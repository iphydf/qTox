// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// Standard header back/close button with an accessible label.
IconButton {
    property bool close: false

    iconName: close ? "close" : "arrow_back"
    iconColor: Theme.onSurface
    Accessible.name: close ? qsTr("Close") : qsTr("Back")
}
