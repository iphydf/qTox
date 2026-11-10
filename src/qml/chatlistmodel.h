/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/core/toxpk.h"
#include "src/model/chatkind.h"

#include <QAbstractListModel>
#include <QList>

class Chat;
class Conference;
class Friend;
class Group;
class IChatLog;

/**
 * @brief QML list model for friend, conference and group chats.
 */
class ChatListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        // A ChatKind::Kind.
        KindRole = Qt::UserRole + 1,
        // Friend public key or persistent conference/group ID.
        IdRole,
        // User alias if set, otherwise the default chat name.
        NameRole,
        // Friend chats only.
        UserNameRole,
        AliasRole,
        StatusMessageRole,
        OnlineRole,
        // A Status::Status.
        StatusRole,
        LastMessageRole,
        // Last message sender name. Empty for self and system messages.
        LastSenderRole,
        LastIsSelfRole,
        // Invalid if the chat is empty.
        LastTimeRole,
        // Count of unread messages since the chat was last viewed.
        UnreadRole,
        // Friend chats only: saved PNG avatar bytes and avatar change hash.
        AvatarRole,
        AvatarHashRole,
        // Friend chats only: auto-join conference/group invites and auto-accept incoming files.
        AutoAcceptInvitesRole,
        AutoAcceptFilesRole,
        // Friends only: whether they're writing to the user.
        TypingRole,
        // Friend chats only: user note for this friend.
        NoteRole,
        // Conference and group peers sorted by name (including self) as {name, publicKey, self}.
        // Groups also include {role} (PeerRole::Role) and use group-specific public keys.
        PeersRole,
        // Conferences only: whether they have calls.
        AudioRole,
        // Group chats only: group topic and local nickname (empty to use profile name).
        TopicRole,
        NicknameRole,
        // Group chats only: founder settings. Voice state uses VoiceState::State.
        PasswordSetRole,
        PrivateRole,
        PeerLimitRole,
        TopicLockedRole,
        VoiceStateRole,
    };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /** Set the local user public key before adding chats. */
    void setSelf(const ToxPk& selfPk);
    void addFriend(const Friend* f, const IChatLog& chatLog);
    void addConference(const Conference* conference, const IChatLog& chatLog);
    void addGroup(const Group* group, const IChatLog& chatLog);
    /** Empty for none. */
    void setAvatar(const QString& publicKey, const QByteArray& avatar);
    void setAutoAcceptInvites(const QString& publicKey, bool accept);
    void setAutoAcceptFiles(const QString& publicKey, bool accept);
    void setTyping(const QString& publicKey, bool typing);
    void setNote(const QString& publicKey, const QString& note);
    void removeChat(ChatKind::Kind kind, const QString& id);
    void addUnread(ChatKind::Kind kind, const QString& id);
    void markRead(ChatKind::Kind kind, const QString& id);
    void clear();

    /** Return a hash of @p avatar or empty if null. */
    static QString avatarHash(const QByteArray& avatar);

private:
    struct ChatRow
    {
        ChatKind::Kind kind;
        const Chat* chat;
        const IChatLog* chatLog;
        int unread;
        QByteArray avatar;
        bool autoAcceptInvites;
        bool autoAcceptFiles;
        bool typing;
        QString note;
    };

    void addChat(ChatKind::Kind kind, const Chat* chat, const IChatLog& chatLog);
    template <typename T>
    void setFriendField(const QString& publicKey, T ChatRow::* field, const T& value,
                        const QList<int>& roles);
    int findRow(ChatKind::Kind kind, const QString& id) const;
    int findRow(const Chat* chat) const;
    void chatChanged(const Chat* chat, const QList<int>& roles);

    ToxPk selfPk;
    QList<ChatRow> chats;
};
