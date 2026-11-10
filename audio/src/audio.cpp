/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2014-2019 by The qTox Project Contributors
 * Copyright © 2024-2026 The TokTok team.
 */

#include "audio/audio.h"

#include "audio/iaudiocontrol.h"
#include "audio/iaudiosettings.h"
#include "backend/android/androidaudio.h"

#include <memory>
#include <mutex>
#include <utility>

namespace {
std::mutex& factoryMutex()
{
    static std::mutex mutex;
    return mutex;
}

Audio::Factory& audioFactory()
{
    static Audio::Factory factory;
    return factory;
}

Audio::Factory& defaultAudioFactory()
{
    static Audio::Factory factory;
    return factory;
}
} // namespace

void Audio::setFactory(Factory factory)
{
    const std::scoped_lock<std::mutex> lock{factoryMutex()};
    audioFactory() = std::move(factory);
}

void Audio::setDefaultFactory(Factory factory)
{
    const std::scoped_lock<std::mutex> lock{factoryMutex()};
    defaultAudioFactory() = std::move(factory);
}

/**
 * @brief Select the audio backend
 * @param settings Audio settings to use
 * @return Audio backend selection based on settings
 */
std::unique_ptr<IAudioControl> Audio::makeAudio(IAudioSettings& settings)
{
    Q_INIT_RESOURCE(audio_res);
    Factory factory;
    Factory fallback;
    {
        const std::scoped_lock<std::mutex> lock{factoryMutex()};
        factory = audioFactory();
        fallback = defaultAudioFactory();
    }
    if (factory) {
        return factory(settings);
    }
#ifdef Q_OS_ANDROID
    // OpenAL routes calls as media without earpiece output or echo
    // cancellation.
    if (auto android = AndroidAudio::make(settings)) {
        return android;
    }
#endif
    if (fallback) {
        return fallback(settings);
    }
    return {};
}
