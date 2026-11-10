/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/core/toxpk.h"

#include <QObject>
#include <QString>

class Core;
class Settings;

/**
 * @brief Pending friend requests awaiting a response. Persist requests in settings across
 * restarts.
 */
class FriendRequestManager : public QObject
{
    Q_OBJECT

public:
    /** Cap stored pending friend requests so a spam flood cannot grow unboundedly. */
    static constexpr int maxPending = 200;

    explicit FriendRequestManager(Settings& settings, QObject* parent = nullptr);

    void connectToCore(Core& core);

    void accept(const ToxPk& friendPk);
    void reject(const ToxPk& friendPk);
    void rejectAll();

signals:
    /** New friend request received. Duplicate senders only update the stored message. */
    void received(const ToxPk& friendPk, const QString& message);
    /**
     * Friend request removed after being answered or sending a mutual request.
     */
    void removed(const ToxPk& friendPk);
    /** All pending friend requests were cleared at once. */
    void cleared();

private:
    void onRequestReceived(const ToxPk& friendPk, const QString& message);
    bool remove(const ToxPk& friendPk);

    Settings& settings;
    Core* core = nullptr;
};
