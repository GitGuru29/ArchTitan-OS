#include "audiocontroller.h"
#include <QProcess>
#include <QRegularExpression>
#include <QVariantMap>

AudioController::AudioController(QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
{
    queryStatus();
    refreshOutputs();
    connect(m_timer, &QTimer::timeout, this, &AudioController::queryStatus);
    m_timer->start(3000);
}

void AudioController::queryStatus()
{
    if (m_queryRunning) return;
    m_queryRunning = true;

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        m_queryRunning = false;
        if (exitCode == 0) {
            const QString out = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
            const bool isMuted = out.contains(QStringLiteral("[MUTED]"));
            if (isMuted != m_sinkMuted) {
                m_sinkMuted = isMuted;
                emit sinkMutedChanged();
            }

            static const QRegularExpression re(QStringLiteral("Volume:\\s+([0-9.]+)"));
            const auto match = re.match(out);
            if (match.hasMatch()) {
                const int vol = static_cast<int>(match.captured(1).toDouble() * 100.0 + 0.5);
                if (vol != m_sinkVolume) {
                    m_sinkVolume = vol;
                    emit sinkVolumeChanged();
                }
            }

            const QString text = m_sinkMuted ? QStringLiteral("Muted") : QStringLiteral("%1%").arg(m_sinkVolume);
            if (text != m_statusText) {
                m_statusText = text;
                emit statusTextChanged();
            }
        }
        proc->deleteLater();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")});
}

void AudioController::refreshOutputs()
{
    if (m_outputsRunning) return;
    m_outputsRunning = true;

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        m_outputsRunning = false;
        QVariantList list;
        QString activeName;

        if (exitCode == 0) {
            const QString out = QString::fromUtf8(proc->readAllStandardOutput());
            const QStringList lines = out.split('\n');
            bool inSinks = false;
            static const QRegularExpression reSink(QStringLiteral("([*\\s]+)(\\d+)\\.\\s+([^\\[]+)"));

            for (const QString &line : lines) {
                if (line.contains(QStringLiteral("Sinks:"))) { inSinks = true; continue; }
                if (inSinks && (line.contains(QStringLiteral("Sources:")) ||
                                line.contains(QStringLiteral("Filters:")) ||
                                line.contains(QStringLiteral("Streams:")) ||
                                line.trimmed().isEmpty())) {
                    inSinks = false;
                    continue;
                }
                if (!inSinks) continue;
                auto m = reSink.match(line);
                if (!m.hasMatch()) continue;
                const bool isDef = m.captured(1).contains('*');
                const QString id = m.captured(2).trimmed();
                const QString name = m.captured(3).trimmed();
                if (isDef) activeName = name;

                QVariantMap dev;
                dev[QStringLiteral("id")]        = id;
                dev[QStringLiteral("name")]      = name;
                dev[QStringLiteral("isDefault")] = isDef;
                list.append(dev);
            }
            m_audioError.clear();
        } else {
            m_audioError = QStringLiteral("PipeWire audio service unavailable");
        }

        m_outputDevices = list;
        m_currentOutputName = !activeName.isEmpty() ? activeName
                            : (!list.isEmpty() ? list.first().toMap().value(QStringLiteral("name")).toString()
                                               : QStringLiteral("No output device"));
        emit outputsChanged();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("status")});
}

void AudioController::setDefaultOutput(const QString &sinkId)
{
    if (sinkId.isEmpty()) return;
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus) {
        if (exitCode != 0) {
            m_audioError = QStringLiteral("Failed to switch output device");
            emit outputsChanged();
        } else {
            m_audioError.clear();
            refreshOutputs();
            queryStatus();
        }
        proc->deleteLater();
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("set-default"), sinkId});
}

void AudioController::toggleSinkMute()
{
    QProcess::startDetached(QStringLiteral("wpctl"),
                            {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), QStringLiteral("toggle")});
    m_sinkMuted = !m_sinkMuted;
    m_statusText = m_sinkMuted ? QStringLiteral("Muted") : QStringLiteral("%1%").arg(m_sinkVolume);
    emit sinkMutedChanged();
    emit statusTextChanged();
    QTimer::singleShot(150, this, &AudioController::queryStatus);
}

void AudioController::toggleSourceMute()
{
    QProcess::startDetached(QStringLiteral("wpctl"),
                            {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SOURCE@"), QStringLiteral("toggle")});
    m_sourceMuted = !m_sourceMuted;
    emit sourceMutedChanged();
}

void AudioController::setVolume(int vol)
{
    vol = qBound(0, vol, 150);
    m_sinkVolume = vol;
    m_sinkMuted = (vol == 0);
    m_statusText = m_sinkMuted ? QStringLiteral("Muted") : QStringLiteral("%1%").arg(vol);
    emit sinkVolumeChanged();
    emit sinkMutedChanged();
    emit statusTextChanged();

    const QString volArg = QStringLiteral("%1%").arg(vol);
    QProcess::startDetached(QStringLiteral("wpctl"),
                            {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), volArg});
}

void AudioController::refresh()
{
    queryStatus();
    refreshOutputs();
}
