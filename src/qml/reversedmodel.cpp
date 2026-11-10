/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "reversedmodel.h"

ReversedModel::ReversedModel(QAbstractItemModel& source_, QObject* parent)
    : QAbstractListModel(parent)
    , source{source_}
{
    connect(&source, &QAbstractItemModel::modelAboutToBeReset, this, &ReversedModel::beginResetModel);
    connect(&source, &QAbstractItemModel::modelReset, this, &ReversedModel::endResetModel);
    connect(&source, &QAbstractItemModel::rowsAboutToBeInserted, this,
            [this](const QModelIndex& parentIdx, int first, int last) {
                if (parentIdx.isValid()) {
                    return;
                }
                const int revFirst = source.rowCount() - first;
                const int revLast = revFirst + (last - first);
                beginInsertRows(QModelIndex(), revFirst, revLast);
            });
    connect(&source, &QAbstractItemModel::rowsInserted, this,
            [this](const QModelIndex& parentIdx, int, int) {
                if (!parentIdx.isValid()) {
                    endInsertRows();
                }
            });
    connect(&source, &QAbstractItemModel::rowsAboutToBeRemoved, this,
            [this](const QModelIndex& parentIdx, int first, int last) {
                if (parentIdx.isValid()) {
                    return;
                }
                const int count = source.rowCount();
                beginRemoveRows(QModelIndex(), count - 1 - last, count - 1 - first);
            });
    connect(&source, &QAbstractItemModel::rowsRemoved, this,
            [this](const QModelIndex& parentIdx, int, int) {
                if (!parentIdx.isValid()) {
                    endRemoveRows();
                }
            });
    connect(&source, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex& topLeft, const QModelIndex& bottomRight, const QList<int>& roles) {
                const int count = source.rowCount();
                if (count <= 0 || !topLeft.isValid() || !bottomRight.isValid()) {
                    return;
                }
                const int revTop = count - 1 - bottomRight.row();
                const int revBottom = count - 1 - topLeft.row();
                if (revTop >= 0 && revBottom < count && revTop <= revBottom) {
                    emit dataChanged(index(revTop), index(revBottom), roles);
                }
            });
}

ReversedModel::~ReversedModel() = default;

int ReversedModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : source.rowCount();
}

QVariant ReversedModel::data(const QModelIndex& idx, int role) const
{
    const int count = source.rowCount();
    if (!idx.isValid() || idx.row() < 0 || idx.row() >= count) {
        return {};
    }
    return source.data(source.index(count - 1 - idx.row(), 0), role);
}

QHash<int, QByteArray> ReversedModel::roleNames() const
{
    return source.roleNames();
}
