#pragma once
#include <QObject>
#include <QTimer>

class DisplayManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(int brightness READ brightness WRITE setBrightness NOTIFY brightnessChanged)
    Q_PROPERTY(int nightLightTemp READ nightLightTemp WRITE setNightLightTemp NOTIFY nightLightTempChanged)
    Q_PROPERTY(bool nightLightEnabled READ nightLightEnabled WRITE setNightLightEnabled NOTIFY nightLightEnabledChanged)
    Q_PROPERTY(QString monitorName READ monitorName NOTIFY monitorNameChanged)
    Q_PROPERTY(QString resolution READ resolution NOTIFY resolutionChanged)
    Q_PROPERTY(double refreshRate READ refreshRate NOTIFY refreshRateChanged)
    Q_PROPERTY(double scaleFactor READ scaleFactor WRITE setScaleFactor NOTIFY scaleFactorChanged)
    Q_PROPERTY(double pendingScale READ pendingScale WRITE setPendingScale NOTIFY pendingScaleChanged)
    Q_PROPERTY(bool confirmPending READ confirmPending NOTIFY confirmPendingChanged)
    Q_PROPERTY(int revertSecondsLeft READ revertSecondsLeft NOTIFY revertSecondsLeftChanged)

public:
    explicit DisplayManager(QObject *parent = nullptr);

    int brightness() const;
    void setBrightness(int v);
    int nightLightTemp() const;
    void setNightLightTemp(int v);
    bool nightLightEnabled() const;
    void setNightLightEnabled(bool v);
    QString monitorName() const;
    QString resolution() const;
    double refreshRate() const;
    double scaleFactor() const;
    void setScaleFactor(double v);
    double pendingScale() const;
    void setPendingScale(double v);
    bool confirmPending() const;
    int revertSecondsLeft() const;

    Q_INVOKABLE void applyPendingScale();
    Q_INVOKABLE void confirmScaleChange();
    Q_INVOKABLE void revertScaleChange();

signals:
    void brightnessChanged();
    void nightLightTempChanged();
    void nightLightEnabledChanged();
    void monitorNameChanged();
    void resolutionChanged();
    void refreshRateChanged();
    void scaleFactorChanged();
    void pendingScaleChanged();
    void confirmPendingChanged();
    void revertSecondsLeftChanged();

private:
    int m_brightness = 100;
    int m_nightLightTemp = 4500;
    bool m_nightLightEnabled = false;
    QString m_monitorName;
    QString m_resolution;
    double m_refreshRate = 60.0;
    double m_scaleFactor = 1.0;
    double m_pendingScale = 1.0;
    double m_preApplyScale = 1.0;
    bool m_confirmPending = false;
    int m_revertSecondsLeft = 0;
    QTimer m_revertTimer;
    bool m_initialized = false;  // guards against startup-binding side-effects

    QString findBacklightPath() const;
    int maxBrightness() const;
    void applyNightLight();
    void dispatchMonitorScale(double scale);
};
