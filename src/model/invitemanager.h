/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/core/toxpk.h"
#include "src/model/conferenceinvite.h"
#include "src/model/groupinvite.h"

#include <QList>
#include <QObject>

#include <variant>

class Core;
class FriendList;
class Settings;

/**
 * @brief Manage conference and group invites. Auto-accept configured invites and queue pending
 * invites for the UI to present and resolve.
 */
class InviteManager : public QObject
{
    Q_OBJECT

public:
    static constexpr int maxPending = 100;

    using Invite = std::variant<ConferenceInvite, GroupInvite>;

    InviteManager(FriendList& friendList, Settings& settings, QObject* parent = nullptr);

    void connectToCore(Core& core);

    /** Join the invited chat. @param password Optional group password. */
    void accept(const Invite& invite, const QString& password = {});
    void reject(const Invite& invite);
    void rejectAll();

signals:
    /** Signal any incoming invite from a friend (auto-accepted or pending). */
    void received(const ToxPk& friendPk);
    /** Signal a pending invite awaiting user confirmation. */
    void added(const InviteManager::Invite& invite, const ToxPk& friendPk);
    /** Signal that all pending invites were discarded at once. */
    void cleared();

private:
    void onConferenceInvite(const ConferenceInvite& invite);
    void onGroupInvite(const GroupInvite& invite);
    void add(const Invite& invite, const ToxPk& friendPk);

    FriendList& friendList;
    Settings& settings;
    Core* core = nullptr;
    QList<Invite> waiting;
};
