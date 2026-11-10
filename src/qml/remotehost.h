/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/model/inotifier.h"

#include <QHostInfo>
#include <QObject>
#include <QRemoteObjectNode>
#include <QUrl>

#include <atomic>
#include <functional>
#include <memory>

class PlatformHostReplica;

/**
 * @brief Client-side bridge from an out-of-process Tox service (such as Fil-C) to PlatformHost.
 *
 * Registers remote implementations for INotifier, CallAudio, Audio, CameraDevice, and DNS lookup
 * for the lifetime of this object.
 */
class RemoteHost : public QObject
{
    Q_OBJECT

public:
    explicit RemoteHost(const QUrl& hostUrl, QObject* parent = nullptr);
    ~RemoteHost() override;
    RemoteHost(const RemoteHost&) = delete;
    RemoteHost& operator=(const RemoteHost&) = delete;
    RemoteHost(RemoteHost&&) = delete;
    RemoteHost& operator=(RemoteHost&&) = delete;

    bool waitForReady(int timeoutMs = 10000);
    INotifier& notifier();
    PlatformHostReplica& replica();
    bool isAudioOutputReady() const;

    /** Run @p action on RemoteHost's thread (where the QtRO replica lives). */
    void post(std::function<void(PlatformHostReplica&)> action);

signals:
    void disconnected();

private:
    class RemoteNotifier;
    class RemoteCallAudio;
    class RemoteCameraBackend;

    QHostInfo lookupHost(const QString& hostName);
    void updateCameras();

    QRemoteObjectNode node;
    std::unique_ptr<PlatformHostReplica> hostReplica;
    std::unique_ptr<RemoteNotifier> remoteNotifier;
    std::unique_ptr<RemoteCallAudio> callAudio;
    std::unique_ptr<RemoteCameraBackend> camera;
    std::atomic_bool audioReady{false};
    bool wasValid = false;
};
