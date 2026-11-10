// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// Pin the view to the last item across resizes (such as keyboard open) unless the user scrolled
// up.
ListView {
    id: list

    property bool following: true

    onMovementEnded: following = atYEnd
    onCountChanged: if (following) positionViewAtEnd()
    onHeightChanged: if (following) positionViewAtEnd()
    // Item height updates after count changes once the service delivers row data.
    onContentHeightChanged: if (following && !moving) positionViewAtEnd()
    Component.onCompleted: positionViewAtEnd()
}
