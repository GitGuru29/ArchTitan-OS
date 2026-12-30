#include "networkcontroller.h"
#include <QProcess>
#include <QDebug>
#include <QPointer>
#include <algorithm>
#include <memory>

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

static QString tempConnectionName(const QString &ssid)
{
    return ssid + QStringLiteral(".__archtitan_tmp");
}

void NetworkController::connectToNetwork(const QString &ssid, const QString &password)
{
    if (m_isConnecting || ssid.isEmpty())
        return;

    m_isConnecting = true;
    m_statusMessage = QStringLiteral("Connecting to %1...").arg(ssid);
    emit isConnectingChanged();
    emit statusMessageChanged();

    // No password supplied: connect using any open/saved profile as-is.
    if (password.isEmpty()) {
        runWifiConnect(ssid, password, {}, {});
        return;
    }

    // Check existing NetworkManager profiles asynchronously before changing anything.
    // Deleting an existing profile up-front blocks the UI thread and destroys a
    // working saved profile if the new password fails or contains a typo.
    auto *probe = new QProcess(this);
    probe->setStandardInputFile(QProcess::nullDevice());
    auto probeDone = std::make_shared<bool>(false);
    auto *probeTimeout = new QTimer(probe);
    probeTimeout->setSingleShot(true);

    QPointer<NetworkController> self(this);
    auto finishProbe = [self, probe, probeTimeout, probeDone, ssid, password](bool ok) {
        if (*probeDone)
            return;
        *probeDone = true;
        probeTimeout->stop();

        QStringList oldUuids;
        QStringList staleTmpUuids;
        const QString tmpName = tempConnectionName(ssid);
        if (ok) {
            const QString out = QString::fromUtf8(probe->readAllStandardOutput());
            for (const QString &line : out.split('\n', Qt::SkipEmptyParts)) {
                const QStringList fields = nmcliFields(line);
                if (fields.size() < 2)
                    continue;
                const QString uuid = fields[0].trimmed();
                const QString name = fields[1];
                if (uuid.isEmpty())
                    continue;
                if (name == ssid)
                    oldUuids.append(uuid);
                else if (name == tmpName)
                    staleTmpUuids.append(uuid);
            }
        }
        probe->deleteLater();
        if (!self)
            return;

        auto launchConnect = [self, ssid, password, tmpName, oldUuids]() {
            if (!self)
                return;
            if (oldUuids.isEmpty())
                self->runWifiConnect(ssid, password, {}, {});
            else
                self->runWifiConnect(ssid, password, tmpName, oldUuids);
        };

        if (staleTmpUuids.isEmpty()) {
            launchConnect();
            return;
        }

        // Remove leftover temporary profiles from a prior interrupted attempt asynchronously.
        auto *cleanProc = new QProcess(self);
        cleanProc->setStandardInputFile(QProcess::nullDevice());
        connect(cleanProc, &QProcess::finished, self, [cleanProc, launchConnect](int, QProcess::ExitStatus) {
            cleanProc->deleteLater();
            launchConnect();
        });
        connect(cleanProc, &QProcess::errorOccurred, self, [cleanProc, launchConnect](QProcess::ProcessError err) {
            if (err == QProcess::FailedToStart) {
                cleanProc->deleteLater();
                launchConnect();
            }
        });
        QStringList cleanArgs{"connection", "delete", "uuid"};
        cleanArgs.append(staleTmpUuids);
        cleanProc->start(QStringLiteral("nmcli"), cleanArgs);
    };

    connect(probeTimeout, &QTimer::timeout, probe, [probe, finishProbe]() {
        probe->kill();
        finishProbe(false);
    });
    connect(probe, &QProcess::finished, this, [finishProbe](int code, QProcess::ExitStatus status) {
        finishProbe(status == QProcess::NormalExit && code == 0);
    });
    connect(probe, &QProcess::errorOccurred, this, [finishProbe](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart)
            finishProbe(false);
    });
    probeTimeout->start(5000);
    probe->start(QStringLiteral("nmcli"), {"-t", "-f", "UUID,NAME", "connection", "show"});
}

void NetworkController::runWifiConnect(const QString &ssid, const QString &password,
                                       const QString &tempName, const QStringList &oldUuids)
{
    auto *proc = new QProcess(this);
    proc->setStandardInputFile(QProcess::nullDevice());
    auto done = std::make_shared<bool>(false);
    auto *timeoutTimer = new QTimer(proc);
    timeoutTimer->setSingleShot(true);

    QPointer<NetworkController> self(this);
    connect(timeoutTimer, &QTimer::timeout, proc, [self, proc, done, ssid, tempName]() {
        if (*done)
            return;
        *done = true;
        proc->kill();
        proc->deleteLater();
        if (!tempName.isEmpty())
            QProcess::startDetached(QStringLiteral("nmcli"), {"connection", "delete", "id", tempName});
        if (!self)
            return;
        self->m_isConnecting = false;
        self->m_statusMessage = QStringLiteral("Connection timed out");
        emit self->isConnectingChanged();
        emit self->statusMessageChanged();
        emit self->connectionResult(false, self->m_statusMessage);
    });

    auto handleFinish = [self, proc, timeoutTimer, done, ssid, tempName, oldUuids](int exitCode, QProcess::ExitStatus status) {
        if (*done)
            return;
        *done = true;
        timeoutTimer->stop();

        const bool ok = (status == QProcess::NormalExit && exitCode == 0);
        const QString stderrStr = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        const QString stdoutStr = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
        proc->deleteLater();

        if (!self)
            return;

        if (ok) {
            if (!tempName.isEmpty() && !oldUuids.isEmpty()) {
                self->finalizeTempProfile(ssid, tempName, oldUuids);
                return;
            }
            self->m_isConnecting = false;
            emit self->isConnectingChanged();
            self->m_statusMessage = QStringLiteral("Connected to %1").arg(ssid);
            emit self->statusMessageChanged();
            emit self->connectionResult(true, self->m_statusMessage);
            self->m_statusQuery.cancel();
            self->refresh();
        } else {
            if (!tempName.isEmpty())
                QProcess::startDetached(QStringLiteral("nmcli"), {"connection", "delete", "id", tempName});
            self->m_isConnecting = false;
            emit self->isConnectingChanged();
            const QString err = !stderrStr.isEmpty() ? stderrStr : stdoutStr;
            self->m_statusMessage = err.isEmpty() ? QStringLiteral("Failed to connect to %1").arg(ssid) : err;
            emit self->statusMessageChanged();
            emit self->connectionResult(false, self->m_statusMessage);
        }
    };

    connect(proc, &QProcess::finished, this, handleFinish);
    connect(proc, &QProcess::errorOccurred, this, [handleFinish](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart)
            handleFinish(-1, QProcess::CrashExit);
    });

    QStringList args;
    args << "--wait" << "20" << "dev" << "wifi" << "connect" << ssid;
    if (!password.isEmpty()) {
        args << "password" << password;
    }
    if (!tempName.isEmpty()) {
        args << "name" << tempName;
    }
    timeoutTimer->start(25000);
    proc->start(QStringLiteral("nmcli"), args);
}

void NetworkController::finalizeTempProfile(const QString &ssid, const QString &tempName,
                                            const QStringList &oldUuids)
{
    QPointer<NetworkController> self(this);
    auto *delProc = new QProcess(this);
    delProc->setStandardInputFile(QProcess::nullDevice());

    auto renameAndFinish = [self, ssid, tempName]() {
        if (!self)
            return;
        auto *modProc = new QProcess(self);
        modProc->setStandardInputFile(QProcess::nullDevice());
        auto complete = [self, modProc, ssid]() {
            modProc->deleteLater();
            if (!self)
                return;
            self->m_isConnecting = false;
            emit self->isConnectingChanged();
            self->m_statusMessage = QStringLiteral("Connected to %1").arg(ssid);
            emit self->statusMessageChanged();
            emit self->connectionResult(true, self->m_statusMessage);
            self->m_statusQuery.cancel();
            self->refresh();
        };
        connect(modProc, &QProcess::finished, self, [complete](int, QProcess::ExitStatus) { complete(); });
        connect(modProc, &QProcess::errorOccurred, self, [complete](QProcess::ProcessError err) {
            if (err == QProcess::FailedToStart) complete();
        });
        modProc->start(QStringLiteral("nmcli"), {"connection", "modify", "id", tempName, "connection.id", ssid});
    };

    connect(delProc, &QProcess::finished, this, [delProc, renameAndFinish](int, QProcess::ExitStatus) {
        delProc->deleteLater();
        renameAndFinish();
    });
    connect(delProc, &QProcess::errorOccurred, this, [delProc, renameAndFinish](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            delProc->deleteLater();
            renameAndFinish();
        }
    });

    QStringList delArgs{"connection", "delete", "uuid"};
    delArgs.append(oldUuids);
    delProc->start(QStringLiteral("nmcli"), delArgs);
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
