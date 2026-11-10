/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

/**
 * @brief Control Android call audio routing. Other platforms use system device selection.
 */
namespace CallAudio {
// Whether the user is calling someone or talking: calls go to the earpiece meanwhile.
void setInCall(bool inCall);
// Route call audio to the loudspeaker until the call ends.
void setLoudspeaker(bool on);
} // namespace CallAudio
