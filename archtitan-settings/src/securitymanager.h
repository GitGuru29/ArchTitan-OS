#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <atomic>

/// Asynchronously probes real host security posture (sandbox, Secure Boot,
/// LUKS disk encryption, firewall) and launches security actions safely.
class SecurityManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool         checking               READ checking               NOTIFY checkingChanged)
    Q_PROPERTY(bool         sandboxAvailable       READ sandboxAvailable       NOTIFY statusChanged)
    Q_PROPERTY(bool         sandboxServiceActive   READ sandboxServiceActive   NOTIFY statusChanged)
    Q_PROPERTY(bool         secureBootEnabled      READ secureBootEnabled      NOTIFY statusChanged)
    Q_PROPERTY(bool         diskEncryptionEnabled  READ diskEncryptionEnabled  NOTIFY statusChanged)
    Q_PROPERTY(bool         firewallActive         READ firewallActive         NOTIFY statusChanged)
    Q_PROPERTY(QString      firewallBackend        READ firewallBackend        NOTIFY statusChanged)
    Q_PROPERTY(int          activeFeatureCount     READ activeFeatureCount     NOTIFY statusChanged)
    Q_PROPERTY(int          runningSandboxCount    READ runningSandboxCount    NOTIFY statusChanged)
    Q_PROPERTY(int          policyCount            READ policyCount            NOTIFY statusChanged)
    Q_PROPERTY(QVariantList sandboxPolicies        READ sandboxPolicies        NOTIFY statusChanged)
    Q_PROPERTY(QStringList  runningSandboxes       READ runningSandboxes       NOTIFY statusChanged)

public:
    explicit SecurityManager(QObject *parent = nullptr);

    bool         checking()              const { return m_checking; }
    bool         sandboxAvailable()      const { return m_sandboxAvailable; }
    bool         sandboxServiceActive()  const { return m_sandboxServiceActive; }
    bool         secureBootEnabled()     const { return m_secureBootEnabled; }
    bool         diskEncryptionEnabled() const { return m_diskEncryptionEnabled; }
    bool         firewallActive()        const { return m_firewallActive; }
    QString      firewallBackend()       const { return m_firewallBackend; }
    int          activeFeatureCount()    const;
    int          runningSandboxCount()   const { return m_runningSandboxes.size(); }
    int          policyCount()           const { return m_sandboxPolicies.size(); }
    QVariantList sandboxPolicies()       const { return m_sandboxPolicies; }
    QStringList  runningSandboxes()      const { return m_runningSandboxes; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void lockNow();
    Q_INVOKABLE void launchChangePassword();
    Q_INVOKABLE void launchSandboxInspector();

signals:
    void checkingChanged();
    void statusChanged();
    void actionMessage(bool ok, const QString &message);

private:
    bool         m_checking              = false;
    bool         m_sandboxAvailable      = false;
    bool         m_sandboxServiceActive  = false;
    bool         m_secureBootEnabled     = false;
    bool         m_diskEncryptionEnabled = false;
    bool         m_firewallActive        = false;
    QString      m_firewallBackend;
    QVariantList m_sandboxPolicies;
    QStringList  m_runningSandboxes;
    std::atomic_bool m_probing{false};
};
