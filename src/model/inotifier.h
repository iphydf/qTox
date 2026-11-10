/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

class QString;
struct NotificationData;

/**
 * @brief Display and cancel system notifications.
 */
class INotifier
{
public:
    /** Receive user actions from system notifications. */
    class IListener
    {
    public:
        IListener() = default;
        virtual ~IListener();
        IListener(const IListener&) = default;
        IListener& operator=(const IListener&) = default;
        IListener(IListener&&) = default;
        IListener& operator=(IListener&&) = default;

        /** Handle a reply entered directly in a notification. */
        virtual void replied(const QString& tag, const QString& text) = 0;
        /** The user declined the call that a notification is about. */
        virtual void declined(const QString& tag) = 0;
        /** The user opened a notification. */
        virtual void opened() = 0;
    };

    INotifier() = default;
    virtual ~INotifier();
    INotifier(const INotifier&) = default;
    INotifier& operator=(const INotifier&) = default;
    INotifier(INotifier&&) = default;
    INotifier& operator=(INotifier&&) = default;

    /** Extra actions available on a notification. Values must match the Java constants. */
    enum class Actions
    {
        None = 0,
        // Forward reply text to the listener.
        Reply = 1,
        // Call actions: answer opens qTox; decline hangs up.
        AnswerOrDecline = 2,
    };

    /** Set the notification action listener or nullptr. */
    virtual void setListener(IListener* listener) = 0;
    /**
     * Show a notification and replace any existing notification with @p tag.
     */
    virtual void show(const QString& tag, const NotificationData& data, Actions actions) = 0;
    virtual void cancel(const QString& tag) = 0;
    /** Update the ongoing background service notification text. */
    virtual void showStatus(const QString& status) = 0;
    /**
     * Declare active audio and video capture (required by Android for background
     * recording).
     */
    virtual void setRecording(bool microphone, bool camera) = 0;
};
