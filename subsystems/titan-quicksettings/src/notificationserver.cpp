#include "notificationserver.h"
#include <QDBusConnection>
#include <QDBusError>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

NotificationServer::NotificationServer(QObject *parent)
    : QObject(parent)
    , m_model(new NotificationModel(this))
{
    connect(m_model, &NotificationModel::totalCountChanged, this, [this]() {
        emit totalCountChanged();
        publishState();
    });
    m_expiry.setSingleShot(true);
    m_expiry.setTimerType(Qt::PreciseTimer);
    connect(&m_expiry, &QTimer::timeout, this, &NotificationServer::expireDue);
    connect(m_model, &NotificationModel::notificationClosed, this, [this](uint id, uint reason) {
        if (m_deadlines.remove(id)) scheduleExpiry();
        emit NotificationClosed(id, reason);
    });

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.registerService("org.freedesktop.Notifications")) {
        bus.registerObject("/org/freedesktop/Notifications", this,
                           QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals);
        qInfo() << "[titan-qs] Registered org.freedesktop.Notifications D-Bus service.";
    } else {
        qDebug() << "[titan-qs] Could not acquire org.freedesktop.Notifications (another daemon may be running).";
    }
    publishState();
}

void NotificationServer::clearAll()
{
    m_model->clearAll();
}

void NotificationServer::dismissAt(int index)
{
    m_model->dismissGroup(index);
}

void NotificationServer::dismiss(uint id)
{
    m_model->removeNotification(id, NotificationModel::Dismissed);
}

void NotificationServer::toggleExpanded(int index)
{
    m_model->toggleExpanded(index);
}

void NotificationServer::invokeAction(uint id, const QString &key)
{
    const auto *item = m_model->find(id);
    if (!item) return;
    for (const auto &action : item->actions) {
        if (action.toMap().value("key").toString() != key) continue;
        const bool resident = item->resident;
        emit ActionInvoked(id, key);
        if (!resident) dismiss(id);
        return;
    }
}

void NotificationServer::setDndActive(bool dnd)
{
    if (m_dndActive != dnd) {
        m_dndActive = dnd;
        emit dndActiveChanged();
        publishState();
    }
}

void NotificationServer::toggleDnd()
{
    setDndActive(!m_dndActive);
}

void NotificationServer::addNotification(const QString &appName, const QString &summary,
                                         const QString &body, const QString &icon)
{
    Notify(appName, 0, icon, summary, body, {}, {}, -1);
}

uint NotificationServer::Notify(const QString &app_name, uint replaces_id, const QString &app_icon,
                                const QString &summary, const QString &body, const QStringList &actions,
                                const QVariantMap &hints, int timeout)
{
    const bool replacement = replaces_id && m_model->find(replaces_id);
    uint id = replaces_id;
    if (!id) {
        do { id = ++m_nextId; } while (!id || m_model->find(id));
    }

    m_model->addNotification(id, app_name, summary, body, app_icon, actions, hints.value("resident").toBool());

    // The default inbox lifetime is until dismissal. Explicit deadlines and
    // transient messages expire even if the drawer is closed or DND is on.
    if (timeout < 0 && hints.value("transient").toBool()) timeout = 5000;
    if (timeout > 0) {
        m_deadlines.insert(id, QDeadlineTimer(timeout, Qt::PreciseTimer));
        scheduleExpiry();
    } else if (m_deadlines.remove(id)) {
        scheduleExpiry();
    }

    if (!m_dndActive) {
        const auto *item = m_model->find(id);
        if (item) emit popupRequested(id, QStringView(app_name).trimmed().left(128).toString(),
                                      item->summary, item->body, replacement);
    }
    return id;
}

void NotificationServer::scheduleExpiry()
{
    if (m_deadlines.isEmpty()) {
        m_expiry.stop();
        return;
    }
    const auto next = std::min_element(m_deadlines.cbegin(), m_deadlines.cend());
    m_expiry.start(static_cast<int>(next->remainingTime()));
}

void NotificationServer::expireDue()
{
    // A replacement updates a single deadline. No per-update timers accumulate.
    const auto ids = m_deadlines.keys();
    for (uint id : ids) {
        auto it = m_deadlines.constFind(id);
        if (it != m_deadlines.cend() && it->hasExpired()) {
            m_deadlines.remove(id);
            m_model->removeNotification(id, NotificationModel::Expired);
        }
    }
    scheduleExpiry();
}

void NotificationServer::CloseNotification(uint id)
{
    if (!m_model->removeNotification(id, NotificationModel::Closed) && calledFromDBus())
        sendErrorReply(QDBusError::InvalidArgs, QString());
}

QStringList NotificationServer::GetCapabilities()
{
    return {"actions", "body"};
}

void NotificationServer::GetServerInformation(QString &name, QString &vendor, QString &version, QString &spec_version)
{
    name = "ArchTitan One UI Notification Center";
    vendor = "ArchTitan";
    version = "1.0.0";
    spec_version = "1.2";
}

QString NotificationServer::stateFilePath() const
{
    const QString overridePath = qEnvironmentVariable("TITAN_NOTIF_STATE_PATH");
    if (!overridePath.isEmpty()) {
        return overridePath;
    }
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    return runtimeDir + QStringLiteral("/titan-notifications.json");
}

void NotificationServer::publishState() const
{
    const QString path = stateFilePath();
    if (path.isEmpty()) {
        return;
    }

    const int count = m_model->totalCount();
    const bool hasNotif = count > 0;
    const QString alt = m_dndActive
        ? (hasNotif ? QStringLiteral("dnd-notification") : QStringLiteral("dnd-none"))
        : (hasNotif ? QStringLiteral("notification") : QStringLiteral("none"));

    QString summary;
    if (m_dndActive && hasNotif) {
        summary = QStringLiteral("Do Not Disturb on · %1 unread").arg(count);
    } else if (m_dndActive) {
        summary = QStringLiteral("Do Not Disturb on");
    } else if (hasNotif) {
        summary = QStringLiteral("%1 notification%2").arg(count).arg(count == 1 ? QString() : QStringLiteral("s"));
    } else {
        summary = QStringLiteral("No notifications");
    }

    const QString tooltip = QStringLiteral("%1\nLeft-click: Quick Settings & Inbox (Super+N)\nRight-click: Toggle Do Not Disturb")
                                .arg(summary);

    QJsonObject obj;
    obj.insert(QStringLiteral("text"), QString());
    obj.insert(QStringLiteral("alt"), alt);
    obj.insert(QStringLiteral("class"), alt);
    obj.insert(QStringLiteral("count"), count);
    obj.insert(QStringLiteral("dnd"), m_dndActive);
    obj.insert(QStringLiteral("tooltip"), tooltip);

    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile out(path);
    if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        out.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        out.write("\n");
        out.commit();
    }

    if (!qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && !qEnvironmentVariableIsSet("TITAN_NOTIF_STATE_PATH")) {
        QProcess::startDetached(QStringLiteral("pkill"), {QStringLiteral("-RTMIN+9"), QStringLiteral("waybar")});
    }
}
