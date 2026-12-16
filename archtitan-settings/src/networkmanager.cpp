#include "networkmanager.h"
#include <QProcess>
#include <QRegularExpression>
#include <QGuiApplication>
#include <QClipboard>
#include <QSet>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QPointer>
#include <QMetaObject>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace {
struct NetworkSnapshot {
    QString connectedSsid;
    bool isConnected = false;
    bool wifiEnabled = true;
    bool ethernetConnected = false;
    QString ethernetInterface;
    QString primaryConnectionType = QStringLiteral("none");
    QString ethernetIpAddress;
    QString ethernetLinkSpeed;
    QString ipAddress;
    QString ipv6Address;
    QString macAddress;
    QString linkSpeed = QStringLiteral("—");
    int signalStrength = 0;
    QString gatewayAddress;
    QString dnsServers;
    QStringList savedNetworks;
};

static QString runShellOut(const QString &cmd, int timeoutMs = 1000) {
    QProcess proc;
    proc.start(QStringLiteral("bash"), {QStringLiteral("-c"), cmd});
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(100);
        return {};
    }
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

static QString readFirstLine(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(f.readLine()).trimmed();
}

static NetworkSnapshot collectNetworkSnapshot() {
    NetworkSnapshot snap;

    // 1. Wi-Fi status & active SSID
    QString wifiOut = runShellOut(
        QStringLiteral("nmcli -g DEVICE,TYPE,STATE,CONNECTION dev status 2>/dev/null | grep ':wifi:connected:'"), 1500);
    if (wifiOut.isEmpty()) {
        wifiOut = runShellOut(
            QStringLiteral("nmcli -t -f NAME,TYPE,STATE con show --active 2>/dev/null | grep -iE 'wireless|wifi'"), 1000);
    }
    if (!wifiOut.isEmpty()) {
        const QStringList parts = wifiOut.split(':');
        if (parts.size() >= 4 && !parts[3].trimmed().isEmpty()) {
            snap.connectedSsid = parts[3].trimmed();
        } else {
            snap.connectedSsid = parts.value(0).trimmed();
        }
        snap.isConnected = true;
    }

    // Wi-Fi radio status
    snap.wifiEnabled = (runShellOut(QStringLiteral("nmcli radio wifi 2>/dev/null"), 800) == QStringLiteral("enabled"));

    // 2. Ethernet (Wired) status check
    const QString ethOut = runShellOut(
        QStringLiteral("nmcli -g DEVICE,TYPE,STATE dev status 2>/dev/null | grep ':ethernet:connected'"), 1000);
    if (!ethOut.isEmpty()) {
        snap.ethernetConnected = true;
        snap.ethernetInterface = ethOut.split(':').value(0);
    }

    if (snap.ethernetConnected) {
        snap.primaryConnectionType = QStringLiteral("ethernet");
    } else if (snap.isConnected) {
        snap.primaryConnectionType = QStringLiteral("wifi");
    }

    if (snap.ethernetConnected && !snap.ethernetInterface.isEmpty()) {
        snap.ethernetIpAddress = runShellOut(
            QStringLiteral("ip -4 addr show %1 2>/dev/null | grep 'inet ' | awk '{print $2}' | cut -d/ -f1 | head -1")
                .arg(snap.ethernetInterface), 800);
        const QString spdVal = readFirstLine(QStringLiteral("/sys/class/net/%1/speed").arg(snap.ethernetInterface));
        snap.ethernetLinkSpeed = (!spdVal.isEmpty() && spdVal.toInt() > 0)
            ? spdVal + QStringLiteral(" Mb/s")
            : QStringLiteral("1000 Mb/s");
    }

    // 3. IPv4
    snap.ipAddress = runShellOut(
        QStringLiteral("ip -4 addr show | grep 'inet ' | grep -v '127\\.' | awk '{print $2}' | cut -d/ -f1 | head -1"), 1000);

    // 4. IPv6
    snap.ipv6Address = runShellOut(
        QStringLiteral("ip -6 addr show | grep 'inet6' | grep -v 'fe80' | grep -v 'host' | awk '{print $2}' | cut -d/ -f1 | head -1"), 1000);
    if (snap.ipv6Address.isEmpty()) {
        snap.ipv6Address = runShellOut(
            QStringLiteral("ip -6 addr show | grep 'inet6 fe80' | awk '{print $2}' | cut -d/ -f1 | head -1"), 800);
    }

    // 5. MAC Address of active interface
    snap.macAddress = runShellOut(
        QStringLiteral("ip link show | grep -A1 'wl\\|en\\|eth' | grep 'link/ether' | awk '{print $2}' | head -1"), 800).toUpper();

    // 6. Link speed & signal strength (only if Wi-Fi is connected)
    if (snap.isConnected) {
        QString rawSpeed = runShellOut(
            QStringLiteral("iw dev 2>/dev/null | grep -A5 'Interface' | grep bitrate | awk '{print $3,$4}' | head -1"), 800);
        if (rawSpeed.isEmpty()) {
            rawSpeed = runShellOut(
                QStringLiteral("nmcli -t -f IN-USE,RATE dev wifi 2>/dev/null | grep '^\\*' | cut -d: -f2"), 800);
        }
        snap.linkSpeed = rawSpeed.isEmpty() ? QStringLiteral("—") : rawSpeed;
        snap.signalStrength = runShellOut(
            QStringLiteral("nmcli -t -f IN-USE,SIGNAL dev wifi 2>/dev/null | grep '^\\*' | cut -d: -f2"), 1000).toInt();
    }

    // 7. Gateway Address
    snap.gatewayAddress = runShellOut(
        QStringLiteral("ip route show | grep default | awk '{print $3}' | head -1"), 800);

    // 8. DNS Servers (direct file read — zero subprocess)
    {
        QFile resolv(QStringLiteral("/etc/resolv.conf"));
        QStringList dnsList;
        if (resolv.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream ts(&resolv);
            while (!ts.atEnd()) {
                const QString line = ts.readLine().trimmed();
                if (line.startsWith(QStringLiteral("nameserver"))) {
                    const QString addr = line.section(QRegularExpression(QStringLiteral("\\s+")), 1, 1);
                    if (!addr.isEmpty()) dnsList.append(addr);
                }
            }
        }
        snap.dnsServers = dnsList.join(QStringLiteral(", "));
    }

    // 9. Saved Networks
    const QString savedOut = runShellOut(
        QStringLiteral("nmcli -g NAME,TYPE con show 2>/dev/null | grep ':802-11-wireless' | cut -d: -f1"), 1000);
    for (const QString &line : savedOut.split('\n')) {
        const QString s = line.trimmed();
        if (!s.isEmpty()) snap.savedNetworks.append(s);
    }

    return snap;
}
} // namespace

NetworkManager::NetworkManager(QObject *parent) : QObject(parent) {
    m_connectedSsid = QStringLiteral("Disconnected");
    m_isConnected = false;
    m_wifiEnabled = true;

    // Periodic auto-poll timer every 5 seconds — ONLY runs while NetworkPage is active
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(5000);
    connect(m_pollTimer, &QTimer::timeout, this, &NetworkManager::refreshStatus);

    // Periodic speed & ping timer every 1 second (Started on-demand)
    m_speedTimer = new QTimer(this);
    connect(m_speedTimer, &QTimer::timeout, this, &NetworkManager::updateSpeedAndPing);
}

void NetworkManager::setPageActive(bool active) {
    if (m_pageActive == active) return;
    m_pageActive = active;
    if (active) {
        refreshStatus();
        scanNetworks();
        m_pollTimer->start();
    } else {
        m_pollTimer->stop();
    }
}

bool NetworkManager::isSpeedTestRunning() const {
    return m_isSpeedTestRunning;
}

void NetworkManager::toggleSpeedTest() {
    if (m_isSpeedTestRunning) {
        m_speedTimer->stop();
        m_isSpeedTestRunning = false;
        
        m_uploadSpeed = "0 B/s";
        m_downloadSpeed = "0 B/s";
        m_uploadSpeedBps = 0.0;
        m_downloadSpeedBps = 0.0;
        m_pingMs = -1;
        
        emit uploadSpeedChanged();
        emit downloadSpeedChanged();
        emit pingMsChanged();
    } else {
        m_isSpeedTestRunning = true;
        m_prevRxBytes = 0;
        m_prevTxBytes = 0;
        m_lastSpeedTimeMs = 0;
        
        m_speedTimer->start(1000);
    }
    emit isSpeedTestRunningChanged();
}

void NetworkManager::refreshStatus() {
    if (m_isRefreshing.exchange(true))
        return;

    QPointer<NetworkManager> self(this);
    (void)QtConcurrent::run([self]() {
        NetworkSnapshot snap = collectNetworkSnapshot();
        if (!self) return;

        QMetaObject::invokeMethod(self, [self, snap = std::move(snap)]() {
            if (!self) return;

            if (self->m_connectedSsid != snap.connectedSsid) {
                self->m_connectedSsid = snap.connectedSsid;
                emit self->connectedSsidChanged();
            }
            if (self->m_isConnected != snap.isConnected) {
                self->m_isConnected = snap.isConnected;
                emit self->isConnectedChanged();
            }
            if (self->m_wifiEnabled != snap.wifiEnabled) {
                self->m_wifiEnabled = snap.wifiEnabled;
                emit self->wifiEnabledChanged();
            }
            if (self->m_ethernetConnected != snap.ethernetConnected) {
                self->m_ethernetConnected = snap.ethernetConnected;
                emit self->ethernetConnectedChanged();
            }
            if (self->m_ethernetInterface != snap.ethernetInterface) {
                self->m_ethernetInterface = snap.ethernetInterface;
                emit self->ethernetInterfaceChanged();
            }
            if (self->m_primaryConnectionType != snap.primaryConnectionType) {
                self->m_primaryConnectionType = snap.primaryConnectionType;
                emit self->primaryConnectionTypeChanged();
            }
            if (self->m_ethernetIpAddress != snap.ethernetIpAddress) {
                self->m_ethernetIpAddress = snap.ethernetIpAddress;
                emit self->ethernetIpAddressChanged();
            }
            if (self->m_ethernetLinkSpeed != snap.ethernetLinkSpeed) {
                self->m_ethernetLinkSpeed = snap.ethernetLinkSpeed;
                emit self->ethernetLinkSpeedChanged();
            }
            if (self->m_ipAddress != snap.ipAddress) {
                self->m_ipAddress = snap.ipAddress;
                emit self->ipAddressChanged();
            }
            if (self->m_ipv6Address != snap.ipv6Address) {
                self->m_ipv6Address = snap.ipv6Address;
                emit self->ipv6AddressChanged();
            }
            if (self->m_macAddress != snap.macAddress) {
                self->m_macAddress = snap.macAddress;
                emit self->macAddressChanged();
            }
            if (self->m_linkSpeed != snap.linkSpeed) {
                self->m_linkSpeed = snap.linkSpeed;
                emit self->linkSpeedChanged();
            }
            if (self->m_signalStrength != snap.signalStrength) {
                self->m_signalStrength = snap.signalStrength;
                emit self->signalStrengthChanged();
            }
            if (self->m_gatewayAddress != snap.gatewayAddress) {
                self->m_gatewayAddress = snap.gatewayAddress;
                emit self->gatewayAddressChanged();
            }
            if (self->m_dnsServers != snap.dnsServers) {
                self->m_dnsServers = snap.dnsServers;
                emit self->dnsServersChanged();
            }
            if (self->m_savedNetworks != snap.savedNetworks) {
                self->m_savedNetworks = snap.savedNetworks;
                emit self->savedNetworksChanged();
            }

            self->m_isRefreshing.store(false);
        }, Qt::QueuedConnection);
    });
}

bool NetworkManager::wifiEnabled() const { return m_wifiEnabled; }
void NetworkManager::setWifiEnabled(bool v) {
    if (m_wifiEnabled == v) return;
    m_wifiEnabled = v;
    QProcess::startDetached("nmcli", {"radio", "wifi", v ? "on" : "off"});
    emit wifiEnabledChanged();
    QTimer::singleShot(1500, this, &NetworkManager::scanNetworks);
}

QString NetworkManager::connectedSsid() const { return m_connectedSsid; }
int NetworkManager::signalStrength() const { return m_signalStrength; }
QString NetworkManager::ipAddress() const { return m_ipAddress; }
QString NetworkManager::ipv6Address() const { return m_ipv6Address; }
QString NetworkManager::macAddress() const { return m_macAddress; }
QString NetworkManager::linkSpeed() const { return m_linkSpeed; }
bool NetworkManager::isConnected() const { return m_isConnected; }
QStringList NetworkManager::availableNetworks() const { return m_availableNetworks; }
QVariantList NetworkManager::scannedNetworks() const { return m_scannedNetworks; }
QStringList NetworkManager::savedNetworks() const { return m_savedNetworks; }

bool NetworkManager::ethernetConnected() const { return m_ethernetConnected; }
QString NetworkManager::ethernetInterface() const { return m_ethernetInterface; }
QString NetworkManager::ethernetIpAddress() const { return m_ethernetIpAddress; }
QString NetworkManager::ethernetLinkSpeed() const { return m_ethernetLinkSpeed; }
QString NetworkManager::primaryConnectionType() const { return m_primaryConnectionType; }

QString NetworkManager::gatewayAddress() const { return m_gatewayAddress; }
QString NetworkManager::dnsServers() const { return m_dnsServers; }

bool NetworkManager::isScanning() const { return m_isScanning; }
bool NetworkManager::isConnecting() const { return m_isConnecting; }
QString NetworkManager::connectingSsid() const { return m_connectingSsid; }

QString NetworkManager::uploadSpeed() const { return m_uploadSpeed; }
QString NetworkManager::downloadSpeed() const { return m_downloadSpeed; }
double NetworkManager::uploadSpeedBps() const { return m_uploadSpeedBps; }
double NetworkManager::downloadSpeedBps() const { return m_downloadSpeedBps; }
int NetworkManager::pingMs() const { return m_pingMs; }

QString NetworkManager::formatBytesPerSec(double bytesPerSec) const {
    if (bytesPerSec < 1024.0) {
        return QString::number(bytesPerSec, 'f', 0) + " B/s";
    } else if (bytesPerSec < 1024.0 * 1024.0) {
        return QString::number(bytesPerSec / 1024.0, 'f', 1) + " KB/s";
    } else if (bytesPerSec < 1024.0 * 1024.0 * 1024.0) {
        return QString::number(bytesPerSec / (1024.0 * 1024.0), 'f', 1) + " MB/s";
    } else {
        return QString::number(bytesPerSec / (1024.0 * 1024.0 * 1024.0), 'f', 2) + " GB/s";
    }
}

void NetworkManager::updateSpeedAndPing() {
    qDebug() << "updateSpeedAndPing called";
    // 1. Calculate Upload & Download speed from /proc/net/dev
    qint64 totalRxBytes = 0;
    qint64 totalTxBytes = 0;

        QFile file("/proc/net/dev");
        if (file.open(QIODevice::ReadOnly)) {
            QString content = file.readAll();
            QStringList lines = content.split('\n');
            for (const QString &rawLine : lines) {
                QString line = rawLine.trimmed();
                if (line.isEmpty() || line.startsWith("Inter-") || line.startsWith("face")) continue;

                int colonIdx = line.indexOf(':');
                if (colonIdx == -1) continue;

                QString ifaceName = line.left(colonIdx).trimmed();
                if (ifaceName == "lo") continue;

                QString stats = line.mid(colonIdx + 1).trimmed();
                QStringList tokens = stats.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (tokens.size() >= 9) {
                    totalRxBytes += tokens[0].toLongLong();
                    totalTxBytes += tokens[8].toLongLong();
                }
            }
            file.close();
        }


    qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (m_lastSpeedTimeMs > 0 && nowMs > m_lastSpeedTimeMs) {
        double deltaSec = (nowMs - m_lastSpeedTimeMs) / 1000.0;
        if (deltaSec > 0.1) {
            double rxDiff = (totalRxBytes >= m_prevRxBytes) ? (totalRxBytes - m_prevRxBytes) : 0;
            double txDiff = (totalTxBytes >= m_prevTxBytes) ? (totalTxBytes - m_prevTxBytes) : 0;

            m_downloadSpeedBps = rxDiff / deltaSec;
            m_uploadSpeedBps = txDiff / deltaSec;

            m_downloadSpeed = formatBytesPerSec(m_downloadSpeedBps);
            m_uploadSpeed = formatBytesPerSec(m_uploadSpeedBps);

            emit downloadSpeedChanged();
    qDebug() << "Speed:" << m_downloadSpeed << m_uploadSpeed;
            emit uploadSpeedChanged();
        }
    }

    m_prevRxBytes = totalRxBytes;
    m_prevTxBytes = totalTxBytes;
    m_lastSpeedTimeMs = nowMs;

    // 2. Ping Latency Measurement
    if (!m_isCheckingPing && (m_isConnected || m_ethernetConnected || !m_gatewayAddress.isEmpty())) {
        m_isCheckingPing = true;
        QString pingTarget = !m_gatewayAddress.isEmpty() ? m_gatewayAddress : "1.1.1.1";
        QProcess *pingProc = new QProcess(this);
        connect(pingProc, &QProcess::finished, this, [this, pingProc](int code, QProcess::ExitStatus) {
            QString out = pingProc->readAllStandardOutput();
            pingProc->deleteLater();

            int newPing = -1;
            if (code == 0) {
                QRegularExpression re("time=([0-9.]+)\\s*ms");
                QRegularExpressionMatch match = re.match(out);
                if (match.hasMatch()) {
                    newPing = qRound(match.captured(1).toDouble());
                }
            }

            if (m_pingMs != newPing) {
                m_pingMs = newPing;
                emit pingMsChanged();
            }
            m_isCheckingPing = false;
        });

        pingProc->start("ping", {"-c", "1", "-w", "2", pingTarget});
    } else if (!m_isConnected && !m_ethernetConnected && m_gatewayAddress.isEmpty()) {
        if (m_pingMs != -1) {
            m_pingMs = -1;
            emit pingMsChanged();
        }
    }
}

void NetworkManager::scanNetworks() {
    if (m_isScanning) return;
    m_isScanning = true;
    emit isScanningChanged();

    QProcess *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p]() {
        QString out = p->readAllStandardOutput().trimmed();
        p->deleteLater();

        QVariantList newList;
        QStringList plainSsids;
        QSet<QString> seenSsids;

        for (const QString &line : out.split('\n')) {
            if (line.trimmed().isEmpty()) continue;
            // Output format: IN-USE:SSID:SIGNAL:SECURITY
            QStringList parts = line.split(':');
            if (parts.size() < 4) continue;

            bool inUse = (parts[0].trimmed() == "*");
            QString ssid = parts[1].trimmed();
            int signal = parts[2].trimmed().toInt();
            QString security = parts[3].trimmed();

            if (ssid.isEmpty()) continue;
            if (seenSsids.contains(ssid)) continue;
            seenSsids.insert(ssid);

            bool isSaved = m_savedNetworks.contains(ssid);

            QVariantMap netMap;
            netMap["ssid"] = ssid;
            netMap["signal"] = signal;
            netMap["security"] = security;
            netMap["isConnected"] = inUse || (m_isConnected && m_connectedSsid == ssid);
            netMap["isSaved"] = isSaved;

            newList.append(netMap);
        }

        // Sort scanned networks by signal strength descending (highest speed/signal first)
        std::sort(newList.begin(), newList.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap()["signal"].toInt() > b.toMap()["signal"].toInt();
        });

        // Restrict to Top 10 Speed Networks only
        if (newList.size() > 10) {
            newList = newList.mid(0, 10);
        }

        for (const QVariant &v : newList) {
            plainSsids.append(v.toMap()["ssid"].toString());
        }

        m_scannedNetworks = newList;
        m_availableNetworks = plainSsids;

        emit scannedNetworksChanged();
        emit availableNetworksChanged();

        m_isScanning = false;
        emit isScanningChanged();
    });

    p->start("bash", {"-c", "nmcli -g IN-USE,SSID,SIGNAL,SECURITY dev wifi list --rescan yes 2>/dev/null"});
}

void NetworkManager::connectToNetwork(const QString &ssid, const QString &password) {
    if (ssid.isEmpty() || m_isConnecting) return;

    m_isConnecting = true;
    m_connectingSsid = ssid;
    emit isConnectingChanged();
    emit connectingSsidChanged();

    QProcess *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p, ssid](int code, QProcess::ExitStatus exitStatus) {
        QString errStr = p->readAllStandardError().trimmed();
        if (errStr.isEmpty()) errStr = p->readAllStandardOutput().trimmed();
        p->deleteLater();

        m_isConnecting = false;
        m_connectingSsid.clear();
        emit isConnectingChanged();
        emit connectingSsidChanged();

        if (code == 0 && exitStatus == QProcess::NormalExit) {
            refreshStatus();
            emit connectionSuccess(ssid);
        } else {
            if (errStr.isEmpty()) errStr = "Failed to connect to " + ssid;
            emit connectionError(errStr);
        }
    });

    if (!password.isEmpty()) {
        p->start("nmcli", {"dev", "wifi", "connect", ssid, "password", password});
    } else {
        p->start("nmcli", {"dev", "wifi", "connect", ssid});
    }
}

void NetworkManager::disconnectNetwork() {
    QProcess::startDetached("nmcli", {"dev", "disconnect", "wlan0"});
    m_connectedSsid.clear();
    m_isConnected = false;
    emit connectedSsidChanged();
    emit isConnectedChanged();
    refreshStatus();
}

void NetworkManager::forgetNetwork(const QString &ssid) {
    if (ssid.isEmpty()) return;
    QProcess *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [this, p](int code) {
        p->deleteLater();
        refreshStatus();
        scanNetworks();
    });
    p->start("nmcli", {"connection", "delete", "id", ssid});
}

void NetworkManager::copyToClipboard(const QString &text) {
    if (text.isEmpty()) return;
    QClipboard *cb = QGuiApplication::clipboard();
    if (cb) {
        cb->setText(text);
    }
}


