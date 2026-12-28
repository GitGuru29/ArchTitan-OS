#pragma once

#include "statusquery.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

class AudioController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool sinkMuted READ sinkMuted NOTIFY sinkMutedChanged)
    Q_PROPERTY(int sinkVolume READ sinkVolume NOTIFY sinkVolumeChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool sourceMuted READ sourceMuted NOTIFY sourceMutedChanged)
    Q_PROPERTY(QString currentOutputName READ currentOutputName NOTIFY outputsChanged)
    Q_PROPERTY(QVariantList outputDevices READ outputDevices NOTIFY outputsChanged)
    Q_PROPERTY(QString audioError READ audioError NOTIFY outputsChanged)

public:
    explicit AudioController(QObject *parent = nullptr);

    bool sinkMuted() const { return m_sinkMuted; }
    int sinkVolume() const { return m_sinkVolume; }
    QString statusText() const { return m_statusText; }
    bool sourceMuted() const { return m_sourceMuted; }
    QString currentOutputName() const { return m_currentOutputName; }
    QVariantList outputDevices() const { return m_outputDevices; }
    QString audioError() const { return m_audioError; }

public slots:
    void setPanelVisible(bool visible);
    void toggleSinkMute();
    void toggleSourceMute();
    void setVolume(int vol);
    void setDefaultOutput(const QString &sinkId);
    void refreshOutputs();
    void refresh();

signals:
    void sinkMutedChanged();
    void sinkVolumeChanged();
    void statusTextChanged();
    void sourceMutedChanged();
    void outputsChanged();

private:
    void queryStatus();

    bool m_sinkMuted{false};
    int m_sinkVolume{60};
    QString m_statusText{"60%"};
    bool m_sourceMuted{false};
    QString m_currentOutputName{"Default Output"};
    QVariantList m_outputDevices;
    QString m_audioError;

    StatusQuery m_volumeQuery;
    StatusQuery m_outputsQuery;
    QTimer *m_timer;
};
