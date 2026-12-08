#include "controlcentercontroller.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTextStream>
#include <QUuid>

#include <pwd.h>
#include <unistd.h>

namespace {
const QStringList kDefaultLeftTiles = {
    QStringLiteral("wifi"),
    QStringLiteral("bluetooth"),
    QStringLiteral("performance"),
    QStringLiteral("share"),
    QStringLiteral("firewall"),
    QStringLiteral("darkmode"),
    QStringLiteral("dnd"),
    QStringLiteral("airplane"),
};

const QStringList kDefaultRightCards = {
    QStringLiteral("liquidity"),
    QStringLiteral("sharePanel"),
    QStringLiteral("events"),
};
} // namespace

ControlCenterController::ControlCenterController(QObject *parent)
    : QObject(parent)
    , m_telemetryTimer(new QTimer(this))
{
    initIdentity();
    initCatalog();
    applySafeDefaults();
    loadConfig();

    for (int i = 0; i < 20; ++i) {
        m_cpuHistory.append(0);
        m_ramHistory.append(0);
        m_gpuHistory.append(0);
    }

    m_telemetryTimer->setInterval(2000);
    connect(m_telemetryTimer, &QTimer::timeout, this, &ControlCenterController::queryGpuAsync);

    // Seed local "This PC" device immediately so Titan Share is never empty/fabricated
    refreshShareDevices();
    refreshEvents();

    // Lightweight 60s native event reminder check (notifies via notify-send on event start)
    m_reminderTimer = new QTimer(this);
    m_reminderTimer->setInterval(60000);
    connect(m_reminderTimer, &QTimer::timeout, this, &ControlCenterController::checkEventReminders);
    m_reminderTimer->start();
}

void ControlCenterController::initIdentity()
{
    m_hostName = QSysInfo::machineHostName();
    if (m_hostName.isEmpty()) m_hostName = QStringLiteral("ArchTitan");

    struct passwd *pw = getpwuid(getuid());
    if (pw) {
        QString gecos = QString::fromLocal8Bit(pw->pw_gecos).section(',', 0, 0).trimmed();
        m_displayName = !gecos.isEmpty() ? gecos : QString::fromLocal8Bit(pw->pw_name);
    }
    if (m_displayName.isEmpty()) {
        m_displayName = qEnvironmentVariable("USER", QStringLiteral("Titan"));
    }

    QFile osRel(QStringLiteral("/etc/os-release"));
    if (osRel.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString text = QString::fromUtf8(osRel.readAll());
        static const QRegularExpression reVer(QStringLiteral("^VERSION_ID=\"?([^\"\\n]+)\"?"),
                                              QRegularExpression::MultilineOption);
        auto m = reVer.match(text);
        if (m.hasMatch() && !m.captured(1).trimmed().isEmpty()) {
            const QString ver = m.captured(1).trimmed();
            m_osVersion = ver.startsWith('v') ? ver : (QStringLiteral("v") + ver);
        }
    }

    QDir blDir(QStringLiteral("/sys/class/backlight"));
    m_brightnessAvailable = blDir.exists() && !blDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty();
}

void ControlCenterController::initCatalog()
{
    auto entry = [](const QString &key, const QString &name, const QString &cat, const QString &col) {
        QVariantMap m;
        m[QStringLiteral("key")] = key;
        m[QStringLiteral("name")] = name;
        m[QStringLiteral("category")] = cat;
        m[QStringLiteral("column")] = col;
        return m;
    };

    m_widgetCatalog = {
        entry("wifi",        "Wi-Fi",            "Connectivity", "left"),
        entry("bluetooth",   "Bluetooth",        "Connectivity", "left"),
        entry("performance", "Performance Mode", "Performance",  "left"),
        entry("share",       "Titan Share",      "Devices",      "left"),
        entry("firewall",    "Firewall",         "Security",     "left"),
        entry("darkmode",    "Dark Mode",        "Display",      "left"),
        entry("dnd",         "Do Not Disturb",   "System",       "left"),
        entry("airplane",    "Airplane Mode",    "Connectivity", "left"),
        entry("liquidity",   "Titan Pulse",      "Performance",  "right"),
        entry("sharePanel",  "Titan Share Hub",  "Devices",      "right"),
        entry("events",      "Upcoming Events",  "System",       "right"),
    };
}

void ControlCenterController::applySafeDefaults()
{
    m_leftTiles = kDefaultLeftTiles;
    m_rightCards = kDefaultRightCards;
    m_hiddenWidgets.clear();
    m_widgetSizes.clear();
    for (const auto &k : kDefaultLeftTiles)  m_widgetSizes[k] = QStringLiteral("standard");
    for (const auto &k : kDefaultRightCards) m_widgetSizes[k] = QStringLiteral("standard");
}

QString ControlCenterController::configFilePath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + QStringLiteral("/archtitan/control-center.json");
}

void ControlCenterController::loadConfig()
{
    QFile f(configFilePath());
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;

    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        // Corrupted config -> safely recover defaults without crashing
        applySafeDefaults();
        return;
    }

    const QJsonObject obj = doc.object();
    QSet<QString> validLeft(kDefaultLeftTiles.begin(), kDefaultLeftTiles.end());
    QSet<QString> validRight(kDefaultRightCards.begin(), kDefaultRightCards.end());

    if (obj.contains(QStringLiteral("leftTiles")) && obj[QStringLiteral("leftTiles")].isArray()) {
        QStringList loaded;
        for (const auto &v : obj[QStringLiteral("leftTiles")].toArray()) {
            const QString k = v.toString();
            if (validLeft.contains(k) && !loaded.contains(k)) loaded.append(k);
        }
        if (!loaded.isEmpty()) m_leftTiles = loaded;
    }

    if (obj.contains(QStringLiteral("rightCards")) && obj[QStringLiteral("rightCards")].isArray()) {
        QStringList loaded;
        for (const auto &v : obj[QStringLiteral("rightCards")].toArray()) {
            const QString k = v.toString();
            if (validRight.contains(k) && !loaded.contains(k)) loaded.append(k);
        }
        if (!loaded.isEmpty()) m_rightCards = loaded;
    }

    m_hiddenWidgets.clear();
    for (const auto &k : kDefaultLeftTiles)  if (!m_leftTiles.contains(k))  m_hiddenWidgets.append(k);
    for (const auto &k : kDefaultRightCards) if (!m_rightCards.contains(k)) m_hiddenWidgets.append(k);

    if (obj.contains(QStringLiteral("widgetSizes")) && obj[QStringLiteral("widgetSizes")].isObject()) {
        const QJsonObject sz = obj[QStringLiteral("widgetSizes")].toObject();
        for (auto it = sz.begin(); it != sz.end(); ++it) {
            const QString val = it.value().toString();
            if (val == "compact" || val == "standard" || val == "expanded") {
                m_widgetSizes[it.key()] = val;
            }
        }
    }

    if (obj.contains(QStringLiteral("expanded")))      m_expanded      = obj[QStringLiteral("expanded")].toBool(true);
    if (obj.contains(QStringLiteral("reducedMotion"))) m_reducedMotion = obj[QStringLiteral("reducedMotion")].toBool(false);
    if (obj.contains(QStringLiteral("calendarIcs")))   m_customIcsPath = obj[QStringLiteral("calendarIcs")].toString();
}

bool ControlCenterController::saveConfigAtomic()
{
    const QString path = configFilePath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    QJsonObject obj;
    obj[QStringLiteral("version")]       = 1;
    obj[QStringLiteral("leftTiles")]     = QJsonArray::fromStringList(m_leftTiles);
    obj[QStringLiteral("rightCards")]    = QJsonArray::fromStringList(m_rightCards);
    obj[QStringLiteral("hiddenWidgets")] = QJsonArray::fromStringList(m_hiddenWidgets);
    obj[QStringLiteral("widgetSizes")]   = QJsonObject::fromVariantMap(m_widgetSizes);
    obj[QStringLiteral("expanded")]      = m_expanded;
    obj[QStringLiteral("reducedMotion")] = m_reducedMotion;
    if (!m_customIcsPath.isEmpty()) {
        obj[QStringLiteral("calendarIcs")] = m_customIcsPath;
    }

    QSaveFile sf(path);
    if (!sf.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    sf.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return sf.commit();
}

void ControlCenterController::setPanelVisible(bool visible)
{
    if (m_panelVisible == visible) return;
    m_panelVisible = visible;
    if (visible) {
        refreshAll();
        m_telemetryTimer->start();
    } else {
        m_telemetryTimer->stop();
    }
}

void ControlCenterController::refreshAll()
{
    queryGpuAsync();
    queryThmProfile();
    queryFirewall();
    refreshShareDevices();
    refreshEvents();
}

void ControlCenterController::appendHistory(QVariantList &hist, int val)
{
    const int clamped = qBound(0, val, 100);
    if (hist.size() >= 20) hist.removeFirst();
    hist.append(clamped);
}

void ControlCenterController::recordHostStats(int cpuPct, int ramPct)
{
    appendHistory(m_cpuHistory, cpuPct);
    appendHistory(m_ramHistory, ramPct);
    emit telemetryChanged();
}

void ControlCenterController::queryGpuAsync()
{
    if (m_gpuQueryRunning) return;

    // Fast non-blocking sysfs probe for AMD/Intel DRM busy percent
    QDir drm(QStringLiteral("/sys/class/drm"));
    const auto cards = drm.entryList({QStringLiteral("card*")}, QDir::Dirs);
    for (const QString &card : cards) {
        if (card.contains('-')) continue;
        QFile f(QStringLiteral("/sys/class/drm/%1/device/gpu_busy_percent").arg(card));
        if (f.open(QIODevice::ReadOnly)) {
            bool ok = false;
            int pct = QString::fromUtf8(f.readAll()).trimmed().toInt(&ok);
            if (ok) {
                m_gpuAvailable = true;
                m_gpuUsage = qBound(0, pct, 100);
                appendHistory(m_gpuHistory, m_gpuUsage);
                emit telemetryChanged();
                return;
            }
        }
    }

    // Async NVIDIA fallback (never blocks UI thread)
    m_gpuQueryRunning = true;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        m_gpuQueryRunning = false;
        if (exitCode == 0) {
            bool ok = false;
            int pct = QString::fromUtf8(proc->readAllStandardOutput()).trimmed().section('\n', 0, 0).toInt(&ok);
            if (ok) {
                m_gpuAvailable = true;
                m_gpuUsage = qBound(0, pct, 100);
                appendHistory(m_gpuHistory, m_gpuUsage);
                emit telemetryChanged();
            }
        } else {
            appendHistory(m_gpuHistory, m_gpuUsage);
        }
        proc->deleteLater();
    });
    proc->start(QStringLiteral("nvidia-smi"),
                {QStringLiteral("--query-gpu=utilization.gpu"), QStringLiteral("--format=csv,noheader,nounits")});
}

// ─── THM Performance Orchestration Client ─────────────────────────────────────

QString ControlCenterController::thmProfileDesc() const
{
    const QString p = m_thmProfile.toLower();
    if (p.contains("perf"))  return QStringLiteral("Maximum throughput & boost headroom.");
    if (p.contains("saver")) return QStringLiteral("Extended battery & quiet acoustics.");
    return QStringLiteral("Balance performance & power.");
}

void ControlCenterController::queryThmProfile()
{
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            const QString out = QString::fromUtf8(proc->readAllStandardOutput()).trimmed().toLower();
            if (out.contains("performance"))      m_thmProfile = QStringLiteral("Performance");
            else if (out.contains("power-saver")) m_thmProfile = QStringLiteral("Power Saver");
            else if (out.contains("balanced"))    m_thmProfile = QStringLiteral("Balanced");
            else if (!out.isEmpty())              m_thmProfile = out.at(0).toUpper() + out.mid(1);
            if (m_thmState == "unavailable") m_thmState = QStringLiteral("applied");
            emit thmChanged();
        }
        proc->deleteLater();
    });
    proc->start(QStringLiteral("powerprofilesctl"), {QStringLiteral("get")});
}

void ControlCenterController::setThmProfile(const QString &profile)
{
    if (!m_thmProfiles.contains(profile)) return;

    m_thmProfile = profile;
    m_thmState = QStringLiteral("pending");
    m_thmError.clear();
    emit thmChanged();

    // Map ArchTitan power profile cleanly to THM CLI / powerprofilesctl
    QString ppArg = QStringLiteral("balanced");
    if (profile == "Performance") {
        ppArg = QStringLiteral("performance");
    } else if (profile == "Power Saver") {
        ppArg = QStringLiteral("power-saver");
    }

    QString thmSlug = profile.toLower().replace(' ', '-');

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        if (exitCode == 0) {
            m_thmState = QStringLiteral("applied");
            m_thmError.clear();
        } else if (exitCode == 127) {
            m_thmState = QStringLiteral("unavailable");
            m_thmError = QStringLiteral("THM / power-profiles-daemon unavailable");
        } else {
            m_thmState = QStringLiteral("failed");
            const QString errTxt = QString::fromUtf8(proc->readAllStandardError()).trimmed();
            m_thmError = errTxt.isEmpty() ? QStringLiteral("Profile switch failed") : errTxt;
        }
        emit thmChanged();
        proc->deleteLater();
    });

    // Prefer THM CLI when present; fall back to powerprofilesctl (never touches cgroups directly!)
    const QString cmd = QStringLiteral(
        "if command -v titan-hwm >/dev/null 2>&1; then "
        "  titan-hwm profile %1 >/dev/null 2>&1 || powerprofilesctl set %2; "
        "elif command -v powerprofilesctl >/dev/null 2>&1; then "
        "  powerprofilesctl set %2; "
        "else exit 127; fi"
    ).arg(thmSlug, ppArg);

    proc->start(QStringLiteral("bash"), {QStringLiteral("-c"), cmd});
}

void ControlCenterController::cycleThmProfile()
{
    int idx = m_thmProfiles.indexOf(m_thmProfile);
    int next = (idx < 0) ? 0 : (idx + 1) % m_thmProfiles.size();
    setThmProfile(m_thmProfiles.at(next));
}

// ─── Firewall Control (Real ufw / firewalld / nftables) ───────────────────────

void ControlCenterController::queryFirewall()
{
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
        const QStringList parts = out.split(':');
        if (parts.size() >= 2) {
            m_firewallBackend = parts[0];
            m_firewallAvailable = (m_firewallBackend != "none");
            m_firewallActive = (parts[1] == "active");
            m_firewallStatus = !m_firewallAvailable ? QStringLiteral("Unavailable")
                             : (m_firewallActive ? QStringLiteral("On") : QStringLiteral("Off"));
        } else {
            m_firewallAvailable = false;
            m_firewallActive = false;
            m_firewallStatus = QStringLiteral("Unavailable");
        }
        emit firewallChanged();
        proc->deleteLater();
    });

    proc->start(QStringLiteral("bash"), {QStringLiteral("-c"), QStringLiteral(
        "for svc in ufw firewalld nftables; do "
        "  if systemctl list-unit-files ${svc}.service 2>/dev/null | grep -q ${svc}.service; then "
        "    st=$(systemctl is-active ${svc}.service 2>/dev/null || true); "
        "    echo \"${svc}:${st}\"; exit 0; "
        "  fi; "
        "done; echo 'none:inactive'"
    )});
}

void ControlCenterController::toggleFirewall()
{
    if (m_firewallBusy || !m_firewallAvailable) return;
    m_firewallBusy = true;
    m_firewallError.clear();
    emit firewallChanged();

    const QString action = m_firewallActive ? QStringLiteral("stop") : QStringLiteral("start");
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        m_firewallBusy = false;
        if (exitCode != 0) {
            m_firewallError = QStringLiteral("Authorization cancelled or failed");
        }
        queryFirewall();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("pkexec"),
                {QStringLiteral("systemctl"), action, m_firewallBackend + QStringLiteral(".service")});
}

void ControlCenterController::openFirewallSettings()
{
    QProcess::startDetached(QStringLiteral("bash"), {QStringLiteral("-c"),
        QStringLiteral("gufw || firewall-config || archtitan-settings")});
}

// ─── Titan Share (Real Local Discovery & File Transfer) ───────────────────────

void ControlCenterController::toggleShare()
{
    m_shareActive = !m_shareActive;
    m_shareStatus = m_shareActive ? QStringLiteral("Active") : QStringLiteral("Paused");
    emit shareChanged();
    if (m_shareActive) refreshShareDevices();
}

void ControlCenterController::refreshShareDevices()
{
    if (m_shareScanning) return;
    m_shareScanning = true;
    emit shareChanged();

    auto buildLocal = [this]() {
        QVariantMap local;
        local[QStringLiteral("id")]      = QStringLiteral("local");
        local[QStringLiteral("name")]    = QStringLiteral("This PC");
        local[QStringLiteral("sub")]     = m_hostName;
        local[QStringLiteral("type")]    = QStringLiteral("laptop");
        local[QStringLiteral("status")]  = QStringLiteral("Online");
        local[QStringLiteral("online")]  = true;
        local[QStringLiteral("isLocal")] = true;
        return local;
    };

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, buildLocal](int, QProcess::ExitStatus) {
        m_shareScanning = false;
        QVariantList devices;
        devices.append(buildLocal());

        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        const QStringList lines = out.split('\n', Qt::SkipEmptyParts);
        QSet<QString> seen;

        for (const QString &line : lines) {
            const QStringList parts = line.split('\t');
            if (parts.size() < 3) continue;
            const QString id     = parts[0].trimmed();
            const QString name   = parts[1].trimmed();
            const bool    online = (parts[2].trimmed() == "online");
            if (id.isEmpty() || seen.contains(id)) continue;
            seen.insert(id);

            QString type = QStringLiteral("phone");
            const QString low = name.toLower();
            if (low.contains("ipad") || low.contains("tab")) type = QStringLiteral("tablet");
            else if (low.contains("pc") || low.contains("book") || low.contains("laptop")) type = QStringLiteral("laptop");

            QVariantMap d;
            d[QStringLiteral("id")]      = id;
            d[QStringLiteral("name")]    = name;
            d[QStringLiteral("type")]    = type;
            d[QStringLiteral("status")]  = online ? QStringLiteral("Online") : QStringLiteral("Offline");
            d[QStringLiteral("online")]  = online;
            d[QStringLiteral("isLocal")] = false;
            devices.append(d);
        }

        m_shareDevices = devices;
        emit shareChanged();
        proc->deleteLater();
    });

    // Discover real paired/reachable devices via kdeconnect-cli if installed
    proc->start(QStringLiteral("bash"), {QStringLiteral("-c"), QStringLiteral(
        "if command -v kdeconnect-cli >/dev/null 2>&1; then "
        "  avail=$(kdeconnect-cli -a --id-only 2>/dev/null || true); "
        "  kdeconnect-cli -l --id-name-only 2>/dev/null | while IFS= read -r l; do "
        "    id=${l%% *}; name=${l#* }; "
        "    [ -z \"$id\" ] && continue; "
        "    if echo \"$avail\" | grep -qxF \"$id\"; then st=online; else st=offline; fi; "
        "    printf '%s\\t%s\\t%s\\n' \"$id\" \"$name\" \"$st\"; "
        "  done; "
        "fi"
    )});
}

QString ControlCenterController::browseFileToShare()
{
    return QFileDialog::getOpenFileName(nullptr, QStringLiteral("Select File for Titan Share"),
                                        QDir::homePath());
}

void ControlCenterController::sendFileToDevice(const QString &deviceId, const QString &filePath)
{
    if (deviceId.isEmpty() || deviceId == "local" || filePath.isEmpty()) return;
    if (!QFileInfo::exists(filePath)) {
        m_transferError = QStringLiteral("Selected file does not exist");
        emit transferChanged();
        return;
    }
    if (m_transferProc) {
        m_transferProc->kill();
        m_transferProc->deleteLater();
        m_transferProc = nullptr;
    }

    m_transferActive = true;
    m_transferProgress = 25;
    m_transferError.clear();
    m_transferStatus = QStringLiteral("Sending %1...").arg(QFileInfo(filePath).fileName());
    emit transferChanged();

    m_transferProc = new QProcess(this);
    connect(m_transferProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus) {
        m_transferActive = false;
        if (exitCode == 0) {
            m_transferProgress = 100;
            m_transferStatus = QStringLiteral("Transfer complete");
            m_transferError.clear();
        } else {
            m_transferProgress = 0;
            m_transferStatus.clear();
            m_transferError = QStringLiteral("Transfer failed or device unreachable");
        }
        if (m_transferProc) {
            m_transferProc->deleteLater();
            m_transferProc = nullptr;
        }
        emit transferChanged();
    });

    m_transferProc->start(QStringLiteral("kdeconnect-cli"),
                          {QStringLiteral("-d"), deviceId, QStringLiteral("--share"), filePath});
}

void ControlCenterController::cancelTransfer()
{
    if (m_transferProc) {
        m_transferProc->kill();
        m_transferProc->deleteLater();
        m_transferProc = nullptr;
    }
    m_transferActive = false;
    m_transferProgress = 0;
    m_transferStatus = QStringLiteral("Transfer cancelled");
    emit transferChanged();
}

// ─── Native ArchTitan Calendar Event Store + Optional .ics Providers ──────────

QString ControlCenterController::eventsFilePath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + QStringLiteral("/archtitan/events.json");
}

QVariantList ControlCenterController::loadLocalEvents() const
{
    QVariantList result;
    QFile f(eventsFilePath());
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return result;

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return result;

    const QJsonArray arr = doc.object().value(QStringLiteral("events")).toArray();
    for (const QJsonValue &v : arr) {
        if (!v.isObject()) continue;
        const QJsonObject o = v.toObject();
        const QString title = o.value(QStringLiteral("title")).toString().trimmed();
        const QString isoDate = o.value(QStringLiteral("date")).toString().trimmed();
        if (title.isEmpty() || !QDate::fromString(isoDate, Qt::ISODate).isValid()) continue;

        QVariantMap m;
        m[QStringLiteral("id")]     = o.value(QStringLiteral("id")).toString();
        m[QStringLiteral("title")]  = title;
        m[QStringLiteral("date")]   = isoDate;
        m[QStringLiteral("time")]   = o.value(QStringLiteral("time")).toString().trimmed();
        m[QStringLiteral("allDay")] = o.value(QStringLiteral("allDay")).toBool(true);
        m[QStringLiteral("notes")]  = o.value(QStringLiteral("notes")).toString().trimmed();
        m[QStringLiteral("source")] = QStringLiteral("local");
        result.append(m);
    }
    return result;
}

bool ControlCenterController::saveLocalEventsAtomic(const QVariantList &localEvents)
{
    const QString path = eventsFilePath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    QJsonArray arr;
    for (const QVariant &v : localEvents) {
        const QVariantMap m = v.toMap();
        QJsonObject o;
        o[QStringLiteral("id")]     = m.value(QStringLiteral("id")).toString();
        o[QStringLiteral("title")]  = m.value(QStringLiteral("title")).toString();
        o[QStringLiteral("date")]   = m.value(QStringLiteral("date")).toString();
        o[QStringLiteral("time")]   = m.value(QStringLiteral("time")).toString();
        o[QStringLiteral("allDay")] = m.value(QStringLiteral("allDay")).toBool();
        o[QStringLiteral("notes")]  = m.value(QStringLiteral("notes")).toString();
        arr.append(o);
    }

    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("events")]  = arr;

    QSaveFile sf(path);
    if (!sf.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    sf.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return sf.commit();
}

void ControlCenterController::refreshEvents()
{
    struct Ev {
        QString id;
        QDateTime dt;
        QString title;
        QString isoDate;
        QString timeHHMM;
        bool allDay;
        QString notes;
        QString source;
    };
    QList<Ev> list;

    // 1. Load ArchTitan native local events (~/.config/archtitan/events.json)
    const QVariantList localList = loadLocalEvents();
    for (const QVariant &v : localList) {
        const QVariantMap m = v.toMap();
        const QDate d = QDate::fromString(m.value(QStringLiteral("date")).toString(), Qt::ISODate);
        if (!d.isValid()) continue;
        const bool allDay = m.value(QStringLiteral("allDay"), true).toBool();
        const QString tStr = m.value(QStringLiteral("time")).toString();
        QTime t = QTime::fromString(tStr, QStringLiteral("HH:mm"));
        if (allDay || !t.isValid()) t = QTime(0, 0);
        list.append({
            m.value(QStringLiteral("id")).toString(),
            QDateTime(d, t),
            m.value(QStringLiteral("title")).toString(),
            d.toString(Qt::ISODate),
            allDay ? QString() : t.toString(QStringLiteral("HH:mm")),
            allDay,
            m.value(QStringLiteral("notes")).toString(),
            QStringLiteral("local")
        });
    }

    // 2. Also merge optional linked / system .ics calendar files
    QStringList candidates;
    if (!m_customIcsPath.isEmpty()) candidates.append(m_customIcsPath);
    const QString home = QDir::homePath();
    candidates << home + QStringLiteral("/.config/archtitan/events.ics")
               << home + QStringLiteral("/.local/share/evolution/calendar/system/calendar.ics");

    QDir calDir(home + QStringLiteral("/.local/share/calendars"));
    if (calDir.exists()) {
        for (const QString &f : calDir.entryList({QStringLiteral("*.ics")}, QDir::Files)) {
            candidates.append(calDir.filePath(f));
        }
    }

    QStringList existing;
    for (const QString &p : candidates) {
        if (QFileInfo::exists(p) && !existing.contains(p)) existing.append(p);
    }

    for (const QString &path : existing) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
        QTextStream ts(&f);
        bool inEvent = false;
        QString summary;
        QString dtStart;

        while (!ts.atEnd()) {
            const QString line = ts.readLine().trimmed();
            if (line == QStringLiteral("BEGIN:VEVENT")) {
                inEvent = true;
                summary.clear();
                dtStart.clear();
            } else if (line == QStringLiteral("END:VEVENT") && inEvent) {
                inEvent = false;
                if (!summary.isEmpty() && !dtStart.isEmpty()) {
                    bool allDay = (dtStart.length() == 8);
                    QDateTime dt = allDay
                        ? QDateTime(QDate::fromString(dtStart, QStringLiteral("yyyyMMdd")), QTime(0, 0))
                        : QDateTime::fromString(dtStart.left(15), QStringLiteral("yyyyMMdd'T'HHmmss"));
                    if (dt.isValid()) {
                        list.append({
                            QString(),
                            dt,
                            summary,
                            dt.date().toString(Qt::ISODate),
                            allDay ? QString() : dt.time().toString(QStringLiteral("HH:mm")),
                            allDay,
                            QString(),
                            QStringLiteral("ics")
                        });
                    }
                }
            } else if (inEvent) {
                if (line.startsWith(QStringLiteral("SUMMARY:"))) {
                    summary = line.mid(8).trimmed();
                } else if (line.startsWith(QStringLiteral("DTSTART"))) {
                    dtStart = line.section(':', 1).trimmed();
                }
            }
        }
    }

    std::sort(list.begin(), list.end(), [](const Ev &a, const Ev &b) {
        if (a.dt != b.dt) return a.dt < b.dt;
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    });

    const QDate today = QDate::currentDate();
    QVariantList allOut;
    QVariantList upcomingOut;

    auto toMap = [today](const Ev &e) {
        QVariantMap m;
        m[QStringLiteral("id")]        = e.id;
        m[QStringLiteral("title")]     = e.title;
        m[QStringLiteral("date")]      = e.isoDate;
        m[QStringLiteral("time")]      = e.timeHHMM;
        m[QStringLiteral("notes")]     = e.notes;
        m[QStringLiteral("source")]    = e.source;
        m[QStringLiteral("allDay")]    = e.allDay;
        if (e.dt.date() == today)               m[QStringLiteral("dateLabel")] = QStringLiteral("Today");
        else if (e.dt.date() == today.addDays(1)) m[QStringLiteral("dateLabel")] = QStringLiteral("Tomorrow");
        else                                    m[QStringLiteral("dateLabel")] = e.dt.toString(QStringLiteral("MMM d"));
        m[QStringLiteral("timeLabel")] = e.allDay
            ? QStringLiteral("All Day")
            : e.dt.toString(QStringLiteral("h:mm AP"));
        return m;
    };

    for (const Ev &e : list) {
        const QVariantMap m = toMap(e);
        allOut.append(m);
        if (e.dt.date() >= today) {
            upcomingOut.append(m);
        }
    }

    m_calendarConfigured = true;
    m_allEvents = allOut;
    m_events = upcomingOut;
    emit eventsChanged();
}

bool ControlCenterController::addEvent(const QString &title, const QString &isoDate,
                                       const QString &timeHHMM, bool allDay,
                                       const QString &notes)
{
    const QString cleanTitle = title.trimmed();
    const QDate d = QDate::fromString(isoDate.trimmed(), Qt::ISODate);
    if (cleanTitle.isEmpty() || !d.isValid()) return false;

    QString cleanTime;
    bool effectiveAllDay = allDay;
    if (!allDay) {
        QTime parsed = QTime::fromString(timeHHMM.trimmed(), QStringLiteral("HH:mm"));
        if (!parsed.isValid()) parsed = QTime::fromString(timeHHMM.trimmed(), QStringLiteral("H:mm"));
        if (parsed.isValid()) {
            cleanTime = parsed.toString(QStringLiteral("HH:mm"));
        } else {
            effectiveAllDay = true;
        }
    }

    QVariantList local = loadLocalEvents();
    QVariantMap entry;
    entry[QStringLiteral("id")]     = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entry[QStringLiteral("title")]  = cleanTitle;
    entry[QStringLiteral("date")]   = d.toString(Qt::ISODate);
    entry[QStringLiteral("time")]   = cleanTime;
    entry[QStringLiteral("allDay")] = effectiveAllDay;
    entry[QStringLiteral("notes")]  = notes.trimmed();
    local.append(entry);

    if (!saveLocalEventsAtomic(local)) return false;
    refreshEvents();
    return true;
}

bool ControlCenterController::deleteEvent(const QString &eventId)
{
    if (eventId.trimmed().isEmpty()) return false;
    QVariantList local = loadLocalEvents();
    bool removed = false;
    for (int i = local.size() - 1; i >= 0; --i) {
        if (local.at(i).toMap().value(QStringLiteral("id")).toString() == eventId) {
            local.removeAt(i);
            removed = true;
        }
    }
    if (!removed) return false;
    if (!saveLocalEventsAtomic(local)) return false;
    refreshEvents();
    return true;
}

QVariantList ControlCenterController::eventsForDate(const QString &isoDate) const
{
    QVariantList out;
    for (const QVariant &v : m_allEvents) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("date")).toString() == isoDate) {
            out.append(m);
        }
    }
    return out;
}

bool ControlCenterController::hasEventsOnDate(const QString &isoDate) const
{
    for (const QVariant &v : m_allEvents) {
        if (v.toMap().value(QStringLiteral("date")).toString() == isoDate) {
            return true;
        }
    }
    return false;
}

void ControlCenterController::checkEventReminders()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QString todayIso = now.date().toString(Qt::ISODate);
    const QString nowHHMM = now.time().toString(QStringLiteral("HH:mm"));

    for (const QVariant &v : m_events) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("allDay")).toBool()) continue;
        if (m.value(QStringLiteral("date")).toString() != todayIso) continue;
        const QString evTime = m.value(QStringLiteral("time")).toString();
        if (evTime != nowHHMM) continue;

        const QString key = todayIso + QLatin1Char('|') + evTime + QLatin1Char('|') + m.value(QStringLiteral("title")).toString();
        if (m_notifiedEventKeys.contains(key)) continue;
        m_notifiedEventKeys.insert(key);

        const QString title = m.value(QStringLiteral("title")).toString();
        const QString notes = m.value(QStringLiteral("notes")).toString();
        const QString body = notes.isEmpty()
            ? QStringLiteral("Starting now (%1)").arg(m.value(QStringLiteral("timeLabel")).toString())
            : QStringLiteral("%1 · %2").arg(m.value(QStringLiteral("timeLabel")).toString(), notes);
        QProcess::startDetached(QStringLiteral("notify-send"),
                                {QStringLiteral("-a"), QStringLiteral("ArchTitan Calendar"), title, body});
    }
}

void ControlCenterController::linkCalendarFile()
{
    const QString path = QFileDialog::getOpenFileName(
        nullptr, QStringLiteral("Import Calendar (.ics)"),
        QDir::homePath(), QStringLiteral("iCalendar Files (*.ics)"));
    if (!path.isEmpty()) {
        m_customIcsPath = path;
        saveConfigAtomic();
        refreshEvents();
    }
}

void ControlCenterController::openAccountInfo()
{
    QProcess::startDetached(QStringLiteral("bash"), {QStringLiteral("-c"),
        QStringLiteral("archtitan-settings || gnome-control-center")});
}

void ControlCenterController::openSysmonTab(const QString &)
{
    QProcess::startDetached(QStringLiteral("titan-sysmon"), {QStringLiteral("--toggle")});
}

// ─── Section 3: Edit Controls Transaction & Atomic Persistence ────────────────

void ControlCenterController::beginEdit()
{
    if (m_editMode) return;
    m_snapLeftTiles     = m_leftTiles;
    m_snapRightCards    = m_rightCards;
    m_snapHiddenWidgets = m_hiddenWidgets;
    m_snapWidgetSizes   = m_widgetSizes;
    m_editMode = true;
    emit editModeChanged();
}

void ControlCenterController::saveEdit()
{
    if (!m_editMode) return;
    saveConfigAtomic();
    m_editMode = false;
    emit editModeChanged();
    emit layoutChanged();
}

void ControlCenterController::cancelEdit()
{
    if (!m_editMode) return;
    m_leftTiles     = m_snapLeftTiles;
    m_rightCards    = m_snapRightCards;
    m_hiddenWidgets = m_snapHiddenWidgets;
    m_widgetSizes   = m_snapWidgetSizes;
    m_editMode = false;
    ++m_layoutRevision;
    emit editModeChanged();
    emit layoutChanged();
}

void ControlCenterController::resetDefaults()
{
    applySafeDefaults();
    ++m_layoutRevision;
    if (!m_editMode) saveConfigAtomic();
    emit layoutChanged();
}

void ControlCenterController::moveLeftTile(int fromIdx, int toIdx)
{
    if (fromIdx < 0 || fromIdx >= m_leftTiles.size() || toIdx < 0 || toIdx >= m_leftTiles.size() || fromIdx == toIdx)
        return;
    m_leftTiles.move(fromIdx, toIdx);
    ++m_layoutRevision;
    emit layoutChanged();
}

void ControlCenterController::moveRightCard(int fromIdx, int toIdx)
{
    if (fromIdx < 0 || fromIdx >= m_rightCards.size() || toIdx < 0 || toIdx >= m_rightCards.size() || fromIdx == toIdx)
        return;
    m_rightCards.move(fromIdx, toIdx);
    ++m_layoutRevision;
    emit layoutChanged();
}

void ControlCenterController::removeWidget(const QString &key)
{
    bool removed = false;
    if (m_leftTiles.size() > 1 && m_leftTiles.removeOne(key))   removed = true;
    if (m_rightCards.size() > 1 && m_rightCards.removeOne(key)) removed = true;
    if (removed) {
        if (!m_hiddenWidgets.contains(key)) m_hiddenWidgets.append(key);
        ++m_layoutRevision;
        emit layoutChanged();
    }
}

void ControlCenterController::addWidget(const QString &key)
{
    if (!m_hiddenWidgets.contains(key)) return;
    m_hiddenWidgets.removeOne(key);
    if (kDefaultLeftTiles.contains(key) && !m_leftTiles.contains(key)) {
        m_leftTiles.append(key);
    } else if (kDefaultRightCards.contains(key) && !m_rightCards.contains(key)) {
        m_rightCards.append(key);
    }
    ++m_layoutRevision;
    emit layoutChanged();
}

void ControlCenterController::cycleWidgetSize(const QString &key)
{
    const QString cur = widgetSize(key);
    const QString next = (cur == "compact") ? QStringLiteral("standard")
                       : (cur == "standard") ? QStringLiteral("expanded")
                       : QStringLiteral("compact");
    m_widgetSizes[key] = next;
    ++m_layoutRevision;
    emit layoutChanged();
}

QString ControlCenterController::widgetSize(const QString &key) const
{
    return m_widgetSizes.value(key, QStringLiteral("standard")).toString();
}

void ControlCenterController::setExpanded(bool exp)
{
    if (m_expanded == exp) return;
    m_expanded = exp;
    saveConfigAtomic();
    emit layoutChanged();
}

void ControlCenterController::setReducedMotion(bool reduced)
{
    if (m_reducedMotion == reduced) return;
    m_reducedMotion = reduced;
    saveConfigAtomic();
    emit layoutChanged();
}

