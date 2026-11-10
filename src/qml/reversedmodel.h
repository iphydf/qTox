/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QAbstractListModel>

/**
 * @brief Expose a flat list model newest-first without triggering fetches on untouched rows.
 *
 * Row @c i maps to source row @c count - 1 - i, keeping an append-only FetchRootSize source
 * oldest-first while letting a BottomToTop ListView start at index 0 (newest).
 */
class ReversedModel final : public QAbstractListModel
{
public:
    explicit ReversedModel(QAbstractItemModel& source, QObject* parent = nullptr);
    ~ReversedModel() override;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    QAbstractItemModel& source;
};
