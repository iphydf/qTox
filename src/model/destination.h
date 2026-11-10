/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/model/chatkind.h"

#include <QString>
#include <QStringList>

#include <optional>
#include <utility>

class Chat;
class ConferenceList;
class FriendList;
class GroupList;

/**
 * @brief Target identifiers for UI views: chats, friend requests or invites.
 *
 * Notifications attach a destination identifier so tapping opens the matching view.
 */
namespace Destination {
inline const QString friendRequests = QStringLiteral("friendRequests");
inline const QString invites = QStringLiteral("invites");

/**
 * Build a chat destination from @p kind and @p id (friend public key or persistent chat
 * ID).
 */
inline QString chat(ChatKind::Kind kind, const QString& id)
{
    return QStringLiteral("chat/%1/%2").arg(static_cast<int>(kind)).arg(id);
}

QString chat(const Chat& chat);

/** The chat a chat() name names, if there is one. */
Chat* findChat(const QString& name, FriendList& friendList, ConferenceList& conferenceList,
               GroupList& groupList);

/** Parse a chat() destination into a kind and ID. */
inline std::optional<std::pair<ChatKind::Kind, QString>> parseChat(const QString& name)
{
    const QStringList parts = name.split(u'/');
    bool isNumber = false;
    const int kind = parts.size() == 3 && parts[0] == u"chat" ? parts[1].toInt(&isNumber) : 0;
    const std::optional<ChatKind::Kind> chatKind = isNumber ? ChatKind::fromInt(kind) : std::nullopt;
    if (!chatKind || parts[2].isEmpty()) {
        return std::nullopt;
    }
    return std::pair{*chatKind, parts[2]};
}
} // namespace Destination
