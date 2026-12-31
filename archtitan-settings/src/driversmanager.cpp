#include "driversmanager.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QVariantMap>

#include <unistd.h>

namespace {

QString statusLabel(const QString &status) {
    if (status == QStringLiteral("healthy"))              return QStringLiteral("Healthy");
    if (status == QStringLiteral("dkms_active"))          return QStringLiteral("DKMS Active");
    if (status == QStringLiteral("quirk_recommended"))    return QStringLiteral("Quirk Needed");
    if (status == QStringLiteral("firmware_missing"))     return QStringLiteral("Missing Pkg/FW");
    if (status == QStringLiteral("unbound_needs_driver")) return QStringLiteral("Needs Driver");
    if (status == QStringLiteral("modeswitch_needed"))    return QStringLiteral("CD-ROM Mode");
    return status;
}

QString categoryLabel(const QString &category) {
    if (category == QStringLiteral("wifi"))           return QStringLiteral("Wi-Fi");
    if (category == QStringLiteral("ethernet"))       return QStringLiteral("Ethernet");
    if (category == QStringLiteral("bluetooth"))      return QStringLiteral("Bluetooth");
    if (category == QStringLiteral("usb_modeswitch")) return QStringLiteral("USB Mode");
    if (category == QStringLiteral("gpu"))            return QStringLiteral("GPU");
    if (category == QStringLiteral("audio"))          return QStringLiteral("Audio");
    if (category == QStringLiteral("biometric"))      return QStringLiteral("Biometric");
    if (category == QStringLiteral("thermal"))        return QStringLiteral("Laptop Thermal");
    if (category == QStringLiteral("virtualization")) return QStringLiteral("VM Guest");
    if (category == QStringLiteral("card_reader"))    return QStringLiteral("Card Reader");
    if (category == QStringLiteral("storage"))        return QStringLiteral("Storage");
    return QStringLiteral("Hardware");
}

QString joinJsonStringArray(const QJsonArray &arr, const QString &sep = QStringLiteral(", ")) {
    QStringList items;
    items.reserve(arr.size());
    for (const QJsonValue &v : arr) {
        items.append(v.toString());
    }
    return items.join(sep);
}

}  // namespace

DriversManager::DriversManager(QObject *parent)
    : QObject(parent) {
    refresh();
}

QString DriversManager::resolveBinaryPath() const {
    const QStringList candidates = {
        QStringLiteral("/usr/local/bin/titan-drivers"),
        QStringLiteral("/usr/bin/titan-drivers"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/titan-drivers"),
    };
    for (const QString &c : candidates) {
        if (QFile::exists(c)) {
            return c;
        }
    }
    return QStandardPaths::findExecutable(QStringLiteral("titan-drivers"));
}

bool DriversManager::binaryAvailable() const {
    return !resolveBinaryPath().isEmpty();
}

void DriversManager::setBusy(bool value) {
    if (m_busy != value) {
        m_busy = value;
        emit busyChanged();
    }
}

void DriversManager::setShowAllDevices(bool showAll) {
    if (m_showAllDevices != showAll) {
        m_showAllDevices = showAll;
        emit showAllDevicesChanged();
        refresh();
    }
}

void DriversManager::clearActionLog() {
    if (!m_lastActionLog.isEmpty()) {
        m_lastActionLog.clear();
        emit lastActionLogChanged();
    }
}

void DriversManager::refresh() {
    if (m_scanRunning) {
        return;
    }
    const QString bin = resolveBinaryPath();
    if (bin.isEmpty()) {
        m_kernelVersion.clear();
        m_deviceCount = 0;
        m_attentionCount = 0;
        m_devices.clear();
        emit dataChanged();
        return;
    }

    m_scanRunning = true;
    auto *proc = new QProcess(this);
    QStringList args = {QStringLiteral("scan"), QStringLiteral("--json")};
    if (m_showAllDevices) {
        args.append(QStringLiteral("--all"));
    }

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        m_scanRunning = false;
        const QByteArray rawOut = proc->readAllStandardOutput();
        proc->deleteLater();

        if (status != QProcess::NormalExit || exitCode != 0) {
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(rawOut);
        if (!doc.isObject()) {
            return;
        }
        const QJsonObject root = doc.object();
        m_kernelVersion = root.value(QStringLiteral("kernel")).toString();
        m_deviceCount = root.value(QStringLiteral("device_count")).toInt();
        m_attentionCount = root.value(QStringLiteral("attention_count")).toInt();

        QVariantList list;
        const QJsonArray devs = root.value(QStringLiteral("devices")).toArray();
        list.reserve(devs.size());
        for (const QJsonValue &val : devs) {
            const QJsonObject obj = val.toObject();
            QVariantMap item;
            const QString rawStatus = obj.value(QStringLiteral("status")).toString();
            const QString rawCat = obj.value(QStringLiteral("category")).toString();
            const QString activeDrv = obj.value(QStringLiteral("active_driver")).toString();

            item.insert(QStringLiteral("bus"), obj.value(QStringLiteral("bus")).toString());
            item.insert(QStringLiteral("slot"), obj.value(QStringLiteral("slot")).toString());
            item.insert(QStringLiteral("vidPid"),
                        obj.value(QStringLiteral("vendor_id")).toString() + QStringLiteral(":") +
                        obj.value(QStringLiteral("device_id")).toString());
            item.insert(QStringLiteral("chipsetName"), obj.value(QStringLiteral("chipset_name")).toString());
            item.insert(QStringLiteral("familyName"), obj.value(QStringLiteral("family_name")).toString());
            item.insert(QStringLiteral("ruleId"), obj.value(QStringLiteral("rule_id")).toString());
            item.insert(QStringLiteral("category"), rawCat);
            item.insert(QStringLiteral("categoryLabel"), categoryLabel(rawCat));
            item.insert(QStringLiteral("status"), rawStatus);
            item.insert(QStringLiteral("statusLabel"), statusLabel(rawStatus));
            item.insert(QStringLiteral("isRealtek"), obj.value(QStringLiteral("is_realtek")).toBool());
            item.insert(QStringLiteral("activeDriver"), activeDrv.isEmpty() ? QStringLiteral("None") : activeDrv);
            item.insert(QStringLiteral("netInterface"), obj.value(QStringLiteral("net_interface")).toString());
            item.insert(QStringLiteral("repoPackagesText"),
                        joinJsonStringArray(obj.value(QStringLiteral("repo_packages")).toArray()));
            item.insert(QStringLiteral("missingRepoText"),
                        joinJsonStringArray(obj.value(QStringLiteral("missing_repo_packages")).toArray()));
            item.insert(QStringLiteral("firmwarePresent"), obj.value(QStringLiteral("firmware_present")).toBool(true));
            item.insert(QStringLiteral("aurDkmsPackage"), obj.value(QStringLiteral("aur_dkms_package")).toString());
            item.insert(QStringLiteral("aurDkmsInstalled"), obj.value(QStringLiteral("aur_dkms_installed")).toBool());
            item.insert(QStringLiteral("aurAutoQueue"), obj.value(QStringLiteral("aur_auto_queue")).toBool());
            item.insert(QStringLiteral("hasQuirk"), obj.value(QStringLiteral("has_quirk")).toBool());
            item.insert(QStringLiteral("quirkId"), obj.value(QStringLiteral("quirk_id")).toString());
            item.insert(QStringLiteral("quirkFile"), obj.value(QStringLiteral("quirk_file")).toString());
            item.insert(QStringLiteral("quirkSummary"), obj.value(QStringLiteral("quirk_summary")).toString());
            item.insert(QStringLiteral("quirkApplied"), obj.value(QStringLiteral("quirk_applied")).toBool());
            item.insert(QStringLiteral("systemdEnableText"),
                        joinJsonStringArray(obj.value(QStringLiteral("systemd_enable_units")).toArray()));
            item.insert(QStringLiteral("systemdDisableText"),
                        joinJsonStringArray(obj.value(QStringLiteral("systemd_disable_units")).toArray()));
            item.insert(QStringLiteral("notes"), obj.value(QStringLiteral("notes")).toString());
            list.append(item);
        }
        m_devices = list;
        emit dataChanged();
    });

    proc->start(bin, args);
}

void DriversManager::applyRecommended(bool withAur) {
    QStringList args = {QStringLiteral("apply"), QStringLiteral("--reload"), QStringLiteral("--json")};
    if (withAur) {
        args.append(QStringLiteral("--with-aur"));
    }
    runPrivilegedCommand(args, QStringLiteral("Applying recommended driver packages & stability quirks"));
}

QVariantMap DriversManager::buildRecommendedPlan(bool withAur) const {
    QStringList repoPkgs;
    QStringList aurPkgs;
    QStringList quirks;
    QStringList units;

    for (const QVariant &v : m_devices) {
        const QVariantMap item = v.toMap();
        const QString status = item.value(QStringLiteral("status")).toString();
        if (status == QStringLiteral("healthy") || status == QStringLiteral("dkms_active")) {
            continue;
        }
        const QString missingRepo = item.value(QStringLiteral("missingRepoText")).toString();
        if (!missingRepo.isEmpty()) {
            for (const QString &pkg : missingRepo.split(QStringLiteral(", "), Qt::SkipEmptyParts)) {
                if (!repoPkgs.contains(pkg)) repoPkgs.append(pkg);
            }
        }
        if (withAur) {
            const QString aurPkg = item.value(QStringLiteral("aurDkmsPackage")).toString();
            const bool aurInstalled = item.value(QStringLiteral("aurDkmsInstalled")).toBool();
            if (!aurPkg.isEmpty() && !aurInstalled && !aurPkgs.contains(aurPkg)) {
                aurPkgs.append(aurPkg);
            }
        }
        if (item.value(QStringLiteral("hasQuirk")).toBool() && !item.value(QStringLiteral("quirkApplied")).toBool()) {
            const QString qFile = item.value(QStringLiteral("quirkFile")).toString();
            if (!qFile.isEmpty() && !quirks.contains(qFile)) quirks.append(qFile);
        }
        const QString enUnits = item.value(QStringLiteral("systemdEnableText")).toString();
        if (!enUnits.isEmpty()) {
            for (const QString &u : enUnits.split(QStringLiteral(", "), Qt::SkipEmptyParts)) {
                if (!units.contains(u)) units.append(u);
            }
        }
    }

    QVariantMap plan;
    plan.insert(QStringLiteral("repoPackages"), repoPkgs);
    plan.insert(QStringLiteral("aurPackages"), aurPkgs);
    plan.insert(QStringLiteral("quirks"), quirks);
    plan.insert(QStringLiteral("units"), units);
    plan.insert(QStringLiteral("hasActions"),
                !repoPkgs.isEmpty() || !aurPkgs.isEmpty() || !quirks.isEmpty() || !units.isEmpty());
    return plan;
}

void DriversManager::switchDriver(const QString &selector, const QString &mode) {
    const QStringList args = {
        QStringLiteral("switch"),
        selector,
        mode,
        QStringLiteral("--json"),
    };
    runPrivilegedCommand(args, QStringLiteral("Switching driver for %1 to %2").arg(selector, mode));
}

void DriversManager::toggleQuirk(const QString &quirkId, bool enable) {
    const QStringList args = {
        QStringLiteral("quirk"),
        enable ? QStringLiteral("enable") : QStringLiteral("disable"),
        quirkId,
        QStringLiteral("--reload"),
        QStringLiteral("--json"),
    };
    runPrivilegedCommand(args, QStringLiteral("%1 quirk %2").arg(enable ? QStringLiteral("Enabling") : QStringLiteral("Disabling"), quirkId));
}

void DriversManager::runPrivilegedCommand(const QStringList &driverArgs, const QString &label) {
    if (m_busy) {
        return;
    }
    const QString bin = resolveBinaryPath();
    if (bin.isEmpty()) {
        emit operationFinished(false, QStringLiteral("titan-drivers binary not found"));
        return;
    }

    setBusy(true);
    launchElevatedProcess(bin, driverArgs, label, false);
}

void DriversManager::launchElevatedProcess(
    const QString &bin, const QStringList &driverArgs,
    const QString &label, bool useSudoFallback) {
    auto *proc = new QProcess(this);

    QString program;
    QStringList args;
    if (geteuid() == 0) {
        program = bin;
        args = driverArgs;
    } else if (useSudoFallback) {
        program = QStringLiteral("sudo");
        args.append(QStringLiteral("-n"));
        args.append(bin);
        args.append(driverArgs);
    } else {
        program = QStringLiteral("pkexec");
        args.append(bin);
        args.append(driverArgs);
    }

    connect(proc, &QProcess::errorOccurred, this,
            [this, proc, bin, driverArgs, label, useSudoFallback](QProcess::ProcessError err) {
        if (err != QProcess::FailedToStart) {
            return;
        }
        proc->deleteLater();
        if (!useSudoFallback && geteuid() != 0) {
            launchElevatedProcess(bin, driverArgs, label, true);
            return;
        }
        setBusy(false);
        const QString msg = QStringLiteral("Could not launch privilege helper for ") + label;
        m_lastActionLog = msg;
        emit lastActionLogChanged();
        emit operationFinished(false, msg);
    });

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc, bin, driverArgs, label, useSudoFallback](int exitCode, QProcess::ExitStatus status) {
        const QByteArray stdOut = proc->readAllStandardOutput();
        const QByteArray stdErr = proc->readAllStandardError();
        proc->deleteLater();

        const QJsonDocument doc = QJsonDocument::fromJson(stdOut);
        const QString errText = QString::fromUtf8(stdErr);
        const bool missingAgent =
            !useSudoFallback && geteuid() != 0 && !doc.isObject() &&
            (exitCode == 126 || exitCode == 127 ||
             errText.contains(QStringLiteral("authentication agent"), Qt::CaseInsensitive) ||
             errText.contains(QStringLiteral("/dev/tty")) ||
             errText.contains(QStringLiteral("not authorized"), Qt::CaseInsensitive));
        if (missingAgent) {
            // Live ISO and NOPASSWD sessions can still elevate via `sudo -n`
            // if Polkit's agent isn't attached yet.
            launchElevatedProcess(bin, driverArgs, label, true);
            return;
        }

        setBusy(false);

        bool ok = (status == QProcess::NormalExit && exitCode == 0);
        QString summary = ok ? QStringLiteral("Completed: ") + label
                             : QStringLiteral("Action failed: ") + label;
        QStringList logLines;

        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            ok = obj.value(QStringLiteral("ok")).toBool(ok);
            if (obj.value(QStringLiteral("reboot_recommended")).toBool()) {
                if (!m_rebootRecommended) {
                    m_rebootRecommended = true;
                    emit rebootRecommendedChanged();
                }
            }
            for (const QJsonValue &v : obj.value(QStringLiteral("actions")).toArray()) {
                logLines.append(QStringLiteral("[OK] ") + v.toString());
            }
            for (const QJsonValue &v : obj.value(QStringLiteral("warnings")).toArray()) {
                logLines.append(QStringLiteral("[WARN] ") + v.toString());
            }
            for (const QJsonValue &v : obj.value(QStringLiteral("errors")).toArray()) {
                logLines.append(QStringLiteral("[ERROR] ") + v.toString());
            }
            const QJsonArray errors = obj.value(QStringLiteral("errors")).toArray();
            if (!errors.isEmpty()) {
                summary = errors.first().toString();
            }
        } else {
            const QString combined = QString::fromUtf8(stdOut + stdErr).trimmed();
            if (!combined.isEmpty()) {
                logLines.append(combined);
            }
            if (!ok) {
                if (useSudoFallback && errText.contains(QStringLiteral("password is required"), Qt::CaseInsensitive)) {
                    summary = QStringLiteral("Authentication required: Polkit agent unavailable (run with sudo)");
                } else if (!combined.isEmpty()) {
                    summary = combined.section(QLatin1Char('\n'), 0, 0);
                }
            }
        }

        m_lastActionLog = logLines.join(QLatin1Char('\n'));
        emit lastActionLogChanged();
        emit operationFinished(ok, summary);
        refresh();
    });

    proc->start(program, args);
}

