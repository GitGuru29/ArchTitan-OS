#pragma once

#include <QDBusContext>
#include <QDeadlineTimer>
#include <QTimer>
#include "notificationmodel.h"

class NotificationServer : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(NotificationModel* model READ model CONSTANT)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY totalCountChanged)
    Q_PROPERTY(bool dndActive READ dndActive WRITE setDndActive NOTIFY dndActiveChanged)

public:
    explicit NotificationServer(QObject *parent = nullptr);

    NotificationModel* model() const { return m_model; }
    int totalCount() const { return m_model->totalCount(); }
    bool dndActive() const { return m_dndActive; }
    void setDndActive(bool dnd);

public slots:
    void clearAll();
    void dismissAt(int index);
    void dismiss(uint id);
    void toggleDnd();
    void toggleExpanded(int index);
    void invokeAction(uint id, const QString &key);
    void addNotification(const QString &appName, const QString &summary, const QString &body, const QString &icon = "");

    // Only the desktop protocol is exported. User gestures are local to QML.
    Q_SCRIPTABLE uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon,
                             const QString &summary, const QString &body, const QStringList &actions,
                             const QVariantMap &hints, int timeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    Q_SCRIPTABLE QStringList GetCapabilities();
    Q_SCRIPTABLE void GetServerInformation(QString &name, QString &vendor, QString &version, QString &spec_version);

signals:
    void totalCountChanged();
    void dndActiveChanged();
    void popupRequested(uint id, const QString &appName, const QString &summary, const QString &body,
                        bool replacement);
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &action_key);

private:
    void scheduleExpiry();
    void expireDue();
    void publishState() const;
    QString stateFilePath() const;

    NotificationModel *m_model;
    QHash<uint, QDeadlineTimer> m_deadlines;
    QTimer m_expiry;
    bool m_dndActive{false};
    uint m_nextId{100};
};
