/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QtGlobal>

#include <atomic>
#include <cstddef>
#include <cstdint>

/**
 * @brief Amplify captured frames and transmit frames above the threshold or within the
 * subsequent hold window. Gain and threshold are thread-safe.
 */
class VoiceGate
{
public:
    static constexpr qreal minGain = -30;
    static constexpr qreal maxGain = 30;
    static constexpr qreal minThreshold = 0.0;
    static constexpr qreal maxThreshold = 0.4;

    qreal gain() const;
    // In dB, between minGain and maxGain.
    void setGain(qreal dB);

    qreal threshold() const;
    // A normalised volume.
    void setThreshold(qreal normalisedThreshold);

    // Amplify a frame of @p durationMs and return volume in [0, 1] (or 0 if closed).
    qreal process(int16_t* samples, size_t count, uint32_t durationMs);
    bool isOpen() const;

private:
    static constexpr uint32_t holdMs = 250;

    std::atomic<qreal> gain_{0};
    std::atomic<qreal> gainFactor_{1};
    std::atomic<qreal> threshold_{0};
    // Elapsed milliseconds since the last above-threshold frame (capped at holdMs).
    uint32_t quietMs = holdMs;
};
