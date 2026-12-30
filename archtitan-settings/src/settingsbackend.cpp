#include "settingsbackend.h"
#include <QProcess>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QTextStream>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusVariant>
#include <QStandardPaths>

SettingsBackend::SettingsBackend(QObject *parent)
    : QObject(parent)
    , m_settings(QStringLiteral("ArchTitan"), QStringLiteral("archtitan-settings"))
{
    loadSettings();
    loadThemeState();
    scanThemes();

    // Listen to external D-Bus changes for power profile (try both common service names)
    QDBusConnection::systemBus().connect(
        QStringLiteral("net.hadess.PowerProfiles"),
        QStringLiteral("/net/hadess/PowerProfiles"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onDBusPropertiesChanged(QString,QVariantMap,QStringList))
    );
    QDBusConnection::systemBus().connect(
        QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
        QStringLiteral("/org/freedesktop/UPower/PowerProfiles"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onDBusPropertiesChanged(QString,QVariantMap,QStringList))
    );

    // Always sync initial power profile from the live power-profiles-daemon
    // so Settings never displays a stale QSettings value after Control Center
    // or Super+Shift+P changes.
    syncPowerProfileFromDaemon();
}

void SettingsBackend::loadSettings() {
    m_colorTheme   = m_settings.value("appearance/colorTheme",   "Dark").toString();
    m_accentColor  = m_settings.value("appearance/accentColor",  "#89B4FA").toString();
    m_glassmorphism= m_settings.value("appearance/glassmorphism", true).toBool();
    m_panelOpacity = m_settings.value("appearance/panelOpacity",  0.88).toDouble();
    m_iconTheme    = m_settings.value("appearance/iconTheme",    "Papirus-Dark").toString();
    m_fontFamily   = m_settings.value("appearance/fontFamily",   "Inter").toString();
    m_fontSize     = m_settings.value("appearance/fontSize",     13).toInt();

    m_screenTimeout  = m_settings.value("power/screenTimeout",  300).toInt();
    m_suspendTimeout = m_settings.value("power/suspendTimeout", 600).toInt();
    m_powerProfile   = m_settings.value("power/profile",        "Balanced").toString();

    m_autolockEnabled = m_settings.value("security/autolockEnabled", true).toBool();
    m_autolockDelay   = m_settings.value("security/autolockDelay",   300).toInt();
    m_lockOnScreenOff = m_settings.value("security/lockOnScreenOff", false).toBool();
    m_lockscreenBlur  = m_settings.value("security/lockscreenBlur", false).toBool();
    m_lockscreenRingColor = m_settings.value("security/lockscreenRingColor", "default").toString();
}

void SettingsBackend::loadThemeState() {
    // The theme engine's state file (~/.config/archtitan/theme.json, written by
    // `titan-theme`) is the source of truth for the desktop's look. Mirror it
    // into the UI so the appearance page reflects the active theme.
    const QString path =
        QDir::homePath() + QStringLiteral("/.config/archtitan/theme.json");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_currentThemeId = QStringLiteral("archtitan");
        emit currentThemeIdChanged();
        return;
    }
    const QJsonObject theme = QJsonDocument::fromJson(file.readAll()).object();
    if (theme.isEmpty())
        return;

    if (theme.contains(QStringLiteral("id"))) {
        const QString tid = theme.value(QStringLiteral("id")).toString();
        if (tid != m_currentThemeId) {
            m_currentThemeId = tid;
            emit currentThemeIdChanged();
        }
    } else {
        m_currentThemeId = QStringLiteral("archtitan");
        emit currentThemeIdChanged();
    }

    if (theme.contains(QStringLiteral("isDark")))
        m_colorTheme = theme.value(QStringLiteral("isDark")).toBool()
                           ? QStringLiteral("Dark") : QStringLiteral("Light");
    const QString accent = theme.value(QStringLiteral("accent")).toString();
    if (!accent.isEmpty())
        m_accentColor = accent;

    qDebug() << "[SettingsBackend] Theme state adopted:" << m_currentThemeId << m_colorTheme << m_accentColor;
}

void SettingsBackend::scanThemes() {
    m_installedThemes.clear();
    QString themeDir = QStringLiteral("/usr/share/archtitan/themes");
    if (!QDir(themeDir).exists()) {
        themeDir = QDir::currentPath() + QStringLiteral("/airootfs/usr/share/archtitan/themes");
    }
    QDir d(themeDir);
    if (d.exists()) {
        QStringList files = d.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
        // Always feature ArchTitan's signature Dark & Light Spatial Glass themes first
        for (int i = 1; i >= 0; --i) {
            const QString sig = (i == 0) ? QStringLiteral("archtitan.json")
                                         : QStringLiteral("archtitan-light.json");
            if (files.removeAll(sig) > 0)
                files.prepend(sig);
        }
        for (const QString &file : files) {
            QFile f(d.filePath(file));
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
            if (obj.isEmpty())
                continue;

            QVariantMap item;
            item[QStringLiteral("id")] = obj.value(QStringLiteral("id")).toString();
            item[QStringLiteral("name")] = obj.value(QStringLiteral("name")).toString();
            item[QStringLiteral("isDark")] = obj.value(QStringLiteral("isDark")).toBool(true);
            item[QStringLiteral("accent")] = obj.value(QStringLiteral("accent")).toString();
            item[QStringLiteral("accent2")] = obj.value(QStringLiteral("accent2")).toString();
            item[QStringLiteral("wallpaper")] = obj.value(QStringLiteral("wallpaper")).toString();

            const QJsonObject pal = obj.value(QStringLiteral("palette")).toObject();
            item[QStringLiteral("base")] = pal.value(QStringLiteral("base")).toString("#1E1E2E");
            item[QStringLiteral("crust")] = pal.value(QStringLiteral("crust")).toString("#11111B");
            item[QStringLiteral("textHigh")] = pal.value(QStringLiteral("textHigh")).toString("#CDD6F4");

            m_installedThemes.append(item);
        }
    }
    emit installedThemesChanged();
}

QString SettingsBackend::currentThemeId() const { return m_currentThemeId; }
QVariantList SettingsBackend::installedThemes() const { return m_installedThemes; }

void SettingsBackend::applyThemeTemplate(const QString &id) {
    if (id.isEmpty()) return;

    QString bin = QStandardPaths::findExecutable("titan-theme");
    if (bin.isEmpty()) bin = QStringLiteral("/usr/local/bin/titan-theme");

    auto *proc = new QProcess(this);
    proc->setStandardInputFile(QProcess::nullDevice());
    QPointer<SettingsBackend> self(this);
    connect(proc, &QProcess::finished, this, [self, proc, id](int exitCode, QProcess::ExitStatus status) {
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        if (!self) return;

        if (status == QProcess::NormalExit && exitCode == 0) {
            self->m_currentThemeId = id;
            emit self->currentThemeIdChanged();
            self->loadThemeState();
            emit self->colorThemeChanged();
            emit self->accentColorChanged();
            emit self->settingsSaved();
        } else {
            self->loadThemeState();
            emit self->settingsSaveFailed(err.isEmpty() ? QStringLiteral("titan-theme failed to apply %1").arg(id) : err);
        }
    });
    connect(proc, &QProcess::errorOccurred, this, [self, proc](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            proc->deleteLater();
            if (self) emit self->settingsSaveFailed(QStringLiteral("titan-theme helper could not be started"));
        }
    });
    proc->start(bin, {QStringLiteral("set"), id});
}

void SettingsBackend::applyAppearance() {
    // 1. Persist to QSettings
    m_settings.setValue("appearance/colorTheme",   m_colorTheme);
    m_settings.setValue("appearance/accentColor",  m_accentColor);
    m_settings.setValue("appearance/glassmorphism",m_glassmorphism);
    m_settings.setValue("appearance/panelOpacity", m_panelOpacity);
    m_settings.setValue("appearance/iconTheme",    m_iconTheme);
    m_settings.setValue("appearance/fontFamily",   m_fontFamily);
    m_settings.setValue("appearance/fontSize",     m_fontSize);
    m_settings.sync();

    const QString mode =
        (m_colorTheme == QLatin1String("Light")) ? QStringLiteral("light")
                                                 : QStringLiteral("dark");

    // 2. Apply icon and font preferences via gsettings when available.
    QProcess::startDetached("gsettings", {"set", "org.gnome.desktop.interface", "icon-theme", m_iconTheme});
    QString fontSpec = m_fontFamily + " " + QString::number(m_fontSize);
    QProcess::startDetached("gsettings", {"set", "org.gnome.desktop.interface", "font-name", fontSpec});
    QProcess::startDetached("gsettings", {"set", "org.gnome.desktop.interface", "document-font-name", fontSpec});
    QProcess::startDetached("gsettings", {"set", "org.gnome.desktop.interface", "monospace-font-name", fontSpec});

    // 3. Drive `titan-theme` asynchronously and verify exit status before emitting settingsSaved().
    auto *proc = new QProcess(this);
    proc->setStandardInputFile(QProcess::nullDevice());
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("TITAN_QUIET"), QStringLiteral("1"));
    proc->setProcessEnvironment(env);

    QString bin = QStandardPaths::findExecutable("titan-theme");
    if (bin.isEmpty()) bin = QStringLiteral("/usr/local/bin/titan-theme");

    QPointer<SettingsBackend> self(this);
    connect(proc, &QProcess::finished, this, [self, proc, bin, fontSpec](int modeRc, QProcess::ExitStatus modeSt) {
        const QString modeErr = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        if (!self) return;

        if (modeSt != QProcess::NormalExit || modeRc != 0) {
            emit self->settingsSaveFailed(modeErr.isEmpty() ? QStringLiteral("Failed to apply theme mode") : modeErr);
            return;
        }

        auto *accentProc = new QProcess(self);
        accentProc->setStandardInputFile(QProcess::nullDevice());
        QProcessEnvironment aEnv = QProcessEnvironment::systemEnvironment();
        aEnv.insert(QStringLiteral("TITAN_QUIET"), QStringLiteral("1"));
        accentProc->setProcessEnvironment(aEnv);
        connect(accentProc, &QProcess::finished, self, [self, accentProc, fontSpec](int accRc, QProcess::ExitStatus accSt) {
            const QString accErr = QString::fromUtf8(accentProc->readAllStandardError()).trimmed();
            accentProc->deleteLater();
            if (!self) return;
            if (accSt == QProcess::NormalExit && accRc == 0) {
                qDebug() << "[SettingsBackend] Appearance Applied:" << self->m_colorTheme << self->m_accentColor << self->m_iconTheme << fontSpec;
                emit self->settingsSaved();
            } else {
                emit self->settingsSaveFailed(accErr.isEmpty() ? QStringLiteral("Failed to apply accent color") : accErr);
            }
        });
        connect(accentProc, &QProcess::errorOccurred, self, [self, accentProc](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) {
                accentProc->deleteLater();
                if (self) emit self->settingsSaveFailed(QStringLiteral("titan-theme helper failed during accent step"));
            }
        });
        accentProc->start(bin, {QStringLiteral("accent"), self->m_accentColor});
    });
    connect(proc, &QProcess::errorOccurred, this, [self, proc](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            proc->deleteLater();
            if (self) emit self->settingsSaveFailed(QStringLiteral("titan-theme helper not found"));
        }
    });
    proc->start(bin, {QStringLiteral("mode"), mode});
}

void SettingsBackend::applySecurity() {
    m_settings.setValue("security/autolockEnabled",m_autolockEnabled);
    m_settings.setValue("security/autolockDelay",  m_autolockDelay);
    m_settings.setValue("security/lockOnScreenOff", m_lockOnScreenOff);
    m_settings.setValue("security/lockscreenBlur", m_lockscreenBlur);
    m_settings.setValue("security/lockscreenRingColor", m_lockscreenRingColor);
    m_settings.sync();

    updateIdleConfig();

    qDebug() << "[SettingsBackend] Security Applied";
    emit settingsSaved();
}

void SettingsBackend::updateIdleConfig() {
    QProcess::startDetached("bash", {"-c", "hyprctl keyword decoration:screen_shader '' 2>/dev/null"});

    // ArchTitan ships hypridle (not swayidle), with its config at
    // ~/.config/hypr/hypridle.conf. Generate listeners using the same
    // `hyprctl dispatch dpms off/on` syntax as the shipped skel config.
    QString lockCmd = QStringLiteral("swaylock -f");
    if (m_lockscreenBlur)
        lockCmd += QStringLiteral(" --effect-blur 7x5");
    if (m_lockscreenRingColor != QStringLiteral("default")) {
        lockCmd += QStringLiteral(" --ring-color ") + m_lockscreenRingColor
                 + QStringLiteral(" --inside-color 00000000 --line-color 00000000 --separator-color 00000000");
    }

    QString conf = QStringLiteral(
        "general {\n"
        "    lock_cmd = %1\n"
        "    before_sleep_cmd = %1\n"
        "    after_sleep_cmd = hyprctl dispatch dpms on\n"
        "    ignore_dbus_inhibit = false\n"
        "}\n"
    ).arg(lockCmd);

    // Screen blanking. The UI uses 99999 as the "Never" sentinel.
    if (m_screenTimeout < 99999) {
        QString onTimeout = QStringLiteral("hyprctl dispatch dpms off");
        if (m_lockOnScreenOff)
            onTimeout += QStringLiteral("; ") + lockCmd + QStringLiteral(" &");
        // hypridle option keys use hyphens, not underscores.
        conf += QStringLiteral("\nlistener {\n    timeout = %1\n    on-timeout = %2\n    on-resume = hyprctl dispatch dpms on\n}\n")
                    .arg(m_screenTimeout).arg(onTimeout);
    }

    // Suspend
    if (m_suspendTimeout < 99999) {
        conf += QStringLiteral("\nlistener {\n    timeout = %1\n    on-timeout = systemctl suspend\n}\n")
                    .arg(m_suspendTimeout);
    }

    // Autolock
    if (m_autolockEnabled) {
        conf += QStringLiteral("\nlistener {\n    timeout = %1\n    on-timeout = %2 &\n}\n")
                    .arg(m_autolockDelay).arg(lockCmd);
    }

    const QString hyprDir = QDir::homePath() + QStringLiteral("/.config/hypr");
    QDir().mkpath(hyprDir);
    QFile idleConf(hyprDir + QStringLiteral("/hypridle.conf"));
    if (idleConf.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream(&idleConf) << conf;
        idleConf.close();
    } else {
        qWarning() << "[SettingsBackend] could not write hypridle.conf";
    }

    // hypridle is deliberately not autostarted on the live session; start it
    // here so the configured idle policy actually takes effect.
    QProcess::startDetached(QStringLiteral("bash"), {
        QStringLiteral("-c"),
        QStringLiteral("pkill -x hypridle 2>/dev/null || true; command -v hypridle >/dev/null && hypridle >/dev/null 2>&1 &")
    });
}

void SettingsBackend::resetToDefaults() {
    m_settings.clear();
    loadSettings();
    emit colorThemeChanged();
    emit accentColorChanged();
    emit glassmorphismChanged();
    emit panelOpacityChanged();
    emit iconThemeChanged();
    emit fontFamilyChanged();
    emit fontSizeChanged();
    emit screenTimeoutChanged();
    emit suspendTimeoutChanged();
    emit powerProfileChanged();
    emit autolockEnabledChanged();
    emit autolockDelayChanged();
    emit lockOnScreenOffChanged();
    emit lockscreenBlurChanged();
    emit lockscreenRingColorChanged();
}

// Apply & persist the power profile immediately — no full applyAndSave() needed.
// Called directly from QML when the user clicks a profile card.
void SettingsBackend::applyPowerProfileNow(const QString &profile)
{
    // 1. Update in-memory state and emit so UI updates instantly
    if (m_powerProfile != profile) {
        m_powerProfile = profile;
        emit powerProfileChanged();
    }

    // 2. Persist just the profile key
    m_settings.setValue(QStringLiteral("power/profile"), profile);
    m_settings.sync();

    // 3. Map display name → daemon ID  ("Power Saver" → "power-saver")
    QString prof = profile.toLower();
    prof.replace(QLatin1Char(' '), QLatin1Char('-'));

    // 4. Try D-Bus first; synchronous fallback if daemon unavailable
    bool ok = applyPowerProfileDBus(prof);
    if (!ok) {
        qWarning() << "[SettingsBackend] D-Bus failed, falling back to powerprofilesctl";
        int rc = QProcess::execute(QStringLiteral("powerprofilesctl"), {QStringLiteral("set"), prof});
        ok = (rc == 0);
    }
    if (!ok) {
        qWarning() << "[SettingsBackend] Failed to apply power profile:" << prof << "— reverting to daemon state";
        syncPowerProfileFromDaemon();
    }
}

// Apply screen-off timeout immediately — persists and rewrites hypridle config.
void SettingsBackend::applyScreenTimeoutNow(int seconds)
{
    if (m_screenTimeout != seconds) {
        m_screenTimeout = seconds;
        emit screenTimeoutChanged();
    }
    m_settings.setValue(QStringLiteral("power/screenTimeout"), seconds);
    m_settings.sync();

    updateIdleConfig();

    qDebug() << "[SettingsBackend] Screen timeout applied:" << seconds << "s";
}

// Apply suspend timeout immediately — persists and rewrites hypridle config.
void SettingsBackend::applySuspendTimeoutNow(int seconds)
{
    if (m_suspendTimeout != seconds) {
        m_suspendTimeout = seconds;
        emit suspendTimeoutChanged();
    }
    m_settings.setValue(QStringLiteral("power/suspendTimeout"), seconds);
    m_settings.sync();

    // "Never" sentinel (99999) is handled inside updateIdleConfig() by simply
    // omitting the suspend listener; other idle policies stay active.
    updateIdleConfig();

    qDebug() << "[SettingsBackend] Suspend timeout applied:" << seconds << "s";
}

// ── Getters / Setters ──────────────────────────────────────────────────────

QString SettingsBackend::colorTheme() const { return m_colorTheme; }
void SettingsBackend::setColorTheme(const QString &v) {
    if (m_colorTheme == v) return;
    m_colorTheme = v;
    emit colorThemeChanged();
}

QString SettingsBackend::accentColor() const { return m_accentColor; }
void SettingsBackend::setAccentColor(const QString &v) {
    if (m_accentColor == v) return;
    m_accentColor = v;
    emit accentColorChanged();
}

bool SettingsBackend::glassmorphism() const { return m_glassmorphism; }
void SettingsBackend::setGlassmorphism(bool v) {
    if (m_glassmorphism == v) return;
    m_glassmorphism = v;
    emit glassmorphismChanged();
}

double SettingsBackend::panelOpacity() const { return m_panelOpacity; }
void SettingsBackend::setPanelOpacity(double v) {
    if (qFuzzyCompare(m_panelOpacity, v)) return;
    m_panelOpacity = v;
    emit panelOpacityChanged();
}

QString SettingsBackend::iconTheme() const { return m_iconTheme; }
void SettingsBackend::setIconTheme(const QString &v) {
    if (m_iconTheme == v) return;
    m_iconTheme = v;
    emit iconThemeChanged();
}

QString SettingsBackend::fontFamily() const { return m_fontFamily; }
void SettingsBackend::setFontFamily(const QString &v) {
    if (m_fontFamily == v) return;
    m_fontFamily = v;
    emit fontFamilyChanged();
}

int SettingsBackend::fontSize() const { return m_fontSize; }
void SettingsBackend::setFontSize(int v) {
    if (m_fontSize == v) return;
    m_fontSize = v;
    emit fontSizeChanged();
}

int SettingsBackend::screenTimeout() const { return m_screenTimeout; }
void SettingsBackend::setScreenTimeout(int v) {
    if (m_screenTimeout == v) return;
    m_screenTimeout = v;
    emit screenTimeoutChanged();
}

int SettingsBackend::suspendTimeout() const { return m_suspendTimeout; }
void SettingsBackend::setSuspendTimeout(int v) {
    if (m_suspendTimeout == v) return;
    m_suspendTimeout = v;
    emit suspendTimeoutChanged();
}

QString SettingsBackend::powerProfile() const { return m_powerProfile; }
void SettingsBackend::setPowerProfile(const QString &v) {
    if (m_powerProfile == v) return;
    m_powerProfile = v;
    emit powerProfileChanged();
}

bool SettingsBackend::autolockEnabled() const { return m_autolockEnabled; }
void SettingsBackend::setAutolockEnabled(bool v) {
    if (m_autolockEnabled == v) return;
    m_autolockEnabled = v;
    emit autolockEnabledChanged();
}

int SettingsBackend::autolockDelay() const { return m_autolockDelay; }
void SettingsBackend::setAutolockDelay(int v) {
    if (m_autolockDelay == v) return;
    m_autolockDelay = v;
    emit autolockDelayChanged();
}

bool SettingsBackend::lockOnScreenOff() const { return m_lockOnScreenOff; }
void SettingsBackend::setLockOnScreenOff(bool v) {
    if (m_lockOnScreenOff == v) return;
    m_lockOnScreenOff = v;
    emit lockOnScreenOffChanged();
}

bool SettingsBackend::lockscreenBlur() const { return m_lockscreenBlur; }
void SettingsBackend::setLockscreenBlur(bool v) {
    if (m_lockscreenBlur == v) return;
    m_lockscreenBlur = v;
    emit lockscreenBlurChanged();
}

QString SettingsBackend::lockscreenRingColor() const { return m_lockscreenRingColor; }
void SettingsBackend::setLockscreenRingColor(const QString &v) {
    if (m_lockscreenRingColor == v) return;
    m_lockscreenRingColor = v;
    emit lockscreenRingColorChanged();
}

// ── D-Bus power profile helpers ────────────────────────────────────────────
// Talks directly to power-profiles-daemon over the system bus.
// Supports both modern org.freedesktop.UPower.PowerProfiles and legacy net.hadess.PowerProfiles.
// Profile IDs: "power-saver" | "balanced" | "performance"
void SettingsBackend::syncPowerProfileFromDaemon()
{
    auto readFromBus = [](const QString &service, const QString &path, const QString &iface) -> QString {
        QDBusInterface prop(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QDBusConnection::systemBus());
        if (!prop.isValid()) return QString();
        QDBusReply<QDBusVariant> reply = prop.call(QStringLiteral("Get"), iface, QStringLiteral("ActiveProfile"));
        if (!reply.isValid()) return QString();
        return reply.value().variant().toString().trimmed().toLower();
    };

    QString active = readFromBus(
        QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
        QStringLiteral("/org/freedesktop/UPower/PowerProfiles"),
        QStringLiteral("org.freedesktop.UPower.PowerProfiles"));

    if (active.isEmpty()) {
        active = readFromBus(
            QStringLiteral("net.hadess.PowerProfiles"),
            QStringLiteral("/net/hadess/PowerProfiles"),
            QStringLiteral("net.hadess.PowerProfiles"));
    }

    if (active.isEmpty()) {
        QProcess proc;
        proc.start(QStringLiteral("powerprofilesctl"), {QStringLiteral("get")});
        if (proc.waitForFinished(1000) && proc.exitCode() == 0) {
            active = QString::fromUtf8(proc.readAllStandardOutput()).trimmed().toLower();
        }
    }

    if (active.isEmpty()) return;

    QString uiProfile = QStringLiteral("Balanced");
    if (active == QLatin1String("performance"))      uiProfile = QStringLiteral("Performance");
    else if (active == QLatin1String("power-saver")) uiProfile = QStringLiteral("Power Saver");

    if (m_powerProfile != uiProfile) {
        m_powerProfile = uiProfile;
        m_settings.setValue(QStringLiteral("power/profile"), m_powerProfile);
        m_settings.sync();
        emit powerProfileChanged();
    }
}

bool SettingsBackend::applyPowerProfileDBus(const QString &profile)
{
    auto trySet = [&](const QString &service, const QString &path, const QString &ppIface) -> bool {
        QDBusInterface iface(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QDBusConnection::systemBus());
        if (!iface.isValid()) return false;

        QDBusReply<void> reply = iface.call(
            QStringLiteral("Set"),
            ppIface,
            QStringLiteral("ActiveProfile"),
            QVariant::fromValue(QDBusVariant(profile))
        );
        if (!reply.isValid()) {
            qWarning() << "[SettingsBackend] D-Bus Set(ActiveProfile) failed on" << service << ":"
                       << reply.error().message();
            return false;
        }
        qDebug() << "[SettingsBackend] Power profile set via D-Bus (" << service << "):" << profile;
        return true;
    };

    if (trySet(QStringLiteral("org.freedesktop.UPower.PowerProfiles"),
               QStringLiteral("/org/freedesktop/UPower/PowerProfiles"),
               QStringLiteral("org.freedesktop.UPower.PowerProfiles"))) {
        return true;
    }

    if (trySet(QStringLiteral("net.hadess.PowerProfiles"),
               QStringLiteral("/net/hadess/PowerProfiles"),
               QStringLiteral("net.hadess.PowerProfiles"))) {
        return true;
    }

    return false;
}

void SettingsBackend::onDBusPropertiesChanged(const QString &interface, const QVariantMap &changedProperties, const QStringList &invalidatedProperties)
{
    Q_UNUSED(invalidatedProperties);

    // Log what interface name the daemon actually sends so we can debug
    qDebug() << "[SettingsBackend] PropertiesChanged from interface:" << interface
             << "keys:" << changedProperties.keys();

    // Accept from any power profiles interface — covers both
    // net.hadess.PowerProfiles and org.freedesktop.UPower.PowerProfiles
    if (!changedProperties.contains(QStringLiteral("ActiveProfile"))) return;

    QString newProfile = changedProperties.value(QStringLiteral("ActiveProfile")).toString();

    // Map dbus value ("power-saver") back to UI value ("Power Saver")
    QString uiProfile = QStringLiteral("Balanced");
    if (newProfile == QStringLiteral("performance"))  uiProfile = QStringLiteral("Performance");
    else if (newProfile == QStringLiteral("power-saver")) uiProfile = QStringLiteral("Power Saver");

    qDebug() << "[SettingsBackend] External profile change detected:" << newProfile << "->" << uiProfile;

    if (m_powerProfile != uiProfile) {
        m_powerProfile = uiProfile;
        m_settings.setValue("power/profile", m_powerProfile);
        m_settings.sync();
        emit powerProfileChanged();
    }
}

