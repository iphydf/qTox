/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

namespace Platform {
/**
 * @brief Maintain Tox connectivity while backgrounded on Android.
 *
 * Android otherwise suspends background apps. The ongoing notification displays text
 * from INotifier::showStatus(). No-op on other platforms.
 */
class KeepAlive
{
public:
    KeepAlive();
    ~KeepAlive();
    KeepAlive(const KeepAlive&) = delete;
    KeepAlive& operator=(const KeepAlive&) = delete;
    KeepAlive(KeepAlive&&) = delete;
    KeepAlive& operator=(KeepAlive&&) = delete;
};
} // namespace Platform
