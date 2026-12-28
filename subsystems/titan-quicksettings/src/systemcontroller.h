#pragma once

#include "statusquery.h"

#include <QDateTime>
#include <QObject>
#include <QTimer>

class SystemController : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString uptime READ uptime NOTIFY uptimeChanged)
  Q_PROPERTY(QString currentDateString READ currentDateString NOTIFY
                 currentDateStringChanged)
  Q_PROPERTY(QString userName READ userName CONSTANT)
  Q_PROPERTY(bool caffeineActive READ caffeineActive WRITE setCaffeineActive
                 NOTIFY caffeineActiveChanged)
  Q_PROPERTY(
      bool themeDark READ themeDark WRITE setThemeDark NOTIFY themeDarkChanged)
  Q_PROPERTY(bool visualizerActive READ visualizerActive WRITE
                 setVisualizerActive NOTIFY visualizerActiveChanged)
  Q_PROPERTY(bool gameModeActive READ gameModeActive WRITE setGameModeActive
                 NOTIFY gameModeActiveChanged)
  Q_PROPERTY(
      bool vpnActive READ vpnActive WRITE setVpnActive NOTIFY vpnActiveChanged)
  Q_PROPERTY(bool screenRecordingActive READ screenRecordingActive NOTIFY
                 screenRecordingActiveChanged)
  Q_PROPERTY(bool airplaneMode READ airplaneMode WRITE setAirplaneMode NOTIFY
                 airplaneModeChanged)
  Q_PROPERTY(int brightness READ brightness NOTIFY brightnessChanged)
  Q_PROPERTY(int glassOpacity READ glassOpacity WRITE setGlassOpacity NOTIFY glassOpacityChanged)
  Q_PROPERTY(int tileVisibilityRevision READ tileVisibilityRevision NOTIFY tileVisibilityChanged)
  Q_PROPERTY(int globalIconSize READ globalIconSize WRITE setGlobalIconSize NOTIFY iconSizesChanged)
  Q_PROPERTY(int cpuUsage READ cpuUsage NOTIFY statsChanged)
  Q_PROPERTY(int ramUsage READ ramUsage NOTIFY statsChanged)
  Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY statsChanged)
  Q_PROPERTY(bool batteryCharging READ batteryCharging NOTIFY statsChanged)
  Q_PROPERTY(bool hasBattery READ hasBattery NOTIFY statsChanged)

public:
  explicit SystemController(QObject *parent = nullptr);

  QString uptime() const { return m_uptime; }
  QString currentDateString() const { return m_currentDateString; }
  QString userName() const;
  bool caffeineActive() const { return m_caffeineActive; }
  bool themeDark() const { return m_themeDark; }
  bool visualizerActive() const { return m_visualizerActive; }
  bool gameModeActive() const { return m_gameModeActive; }
  bool vpnActive() const { return m_vpnActive; }
  bool screenRecordingActive() const { return m_screenRecordingActive; }
  bool airplaneMode() const { return m_airplaneMode; }
  int brightness() const { return m_brightness; }
  int glassOpacity() const { return m_glassOpacity; }
  int tileVisibilityRevision() const { return m_tileVisibilityRevision; }
  int globalIconSize() const { return m_globalIconSize; }
  int cpuUsage() const { return m_cpuUsage; }
  int ramUsage() const { return m_ramUsage; }
  int batteryPercent() const { return m_batteryPercent; }
  bool batteryCharging() const { return m_batteryCharging; }
  bool hasBattery() const { return m_hasBattery; }

  void setCaffeineActive(bool active);
  void setThemeDark(bool dark);
  void setVisualizerActive(bool active);
  void setGameModeActive(bool active);
  void setVpnActive(bool active);
  void setAirplaneMode(bool active);

  Q_INVOKABLE bool getTileVisible(const QString &tileKey, bool defaultVal = true) const;
  Q_INVOKABLE void setTileVisible(const QString &tileKey, bool visible);
  Q_INVOKABLE void resetTileVisibility();
  Q_INVOKABLE QStringList getActionOrder() const;
  Q_INVOKABLE void setActionOrder(const QStringList &order);
  Q_INVOKABLE void moveActionOrder(int fromIndex, int toIndex);
  Q_INVOKABLE void setGlobalIconSize(int size);
  Q_INVOKABLE QString getActionSize(const QString &key) const;
  Q_INVOKABLE void setActionSize(const QString &key, const QString &size);
  Q_INVOKABLE int getEffectiveActionSize(const QString &key) const;
  Q_INVOKABLE void cycleActionSize(const QString &key);

  Q_INVOKABLE QStringList getSectionOrder() const;
  Q_INVOKABLE void setSectionOrder(const QStringList &order);
  Q_INVOKABLE void moveSectionOrder(int fromIndex, int toIndex);
  Q_INVOKABLE void addSection(const QString &sectionKey);
  Q_INVOKABLE void removeSection(const QString &sectionKey);
  Q_INVOKABLE void splitTopRow();
  Q_INVOKABLE void mergeTopRow();
  Q_INVOKABLE QString getWidgetSize(const QString &widgetKey, const QString &defaultSize = "compact") const;
  Q_INVOKABLE void setWidgetSize(const QString &widgetKey, const QString &size);
  Q_INVOKABLE void toggleWidgetSize(const QString &widgetKey);

public slots:
  void setPanelVisible(bool visible);
  void refresh();
  void openSettings();
  void openSysmon();
  void openPowerMenu();
  void lockSession();
  void suspendSession();
  void logoutSession();
  void rebootSystem();
  void poweroffSystem();
  void takeScreenshot();
  void pickColor();
  void toggleVirtualKeyboard();
  void openMediaWidget();
  void setBrightness(int value);
  void setGlassOpacity(int value);
  void toggleScreenRecording();
  void toggleAirplaneMode();
  void openClipboard();
  void toggleFocusMode();

signals:
  void uptimeChanged();
  void currentDateStringChanged();
  void caffeineActiveChanged();
  void themeDarkChanged();
  void visualizerActiveChanged();
  void gameModeActiveChanged();
  void vpnActiveChanged();
  void screenRecordingActiveChanged();
  void airplaneModeChanged();
  void brightnessChanged();
  void glassOpacityChanged();
  void tileVisibilityChanged();
  void iconSizesChanged();
  void statsChanged();

private:
  void updateUptime();
  void updateDate();
  void updateBrightness();
  void updateTheme();
  void updateScreenRecording();
  void updateAirplaneMode();
  void updateStats();

  QString m_uptime{"Up 0m"};
  QString m_currentDateString;
  bool m_caffeineActive{false};
  bool m_themeDark{true};
  bool m_themeSwitching{false};
  qint64 m_themeSwitchingTime{0};
  bool m_visualizerActive{true};
  bool m_gameModeActive{false};
  bool m_vpnActive{false};
  bool m_screenRecordingActive{false};
  bool m_airplaneMode{false};
  int m_brightness{80};
  int m_glassOpacity{35};
  int m_tileVisibilityRevision{0};
  int m_globalIconSize{48};

  int m_cpuUsage{0};
  int m_ramUsage{0};
  int m_batteryPercent{100};
  bool m_batteryCharging{false};
  bool m_hasBattery{false};
  unsigned long long m_prevCpuIdle{0};
  unsigned long long m_prevCpuTotal{0};

  StatusQuery m_recordingQuery;
  StatusQuery m_airplaneQuery;
  StatusQuery m_themeQuery;
  QTimer *m_timer;
  QTimer *m_glassApplyTimer{nullptr};
  class QFileSystemWatcher *m_themeWatcher{nullptr};
};
