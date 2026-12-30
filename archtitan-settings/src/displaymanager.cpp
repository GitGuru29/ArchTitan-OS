#include "displaymanager.h"
#include <QProcess>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

DisplayManager::DisplayManager(QObject *parent) : QObject(parent) {
    m_resolution = QStringLiteral("1920x1080");
    m_refreshRate = 60.0;
    m_scaleFactor = 1.0;
    m_pendingScale = 1.0;
    m_preApplyScale = 1.0;
    m_brightness = 80;

    m_revertTimer.setInterval(1000);
    connect(&m_revertTimer, &QTimer::timeout, this, [this]() {
        if (!m_confirmPending) {
            m_revertTimer.stop();
            return;
        }
        if (m_revertSecondsLeft > 1) {
            --m_revertSecondsLeft;
            emit revertSecondsLeftChanged();
        } else {
            revertScaleChange();
        }
    });

    // Fast sysfs read for brightness
    QFile bf(findBacklightPath() + "/brightness");
    QFile mf(findBacklightPath() + "/max_brightness");
    if (bf.open(QIODevice::ReadOnly) && mf.open(QIODevice::ReadOnly)) {
        int cur = QTextStream(&bf).readLine().toInt();
        int max = QTextStream(&mf).readLine().toInt();
        if (max > 0) m_brightness = cur * 100 / max;
    }

    // Query monitors asynchronously after startup so constructor stays non-blocking.
    QTimer::singleShot(50, this, [this]() {
        auto *p = new QProcess(this);
        p->setStandardInputFile(QProcess::nullDevice());
        connect(p, &QProcess::finished, this, [this, p](int exitCode, QProcess::ExitStatus status) {
            const QByteArray out = p->readAllStandardOutput().trimmed();
            p->deleteLater();
            if (status == QProcess::NormalExit && exitCode == 0) {
                const QJsonDocument doc = QJsonDocument::fromJson(out);
                if (doc.isArray() && !doc.array().isEmpty()) {
                    QJsonObject mon = doc.array().first().toObject();
                    for (const QJsonValue &val : doc.array()) {
                        const QJsonObject candidate = val.toObject();
                        if (candidate.value(QStringLiteral("focused")).toBool()) {
                            mon = candidate;
                            break;
                        }
                    }

                    const QString name = mon.value(QStringLiteral("name")).toString();
                    if (!name.isEmpty() && name != m_monitorName) {
                        m_monitorName = name;
                        emit monitorNameChanged();
                    }

                    int w = mon.value(QStringLiteral("width")).toInt(1920);
                    int h = mon.value(QStringLiteral("height")).toInt(1080);
                    m_resolution = QStringLiteral("%1x%2").arg(w).arg(h);
                    emit resolutionChanged();

                    double rr = mon.value(QStringLiteral("refreshRate")).toDouble(60.0);
                    if (rr >= 1.0) {
                        m_refreshRate = rr;
                        emit refreshRateChanged();
                    }

                    double s = mon.value(QStringLiteral("scale")).toDouble(1.0);
                    if (s >= 0.5 && s <= 3.0) {
                        m_scaleFactor = s;
                        m_pendingScale = s;
                        m_preApplyScale = s;
                        emit scaleFactorChanged();
                        emit pendingScaleChanged();
                    }
                }
            }
            m_initialized = true;
        });
        connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError err) {
            if (err == QProcess::FailedToStart) {
                p->deleteLater();
                m_initialized = true;
            }
        });
        p->start(QStringLiteral("hyprctl"), {QStringLiteral("monitors"), QStringLiteral("-j")});
    });
}

QString DisplayManager::findBacklightPath() const {
    QDir dir("/sys/class/backlight");
    QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (!entries.isEmpty()) return "/sys/class/backlight/" + entries.first();
    return "/sys/class/backlight/intel_backlight";
}

int DisplayManager::maxBrightness() const {
    QFile f(findBacklightPath() + "/max_brightness");
    if (f.open(QIODevice::ReadOnly)) return QTextStream(&f).readLine().toInt();
    return 255;
}

int DisplayManager::brightness() const { return m_brightness; }
void DisplayManager::setBrightness(int v) {
    v = qBound(0, v, 100);
    if (m_brightness == v) return;
    m_brightness = v;
    // Try brightnessctl first, fall back to xrandr/wlr-randr
    int raw = v * maxBrightness() / 100;
    QProcess::startDetached("bash", {"-c", QString("brightnessctl set %1 2>/dev/null || wlr-randr --output $(wlr-randr | head -1 | awk '{print $1}') --brightness %2").arg(raw).arg(v / 100.0)});
    emit brightnessChanged();
}

int DisplayManager::nightLightTemp() const { return m_nightLightTemp; }
void DisplayManager::setNightLightTemp(int v) {
    v = qBound(1000, v, 6500);
    if (m_nightLightTemp == v) return;
    m_nightLightTemp = v;
    if (m_nightLightEnabled)
        applyNightLight();
    emit nightLightTempChanged();
}

bool DisplayManager::nightLightEnabled() const { return m_nightLightEnabled; }
void DisplayManager::setNightLightEnabled(bool v) {
    if (m_nightLightEnabled == v) return;
    m_nightLightEnabled = v;
    applyNightLight();
    emit nightLightEnabledChanged();
}

void DisplayManager::applyNightLight() {
    // ArchTitan ships hyprsunset (not wlsunset). hyprsunset is a long-running
    // daemon, so stop any previous instance before starting with the new
    // temperature — otherwise temperature changes stack multiple instances.
    if (!m_nightLightEnabled) {
        QProcess::startDetached("bash", {"-c", "pkill -x hyprsunset 2>/dev/null || true"});
        return;
    }
    QProcess::startDetached("bash", {"-c",
        QStringLiteral("pkill -x hyprsunset 2>/dev/null; exec hyprsunset -t %1")
            .arg(m_nightLightTemp)});
}

QString DisplayManager::monitorName() const { return m_monitorName; }
QString DisplayManager::resolution() const { return m_resolution; }
double DisplayManager::refreshRate() const { return m_refreshRate; }
double DisplayManager::scaleFactor() const { return m_scaleFactor; }
double DisplayManager::pendingScale() const { return m_pendingScale; }
bool DisplayManager::confirmPending() const { return m_confirmPending; }
int DisplayManager::revertSecondsLeft() const { return m_revertSecondsLeft; }

void DisplayManager::dispatchMonitorScale(double scale) {
    const QString target = m_monitorName.isEmpty() ? QStringLiteral("") : m_monitorName;
    QProcess::startDetached(
        QStringLiteral("hyprctl"),
        {QStringLiteral("keyword"), QStringLiteral("monitor"),
         QStringLiteral("%1,preferred,auto,%2").arg(target).arg(scale)});
}

void DisplayManager::setScaleFactor(double v) {
    v = qBound(0.5, v, 3.0);
    if (qFuzzyCompare(m_scaleFactor, v)) return;
    m_scaleFactor = v;
    if (!qFuzzyCompare(m_pendingScale, v)) {
        m_pendingScale = v;
        emit pendingScaleChanged();
    }
    if (m_initialized) {
        dispatchMonitorScale(v);
    }
    emit scaleFactorChanged();
}

void DisplayManager::setPendingScale(double v) {
    v = qBound(0.5, v, 3.0);
    if (qFuzzyCompare(m_pendingScale, v)) return;
    m_pendingScale = v;
    emit pendingScaleChanged();
}

void DisplayManager::applyPendingScale() {
    const double target = qBound(0.5, m_pendingScale, 3.0);
    if (qFuzzyCompare(m_scaleFactor, target)) return;

    m_preApplyScale = m_scaleFactor;
    m_scaleFactor = target;
    emit scaleFactorChanged();
    dispatchMonitorScale(target);

    m_confirmPending = true;
    m_revertSecondsLeft = 15;
    emit confirmPendingChanged();
    emit revertSecondsLeftChanged();
    m_revertTimer.start();
}

void DisplayManager::confirmScaleChange() {
    m_revertTimer.stop();
    m_preApplyScale = m_scaleFactor;
    if (m_confirmPending) {
        m_confirmPending = false;
        emit confirmPendingChanged();
    }
    if (m_revertSecondsLeft != 0) {
        m_revertSecondsLeft = 0;
        emit revertSecondsLeftChanged();
    }
}

void DisplayManager::revertScaleChange() {
    m_revertTimer.stop();
    const double prev = m_preApplyScale;
    if (!qFuzzyCompare(m_scaleFactor, prev)) {
        m_scaleFactor = prev;
        emit scaleFactorChanged();
    }
    if (!qFuzzyCompare(m_pendingScale, prev)) {
        m_pendingScale = prev;
        emit pendingScaleChanged();
    }
    dispatchMonitorScale(prev);
    if (m_confirmPending) {
        m_confirmPending = false;
        emit confirmPendingChanged();
    }
    if (m_revertSecondsLeft != 0) {
        m_revertSecondsLeft = 0;
        emit revertSecondsLeftChanged();
    }
}
