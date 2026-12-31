#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QVariantList>

/// Asynchronous Qt bridge between DriversPage.qml and /usr/local/bin/titan-drivers.
class DriversManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool         busy              READ busy              NOTIFY busyChanged)
    Q_PROPERTY(bool         showAllDevices    READ showAllDevices    WRITE setShowAllDevices NOTIFY showAllDevicesChanged)
    Q_PROPERTY(QString      kernelVersion     READ kernelVersion     NOTIFY dataChanged)
    Q_PROPERTY(int          deviceCount       READ deviceCount       NOTIFY dataChanged)
    Q_PROPERTY(int          attentionCount    READ attentionCount    NOTIFY dataChanged)
    Q_PROPERTY(QVariantList devices           READ devices           NOTIFY dataChanged)
    Q_PROPERTY(QString      lastActionLog     READ lastActionLog     NOTIFY lastActionLogChanged)
    Q_PROPERTY(bool         rebootRecommended READ rebootRecommended NOTIFY rebootRecommendedChanged)
    Q_PROPERTY(bool         binaryAvailable   READ binaryAvailable   CONSTANT)

public:
    explicit DriversManager(QObject *parent = nullptr);

    bool         busy()              const { return m_busy; }
    bool         showAllDevices()    const { return m_showAllDevices; }
    QString      kernelVersion()     const { return m_kernelVersion; }
    int          deviceCount()       const { return m_deviceCount; }
    int          attentionCount()    const { return m_attentionCount; }
    QVariantList devices()           const { return m_devices; }
    QString      lastActionLog()     const { return m_lastActionLog; }
    bool         rebootRecommended() const { return m_rebootRecommended; }
    bool         binaryAvailable()   const;

    void setShowAllDevices(bool showAll);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void applyRecommended(bool withAur);
    Q_INVOKABLE QVariantMap buildRecommendedPlan(bool withAur) const;
    Q_INVOKABLE void switchDriver(const QString &selector, const QString &mode);
    Q_INVOKABLE void toggleQuirk(const QString &quirkId, bool enable);
    Q_INVOKABLE void clearActionLog();

signals:
    void busyChanged();
    void showAllDevicesChanged();
    void dataChanged();
    void lastActionLogChanged();
    void rebootRecommendedChanged();
    void operationFinished(bool ok, const QString &message);

private:
    QString resolveBinaryPath() const;
    void    runPrivilegedCommand(const QStringList &driverArgs, const QString &label);
    void    launchElevatedProcess(const QString &bin, const QStringList &driverArgs,
                                  const QString &label, bool useSudoFallback);
    void    setBusy(bool value);

    bool         m_busy              = false;
    bool         m_showAllDevices    = false;
    QString      m_kernelVersion;
    int          m_deviceCount       = 0;
    int          m_attentionCount    = 0;
    QVariantList m_devices;
    QString      m_lastActionLog;
    bool         m_rebootRecommended = false;
    bool         m_scanRunning       = false;
};

