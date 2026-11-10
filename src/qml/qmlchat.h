/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/model/chatkind.h"
#include "src/model/status.h"
#include "src/qml/peerrole.h"
#include "src/qml/voicestate.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include <QtQml/qqmlregistration.h>
#include <memory>

class QAbstractItemModelReplica;
class QAbstractListModel;
class QRemoteObjectNode;
class ToxServiceReplica;

/**
 * @brief Chat model exposed to QML.
 */
class QmlChat : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(ChatKind::Kind kind READ getKind CONSTANT)
    Q_PROPERTY(QString name READ getName NOTIFY changed)
    /** Friend chat fields: friend name, local alias and status. */
    Q_PROPERTY(QString userName READ getUserName NOTIFY changed)
    Q_PROPERTY(QString alias READ getAlias NOTIFY changed)
    Q_PROPERTY(QString statusMessage READ getStatusMessage NOTIFY changed)
    Q_PROPERTY(bool online READ isOnline NOTIFY changed)
    /** A UserStatus::Status. */
    Q_PROPERTY(int status READ getStatus NOTIFY changed)
    /** An image source. */
    Q_PROPERTY(QString avatar READ getAvatar NOTIFY changed)
    /** For friend chats, accept conference and group invites automatically. */
    Q_PROPERTY(bool autoAcceptInvites READ getAutoAcceptInvites NOTIFY changed)
    /** For friend chats, save incoming files without prompting. */
    Q_PROPERTY(bool autoAcceptFiles READ getAutoAcceptFiles NOTIFY changed)
    /** Friends only: whether they're writing to the user. */
    Q_PROPERTY(bool typing READ isTyping NOTIFY changed)
    /** User note for a friend chat. */
    Q_PROPERTY(QString note READ getNote NOTIFY changed)
    /**
     * Sorted peer list for conferences and groups including the local user. Entries contain
     * {name, publicKey, self} and in groups {role} (PeerRole::Role). Group public keys are
     * group-specific.
     */
    Q_PROPERTY(QVariantList peers READ getPeers NOTIFY changed)
    /** Conferences only: whether they have calls. */
    Q_PROPERTY(bool audio READ hasAudio NOTIFY changed)
    /** Group topic and local nickname (empty uses the profile name). */
    Q_PROPERTY(QString topic READ getTopic NOTIFY changed)
    Q_PROPERTY(QString nickname READ getNickname NOTIFY changed)
    /** Group settings chosen by the founder. */
    Q_PROPERTY(bool passwordSet READ isPasswordSet NOTIFY changed)
    Q_PROPERTY(bool isPrivate READ isPrivate NOTIFY changed)
    Q_PROPERTY(int peerLimit READ getPeerLimit NOTIFY changed)
    Q_PROPERTY(bool topicLocked READ isTopicLocked NOTIFY changed)
    Q_PROPERTY(VoiceState::State voiceState READ getVoiceState NOTIFY changed)
    /**
     * Local group role and permissions. Observers cannot send messages, but other roles can always
     * write to privateTo.
     */
    Q_PROPERTY(PeerRole::Role selfRole READ getSelfRole NOTIFY changed)
    Q_PROPERTY(bool canSetTopic READ canSetTopic NOTIFY changed)
    Q_PROPERTY(bool canWrite READ canWrite NOTIFY changed)
    /** Target peer public key for private sendMessage() calls in a group. */
    Q_PROPERTY(QString privateTo READ getPrivateTo WRITE setPrivateTo NOTIFY changed)
    Q_PROPERTY(QString privateToName READ getPrivateToName NOTIFY changed)
    /** Messages in chronological order (0 = oldest, matches find() / found() row indices). */
    Q_PROPERTY(QAbstractItemModel* messages READ getMessages CONSTANT)
    /** Same messages newest-first (row i maps to messages row count - 1 - i) for BottomToTop views. */
    Q_PROPERTY(QAbstractItemModel* recentMessages READ getRecentMessages CONSTANT)

public:
    /** @param chats Service chat list providing the chat name and metadata. */
    QmlChat(ChatKind::Kind kind, QString id, ToxServiceReplica& service, QRemoteObjectNode& node,
            QAbstractItemModel& chats, QObject* parent = nullptr);
    ~QmlChat() override;

    ChatKind::Kind getKind() const;
    QString getName() const;
    QString getUserName() const;
    QString getAlias() const;
    QString getStatusMessage() const;
    bool isOnline() const;
    int getStatus() const;
    QString getAvatar() const;
    bool getAutoAcceptInvites() const;
    bool getAutoAcceptFiles() const;
    bool isTyping() const;
    QString getNote() const;
    QVariantList getPeers() const;
    bool hasAudio() const;
    QString getTopic() const;
    QString getNickname() const;
    bool isPasswordSet() const;
    bool isPrivate() const;
    int getPeerLimit() const;
    bool isTopicLocked() const;
    VoiceState::State getVoiceState() const;
    PeerRole::Role getSelfRole() const;
    bool canSetTopic() const;
    bool canWrite() const;
    QString getPrivateTo() const;
    void setPrivateTo(const QString& publicKey);
    QString getPrivateToName() const;
    QAbstractItemModel* getMessages();
    QAbstractItemModel* getRecentMessages();

    /** Returns false if privateTo has left, so the text can be kept. */
    Q_INVOKABLE bool sendMessage(const QString& text);
    /** Looks for @p phrase from @p fromRow (index in messages, oldest-first); found() reports it. */
    Q_INVOKABLE void find(const QString& phrase, int fromRow, bool backward);
    /** Set friend alias (empty to clear). */
    Q_INVOKABLE void setAlias(const QString& alias);
    Q_INVOKABLE void setAutoAcceptInvites(bool accept);
    Q_INVOKABLE void setAutoAcceptFiles(bool accept);
    Q_INVOKABLE void setNote(const QString& note);
    /** Delete friend chat history and clear the chat. */
    Q_INVOKABLE void removeHistory();
    /** Update the friend message draft and typing indicator. */
    Q_INVOKABLE void setDraft(const QString& text);
    /** Set conference title. */
    Q_INVOKABLE void setTitle(const QString& title);
    /** For group chats. */
    Q_INVOKABLE void setTopic(const QString& topic);
    Q_INVOKABLE void setNickname(const QString& nickname);
    /** Founder-only group settings. An empty password removes the password. */
    Q_INVOKABLE void setPassword(const QString& password);
    Q_INVOKABLE void setPrivate(bool isPrivate);
    Q_INVOKABLE void setPeerLimit(int peerLimit);
    Q_INVOKABLE void setTopicLocked(bool locked);
    Q_INVOKABLE void setVoiceState(VoiceState::State voiceState);
    /** Check whether the local user can change @p role or kick that peer. */
    Q_INVOKABLE bool canModerate(PeerRole::Role role) const;
    /** Whether the user may give a peer in role @p current role @p role. */
    Q_INVOKABLE bool canGiveRole(PeerRole::Role current, PeerRole::Role role) const;
    Q_INVOKABLE void setPeerRole(const QString& publicKey, PeerRole::Role role);
    Q_INVOKABLE void kick(const QString& publicKey);
    /** Into a conference or group: the friend must be online. */
    Q_INVOKABLE void invite(const QString& publicKey);
    /** Accept a friend file by message fileNum into the received files directory. */
    Q_INVOKABLE void acceptFile(int fileNum);
    Q_INVOKABLE void cancelFile(int fileNum, bool sending);
    /** Pause or resume the local side of a friend file transfer. */
    Q_INVOKABLE void pauseFile(int fileNum);
    /** Send a file to a friend or copy the Android picker file. */
    Q_INVOKABLE void sendFile(const QUrl& file);

signals:
    void changed();
    /** Row index in messages (oldest-first) matched by find(), or -1. */
    void found(int row);
    void error(const QString& title, const QString& text);

private:
    void update();

    const ChatKind::Kind kind;
    const QString id;
    ToxServiceReplica& service;
    QAbstractItemModel& chats;
    std::unique_ptr<QAbstractItemModelReplica> messages;
    std::unique_ptr<QAbstractListModel> recentMessages;
    // Cached chat metadata from the chat list.
    struct State
    {
        QString name;
        QString userName;
        QString alias;
        QString statusMessage;
        bool online{false};
        int status{static_cast<int>(Status::Status::Offline)};
        QString avatar;
        bool autoAcceptInvites{false};
        bool autoAcceptFiles{false};
        bool typing{false};
        QString note;
        QVariantList peers;
        bool audio{false};
        QString topic;
        QString nickname;
        bool passwordSet{false};
        bool isPrivate{false};
        int peerLimit{0};
        bool topicLocked{false};
        VoiceState::State voiceState{VoiceState::State::All};

        bool operator==(const State& other) const = default;
    };
    State state;
    QString privateTo;
    // Kept to still show it when they leave.
    QString privateToName;
};
