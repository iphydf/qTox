/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "rep_toxservice_source.h"

#include "audio/iaudiosink.h"
#include "src/conferencelist.h"
#include "src/core/core.h"
#include "src/core/toxfile.h"
#include "src/friendlist.h"
#include "src/grouplist.h"
#include "src/model/callmanager.h"
#include "src/model/chatkind.h"
#include "src/model/filemanager.h"
#include "src/model/friendrequestmanager.h"
#include "src/model/ichatlog.h"
#include "src/model/inotifier.h"
#include "src/model/invitemanager.h"
#include "src/model/notifications.h"
#include "src/model/session.h"
#include "src/model/status.h"
#include "src/model/systemmessage.h"
#include "src/qml/callstate.h"
#include "src/qml/chatlistmodel.h"
#include "src/qml/friendrequestmodel.h"
#include "src/qml/invitemodel.h"
#include "src/qml/qmldialogsmanager.h"

#include <QHash>
#include <QSet>

#include <chrono>
#include <functional>
#include <memory>

class CameraSource;
class Chat;
class ChatManager;
class ChatModel;
class ConferenceInvite;
class Group;
class GroupId;
class GroupInvite;
class IAudioControl;
class IMessageBoxManager;
class IMessageDispatcher;
class Profile;
class ProfileInfo;
class QRemoteObjectHostBase;
class Settings;
class ToxPk;
class VideoFrame;
class VideoSource;

/**
 * @brief Manage the active profile and Tox connection for the UI.
 *
 * On Android this service runs in a separate process. Tox remains connected while the UI is
 * closed.
 */
class ToxService : public ToxServiceSimpleSource
{
    Q_OBJECT

public:
    ToxService(Settings& settings, IMessageBoxManager& messageBoxManager, CameraSource& cameraSource,
               INotifier& notifier, QRemoteObjectHostBase& host, QObject* parent = nullptr);
    ~ToxService() override;

    void createProfile(const QString& name, const QString& password, bool autoLogin) override;
    void loadProfile(const QString& name, const QString& password, bool autoLogin) override;
    void logout() override;
    void setPassword(const QString& password) override;
    void renameProfile(const QString& name) override;
    void deleteProfile() override;
    QByteArray exportProfile() override;
    void importProfile(const QString& name, const QByteArray& save) override;
    void changeName(const QString& name) override;
    void changeStatusMessage(const QString& message) override;
    void changeStatus(int status) override;
    void newNospam() override;
    void setNospam(quint32 nospam) override;
    void changeAvatar(const QByteArray& avatar) override;
    void removeAvatar() override;
    void addFriend(const QString& toxId, const QString& message) override;
    void acceptFriendRequest(const QString& publicKey) override;
    void rejectFriendRequest(const QString& publicKey) override;
    void rejectAllFriendRequests() override;
    void setFriendAlias(const QString& publicKey, const QString& alias) override;
    void removeFriend(const QString& publicKey, bool removeHistory) override;
    void removeHistory(const QString& publicKey) override;
    void setFriendNote(const QString& publicKey, const QString& note) override;
    void acceptInvite(const QString& id, const QString& password) override;
    void rejectInvite(const QString& id) override;
    void rejectAllInvites() override;
    void openChat(int kind, const QString& id) override;
    void sendMessage(int kind, const QString& id, const QString& text) override;
    int findMessage(int kind, const QString& id, const QString& phrase, int fromRow,
                    bool backward) override;
    void acceptFile(const QString& publicKey, int fileNum) override;
    void cancelFile(const QString& publicKey, int fileNum, bool sending) override;
    void pauseFile(const QString& publicKey, int fileNum) override;
    void sendFile(const QString& publicKey, const QString& path) override;
    QString createConference(const QString& title) override;
    void inviteToConference(const QString& id, const QString& publicKey) override;
    void setConferenceTitle(const QString& id, const QString& title) override;
    QString createGroup(const QString& name) override;
    QString joinGroup(const QString& id, const QString& password) override;
    void inviteToGroup(const QString& id, const QString& publicKey) override;
    void setGroupTopic(const QString& id, const QString& topic) override;
    void setGroupNickname(const QString& id, const QString& nickname) override;
    void setGroupPassword(const QString& id, const QString& password) override;
    void setGroupPrivate(const QString& id, bool isPrivate) override;
    void setGroupPeerLimit(const QString& id, int peerLimit) override;
    void setGroupTopicLocked(const QString& id, bool locked) override;
    void setGroupVoiceState(const QString& id, int voiceState) override;
    void setGroupPeerRole(const QString& id, const QString& publicKey, int role) override;
    void kickGroupPeer(const QString& id, const QString& publicKey) override;
    void sendGroupPrivateMessage(const QString& id, const QString& publicKey,
                                 const QString& text) override;
    void startCall(const QString& publicKey, bool video) override;
    void answerCall(bool video) override;
    void joinConferenceCall(const QString& id) override;
    void endCall() override;
    void toggleCallMic() override;
    void toggleCallSpeaker() override;
    void toggleCallLoudspeaker() override;
    void switchCamera() override;
    void leaveConference(const QString& id) override;
    void leaveGroup(const QString& id) override;
    void setAutoAcceptInvites(const QString& publicKey, bool accept) override;
    void setAutoAcceptFiles(const QString& publicKey, bool accept) override;
    void setTyping(const QString& publicKey, bool typing) override;
    void eraseHistory() override;
    void setActiveChat(int kind, const QString& id) override;


private:
    void connectSettings();
    void readSettings();
    /** Log in to the last profile if auto-login is enabled and no password is set. */
    void logInAutomatically();
    void closeProfile();
    void start(std::unique_ptr<Session> newSession, bool autoLogin);
    static QString describe(Session::LoginError loginError);

    // Active session accessors (nullptr when logged out).
    Profile* profile() const;
    ProfileInfo* profileInfo() const;
    ChatManager* chatManager() const;
    CallManager* calls() const;
    InviteManager* inviteManager() const;
    FileManager* files() const;
    Friend* findFriend(const ToxPk& friendPk) const;
    Conference* findConference(const ConferenceId& id) const;
    Group* findGroup(const GroupId& id) const;
    void onCoreChanged(Core& newCore);
    void updateSelfAvatar();
    void onInviteAdded(const InviteManager::Invite& invite, const ToxPk& friendPk);
    void onMessageReceived(Chat& chat);
    /** Apply a group change and emit an error if Tox rejects it. */
    void changeGroup(const QString& id, const std::function<bool(Group&)>& change);
    /**
     * @brief Remove a group and all references using @p removeModel. Also leave the group if
     * requested.
     */
    void removeChat(ChatKind::Kind kind, const QString& id, bool leave);
    Chat* findChat(ChatKind::Kind kind, const QString& id) const;
    void onFriendStatusChanged(const Friend& f, Status::Status status);
    void onCallStateChanged(const ToxPk& friendPk, CallManager::State state);
    /** Return the friend or conference in the active call. */
    Friend* callingFriend();
    Conference* callingConference();
    void setCall(const Friend* f, CallState::State state);
    void setCall(ChatKind::Kind kind, const QString& id, CallState::State state);
    void clearCall();
    /** Display remote video when the call includes video. */
    void watchCallVideo(const Friend& f);
    void stopCallVideo();
    void onCallVideoFrame(const std::shared_ptr<VideoFrame>& frame);
    /** Select the video call camera: @p device, the previous camera or the first available. */
    void chooseCamera(QString device = {});
    void setSendsVideo(bool sends);
    void onSelfVideoFrame(const std::shared_ptr<VideoFrame>& frame);
    /** Update Android with the active call recording state. */
    void updateRecording();
    /** Play a call sound like the Widgets UI: use @p loop until the call changes. */
    QString receivedFilesDir() const;
    /** Return the auto-accept directory for friend files or empty to prompt. */
    IChatLog* findChatLog(ChatKind::Kind kind, const QString& id) const;
    /** Return the first visible chat log index. */
    ChatLogIdx firstShown(ChatKind::Kind kind, const QString& id, const IChatLog& chatLog) const;
    IMessageDispatcher* findDispatcher(ChatKind::Kind kind, const QString& id) const;
    void closeChat(ChatKind::Kind kind, const QString& id);
    /**
     * Increment the unread count unless the target chat is currently active.
     */
    void countUnread(ChatKind::Kind kind, const QString& id);
    QString describeStatus() const;
    /** Update the ongoing notification with the current login and connection state. */
    void updateStatus();
    /** Schedule a deferred save of the profile Tox data after batched updates. */
    void saveSoon();
    void updateProfiles();
    void updateFriendRequests();

    Settings& settings;
    IMessageBoxManager& messageBoxManager;
    CameraSource& cameraSource;
    INotifier& notifier;
    QRemoteObjectHostBase& host;
    QmlDialogsManager dialogsManager;
    ChatListModel chatList;
    FriendRequestModel friendRequests;
    InviteModel invites;
    // Active login session, null when logged out.
    std::unique_ptr<Session> session;
    // Declared after session so destructors destroy notifications first.
    std::unique_ptr<Notifications> notifications;
    // Active call sound if playing. Remote call video source and last UI frame timestamp.
    std::shared_ptr<VideoSource> callVideoSource;
    std::chrono::steady_clock::time_point callVideoShown;
    std::chrono::steady_clock::time_point selfVideoShown;
    // Active remotemodels.h chat name or empty.
    QString activeChat;
    bool savePending{false};
    // Text displayed in the ongoing notification.
    QString shownStatus;
    Core::Connection connection{Core::Connection::None};
    // Keyed by remotemodels.h chat name.
    QHash<QString, ChatModel*> chats;
    // Start index for cleared chats, keyed by remotemodels.h chat name.
    QHash<QString, ChatLogIdx> clearedFrom;
    // Pending incoming file transfers keyed by fileKey(). Last UI progress
    // update time keyed by fileKey().
    Core* core{nullptr};
};
