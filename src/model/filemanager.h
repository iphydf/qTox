/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/core/toxfile.h"
#include "src/core/toxpk.h"

#include <QHash>
#include <QObject>
#include <QString>

#include <chrono>
#include <optional>

class ChatManager;
class Core;
class FriendList;
class Settings;

/**
 * @brief Manage friend file transfers, chat transfer state and auto-accepted files. The UI
 * displays transfers and reports user actions.
 */
class FileManager : public QObject
{
    Q_OBJECT

public:
    FileManager(FriendList& friendList, ChatManager& chatManager, Settings& settings,
                QObject* parent = nullptr);

    void connectToCore(Core& core);

    /** Throttle transfer progress updates emitted from Toxcore chunks. */
    void setProgressInterval(std::chrono::milliseconds interval);
    /** Override the destination directory for auto-accepted files. */
    void setAutoAcceptDir(const QString& dir);

    /** Return a pending incoming file offer from @p friendPk. */
    std::optional<ToxFile> offeredFile(const ToxPk& friendPk, uint32_t fileNum) const;
    /**
     * Accept @p file into @p dir using a unique filename. @return false if @p
     * dir is not writable.
     */
    bool accept(const ToxFile& file, const QString& dir);

    enum class SendResult
    {
        Sent,
        CannotOpen,
        /**
         * Sequential device (such as a pipe) with unknown size or non-seekable
         * input.
         */
        Sequential,
    };
    /** Send the file at @p path to @p friendPk. */
    SendResult send(const ToxPk& friendPk, const QString& path);

    /** A path in @p dir for a new file named @p fileName, numbered as in "name (1).txt" if taken. */
    static QString uniquePath(const QString& dir, const QString& fileName);

signals:
    /** Notify listeners after chat state updates. */
    void updated(const ToxFile& file);
    /** A friend offers a file. If we accept it at once, we have done so. */
    void offered(const ToxFile& file, const ToxPk& friendPk);

private:
    void onFileUpdated(const ToxFile& file);
    void onFileProgress(const ToxFile& file);
    void onFileSendFailed(uint32_t friendId, const QString& fileName);
    QString autoAcceptDirFor(const ToxPk& friendPk, uint64_t fileSize) const;

    FriendList& friendList;
    ChatManager& chatManager;
    Settings& settings;
    Core* core = nullptr;
    std::chrono::milliseconds progressInterval{0};
    QString autoAcceptDir;
    QHash<quint64, ToxFile> offeredFiles;
    // Last progress emission timestamp per transfer.
    QHash<quint64, std::chrono::steady_clock::time_point> progressShown;
};
