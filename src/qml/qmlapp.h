/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/model/chatkind.h"

#include <QAbstractItemModel>
#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include <QtQml/qqmlregistration.h>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

class QImage;
class QAbstractItemModelReplica;
class QJSEngine;
class QPermission;
class QQmlEngine;
class QRemoteObjectNode;
class QSortFilterProxyModel;
class QmlChat;
class ToxServiceReplica;

Q_MOC_INCLUDE("src/qml/qmlchat.h")

/**
 * @brief QML interface to qTox profiles, friends and chats from the Tox service.
 */
class QmlApp : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(QStringList profiles READ getProfiles NOTIFY profilesChanged)
    Q_PROPERTY(bool loggedIn READ isLoggedIn NOTIFY loggedInChanged)
    /** Currently logged-in profile name or empty. */
    Q_PROPERTY(QString profileName READ getProfileName NOTIFY profileChanged)
    Q_PROPERTY(bool hasPassword READ hasPassword NOTIFY profileChanged)
    Q_PROPERTY(bool online READ isOnline NOTIFY onlineChanged)
    Q_PROPERTY(QString selfName READ getSelfName WRITE setSelfName NOTIFY selfNameChanged)
    Q_PROPERTY(QString selfId READ getSelfId NOTIFY selfIdChanged)
    Q_PROPERTY(QString selfStatusMessage READ getSelfStatusMessage WRITE setSelfStatusMessage NOTIFY
                   selfStatusMessageChanged)
    /** A UserStatus::Status: Online, Away or Busy. */
    Q_PROPERTY(int selfStatus READ getSelfStatus WRITE setSelfStatus NOTIFY selfStatusChanged)
    /** Current user avatar image source or empty when logged out. */
    Q_PROPERTY(QString selfAvatar READ getSelfAvatar NOTIFY selfAvatarChanged)
    Q_PROPERTY(bool hasOwnAvatar READ hasOwnAvatar NOTIFY selfAvatarChanged)
    /** Friends, conferences and groups, most recent first. */
    Q_PROPERTY(QAbstractItemModel* chats READ getChats CONSTANT)
    /** Chats with names matching chatFilter. */
    Q_PROPERTY(QAbstractItemModel* foundChats READ getFoundChats CONSTANT)
    Q_PROPERTY(QString chatFilter READ getChatFilter WRITE setChatFilter NOTIFY chatFilterChanged)
    Q_PROPERTY(QAbstractItemModel* friendRequests READ getFriendRequests CONSTANT)
    /** Active call ChatKind::Kind and chat ID. Empty when no call is active. */
    Q_PROPERTY(int callKind READ getCallKind NOTIFY callChanged)
    Q_PROPERTY(QString callChat READ getCallChat NOTIFY callChanged)
    /** A CallState::State. */
    Q_PROPERTY(int callState READ getCallState NOTIFY callChanged)
    /** When the call became active. */
    Q_PROPERTY(QDateTime callStarted READ getCallStarted NOTIFY callChanged)
    Q_PROPERTY(bool callMicMuted READ isCallMicMuted NOTIFY callChanged)
    Q_PROPERTY(bool callSpeakerMuted READ isCallSpeakerMuted NOTIFY callChanged)
    /** True if call audio routes to the loudspeaker instead of earpiece or headset. */
    Q_PROPERTY(bool callLoudspeaker READ isCallLoudspeaker NOTIFY callChanged)
    /**
     * True if loudspeaker selection is available (Android only). Other platforms use system
     * settings.
     */
    Q_PROPERTY(bool hasLoudspeakerChoice READ hasLoudspeakerChoice CONSTANT)
    /** Remote friend call video image source or empty when disabled. */
    Q_PROPERTY(QString callVideo READ getCallVideo NOTIFY callVideoChanged)
    /** Local camera video image source or empty. */
    Q_PROPERTY(QString selfVideo READ getSelfVideo NOTIFY callVideoChanged)
    Q_PROPERTY(bool callOffersVideo READ callOffersVideo NOTIFY callChanged)
    Q_PROPERTY(bool callSendsVideo READ callSendsVideo NOTIFY callChanged)
    Q_PROPERTY(bool canSwitchCamera READ canSwitchCamera NOTIFY callChanged)
    Q_PROPERTY(int friendRequestCount READ getFriendRequestCount NOTIFY friendRequestCountChanged)
    Q_PROPERTY(QAbstractItemModel* invites READ getInvites CONSTANT)
    Q_PROPERTY(int inviteCount READ getInviteCount NOTIFY inviteCountChanged)
    /** The choices for language: {code, name}, the system's first with an empty code. */
    Q_PROPERTY(QVariantList languages READ getLanguages NOTIFY translationChanged)
    Q_PROPERTY(QString language READ getLanguage WRITE setLanguage NOTIFY languageChanged)
    /** Profile privacy, notification and file settings. */
    Q_PROPERTY(bool typingNotification READ getTypingNotification WRITE setTypingNotification NOTIFY settingsChanged)
    Q_PROPERTY(bool statusChangeMessages READ getStatusChangeMessages WRITE setStatusChangeMessages
                   NOTIFY settingsChanged)
    Q_PROPERTY(bool keepHistory READ getKeepHistory WRITE setKeepHistory NOTIFY settingsChanged)
    Q_PROPERTY(bool notify READ getNotify WRITE setNotify NOTIFY settingsChanged)
    Q_PROPERTY(bool conferenceAlwaysNotify READ getConferenceAlwaysNotify WRITE
                   setConferenceAlwaysNotify NOTIFY settingsChanged)
    Q_PROPERTY(bool autoSaveFiles READ getAutoSaveFiles WRITE setAutoSaveFiles NOTIFY settingsChanged)
    Q_PROPERTY(qint64 maxAutoAcceptSize READ getMaxAutoAcceptSize WRITE setMaxAutoAcceptSize NOTIFY settingsChanged)
    Q_PROPERTY(bool notifySound READ getNotifySound WRITE setNotifySound NOTIFY settingsChanged)
    Q_PROPERTY(bool busySound READ getBusySound WRITE setBusySound NOTIFY settingsChanged)
    /**
     * Build info {version, commit, toxcore, qt, compiler, serviceCompiler} and
     * runtime info {qtRuntime, system, device}.
     */
    Q_PROPERTY(QVariantMap versions READ getVersions NOTIFY versionsChanged)
    Q_PROPERTY(bool udpEnabled READ isUdpEnabled WRITE setUdpEnabled NOTIFY networkChanged)
    Q_PROPERTY(bool ipv6Enabled READ isIpv6Enabled WRITE setIpv6Enabled NOTIFY networkChanged)
    Q_PROPERTY(bool lanDiscoveryEnabled READ isLanDiscoveryEnabled WRITE setLanDiscoveryEnabled
                   NOTIFY networkChanged)
    /** An ICoreSettings::ProxyType. */
    Q_PROPERTY(int proxyType READ getProxyType WRITE setProxyType NOTIFY networkChanged)
    Q_PROPERTY(QString proxyAddress READ getProxyAddress WRITE setProxyAddress NOTIFY networkChanged)
    Q_PROPERTY(int proxyPort READ getProxyPort WRITE setProxyPort NOTIFY networkChanged)
    /** True while any registered AppMenu or AppDialog popup is open. */
    Q_PROPERTY(bool hasOpenPopup READ hasOpenPopup NOTIFY openPopupsChanged)

public:
    explicit QmlApp(QRemoteObjectNode& node, QObject* parent = nullptr);
    ~QmlApp() override;

    /** Whether the service is there: the other properties are only meaningful when it is. */
    bool isConnected() const;
    QStringList getProfiles() const;
    bool isLoggedIn() const;
    QString getProfileName() const;
    bool hasPassword() const;
    bool isOnline() const;
    QString getSelfName() const;
    void setSelfName(const QString& name);
    QString getSelfId() const;
    QString getSelfStatusMessage() const;
    void setSelfStatusMessage(const QString& message);
    int getSelfStatus() const;
    void setSelfStatus(int status);
    QString getSelfAvatar() const;
    bool hasOwnAvatar() const;
    QAbstractItemModel* getChats();
    QAbstractItemModel* getFoundChats();
    QString getChatFilter() const;
    void setChatFilter(const QString& filter);
    QAbstractItemModel* getFriendRequests();
    int getCallKind() const;
    QString getCallChat() const;
    int getCallState() const;
    QDateTime getCallStarted() const;
    bool isCallMicMuted() const;
    bool isCallSpeakerMuted() const;
    bool isCallLoudspeaker() const;
    static bool hasLoudspeakerChoice();
    QString getCallVideo() const;
    /** Current frame for callVideo. */
    QImage callVideoFrame() const;
    QString getSelfVideo() const;
    QImage selfVideoFrame() const;
    bool callOffersVideo() const;
    bool callSendsVideo() const;
    bool canSwitchCamera() const;
    int getFriendRequestCount() const;
    QAbstractItemModel* getInvites();
    int getInviteCount() const;
    QVariantList getLanguages() const;
    QString getLanguage() const;
    void setLanguage(const QString& language);
    bool getTypingNotification() const;
    void setTypingNotification(bool value);
    bool getStatusChangeMessages() const;
    void setStatusChangeMessages(bool value);
    bool getKeepHistory() const;
    void setKeepHistory(bool value);
    bool getNotify() const;
    void setNotify(bool value);
    bool getConferenceAlwaysNotify() const;
    void setConferenceAlwaysNotify(bool value);
    bool getAutoSaveFiles() const;
    void setAutoSaveFiles(bool value);
    qint64 getMaxAutoAcceptSize() const;
    void setMaxAutoAcceptSize(qint64 value);
    bool getNotifySound() const;
    void setNotifySound(bool value);
    bool getBusySound() const;
    void setBusySound(bool value);
    QVariantMap getVersions() const;
    bool isUdpEnabled() const;
    void setUdpEnabled(bool enabled);
    bool isIpv6Enabled() const;
    void setIpv6Enabled(bool enabled);
    bool isLanDiscoveryEnabled() const;
    void setLanDiscoveryEnabled(bool enabled);
    int getProxyType() const;
    void setProxyType(int type);
    QString getProxyAddress() const;
    void setProxyAddress(const QString& address);
    int getProxyPort() const;
    void setProxyPort(int port);

    Q_INVOKABLE bool isEncrypted(const QString& profileName) const;
    /**
     * @brief Create a profile and set loggedIn or emit error(). With @p autoLogin, the service
     * logs in automatically on startup if unencrypted.
     */
    Q_INVOKABLE void createProfile(const QString& name, const QString& password, bool autoLogin);
    /** Like createProfile(). */
    Q_INVOKABLE void loadProfile(const QString& name, const QString& password, bool autoLogin);
    Q_INVOKABLE void logout();
    /** Empty password removes encryption. */
    Q_INVOKABLE void setPassword(const QString& password);
    Q_INVOKABLE void renameProfile(const QString& name);
    /** Logs out and deletes the profile logged in. */
    Q_INVOKABLE void deleteProfile();
    /** Save the current profile to @p file. Emits notice() on success or error() on failure. */
    Q_INVOKABLE void exportProfile(const QUrl& file);
    /** Return the profile name from @p file or empty after emitting error(). */
    Q_INVOKABLE QString importedProfileName(const QUrl& file);
    /**
     * Import Tox save @p file as a profile and replace any existing profile with the same
     * name.
     */
    Q_INVOKABLE void importProfile(const QUrl& file);
    /** Friend requests to the old Tox ID no longer arrive. */
    Q_INVOKABLE void newNospam();
    /**
     * Set the NoSpam to 8 hexadecimal digits (whitespace ignored).
     * @return True when @p hex is valid and the update was requested.
     */
    Q_INVOKABLE bool setNospam(const QString& hex);
    Q_INVOKABLE void eraseHistory();
    /** The chat with a friend (by public key) or in a conference or group (by ID), owned by this object. */
    Q_INVOKABLE QmlChat* chat(ChatKind::Kind kind, const QString& id);
    /** @return Error message on failure or empty string if sent. */
    Q_INVOKABLE QString addFriend(const QString& toxId, const QString& message);
    Q_INVOKABLE void acceptFriendRequest(const QString& publicKey);
    Q_INVOKABLE void rejectFriendRequest(const QString& publicKey);
    Q_INVOKABLE void rejectAllFriendRequests();
    Q_INVOKABLE void removeFriend(const QString& publicKey, bool removeHistory);
    /** Accept an invite with an optional group password. */
    Q_INVOKABLE void acceptInvite(const QString& id, const QString& password = {});
    Q_INVOKABLE void rejectInvite(const QString& id);
    Q_INVOKABLE void rejectAllInvites();
    /**
     * @brief Create a conference and invite @p publicKey if non-empty. Emits
     * chatAdded() with the ID or error() on failure.
     */
    Q_INVOKABLE void createConference(const QString& title, const QString& publicKey);
    Q_INVOKABLE void leaveConference(const QString& id);
    /** Like createConference(), a public group. */
    Q_INVOKABLE void createGroup(const QString& name, const QString& publicKey);
    /**
     * @brief Join a public group by ID with an optional password. @return Error
     * message on failure or empty if chatAdded() will signal success.
     */
    Q_INVOKABLE QString joinGroup(const QString& id, const QString& password);
    Q_INVOKABLE void leaveGroup(const QString& id);
    /**
     * @brief Start a call with a friend. Requests microphone permission and camera permission
     * when @p video is true.
     */
    Q_INVOKABLE void startCall(const QString& publicKey, bool video = false);
    /** Like startCall(). */
    Q_INVOKABLE void answerCall(bool video = false);
    Q_INVOKABLE void switchCamera();
    /** Join a conference audio call like startCall(). */
    Q_INVOKABLE void joinConferenceCall(const QString& id);
    Q_INVOKABLE void endCall();
    Q_INVOKABLE void toggleCallMic();
    Q_INVOKABLE void toggleCallSpeaker();
    Q_INVOKABLE void toggleCallLoudspeaker();
    /** The chat page shows this chat, which then needs no notifications while qTox is in front. */
    Q_INVOKABLE void showingChat(ChatKind::Kind kind, const QString& id);
    Q_INVOKABLE void hidingChat(ChatKind::Kind kind, const QString& id);
    /** Open the page for a remotemodels.h model name after login. */
    void open(const QString& modelName);
    /** Prompt for a target chat for a shared file or text. */
    void receiveShare(const QUrl& file, const QString& text);
    /**
     * @brief Consume the pending open() request. @return {page: "chat", kind, chatId}, {page:
     * "requests"}, {page: "share", file, text} or empty.
     */
    Q_INVOKABLE QVariantMap takeOpenRequest();
    Q_INVOKABLE void copyToClipboard(const QString& text);
    /** @see TextFormatter::quote */
    Q_INVOKABLE QString quote(const QString& text) const;
    /** Whether share() can share text with other apps. */
    Q_INVOKABLE bool canShare() const;
    /** Lets the user choose an app to send @p text to. */
    Q_INVOKABLE void share(const QString& text);
    /** Open a transferred file in the default handler or emit error() on failure. */
    Q_INVOKABLE void openFile(const QString& path);
    /** Copy a transferred file to @p target and emit notice() on success. */
    Q_INVOKABLE void saveFile(const QString& path, const QUrl& target);
    /** Share a transferred file like share(). */
    Q_INVOKABLE void shareFile(const QString& path);
    /** Set the user avatar from @p file or emit error() on failure. */
    Q_INVOKABLE void setAvatar(const QUrl& file);
    Q_INVOKABLE void removeAvatar();
    /**
     * @brief The avatar that an AvatarProvider ID names: self/HASH, or KIND/ID/HASH for a chat.
     *
     * The hash makes a new avatar a new image source. Without an avatar, the hash is empty and
     * the picture is the one the Widgets UI shows.
     *
     * @return The function that decodes the picture. Any thread can call it.
     */
    std::function<QImage()> avatar(const QString& providerId) const;
    /** AvatarProvider::source(), for the chat list's rows. */
    Q_INVOKABLE QString avatarSource(ChatKind::Kind kind, const QString& id, const QString& hash) const;
    /**
     * @brief Move the Android UI to the background instead of quitting. Standard Android apps do
     * this on Back, because Qt quit calls System.exit() and aborts the Android renderer.
     */
    Q_INVOKABLE void moveToBack();
    /**
     * @brief Accept KeyRelease(Qt::Key_Back) on @p window so Qt's Android platform plugin never
     * runs its fallback moveTaskToBack(true) right after a popup closes on KeyPress(Qt::Key_Back).
     */
    Q_INVOKABLE void installBackKeyFilter(QObject* window);
    /** Track open popups (AppMenu / AppDialog) so Back and Escape close the topmost popup first. */
    Q_INVOKABLE void registerPopup(QObject* popup);
    Q_INVOKABLE void unregisterPopup(QObject* popup);
    Q_INVOKABLE bool closeTopPopup();
    bool hasOpenPopup() const;

    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void connectedChanged();
    void profilesChanged();
    void loggedInChanged();
    void profileChanged();
    void onlineChanged();
    void selfNameChanged();
    void selfIdChanged();
    void selfStatusMessageChanged();
    void selfStatusChanged();
    void selfAvatarChanged();
    void callChanged();
    void callVideoChanged();
    void versionsChanged();
    void chatFilterChanged();
    void friendRequestCountChanged();
    void inviteCountChanged();
    void languageChanged();
    void networkChanged();
    void settingsChanged();
    /** The service changed the language: retranslate. */
    void translationChanged();
    void error(const QString& title, const QString& text);
    /** Something done that the user doesn't see otherwise. */
    void notice(const QString& text);
    /** Emitted when a newly created or joined conference or group can open. */
    void chatAdded(ChatKind::Kind kind, const QString& id);
    void openRequested();
    void openPopupsChanged();

private:
    void updateActiveChat();
    /**
     * @brief Request microphone permission and camera permission if @p video is true. Invokes @p
     * then with the granted video flag.
     */
    void askForCall(bool video, std::function<void(bool video)> then);
    void askFor(const QPermission& permission, std::function<void(bool granted)> then);

    QRemoteObjectNode& node;
    std::unique_ptr<ToxServiceReplica> service;
    std::unique_ptr<QAbstractItemModelReplica> chatList;
    std::unique_ptr<QSortFilterProxyModel> recentChats;
    std::unique_ptr<QSortFilterProxyModel> foundChats;
    QString chatFilter;
    // Latest remote video frame and frame counter. Incrementing the counter invalidates
    // the QML image source.
    QImage videoFrame;
    quint64 videoFrames{0};
    QImage selfFrame;
    quint64 selfFrames{0};
    std::unique_ptr<QAbstractItemModelReplica> friendRequests;
    std::unique_ptr<QAbstractItemModelReplica> invites;
    // Keyed by remotemodels.h chat name.
    QHash<QString, QmlChat*> chats;
    std::optional<std::pair<ChatKind::Kind, QString>> shownChat;
    QString openRequest;
    // External share payload for takeOpenRequest().
    QUrl sharedFile;
    QString sharedText;
    // Open AppMenu / AppDialog stack (most recently opened last).
    QList<QPointer<QObject>> openPopups;
};

/**
 * @brief Makes the one QmlApp the QML singleton QTox.
 */
struct QmlAppForeign
{
    Q_GADGET
    QML_FOREIGN(QmlApp)
    QML_SINGLETON
    QML_NAMED_ELEMENT(QTox)

public:
    /** Set before QML first uses QTox. */
    inline static QmlApp* instance = nullptr;

    static QmlApp* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);
};
