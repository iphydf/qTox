// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Outlined Material TextField that reserves space above its top border for the
// floating placeholder label. (Material's built-in `clip: true` / `topInset`
// shifts the resting placeholder upward in Qt 6.12.)
TextField {
    Layout.topMargin: placeholderText.length > 0 ? Theme.spacingSm : 0
}
