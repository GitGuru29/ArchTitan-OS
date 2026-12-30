#include "securitymanager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>
#include <QVariantMap>
#include <QtConcurrent/QtConcurrentRun>

namespace {

struct SecuritySnapshot {
    bool sandboxAvailable = false;
    bool sandboxServiceActive = false;
    bool secureBootEnabled = false;
    bool diskEncryptionEnabled = false;
    bool firewallActive = false;
    QString firewallBackend;
    QVariantList policies;
    QStringList runningSandboxes;
};

QString runCmd(const QString &program, const QStringList &args, int timeoutMs = 1500, int *exitCode = nullptr) {
    QProcess proc;
    proc.setStandardInputFile(QProcess::nullDevice());
    proc.start(program, args);
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(100);
        if (exitCode) *exitCode = -1;
        return {};
    }
    if (exitCode) *exitCode = (proc.exitStatus() == QProcess::NormalExit) ? proc.exitCode() : -1;
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

bool probeSecureBoot() {
    QDir efivars(QStringLiteral("/sys/firmware/efi/efivars"));
    if (efivars.exists()) {
        const QStringList matches = efivars.entryList({QStringLiteral("SecureBoot-*")}, QDir::Files | QDir::System);
        for (const QString &name : matches) {
            QFile f(efivars.filePath(name));
            if (f.open(QIODevice::ReadOnly)) {
                const QByteArray bytes = f.read(8);
                // EFI variable format: 4-byte attributes followed by 1-byte boolean payload.
                if (bytes.size() >= 5) {
                    return static_cast<unsigned char>(bytes.at(4)) == 1;
                }
            }
        }
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("mokutil")).isEmpty()) {
        int rc = -1;
        const QString out = runCmd(QStringLiteral("mokutil"), {QStringLiteral("--sb-state")}, 1200, &rc);
        if (rc == 0 && out.contains(QStringLiteral("SecureBoot enabled"), Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

bool probeDiskEncryption() {
    // Strip optional btrfs subvolume suffix like "/dev/mapper/cryptroot[/@]" before lsblk.
    QString rootSrc = runCmd(QStringLiteral("findmnt"), {QStringLiteral("-n"), QStringLiteral("-o"), QStringLiteral("SOURCE"), QStringLiteral("/")});
    const int bracketIdx = rootSrc.indexOf(QLatin1Char('['));
    if (bracketIdx > 0) rootSrc = rootSrc.left(bracketIdx);

    if (!rootSrc.isEmpty()) {
        int rc = -1;
        const QString types = runCmd(QStringLiteral("lsblk"), {QStringLiteral("-no"), QStringLiteral("TYPE"), rootSrc}, 1200, &rc);
        if (rc == 0) {
            for (const QString &line : types.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
                if (line.trimmed() == QLatin1String("crypt")) return true;
            }
        }
        // Fallback: inspect sysfs dm-crypt UUID if lsblk didn't walk nested backing devices.
        const QString resolved = QFileInfo(rootSrc).canonicalFilePath();
        const QString base = QFileInfo(resolved).fileName();
        if (base.startsWith(QStringLiteral("dm-"))) {
            QFile uuidFile(QStringLiteral("/sys/block/%1/dm/uuid").arg(base));
            if (uuidFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                if (QString::fromUtf8(uuidFile.readAll()).startsWith(QStringLiteral("CRYPT-"))) {
                    return true;
                }
            }
        }
    }
    return false;
}

void probeFirewall(bool &active, QString &backend) {
    active = false;
    backend.clear();

    auto serviceActive = [](const QString &unit) {
        int rc = -1;
        runCmd(QStringLiteral("systemctl"), {QStringLiteral("is-active"), QStringLiteral("--quiet"), unit}, 1000, &rc);
        return rc == 0;
    };

    if (serviceActive(QStringLiteral("nftables"))) {
        active = true;
        backend = QStringLiteral("nftables");
        return;
    }
    if (serviceActive(QStringLiteral("ufw"))) {
        int rc = -1;
        const QString out = runCmd(QStringLiteral("ufw"), {QStringLiteral("status")}, 1200, &rc);
        if (rc == 0 && out.contains(QStringLiteral("Status: active"), Qt::CaseInsensitive)) {
            active = true;
            backend = QStringLiteral("ufw");
            return;
        }
    }
    if (serviceActive(QStringLiteral("firewalld"))) {
        active = true;
        backend = QStringLiteral("firewalld");
        return;
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("nft")).isEmpty()) {
        int rc = -1;
        const QString tables = runCmd(QStringLiteral("nft"), {QStringLiteral("list"), QStringLiteral("tables")}, 1000, &rc);
        if (rc == 0 && !tables.isEmpty()) {
            active = true;
            backend = QStringLiteral("nftables");
        }
    }
}

QVariantList probeSandboxPolicies() {
    QVariantList result;
    QString policyDirPath = QStringLiteral("/etc/titan-sandbox/policies");
    QDir dir(policyDirPath);
    if (!dir.exists()) {
        policyDirPath = QDir::currentPath() + QStringLiteral("/airootfs/etc/titan-sandbox/policies");
        dir.setPath(policyDirPath);
    }
    if (!dir.exists()) return result;

    const QStringList files = dir.entryList({QStringLiteral("*.toml")}, QDir::Files, QDir::Name);
    for (const QString &fileName : files) {
        bool netAllowed = false;
        QFile f(dir.filePath(fileName));
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream ts(&f);
            while (!ts.atEnd()) {
                const QString line = ts.readLine().trimmed();
                if (line.startsWith(QStringLiteral("network")) && line.contains(QStringLiteral("true"))) {
                    netAllowed = true;
                    break;
                }
            }
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("name"), fileName.chopped(5));
        entry.insert(QStringLiteral("network"), netAllowed ? QStringLiteral("Network") : QStringLiteral("Offline"));
        result.append(entry);
    }
    return result;
}

QStringList probeRunningSandboxes() {
    QStringList active;
    QDir procDir(QStringLiteral("/proc"));
    const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &pid : entries) {
        bool isNum = false;
        pid.toLongLong(&isNum);
        if (!isNum) continue;

        QFile cmdFile(QStringLiteral("/proc/%1/cmdline").arg(pid));
        if (!cmdFile.open(QIODevice::ReadOnly)) continue;
        const QByteArray raw = cmdFile.readAll();
        if (!raw.contains("titan-sandboxd")) continue;

        const QList<QByteArray> parts = raw.split('\0');
        QString label;
        for (const QByteArray &part : parts) {
            const QString arg = QString::fromUtf8(part);
            if (arg.endsWith(QStringLiteral(".toml"))) {
                label = QFileInfo(arg).completeBaseName();
                break;
            }
        }
        if (label.isEmpty()) label = QStringLiteral("sandbox #%1").arg(pid);
        active.append(label);
    }
    return active;
}

SecuritySnapshot collectSecuritySnapshot() {
    SecuritySnapshot snap;
    snap.sandboxAvailable =
        QFile::exists(QStringLiteral("/usr/local/bin/titan-sandboxd")) ||
        QFile::exists(QStringLiteral("/usr/bin/titan-sandboxd")) ||
        !QStandardPaths::findExecutable(QStringLiteral("titan-sandboxd")).isEmpty();

    int svcRc = -1;
    runCmd(QStringLiteral("systemctl"), {QStringLiteral("is-active"), QStringLiteral("--quiet"), QStringLiteral("titan-sandboxd")}, 1000, &svcRc);
    snap.sandboxServiceActive = (svcRc == 0);

    snap.secureBootEnabled = probeSecureBoot();
    snap.diskEncryptionEnabled = probeDiskEncryption();
    probeFirewall(snap.firewallActive, snap.firewallBackend);
    snap.policies = probeSandboxPolicies();
    snap.runningSandboxes = probeRunningSandboxes();
    return snap;
}

QString firstAvailableTerminal() {
    for (const char *term : {"kitty", "alacritty", "foot", "wezterm"}) {
        const QString found = QStandardPaths::findExecutable(QString::fromLatin1(term));
        if (!found.isEmpty()) return found;
    }
    return {};
}

}  // namespace

SecurityManager::SecurityManager(QObject *parent)
    : QObject(parent) {
    refresh();
}

int SecurityManager::activeFeatureCount() const {
    return (sandboxAvailable() ? 1 : 0) +
           (m_secureBootEnabled ? 1 : 0) +
           (m_diskEncryptionEnabled ? 1 : 0) +
           (m_firewallActive ? 1 : 0);
}

void SecurityManager::refresh() {
    if (m_probing.exchange(true)) return;
    m_checking = true;
    emit checkingChanged();

    QPointer<SecurityManager> self(this);
    (void)QtConcurrent::run([self]() {
        const SecuritySnapshot snap = collectSecuritySnapshot();
        if (!self) return;
        QMetaObject::invokeMethod(self, [self, snap]() {
            if (!self) return;
            self->m_sandboxAvailable = snap.sandboxAvailable;
            self->m_sandboxServiceActive = snap.sandboxServiceActive;
            self->m_secureBootEnabled = snap.secureBootEnabled;
            self->m_diskEncryptionEnabled = snap.diskEncryptionEnabled;
            self->m_firewallActive = snap.firewallActive;
            self->m_firewallBackend = snap.firewallBackend;
            self->m_sandboxPolicies = snap.policies;
            self->m_runningSandboxes = snap.runningSandboxes;
            self->m_checking = false;
            self->m_probing.store(false);
            emit self->checkingChanged();
            emit self->statusChanged();
        }, Qt::QueuedConnection);
    });
}

void SecurityManager::lockNow() {
    const bool launched = QProcess::startDetached(
        QStringLiteral("bash"),
        {QStringLiteral("-c"), QStringLiteral("pidof hyprlock || hyprlock || swaylock -f -c 0b0e14 || loginctl lock-session")});
    if (!launched) {
        emit actionMessage(false, QStringLiteral("Could not launch screen locker."));
    }
}

void SecurityManager::launchChangePassword() {
    const QString term = firstAvailableTerminal();
    if (term.isEmpty()) {
        emit actionMessage(false, QStringLiteral("No supported terminal found to run passwd."));
        return;
    }
    const bool ok = QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("sh"), QStringLiteral("-c"), QStringLiteral("passwd; echo; echo 'Press Enter to close...'; read -r _")});
    if (!ok) {
        emit actionMessage(false, QStringLiteral("Failed to launch password prompt."));
    }
}

void SecurityManager::launchSandboxInspector() {
    const QString term = firstAvailableTerminal();
    if (term.isEmpty()) {
        emit actionMessage(false, QStringLiteral("No supported terminal found to inspect sandbox policies."));
        return;
    }
    const QString cmd = QStringLiteral(
        "clear; echo 'Titan Sandbox Policies (/etc/titan-sandbox/policies)'; echo; "
        "ls -la /etc/titan-sandbox/policies 2>/dev/null || echo 'Policy directory missing'; echo; "
        "if command -v titan-exec-hook >/dev/null 2>&1; then titan-exec-hook --list-quarantine || true; fi; "
        "echo; echo 'Press Enter to close...'; read -r _");
    if (!QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("sh"), QStringLiteral("-c"), cmd})) {
        emit actionMessage(false, QStringLiteral("Failed to launch sandbox policy inspector."));
    }
}
