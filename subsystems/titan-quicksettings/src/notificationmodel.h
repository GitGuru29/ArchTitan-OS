#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include <QVariantMap>

struct NotificationItem {
    uint id;
    QString summary;
    QString body;
    QString iconType;
    QDateTime timestamp;
    QVariantList actions;
    bool resident;
    qsizetype payloadBytes;

    QVariantMap toMap() const;
};

struct NotificationGroup {
    QString appName;
    QList<NotificationItem> items;
    bool expanded{false};
};

class NotificationModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int totalCount READ totalCount NOTIFY totalCountChanged)
    Q_PROPERTY(int groupCount READ rowCount NOTIFY totalCountChanged)

public:
    enum NotificationRoles {
        IdRole = Qt::UserRole + 1,
        AppNameRole,
        SummaryRole,
        BodyRole,
        DateStrRole,
        IconTypeRole,
        CountRole,
        ExpandedRole,
        ItemsRole,
        ActionsRole
    };
    Q_ENUM(NotificationRoles)

    enum CloseReason : uint { Expired = 1, Dismissed = 2, Closed = 3, Evicted = 4 };
    static constexpr int MaxItems = 100;
    static constexpr qsizetype MaxPayloadBytes = 256 * 1024;

    explicit NotificationModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int totalCount() const { return m_recency.size(); }
    qsizetype payloadBytes() const { return m_payloadBytes; }
    const NotificationItem *find(uint id) const;
    void addNotification(uint id, const QString &appName, const QString &summary,
                         const QString &body, const QString &icon,
                         const QStringList &actions = {}, bool resident = false);
    bool removeNotification(uint id, CloseReason reason);

public slots:
    void clearAll();
    void dismissGroup(int index);
    void dismissItem(int groupIndex, int itemIndex);
    void toggleExpanded(int index);

signals:
    void totalCountChanged();
    void notificationClosed(uint id, uint reason);

private:
    struct Position { int group; int item; };
    Position locate(uint id) const;
    void removeAt(Position pos);
    void notifyGroup(int row);

    QList<NotificationGroup> m_groups;
    // Update recency independently of visual position so active progress
    // notifications stay put and survive eviction across application groups.
    QList<uint> m_recency;
    qsizetype m_payloadBytes{0};
};
