// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Tappable list row accessible to screen readers with plain-text default content.
ItemDelegate {
    id: row

    hoverEnabled: true
    Accessible.onPressAction: {
        if (enabled)
            clicked();
    }

    background: Rectangle {
        color: row.down ? Theme.surfaceHigh
            : (row.hovered && row.enabled ? Theme.hoverOverlay : "transparent")
    }

    // Force plain text because rows display names and the default label parses HTML.
    contentItem: Label {
        text: Theme.singleLine(row.text)
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontBody
        color: Theme.onSurface
        maximumLineCount: 1
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
}
