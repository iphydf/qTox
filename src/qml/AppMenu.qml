// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Popup menu with an explicit opaque surface so menus stay solid under both GPU and software
// renderers (Qt 6.12's Material RoundedElevationEffect drops to transparent on software).
Menu {
    id: menu

    // Close on release outside so Android edge-back swipes (ACTION_DOWN followed by ACTION_CANCEL
    // and Key_Back) do not dismiss the menu before Back arrives and pop the page underneath.
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnReleaseOutside

    onOpened: QTox.registerPopup(menu)
    onClosed: QTox.unregisterPopup(menu)

    background: Rectangle {
        implicitWidth: 200
        radius: Theme.radiusMedium
        color: Theme.surfaceHigh
        border.width: 1
        border.color: Theme.outlineVariant
    }
}
