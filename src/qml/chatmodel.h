/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/core/toxpk.h"
#include "src/model/ichatlog.h"
#include "src/persistence/settings.h"

#include <QAbstractListModel>

class ChatLogItem;

/**
 * @brief QML list model of chat messages ordered oldest first.
 */
class ChatModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        KindRole = Qt::UserRole + 1,
        TextRole,
        SenderRole,
        IsSelfRole,
        TimeRole,
        PendingRole,
        BrokenRole,
        IsActionRole,
        // Local date formatted as yyyy-MM-dd.
        DayRole,
        // File transfer status: waiting, transmitting, paused, broken, canceled or
        // finished.
        FileStatusRole,
        FileSizeRole,
        FileTransferredRole,
        // File number passed to service file methods.
        FileNumRole,
        // Local file path on this device.
        FilePathRole,
        // True if the local user paused this transfer.
        FilePausedByUserRole,
        // Text messages only: formatted text with links as StyledText.
        HtmlRole,
        // Group chats only: private message flag and recipient name for outgoing private
        // messages.
        IsPrivateRole,
        RecipientRole,
        // Consecutive text messages from the same sender on the same day within a short gap form
        // a run.
        FirstInRunRole,
        LastInRunRole,
        // True for the earliest message on its local calendar day (used for day header pills).
        FirstInDayRole,
    };

    /** Message formatting options from Widgets UI settings. */
    struct Style
    {
        Settings::StyleType markdown;
        bool hidePostNullSuffix;
    };

    /**
     * @param first First chat log index to display after clearing earlier history.
     */
    ChatModel(IChatLog& chatLog, ToxPk selfPk, ChatLogIdx first, Style style,
              QObject* parent = nullptr);

    /**
     * Display chat log entries starting at @p first after clearing the chat.
     */
    void startAt(ChatLogIdx first);

    /** Return display text for @p item: message body, filename or system text. */
    static QString text(const ChatLogItem& item);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    void onItemUpdated(size_t idx);
    QString html(const QString& message) const;
    bool inRun(size_t aboveRow, size_t belowRow) const;

    IChatLog& chatLog;
    const ToxPk selfPk;
    const Style style;
    size_t first;
    size_t rows{0};
};
