/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>

class Settings;

/**
 * @brief Pending friend requests persisted in Settings.
 */
class FriendRequestModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        PublicKeyRole = Qt::UserRole + 1,
        MessageRole,
    };

    explicit FriendRequestModel(Settings& settings, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /** Reload all pending friend requests from Settings (e.g. on login). */
    void reload();
    void add(const QString& publicKey, const QString& message);
    void remove(const QString& publicKey);
    void clear();

private:
    struct Entry
    {
        QString publicKey;
        QString message;
    };

    Settings& settings;
    QList<Entry> entries;
};
