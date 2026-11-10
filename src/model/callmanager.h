/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "audio/iaudiosink.h"
#include "src/core/conferenceid.h"
#include "src/core/toxpk.h"
#include "src/model/status.h"
#include "src/model/systemmessage.h"

#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QObject>

#include <memory>

class ChatManager;
class Conference;
class Core;
class Friend;
class FriendList;
class IAudioControl;
class Settings;

/**
 * @brief Friend call state, audio routing and chat call events. UI layers display call state
 * and forward user actions.
 */
class CallManager : public QObject
{
    Q_OBJECT

public:
    enum class State
    {
        None,
        /** Incoming call waiting for the user to answer. */
        Incoming,
        /** Outgoing call waiting for the friend to answer. */
        Outgoing,
        Active,
    };

    CallManager(FriendList& friendList, ChatManager& chatManager, Settings& settings,
                IAudioControl& audio, QObject* parent = nullptr);
    ~CallManager() override;

    /**
     * Call before ChatManager::connectToCore() so offline friends end active calls before
     * status updates notify chat listeners.
     */
    void connectToCore(Core& core);

    /** Decline incoming calls automatically while another call is active. */
    void setOneCallAtATime(bool one);
    /** Without this, the friends set to be answered automatically ring like the others. */
    void setAnswersAutomatically(bool automatically);

    State state(const ToxPk& friendPk) const;
    /** Return true if the incoming, outgoing or active call includes video. */
    bool hasVideo(const ToxPk& friendPk) const;
    /** Return the elapsed duration of the active call in seconds. */
    quint32 seconds(const ToxPk& friendPk) const;

    bool start(const ToxPk& friendPk, bool video);
    bool answer(const ToxPk& friendPk, bool video);
    /** Hang up, decline or cancel the call. */
    void end(const ToxPk& friendPk);

    /** An audio conference has a single shared call for all members. */
    bool joinConference(const Conference& conference);
    void leaveConference(const Conference& conference);
    bool inConferenceCall(const Conference& conference) const;

signals:
    void stateChanged(const ToxPk& friendPk, CallManager::State state);
    void conferenceCallChanged(const ConferenceId& conferenceId, bool inCall);

private:
    struct Call
    {
        State state;
        bool video;
        QElapsedTimer talking;
    };

    void onInvite(uint32_t friendId, bool video);
    void onStart(uint32_t friendId, bool video);
    void onEnd(uint32_t friendId, bool error);
    void onFriendStatusChanged(uint32_t friendId, Status::Status status);

    bool takesNoCall() const;
    void setActive(const ToxPk& friendPk, bool video);
    void addSystemMessage(const Friend& f, SystemMessageType type, const SystemMessage::Args& args);
    void play(IAudioSink::Sound newSound, bool loop);

    FriendList& friendList;
    ChatManager& chatManager;
    Settings& settings;
    IAudioControl& audio;
    Core* core = nullptr;
    QMap<ToxPk, Call> calls;
    std::unique_ptr<IAudioSink> sound;
    bool oneCallAtATime = false;
    bool answersAutomatically = true;
    QList<ConferenceId> conferenceCalls;
};
