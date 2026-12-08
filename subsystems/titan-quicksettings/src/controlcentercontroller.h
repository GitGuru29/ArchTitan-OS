#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QStringList>
#include <QSet>

/**
 * ControlCenterController — C++20 async backend for ArchTitan OS Control Center.
 *
 * Responsibilities:
 *  - Real user/device/OS identity & live GPU/CPU/RAM rolling sparkline telemetry
 *  - THM performance profile client (never manipulates cgroups directly)
 *  - Firewall status & polkit-authenticated control (ufw / firewalld / nftables)
 *  - Titan Share real nearby device discovery & file transfer workflows
 *  - Upcoming calendar events from local .ics providers (no fabricated data)
 *  - Edit Controls transaction state + atomic JSON persistence (~/.config/archtitan/control-center.json)
 */
class ControlCenterController : public QObject
{
    Q_OBJECT

    // ── Identity & OS ────────────────────────────────────────────────────────
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(QString hostName READ hostName CONSTANT)
    Q_PROPERTY(QString osVersion READ osVersion CONSTANT)
    Q_PROPERTY(bool brightnessAvailable READ brightnessAvailable NOTIFY telemetryChanged)

    // ── Live Telemetry & Histories ───────────────────────────────────────────
    Q_PROPERTY(int gpuUsage READ gpuUsage NOTIFY telemetryChanged)
    Q_PROPERTY(bool gpuAvailable READ gpuAvailable NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList ramHistory READ ramHistory NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList gpuHistory READ gpuHistory NOTIFY telemetryChanged)

    // ── THM Performance Orchestration (Titan Pulse) ──────────────────────────
    Q_PROPERTY(QString thmProfile READ thmProfile NOTIFY thmChanged)
    Q_PROPERTY(QString thmProfileDesc READ thmProfileDesc NOTIFY thmChanged)
    Q_PROPERTY(QString thmState READ thmState NOTIFY thmChanged) // applied | pending | unavailable | failed
    Q_PROPERTY(QString thmError READ thmError NOTIFY thmChanged)
    Q_PROPERTY(QStringList thmProfiles READ thmProfiles NOTIFY thmChanged)

    // ── Firewall ─────────────────────────────────────────────────────────────
    Q_PROPERTY(bool firewallActive READ firewallActive NOTIFY firewallChanged)
    Q_PROPERTY(bool firewallAvailable READ firewallAvailable NOTIFY firewallChanged)
    Q_PROPERTY(bool firewallBusy READ firewallBusy NOTIFY firewallChanged)
    Q_PROPERTY(QString firewallBackend READ firewallBackend NOTIFY firewallChanged)
    Q_PROPERTY(QString firewallStatus READ firewallStatus NOTIFY firewallChanged)
    Q_PROPERTY(QString firewallError READ firewallError NOTIFY firewallChanged)

    // ── Titan Share ──────────────────────────────────────────────────────────
    Q_PROPERTY(bool shareActive READ shareActive NOTIFY shareChanged)
    Q_PROPERTY(bool shareScanning READ shareScanning NOTIFY shareChanged)
    Q_PROPERTY(QString shareStatus READ shareStatus NOTIFY shareChanged)
    Q_PROPERTY(QVariantList shareDevices READ shareDevices NOTIFY shareChanged)
    Q_PROPERTY(bool transferActive READ transferActive NOTIFY transferChanged)
    Q_PROPERTY(int transferProgress READ transferProgress NOTIFY transferChanged)
    Q_PROPERTY(QString transferStatus READ transferStatus NOTIFY transferChanged)
    Q_PROPERTY(QString transferError READ transferError NOTIFY transferChanged)

    // ── Calendar Events (ArchTitan Native JSON Store + optional .ics) ────────
    Q_PROPERTY(bool calendarConfigured READ calendarConfigured NOTIFY eventsChanged)
    Q_PROPERTY(QVariantList events READ events NOTIFY eventsChanged)
    Q_PROPERTY(QVariantList allEvents READ allEvents NOTIFY eventsChanged)

    // ── Edit Controls & Layout Persistence ───────────────────────────────────
    Q_PROPERTY(bool editMode READ editMode NOTIFY editModeChanged)
    Q_PROPERTY(QStringList leftTiles READ leftTiles NOTIFY layoutChanged)
    Q_PROPERTY(QStringList rightCards READ rightCards NOTIFY layoutChanged)
    Q_PROPERTY(QStringList hiddenWidgets READ hiddenWidgets NOTIFY layoutChanged)
    Q_PROPERTY(QVariantMap widgetSizes READ widgetSizes NOTIFY layoutChanged)
    Q_PROPERTY(QVariantList widgetCatalog READ widgetCatalog CONSTANT)
    Q_PROPERTY(bool expanded READ expanded WRITE setExpanded NOTIFY layoutChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion WRITE setReducedMotion NOTIFY layoutChanged)
    Q_PROPERTY(int layoutRevision READ layoutRevision NOTIFY layoutChanged)

public:
    explicit ControlCenterController(QObject *parent = nullptr);

    QString displayName() const { return m_displayName; }
    QString hostName() const { return m_hostName; }
    QString osVersion() const { return m_osVersion; }
    bool brightnessAvailable() const { return m_brightnessAvailable; }

    int gpuUsage() const { return m_gpuUsage; }
    bool gpuAvailable() const { return m_gpuAvailable; }
    QVariantList cpuHistory() const { return m_cpuHistory; }
    QVariantList ramHistory() const { return m_ramHistory; }
    QVariantList gpuHistory() const { return m_gpuHistory; }

    QString thmProfile() const { return m_thmProfile; }
    QString thmProfileDesc() const;
    QString thmState() const { return m_thmState; }
    QString thmError() const { return m_thmError; }
    QStringList thmProfiles() const { return m_thmProfiles; }

    bool firewallActive() const { return m_firewallActive; }
    bool firewallAvailable() const { return m_firewallAvailable; }
    bool firewallBusy() const { return m_firewallBusy; }
    QString firewallBackend() const { return m_firewallBackend; }
    QString firewallStatus() const { return m_firewallStatus; }
    QString firewallError() const { return m_firewallError; }

    bool shareActive() const { return m_shareActive; }
    bool shareScanning() const { return m_shareScanning; }
    QString shareStatus() const { return m_shareStatus; }
    QVariantList shareDevices() const { return m_shareDevices; }
    bool transferActive() const { return m_transferActive; }
    int transferProgress() const { return m_transferProgress; }
    QString transferStatus() const { return m_transferStatus; }
    QString transferError() const { return m_transferError; }

    bool calendarConfigured() const { return m_calendarConfigured; }
    QVariantList events() const { return m_events; }
    QVariantList allEvents() const { return m_allEvents; }

    bool editMode() const { return m_editMode; }
    QStringList leftTiles() const { return m_leftTiles; }
    QStringList rightCards() const { return m_rightCards; }
    QStringList hiddenWidgets() const { return m_hiddenWidgets; }
    QVariantMap widgetSizes() const { return m_widgetSizes; }
    QVariantList widgetCatalog() const { return m_widgetCatalog; }
    bool expanded() const { return m_expanded; }
    bool reducedMotion() const { return m_reducedMotion; }
    int layoutRevision() const { return m_layoutRevision; }

public slots:
    void setExpanded(bool exp);
    void setReducedMotion(bool reduced);

    // Panel lifecycle throttling (0% CPU when hidden)
    void setPanelVisible(bool visible);
    void recordHostStats(int cpuPct, int ramPct);
    void refreshAll();

    // THM Performance Orchestration
    void setThmProfile(const QString &profile);
    void cycleThmProfile();
    void queryThmProfile();

    // Firewall
    void queryFirewall();
    void toggleFirewall();
    void openFirewallSettings();

    // Titan Share
    void toggleShare();
    void refreshShareDevices();
    void sendFileToDevice(const QString &deviceId, const QString &filePath);
    QString browseFileToShare();
    void cancelTransfer();

    // Calendar (Native ArchTitan Events + optional .ics)
    void refreshEvents();
    void linkCalendarFile();
    Q_INVOKABLE bool addEvent(const QString &title, const QString &isoDate,
                              const QString &timeHHMM, bool allDay,
                              const QString &notes = QString());
    Q_INVOKABLE bool deleteEvent(const QString &eventId);
    Q_INVOKABLE QVariantList eventsForDate(const QString &isoDate) const;
    Q_INVOKABLE bool hasEventsOnDate(const QString &isoDate) const;

    // Account / System links
    void openAccountInfo();
    void openSysmonTab(const QString &tab);

    // Section 3: Edit Controls transaction + atomic JSON persistence
    void beginEdit();
    void saveEdit();
    void cancelEdit();
    void resetDefaults();
    void moveLeftTile(int fromIdx, int toIdx);
    void moveRightCard(int fromIdx, int toIdx);
    void removeWidget(const QString &key);
    void addWidget(const QString &key);
    void cycleWidgetSize(const QString &key);
    Q_INVOKABLE QString widgetSize(const QString &key) const;

signals:
    void telemetryChanged();
    void thmChanged();
    void firewallChanged();
    void shareChanged();
    void transferChanged();
    void eventsChanged();
    void editModeChanged();
    void layoutChanged();

private slots:
    void onPowerProfilesDBusChanged(const QString &interface,
                                    const QVariantMap &changedProperties,
                                    const QStringList &invalidatedProperties);

private:
    void initIdentity();
    void initCatalog();
    void initPowerProfilesDBus();
    void parseAvailableProfilesVariant(const QVariant &profilesVar);
    void applySafeDefaults();
    void loadConfig();
    bool saveConfigAtomic();
    QString configFilePath() const;
    QString eventsFilePath() const;
    QVariantList loadLocalEvents() const;
    bool saveLocalEventsAtomic(const QVariantList &localEvents);
    void checkEventReminders();
    void queryGpuAsync();
    void appendHistory(QVariantList &hist, int val);

    QString m_displayName;
    QString m_hostName;
    QString m_osVersion{"v3.4-R1"};
    bool m_brightnessAvailable{true};

    bool m_panelVisible{false};
    int m_gpuUsage{0};
    bool m_gpuAvailable{false};
    bool m_gpuQueryRunning{false};
    QVariantList m_cpuHistory;
    QVariantList m_ramHistory;
    QVariantList m_gpuHistory;

    QString m_thmProfile{"Balanced"};
    QString m_thmState{"applied"};
    QString m_thmError;
    QStringList m_thmProfiles{"Balanced", "Performance", "Power Saver"};
    quint64 m_thmReqSeq{0};

    bool m_firewallActive{false};
    bool m_firewallAvailable{false};
    bool m_firewallBusy{false};
    QString m_firewallBackend;
    QString m_firewallStatus{"Checking..."};
    QString m_firewallError;

    bool m_shareActive{true};
    bool m_shareScanning{false};
    QString m_shareStatus{"Active"};
    QVariantList m_shareDevices;
    bool m_transferActive{false};
    int m_transferProgress{0};
    QString m_transferStatus;
    QString m_transferError;
    QProcess *m_transferProc{nullptr};

    bool m_calendarConfigured{true};
    QString m_customIcsPath;
    QVariantList m_events;
    QVariantList m_allEvents;
    QSet<QString> m_notifiedEventKeys;
    QTimer *m_reminderTimer{nullptr};

    bool m_editMode{false};
    QStringList m_leftTiles;
    QStringList m_rightCards;
    QStringList m_hiddenWidgets;
    QVariantMap m_widgetSizes;
    QVariantList m_widgetCatalog;
    bool m_expanded{true};
    bool m_reducedMotion{false};
    int m_layoutRevision{0};

    // Snapshot for Cancel in Edit Mode
    QStringList m_snapLeftTiles;
    QStringList m_snapRightCards;
    QStringList m_snapHiddenWidgets;
    QVariantMap m_snapWidgetSizes;

    QTimer *m_telemetryTimer{nullptr};
};

