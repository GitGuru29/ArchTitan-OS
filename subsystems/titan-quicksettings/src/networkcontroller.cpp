#include "networkcontroller.h"
#include <QProcess>
#include <QDebug>
#include <QPointer>
#include <algorithm>

// Both network names and connection profiles can contain escaped colons.
static QStringList nmcliFields(const QString &line)
{
    // nmcli -t format escapes colons as \:
    QStringList parts;
    QString cur;
    bool esc = false;
    for (QChar c : line) {
        if (esc) {
            cur.append(c);
            esc = false;
        } else if (c == '\\') {
            esc = true;
        } else if (c == ':') {
            parts.append(cur);
            cur.clear();
        } else {
            cur.append(c);
        }
    }
    parts.append(cur);

    return parts;
}

NetworkController::NetworkController(QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
{
    connect(m_timer, &QTimer::timeout, this, &NetworkController::queryStatus);
}

void NetworkController::setPanelVisible(bool visible)
{
    if (visible == m_timer->isActive()) return;
    if (visible) {
        m_timer->start(5000);
        queryStatus();
    } else {
        m_timer->stop();
        m_statusQuery.cancel();
        setWifiPageVisible(false);
    }
}

void NetworkController::setWifiPageVisible(bool visible)
{
    if (visible == m_wifiPageVisible) return;
    m_wifiPageVisible = visible;
    if (visible) {
        scanNetworks();
    } else if (m_isScanning) {
        m_scanQuery.cancel();
        m_isScanning = false;
        emit isScanningChanged();
    }
}

void NetworkController::queryStatus()
{
    m_statusQuery.run("nmcli", {"radio", "wifi"}, [this](int code, const QString &out) {
        if (code != 0) return;
        const bool enabled = out.compare("enabled", Qt::CaseInsensitive) == 0;
        if (enabled != m_wifiEnabled) {
            m_wifiEnabled = enabled;
            emit wifiEnabledChanged();
            if (enabled && m_wifiPageVisible) scanNetworks();
        }
        if (!enabled) {
            setConnection({});
            return;
        }

        m_statusQuery.run("nmcli", {"-t", "-f", "DEVICE,TYPE,STATE,CONNECTION", "dev"},
                          [this](int code, const QString &devices) {
            if (code == 0) {
                for (const QString &line : devices.split('\n', Qt::SkipEmptyParts)) {
                    const auto fields = nmcliFields(line);
                    if (fields.value(1) == "wifi" && fields.value(2) == "connected"
                        && !fields.value(3).isEmpty()) {
                        setConnection(fields.at(3));
                        return;
                    }
                }
            }
            queryActiveConnection();
        });
    });
}

void NetworkController::queryActiveConnection()
{
    m_statusQuery.run("nmcli", {"-t", "-f", "NAME,TYPE", "con", "show", "--active"},
                      [this](int code, const QString &connections) {
        if (code != 0) return;
        for (const QString &line : connections.split('\n', Qt::SkipEmptyParts)) {
            const auto fields = nmcliFields(line);
            const auto type = fields.value(1);
            if (type.contains("wireless") || type == "wifi") {
                setConnection(fields.first());
                return;
            }
        }
        setConnection({});
    });
}

void NetworkController::setConnection(const QString &name)
{
    const bool connected = !name.isEmpty();
    const QString ssid = !m_wifiEnabled ? "Disabled" : (connected ? name : "Not connected");
    if (m_connected != connected) {
        m_connected = connected;
        emit connectedChanged();
    }
    if (m_ssid != ssid) {
        m_ssid = ssid;
        emit ssidChanged();
    }
}

void NetworkController::toggleWifi()
{
    m_statusQuery.cancel();
    m_wifiEnabled = !m_wifiEnabled;
    emit wifiEnabledChanged();
    setConnection({});
    QProcess::startDetached("nmcli", {"radio", "wifi", m_wifiEnabled ? "on" : "off"});
    QTimer::singleShot(800, this, &NetworkController::refresh);
}

void NetworkController::refresh()
{
    if (!m_timer->isActive()) return;
    queryStatus();
    if (m_wifiPageVisible) scanNetworks();
}

void NetworkController::scanNetworks()
{
    if (m_isScanning || !m_wifiEnabled || !m_wifiPageVisible) return;
    m_isScanning = true;
    emit isScanningChanged();
    m_scanQuery.run("nmcli", {"-t", "-f", "IN-USE,SSID,SIGNAL,SECURITY", "dev", "wifi", "list", "--rescan", "auto"},
                    [this](int code, const QString &out) {
        if (code == 0 && m_wifiEnabled) parseWifiList(out);
        m_isScanning = false;
        emit isScanningChanged();
    }, 12000);
}

void NetworkController::parseWifiList(const QString &output)
{
    QMap<QString, QVariantMap> networkMap;

    QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList parts = nmcliFields(line);
        if (parts.size() < 4)
            continue;

        bool inUse = (parts[0].trimmed() == "*");
        QString ssid = parts[1].trimmed();
        if (ssid.isEmpty() || ssid == "--")
            continue;

        int signal = parts[2].toInt();
        QString security = parts[3].trimmed();
        bool isProtected = (!security.isEmpty() && security != "--");

        if (!networkMap.contains(ssid) || signal > networkMap[ssid]["signal"].toInt() || inUse) {
            QVariantMap item;
            item["ssid"] = ssid;
            item["signal"] = signal;
            item["security"] = security;
            item["isProtected"] = isProtected;
            item["inUse"] = inUse;
            networkMap[ssid] = item;
        }
    }

    QVariantList list;
    for (auto it = networkMap.begin(); it != networkMap.end(); ++it) {
        list.append(it.value());
    }

    // Sort: inUse at top, then signal descending
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        QVariantMap ma = a.toMap();
        QVariantMap mb = b.toMap();
        if (ma["inUse"].toBool() != mb["inUse"].toBool())
            return ma["inUse"].toBool();
        return ma["signal"].toInt() > mb["signal"].toInt();
    });

    m_wifiList = list;
    emit wifiListChanged();
}

void NetworkController::connectToNetwork(const QString &ssid, const QString &password)
{
    if (m_isConnecting || ssid.isEmpty())
        return;

    m_isConnecting = true;
    m_statusMessage = QStringLiteral("Connecting to %1...").arg(ssid);
    emit isConnectingChanged();
    emit statusMessageChanged();

    // If password was provided, delete any stale or conflicting profile for this SSID
    // so NetworkManager does not fail with cached/stale secrets or duplicate profile errors.
    if (!password.isEmpty()) {
        QProcess delProc;
        delProc.start("nmcli", {"connection", "delete", "id", ssid});
        delProc.waitForFinished(1000);
    }

    auto *proc = new QProcess(this);
    proc->closeWriteChannel(); // Ensure stdin is closed so nmcli cannot block on interactive prompts

    QPointer<QProcess> safeProc(proc);
    QTimer::singleShot(25000, this, [this, safeProc, ssid]() {
        if (safeProc && safeProc->state() != QProcess::NotRunning) {
            safeProc->kill();
            m_isConnecting = false;
            m_statusMessage = QStringLiteral("Connection timed out");
            emit isConnectingChanged();
            emit statusMessageChanged();
            emit connectionResult(false, m_statusMessage);
        }
    });

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, ssid](int exitCode, QProcess::ExitStatus) {
        m_isConnecting = false;
        emit isConnectingChanged();

        if (exitCode == 0) {
            m_statusMessage = QStringLiteral("Connected to %1").arg(ssid);
            emit statusMessageChanged();
            emit connectionResult(true, m_statusMessage);
            m_statusQuery.cancel();
            refresh();
        } else {
            QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
            if (err.isEmpty())
                err = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
            m_statusMessage = err.isEmpty() ? QStringLiteral("Failed to connect to %1").arg(ssid) : err;
            emit statusMessageChanged();
            emit connectionResult(false, m_statusMessage);
        }
        proc->deleteLater();
    });

    QStringList args;
    args << "--wait" << "20" << "dev" << "wifi" << "connect" << ssid;
    if (!password.isEmpty()) {
        args << "password" << password;
    }
    proc->start("nmcli", args);
}

void NetworkController::disconnectNetwork()
{
    if (m_connected && !m_ssid.isEmpty() && m_ssid != "Not connected") {
        QProcess::startDetached("nmcli", {"con", "down", "id", m_ssid});
    }

    // Disconnect any active wifi interface dynamically without hardcoding wlan0
    QProcess::startDetached("bash", {"-c", "for d in $(nmcli -t -f DEVICE,TYPE dev 2>/dev/null | grep ':wifi$' | cut -d: -f1); do nmcli dev disconnect \"$d\" 2>/dev/null; done"});

    QTimer::singleShot(800, this, &NetworkController::refresh);
}
