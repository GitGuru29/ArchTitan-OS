#include "powermenucontroller.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>

namespace {
QColor mixColors(const QColor &c1, const QColor &c2, qreal weightC1)
{
    const qreal w = qBound(0.0, weightC1, 1.0);
    return QColor::fromRgbF(w * c1.redF() + (1.0 - w) * c2.redF(),
                            w * c1.greenF() + (1.0 - w) * c2.greenF(),
                            w * c1.blueF() + (1.0 - w) * c2.blueF(),
                            w * c1.alphaF() + (1.0 - w) * c2.alphaF());
}

QJsonObject readJsonObject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

QString quickshellColorsPath()
{
    const QStringList candidates = {
        QDir::homePath() + QStringLiteral("/.local/state/quickshell/user/generated/colors.json"),
        qEnvironmentVariable("XDG_STATE_HOME") + QStringLiteral("/quickshell/user/generated/colors.json"),
        QDir::homePath() + QStringLiteral("/.local/state/user/generated/colors.json"),
    };
    for (const QString &path : candidates) {
        if (!path.isEmpty() && QFileInfo::exists(path))
            return path;
    }
    return candidates.first();
}
} // namespace

PowerMenuController::PowerMenuController(QObject *parent)
    : QObject(parent)
{
    m_userName = qEnvironmentVariable("USER");
    if (m_userName.isEmpty()) {
        m_userName = QStringLiteral("archtitan");
    }

    m_hostName = QHostInfo::localHostName();
    if (m_hostName.isEmpty()) {
        QFile hf(QStringLiteral("/etc/hostname"));
        if (hf.open(QIODevice::ReadOnly | QIODevice::Text)) {
            m_hostName = QString::fromUtf8(hf.readLine()).trimmed();
        }
    }
    if (m_hostName.isEmpty()) {
        m_hostName = QStringLiteral("archtitan");
    }

    refreshStats();
    loadShellTheme();

    const QString colorsPath = quickshellColorsPath();
    const QString configPath = QDir::homePath() + QStringLiteral("/.config/illogical-impulse/config.json");
    for (const QString &path : {colorsPath, configPath}) {
        if (QFileInfo::exists(path) && m_themeWatcher.addPath(path)) {
            // Also watch parent directory to catch atomic file replacements.
            m_themeWatcher.addPath(QFileInfo(path).absolutePath());
        }
    }

    connect(&m_themeWatcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &) {
        QTimer::singleShot(120, this, &PowerMenuController::loadShellTheme);
    });
    connect(&m_themeWatcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &) {
        QTimer::singleShot(120, this, &PowerMenuController::loadShellTheme);
    });
}

void PowerMenuController::loadShellTheme()
{
    const QJsonObject colors = readJsonObject(quickshellColorsPath());
    const QJsonObject config = readJsonObject(
        QDir::homePath() + QStringLiteral("/.config/illogical-impulse/config.json"));

    const auto colorOf = [&](const char *key, const char *fallback) {
        const QString hex = colors.value(QLatin1String(key)).toString(QLatin1String(fallback));
        const QColor c(hex);
        return c.isValid() ? c : QColor(QLatin1String(fallback));
    };

    const QColor m3primary = colorOf("primary", "#67d3ff");
    const QColor m3onPrimary = colorOf("on_primary", "#003546");
    const QColor m3secondaryContainer = colorOf("secondary_container", "#004d64");
    const QColor m3onSecondaryContainer = colorOf("on_secondary_container", "#bde9ff");
    const QColor m3background = colorOf("background", "#11131c");

    const bool darkMode = m3background.lightnessF() < 0.5;
    QColor scrimColor = m3background;
    scrimColor.setAlphaF(darkMode ? 0.95 : 0.88);

    // Matches ColorUtils.mix(colSecondaryContainer, colOnSecondaryContainer, 0.54)
    // in Appearance.qml (colSecondaryContainerActive).
    const QColor secondaryContainerActive = mixColors(m3secondaryContainer, m3onSecondaryContainer, 0.54);

    const QJsonObject appearance = config.value(QStringLiteral("appearance")).toObject();
    const QJsonObject fonts = appearance.value(QStringLiteral("fonts")).toObject();
    const QString mainFont = fonts.value(QStringLiteral("main")).toString(QStringLiteral("Google Sans Flex"));
    const QString titleFont = fonts.value(QStringLiteral("title")).toString(mainFont);

    const QJsonObject apps = config.value(QStringLiteral("apps")).toObject();
    m_taskManagerCommand = apps.value(QStringLiteral("taskManager"))
                               .toString(QStringLiteral("plasma-systemmonitor"));

    QVariantMap theme;
    theme.insert(QStringLiteral("primary"), m3primary);
    theme.insert(QStringLiteral("onPrimary"), m3onPrimary);
    theme.insert(QStringLiteral("secondaryContainer"), m3secondaryContainer);
    theme.insert(QStringLiteral("secondaryContainerActive"), secondaryContainerActive);
    theme.insert(QStringLiteral("onBackground"), colorOf("on_background", "#e2e1ef"));
    theme.insert(QStringLiteral("inverseSurface"), colorOf("inverse_surface", "#e2e1ef"));
    theme.insert(QStringLiteral("inverseOnSurface"), colorOf("inverse_on_surface", "#2e303a"));
    theme.insert(QStringLiteral("scrim"), scrimColor);
    theme.insert(QStringLiteral("darkMode"), darkMode);
    theme.insert(QStringLiteral("mainFont"), mainFont);
    theme.insert(QStringLiteral("titleFont"), titleFont);
    theme.insert(QStringLiteral("iconFont"), QStringLiteral("Material Symbols Rounded"));

    if (theme != m_sessionTheme) {
        m_sessionTheme = theme;
        emit sessionThemeChanged();
    }
}

void PowerMenuController::refreshTheme()
{
    loadShellTheme();
}

void PowerMenuController::setSelectedIndex(int idx)
{
    if (m_selectedIndex != idx) {
        m_selectedIndex = idx;
        emit selectedIndexChanged();
    }
}

void PowerMenuController::refreshStats()
{
    updateUptime();
    updateBattery();
    emit statsChanged();
}

void PowerMenuController::updateUptime()
{
    QFile file(QStringLiteral("/proc/uptime"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QByteArray data = file.readAll();
        QList<QByteArray> parts = data.split(' ');
        if (!parts.isEmpty()) {
            double uptimeSec = parts.first().toDouble();
            int totalMins = static_cast<int>(uptimeSec) / 60;
            int hours = totalMins / 60;
            int mins = totalMins % 60;
            int days = hours / 24;
            hours = hours % 24;

            if (days > 0) {
                m_uptimeString = QStringLiteral("%1d %2h %3m").arg(days).arg(hours).arg(mins);
            } else if (hours > 0) {
                m_uptimeString = QStringLiteral("%1h %2m").arg(hours).arg(mins);
            } else {
                m_uptimeString = QStringLiteral("%1m").arg(mins);
            }
            return;
        }
    }
    m_uptimeString = QStringLiteral("Online");
}

void PowerMenuController::updateBattery()
{
    m_batteryPercent = -1;
    m_batteryCharging = false;
    m_batteryStatus.clear();

    const QStringList batDirs = {
        QStringLiteral("/sys/class/power_supply/BAT0"),
        QStringLiteral("/sys/class/power_supply/BAT1"),
        QStringLiteral("/sys/class/power_supply/battery")
    };

    for (const QString &dirPath : batDirs) {
        QDir dir(dirPath);
        if (dir.exists()) {
            QFile capFile(dirPath + QStringLiteral("/capacity"));
            if (capFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                m_batteryPercent = capFile.readLine().trimmed().toInt();
            }

            QFile statusFile(dirPath + QStringLiteral("/status"));
            if (statusFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QString status = QString::fromUtf8(statusFile.readLine()).trimmed();
                m_batteryStatus = status;
                m_batteryCharging = (status.compare(QStringLiteral("Charging"), Qt::CaseInsensitive) == 0);
            }
            break;
        }
    }
}

void PowerMenuController::cancel()
{
    emit closeRequested();
}

void PowerMenuController::executeAction(const QString &action)
{
    const QString act = action.toLower().trimmed();
    if (act == QStringLiteral("lock")) {
        lockSession();
    } else if (act == QStringLiteral("sleep") || act == QStringLiteral("suspend")) {
        suspendSession();
    } else if (act == QStringLiteral("logout") || act == QStringLiteral("exit")) {
        logoutSession();
    } else if (act == QStringLiteral("taskmanager") || act == QStringLiteral("task-manager")) {
        launchTaskManager();
    } else if (act == QStringLiteral("hibernate")) {
        hibernateSystem();
    } else if (act == QStringLiteral("shutdown") || act == QStringLiteral("poweroff")) {
        shutdownSystem();
    } else if (act == QStringLiteral("reboot") || act == QStringLiteral("restart")) {
        rebootSystem();
    } else if (act == QStringLiteral("firmware") || act == QStringLiteral("firmware-settings")) {
        rebootToFirmware();
    }
}

void PowerMenuController::lockSession()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("loginctl lock-session || hyprlock")
        });
    });
}

void PowerMenuController::suspendSession()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl suspend || loginctl suspend")
        });
    });
}

void PowerMenuController::logoutSession()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("hyprctl dispatch exit || pkill -i Hyprland || loginctl terminate-session \"$XDG_SESSION_ID\"")
        });
    });
}

void PowerMenuController::shutdownSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl poweroff || loginctl poweroff")
        });
    });
}

void PowerMenuController::rebootSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("reboot || loginctl reboot || systemctl reboot")
        });
    });
}

void PowerMenuController::hibernateSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl hibernate || loginctl hibernate")
        });
    });
}

void PowerMenuController::rebootToFirmware()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl reboot --firmware-setup || loginctl reboot --firmware-setup")
        });
    });
}

void PowerMenuController::launchTaskManager()
{
    emit closeRequested();
    const QString cmd = m_taskManagerCommand.isEmpty()
                            ? QStringLiteral("plasma-systemmonitor")
                            : m_taskManagerCommand;
    QTimer::singleShot(120, [cmd]() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            cmd
        });
    });
}
