/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "rep_platformhost_source.h"

#include "audio/iaudiocontrol.h"
#include "audio/iaudiosink.h"
#include "audio/iaudiosource.h"
#include "src/model/inotifier.h"

#include <atomic>
#include <memory>
#include <thread>
#include <unordered_map>

class IAudioSettings;
class QRemoteObjectHostBase;

/**
 * @brief Expose Android platform services (notifications, call audio routing, AAudio, Camera2,
 *        and Bionic DNS) over Qt Remote Objects to an out-of-process Tox service.
 */
class PlatformHost : public PlatformHostSimpleSource
{
    Q_OBJECT

public:
    PlatformHost(INotifier& notifier, QRemoteObjectHostBase& host, QObject* parent = nullptr);
    ~PlatformHost() override;
    PlatformHost(const PlatformHost&) = delete;
    PlatformHost& operator=(const PlatformHost&) = delete;
    PlatformHost(PlatformHost&&) = delete;
    PlatformHost& operator=(PlatformHost&&) = delete;

    void showNotification(const QString& tag, const QString& title, const QString& message,
                          const QByteArray& pngIcon, int actions) override;
    void cancelNotification(const QString& tag) override;
    void showStatus(const QString& status) override;
    void setRecording(bool microphone, bool camera) override;

    void setInCall(bool inCall) override;
    void setLoudspeaker(bool on) override;

    void setAudioOutputVolume(double volume) override;
    void setAudioInputGain(double dB) override;
    void setAudioInputThreshold(double normalizedThreshold) override;
    void openAudioSink(int sinkId) override;
    void closeAudioSink(int sinkId) override;
    void playAudioBuffer(int sinkId, const QByteArray& pcm, int samples, int channels,
                         int sampleRate) override;
    void playMono16Sound(int sinkId, int sound) override;
    void startAudioLoop(int sinkId) override;
    void stopAudioLoop(int sinkId) override;
    void setAudioInputActive(bool active) override;

    void openCamera(const QString& deviceName, int width, int height, double fps) override;
    void closeCamera() override;

    QStringList resolveHost(const QString& hostName) override;

private:
    class NotifierListener : public INotifier::IListener
    {
    public:
        explicit NotifierListener(PlatformHost& host_);
        ~NotifierListener() override;

        void replied(const QString& tag, const QString& text) override;
        void declined(const QString& tag) override;
        void opened() override;

    private:
        PlatformHost& host;
    };

    void populateCameras();
    void streamCamera(const QString& deviceName, int width, int height, double fps);

    INotifier& notifier;
    QRemoteObjectHostBase& host;
    NotifierListener notifierListener{*this};

    std::unique_ptr<IAudioSettings> audioSettings;
    std::unique_ptr<IAudioControl> audio;
    std::unordered_map<int, std::unique_ptr<IAudioSink>> audioSinks;
    std::unique_ptr<IAudioSource> audioSource;

    std::atomic_bool cameraStop{false};
    std::thread cameraThread;
};
