#include "notificationmodel.h"

namespace {
QString bounded(QStringView value, qsizetype limit)
{
    // Copy only the retained prefix, even if the caller reserved a huge buffer.
    value = value.left(limit);
    if (!value.isEmpty() && value.back().isHighSurrogate()) value.chop(1);
    return value.toString();
}

QString relativeTime(const QDateTime &dt)
{
    const qint64 secs = dt.secsTo(QDateTime::currentDateTime());
    if (secs < 60) return QStringLiteral("Just now");
    if (secs < 3600) return QString("%1m ago").arg(secs / 60);
    if (secs < 86400) return QString("%1h ago").arg(secs / 3600);
    return dt.toString("MMM d");
}
}

QVariantMap NotificationItem::toMap() const
{
    return {{"id", id}, {"summary", summary}, {"body", body},
            {"dateStr", relativeTime(timestamp)}, {"actions", actions}};
}

NotificationModel::NotificationModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NotificationModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_groups.size();
}

QVariant NotificationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_groups.size()) return {};
    const auto &group = m_groups.at(index.row());
    const auto &top = group.items.first();
    switch (role) {
    case IdRole: return top.id;
    case AppNameRole: return group.appName;
    case SummaryRole: return top.summary;
    case BodyRole: return top.body;
    case DateStrRole: return relativeTime(top.timestamp);
    case IconTypeRole: return top.iconType;
    case CountRole: return group.items.size();
    case ExpandedRole: return group.expanded;
    case ActionsRole: return top.actions;
    case ItemsRole: {
        QVariantList list;
        list.reserve(group.items.size());
        for (const auto &item : group.items) list.append(item.toMap());
        return list;
    }
    default: return {};
    }
}

QHash<int, QByteArray> NotificationModel::roleNames() const
{
    return {{IdRole, "notifId"}, {AppNameRole, "appName"}, {SummaryRole, "summary"},
            {BodyRole, "body"}, {DateStrRole, "dateStr"}, {IconTypeRole, "iconType"},
            {CountRole, "itemCount"}, {ExpandedRole, "isExpanded"}, {ItemsRole, "subItems"},
            {ActionsRole, "actions"}};
}

NotificationModel::Position NotificationModel::locate(uint id) const
{
    for (int g = 0; g < m_groups.size(); ++g) {
        const auto &items = m_groups.at(g).items;
        for (int i = 0; i < items.size(); ++i) {
            if (items.at(i).id == id) return {g, i};
        }
    }
    return {-1, -1};
}

const NotificationItem *NotificationModel::find(uint id) const
{
    const auto pos = locate(id);
    return pos.group < 0 ? nullptr : &m_groups.at(pos.group).items.at(pos.item);
}

void NotificationModel::notifyGroup(int row)
{
    emit dataChanged(index(row), index(row),
                     {IdRole, SummaryRole, BodyRole, DateStrRole, IconTypeRole,
                      CountRole, ExpandedRole, ActionsRole, ItemsRole});
}

void NotificationModel::clearAll()
{
    if (m_groups.isEmpty()) return;
    beginResetModel();
    const auto ids = m_recency;
    m_groups.clear();
    m_recency.clear();
    m_payloadBytes = 0;
    endResetModel();
    emit totalCountChanged();
    for (uint id : ids) emit notificationClosed(id, Dismissed);
}

void NotificationModel::dismissGroup(int row)
{
    if (row < 0 || row >= m_groups.size()) return;
    beginRemoveRows({}, row, row);
    const auto group = m_groups.takeAt(row);
    for (const auto &item : group.items) {
        m_recency.removeOne(item.id);
        m_payloadBytes -= item.payloadBytes;
    }
    endRemoveRows();
    emit totalCountChanged();
    for (const auto &item : group.items) emit notificationClosed(item.id, Dismissed);
}

void NotificationModel::dismissItem(int groupIndex, int itemIndex)
{
    if (groupIndex < 0 || groupIndex >= m_groups.size()) return;
    const auto &items = m_groups.at(groupIndex).items;
    if (itemIndex < 0 || itemIndex >= items.size()) return;
    removeNotification(items.at(itemIndex).id, Dismissed);
}

void NotificationModel::removeAt(Position pos)
{
    auto &group = m_groups[pos.group];
    const auto &item = group.items.at(pos.item);
    const bool last = group.items.size() == 1;
    if (last) beginRemoveRows({}, pos.group, pos.group);
    m_recency.removeOne(item.id);
    m_payloadBytes -= item.payloadBytes;
    if (last) {
        m_groups.removeAt(pos.group);
        endRemoveRows();
    } else {
        group.items.removeAt(pos.item);
        if (group.items.size() == 1) group.expanded = false;
        notifyGroup(pos.group);
    }
}

bool NotificationModel::removeNotification(uint id, CloseReason reason)
{
    const auto pos = locate(id);
    if (pos.group < 0) return false;
    removeAt(pos);
    emit totalCountChanged();
    emit notificationClosed(id, reason);
    return true;
}

void NotificationModel::toggleExpanded(int row)
{
    if (row < 0 || row >= m_groups.size() || m_groups.at(row).items.size() < 2) return;
    m_groups[row].expanded = !m_groups[row].expanded;
    emit dataChanged(index(row), index(row), {ExpandedRole});
}

void NotificationModel::addNotification(uint id, const QString &appName, const QString &summary,
                                        const QString &body, const QString &icon,
                                        const QStringList &actions, bool resident)
{
    QString app = bounded(QStringView(appName).trimmed(), 128);
    if (app.isEmpty()) app = QStringLiteral("System");
    NotificationItem item{id, bounded(summary, 512), bounded(body, 4096),
                          bounded(QStringView(icon).trimmed(), 256),
                          QDateTime::currentDateTime(), {}, resident, 0};
    if (item.iconType.isEmpty()) item.iconType = QStringLiteral("message");

    qsizetype chars = app.size() + item.summary.size() + item.body.size() + item.iconType.size();
    // Never truncate an action identifier or invent a key for an incomplete pair.
    for (int i = 0; i + 1 < actions.size() && i < 16; i += 2) {
        const auto &key = actions.at(i);
        if (key.isEmpty() || key.size() > 128) continue;
        QString label = bounded(QStringView(actions.at(i + 1)).trimmed(), 80);
        if (label.isEmpty() && key == "default") label = QStringLiteral("Open");
        if (label.isEmpty()) continue;
        item.actions.append(QVariantMap{{"key", QStringView(key).toString()}, {"label", label}});
        chars += key.size() + label.size();
    }
    item.payloadBytes = chars * sizeof(QChar);

    // Make room before notifying observers. The per-field caps guarantee
    // that one item always fits, even with all eight actions.
    const auto *existing = find(id);
    const qsizetype addedBytes = item.payloadBytes - (existing ? existing->payloadBytes : 0);
    const int addedCount = existing ? 0 : 1;
    while (totalCount() + addedCount > MaxItems || m_payloadBytes + addedBytes > MaxPayloadBytes) {
        const uint victim = m_recency.first() == id ? m_recency.at(1) : m_recency.first();
        removeNotification(victim, Evicted);
    }

    const auto old = locate(id);
    const bool replace = old.group >= 0
        && m_groups.at(old.group).appName.compare(app, Qt::CaseInsensitive) == 0;
    if (replace) {
        auto &previous = m_groups[old.group].items[old.item];
        m_payloadBytes -= previous.payloadBytes;
        m_recency.removeOne(id);
        previous = item;
    } else if (old.group >= 0) {
        // A replacement can change application group without closing its ID.
        removeAt(old);
    }

    m_payloadBytes += item.payloadBytes;
    m_recency.append(id);
    if (replace) {
        if (old.item == 0) notifyGroup(old.group);
        else emit dataChanged(index(old.group), index(old.group), {ItemsRole});
    } else {
        int row = 0;
        while (row < m_groups.size() && m_groups.at(row).appName.compare(app, Qt::CaseInsensitive) != 0)
            ++row;
        if (row == m_groups.size()) {
            beginInsertRows({}, 0, 0);
            m_groups.prepend(NotificationGroup{app, {item}});
            endInsertRows();
        } else {
            if (row > 0) {
                beginMoveRows({}, row, row, {}, 0);
                m_groups.move(row, 0);
                endMoveRows();
            }
            m_groups[0].items.prepend(item);
            notifyGroup(0);
        }
        emit totalCountChanged();
    }
}
