/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "callstate.h"
#include "peerrole.h"
#include "userstatus.h"
#include "voicestate.h"

#include <QtQml/qqmlregistration.h>

/**
 * @brief Exposes backend enum namespaces to QML without tying backend headers to QtQml.
 */
namespace CallStateForeign {
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(CallState)
QML_NAMED_ELEMENT(CallState)
} // namespace CallStateForeign

namespace PeerRoleForeign {
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(PeerRole)
QML_NAMED_ELEMENT(PeerRole)
} // namespace PeerRoleForeign

namespace UserStatusForeign {
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(UserStatus)
QML_NAMED_ELEMENT(UserStatus)
} // namespace UserStatusForeign

namespace VoiceStateForeign {
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(VoiceState)
QML_NAMED_ELEMENT(VoiceState)
} // namespace VoiceStateForeign
