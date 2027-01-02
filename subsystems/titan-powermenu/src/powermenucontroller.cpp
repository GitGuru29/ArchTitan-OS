#include "powermenucontroller.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QtMath>

namespace {
QColor mixColors(const QColor &c1, const QColor &c2, qreal weightC1)
{
    const qreal w = qBound(0.0, weightC1, 1.0);
    return QColor::fromRgbF(w * c1.redF() + (1.0 - w) * c2.redF(),
                            w * c1.greenF() + (1.0 - w) * c2.greenF(),
                            w * c1.blueF() + (1.0 - w) * c2.blueF(),
                            w * c1.alphaF() + (1.0 - w) * c2.alphaF());
}

qreal relativeLuminance(const QColor &c)
{
    auto lin = [](qreal v) {
        return v <= 0.03928 ? v / 12.92 : qPow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

QColor bestContrastFg(const QColor &bg, const QColor &lightFg, const QColor &darkFg)
{
    const qreal lBg = relativeLuminance(bg);
    const qreal cLight = (qMax(relativeLuminance(lightFg), lBg) + 0.05)
                         / (qMin(relativeLuminance(lightFg), lBg) + 0.05);
    const qreal cDark = (qMax(relativeLuminance(darkFg), lBg) + 0.05)
                        / (qMin(relativeLuminance(darkFg), lBg) + 0.05);
    return (cDark >= cLight) ? darkFg : lightFg;
}

QJsonObject readJsonObject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

QString archtitanThemePath()
{
    const QString cfg = qEnvironmentVariable("XDG_CONFIG_HOME");
    const QString base = cfg.isEmpty() ? (QDir::homePath() + QStringLiteral("/.config")) : cfg;
    const QString userTheme = base + QStringLiteral("/archtitan/theme.json");
    if (QFileInfo::exists(userTheme))
        return userTheme;
    return QStringLiteral("/etc/skel/.config/archtitan/theme.json");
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

    const QString titanTheme = archtitanThemePath();
    const QString colorsPath = quickshellColorsPath();
    const QString configPath = QDir::homePath() + QStringLiteral("/.config/illogical-impulse/config.json");
    for (const QString &path : {titanTheme, colorsPath, configPath}) {
        if (QFileInfo::exists(path) && m_themeWatcher.addPath(path)) {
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

QString PowerMenuController::resolveTaskManagerCommand(const QString &configured) const
{
    if (!configured.isEmpty()) {
        const QString exe = configured.split(QLatin1Char(' '), Qt::SkipEmptyParts).value(0);
        if (!exe.isEmpty() && !QStandardPaths::findExecutable(exe).isEmpty()) {
            return configured;
        }
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("titan-sysmon")).isEmpty()) {
        return QStringLiteral("titan-sysmon --toggle");
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("btop")).isEmpty()) {
        return QStringLiteral("kitty -e btop");
    }
    return QStringLiteral("titan-sysmon --toggle || kitty -e btop");
}

void PowerMenuController::loadShellTheme()
{
    const QJsonObject titanObj = readJsonObject(archtitanThemePath());
    const QJsonObject colors = readJsonObject(quickshellColorsPath());
    const QJsonObject config = readJsonObject(
        QDir::homePath() + QStringLiteral("/.config/illogical-impulse/config.json"));

    const auto qsColor = [&](const char *key, const char *fallback) {
        const QString hex = colors.value(QLatin1String(key)).toString(QLatin1String(fallback));
        const QColor c(hex);
        return c.isValid() ? c : QColor(QLatin1String(fallback));
    };

    const QJsonObject pal = titanObj.value(QStringLiteral("palette")).toObject();
    const auto titanColor = [&](const char *key, const char *fallback) {
        const QString hex = pal.value(QLatin1String(key)).toString(QLatin1String(fallback));
        const QColor c(hex);
        return c.isValid() ? c : QColor(QLatin1String(fallback));
    };

    const bool hasTitanTheme = !titanObj.isEmpty() && !pal.isEmpty();

    QColor primary;
    QColor primary2;
    QColor onPrimary;
    QColor tileIdle;
    QColor tilePressed;
    QColor tileBorder;
    QColor onBackground;
    QColor textMuted;
    QColor dangerColor;
    QColor onDanger;
    QColor warningColor;
    QColor surface2Color;
    QColor mantleColor;
    QColor crustColor;
    QColor scrimColor;
    bool darkMode = true;

    if (hasTitanTheme) {
        darkMode = titanObj.value(QStringLiteral("isDark")).toBool(true);
        const QString accHex = titanObj.value(QStringLiteral("accent")).toString(QStringLiteral("#00D2FF"));
        const QString acc2Hex = titanObj.value(QStringLiteral("accent2")).toString(QStringLiteral("#0284C7"));
        primary = QColor(accHex).isValid() ? QColor(accHex) : QColor(QStringLiteral("#00D2FF"));
        primary2 = QColor(acc2Hex).isValid() ? QColor(acc2Hex) : QColor(QStringLiteral("#0284C7"));

        crustColor = titanColor("crust", "#11111B");
        mantleColor = titanColor("mantle", "#181825");
        const QColor baseColor = titanColor("base", "#1E1E2E");
        const QColor surface0 = titanColor("surface0", "#313244");
        const QColor surface1 = titanColor("surface1", "#45475A");
        surface2Color = titanColor("surface2", "#585B70");
        onBackground = titanColor("textHigh", "#CDD6F4");
        textMuted = titanColor("textMid", "#A6ADC8");
        dangerColor = titanColor("danger", "#F38BA8");
        warningColor = titanColor("warning", "#F9E2AF");

        const QColor white(QStringLiteral("#FFFFFF"));
        onPrimary = bestContrastFg(primary, white, crustColor);
        onDanger = bestContrastFg(dangerColor, white, crustColor);

        tileIdle = surface0;
        tileIdle.setAlphaF(darkMode ? 0.78 : 0.86);
        tilePressed = surface1;
        tilePressed.setAlphaF(0.92);
        tileBorder = onBackground;
        tileBorder.setAlphaF(darkMode ? 0.14 : 0.22);

        scrimColor = mixColors(crustColor, baseColor, 0.70);
        scrimColor.setAlphaF(darkMode ? 0.76 : 0.56);
    } else {
        primary = qsColor("primary", "#00D2FF");
        primary2 = qsColor("tertiary", "#0284C7");
        const QColor m3onPrimary = qsColor("on_primary", "#11111B");
        const QColor m3sec = qsColor("secondary_container", "#313244");
        const QColor m3onSec = qsColor("on_secondary_container", "#CDD6F4");
        const QColor m3bg = qsColor("background", "#11111B");
        darkMode = m3bg.lightnessF() < 0.5;

        crustColor = m3bg;
        mantleColor = mixColors(m3bg, m3sec, 0.75);
        surface2Color = mixColors(m3onSec, m3sec, 0.45);
        onBackground = qsColor("on_background", "#CDD6F4");
        textMuted = qsColor("on_surface_variant", "#A6ADC8");
        dangerColor = qsColor("error", "#F38BA8");
        warningColor = QColor(QStringLiteral("#F9E2AF"));
        onPrimary = m3onPrimary;
        onDanger = qsColor("on_error", "#11111B");

        tileIdle = m3sec;
        tileIdle.setAlphaF(0.84);
        tilePressed = mixColors(m3sec, m3onSec, 0.54);
        tileBorder = onBackground;
        tileBorder.setAlphaF(0.14);

        scrimColor = m3bg;
        scrimColor.setAlphaF(darkMode ? 0.78 : 0.62);
    }

    const QJsonObject appearance = config.value(QStringLiteral("appearance")).toObject();
    const QJsonObject fonts = appearance.value(QStringLiteral("fonts")).toObject();
    const QString mainFont = fonts.value(QStringLiteral("main"))
                                 .toString(QStringLiteral("Inter"));
    const QString titleFont = fonts.value(QStringLiteral("title")).toString(mainFont);

    const QJsonObject apps = config.value(QStringLiteral("apps")).toObject();
    m_taskManagerCommand = resolveTaskManagerCommand(
        apps.value(QStringLiteral("taskManager")).toString());

    QVariantMap theme;
    theme.insert(QStringLiteral("primary"), primary);
    theme.insert(QStringLiteral("primary2"), primary2);
    theme.insert(QStringLiteral("onPrimary"), onPrimary);
    theme.insert(QStringLiteral("secondaryContainer"), tileIdle);
    theme.insert(QStringLiteral("secondaryContainerActive"), tilePressed);
    theme.insert(QStringLiteral("tileBorder"), tileBorder);
    theme.insert(QStringLiteral("onBackground"), onBackground);
    theme.insert(QStringLiteral("textMuted"), textMuted);
    theme.insert(QStringLiteral("danger"), dangerColor);
    theme.insert(QStringLiteral("onDanger"), onDanger);
    theme.insert(QStringLiteral("warning"), warningColor);
    theme.insert(QStringLiteral("surface2"), surface2Color);
    theme.insert(QStringLiteral("mantle"), mantleColor);
    theme.insert(QStringLiteral("crust"), crustColor);
    theme.insert(QStringLiteral("inverseSurface"), onBackground);
    theme.insert(QStringLiteral("inverseOnSurface"), mantleColor);
    theme.insert(QStringLiteral("scrim"), scrimColor);
    theme.insert(QStringLiteral("darkMode"), darkMode);
    theme.insert(QStringLiteral("mainFont"), mainFont);
    theme.insert(QStringLiteral("titleFont"), titleFont);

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
            QStringLiteral("pidof hyprlock >/dev/null || hyprlock || loginctl lock-session")
        });
    });
}

void PowerMenuController::suspendSession()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl suspend -i || loginctl suspend")
        });
    });
}

void PowerMenuController::logoutSession()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("hyprctl dispatch exit || loginctl terminate-session \"${XDG_SESSION_ID}\" || pkill -u \"$USER\" -x Hyprland")
        });
    });
}

void PowerMenuController::shutdownSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl poweroff -i || loginctl poweroff")
        });
    });
}

void PowerMenuController::rebootSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl reboot -i || reboot || loginctl reboot")
        });
    });
}

void PowerMenuController::hibernateSystem()
{
    emit closeRequested();
    QTimer::singleShot(120, []() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            QStringLiteral("systemctl hibernate -i || loginctl hibernate")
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
                            ? resolveTaskManagerCommand(QString())
                            : m_taskManagerCommand;
    QTimer::singleShot(120, [cmd]() {
        QProcess::startDetached(QStringLiteral("sh"), {
            QStringLiteral("-c"),
            cmd
        });
    });
}
