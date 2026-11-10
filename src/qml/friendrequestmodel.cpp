/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "friendrequestmodel.h"

#include "src/persistence/settings.h"

FriendRequestModel::FriendRequestModel(Settings& settings_, QObject* parent)
    : QAbstractListModel(parent)
    , settings{settings_}
{
}

int FriendRequestModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(entries.size());
}

QVariant FriendRequestModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= entries.size()) {
        return {};
    }

    const Entry& entry = entries.at(index.row());
    switch (role) {
    case PublicKeyRole:
        return entry.publicKey;
    case MessageRole:
        return entry.message;
    default:
        return {};
    }
}

QHash<int, QByteArray> FriendRequestModel::roleNames() const
{
    return {
        {PublicKeyRole, "publicKey"},
        {MessageRole, "message"},
    };
}

void FriendRequestModel::reload()
{
    clear();
    const int count = settings.getFriendRequestSize();
    if (count <= 0) {
        return;
    }
    beginInsertRows(QModelIndex(), 0, count - 1);
    entries.reserve(count);
    for (int row = 0; row < count; ++row) {
        const Settings::Request request = settings.getFriendRequest(row);
        entries.append({request.address, request.message});
    }
    endInsertRows();
}

void FriendRequestModel::add(const QString& publicKey, const QString& message)
{
    for (int row = 0; row < entries.size(); ++row) {
        if (entries[row].publicKey == publicKey) {
            entries[row].message = message;
            const QModelIndex idx = index(row);
            emit dataChanged(idx, idx, {MessageRole});
            return;
        }
    }
    const auto row = static_cast<int>(entries.size());
    beginInsertRows(QModelIndex(), row, row);
    entries.append({publicKey, message});
    endInsertRows();
}

void FriendRequestModel::remove(const QString& publicKey)
{
    for (int row = 0; row < entries.size(); ++row) {
        if (entries[row].publicKey == publicKey) {
            beginRemoveRows(QModelIndex(), row, row);
            entries.removeAt(row);
            endRemoveRows();
            return;
        }
    }
}

void FriendRequestModel::clear()
{
    if (entries.isEmpty()) {
        return;
    }
    // Use beginRemoveRows rather than beginResetModel: Qt 6.12's QAbstractItemModelReplica can
    // dereference null in onRowsRemoved() when rows are removed after a model reset.
    beginRemoveRows(QModelIndex(), 0, static_cast<int>(entries.size()) - 1);
    entries.clear();
    endRemoveRows();
}
