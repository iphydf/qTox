/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

/**
 * @brief Control Android call audio routing. Other platforms use system device selection.
 */
namespace CallAudio {
class Handler
{
public:
    Handler() = default;
    virtual ~Handler();
    Handler(const Handler&) = default;
    Handler& operator=(const Handler&) = default;
    Handler(Handler&&) = default;
    Handler& operator=(Handler&&) = default;

    virtual void setInCall(bool inCall) = 0;
    virtual void setLoudspeaker(bool on) = 0;
};

void setHandler(Handler* handler);
// Whether the user is calling someone or talking: calls go to the earpiece meanwhile.
void setInCall(bool inCall);
// Route call audio to the loudspeaker until the call ends.
void setLoudspeaker(bool on);
} // namespace CallAudio
