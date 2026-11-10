// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Monochrome SVG icon button using Theme.icon(). Callers must set Accessible.name when
// interactive.
ToolButton {
    id: button

    property string iconName: ""
    property color iconColor: Theme.onSurfaceVariant
    property int iconSize: 22
    property bool dimmed: !enabled

    implicitWidth: 44
    implicitHeight: 44
    padding: 0
    display: AbstractButton.IconOnly
    hoverEnabled: enabled
    icon.source: iconName.length > 0 ? Theme.icon(iconName) : ""
    icon.width: iconSize
    icon.height: iconSize
    icon.color: dimmed ? Theme.outline : iconColor
    opacity: dimmed ? 0.45 : 1.0

    background: Rectangle {
        radius: width / 2
        color: button.down ? Theme.surfaceHigh
            : (button.hovered && button.enabled ? Theme.hoverOverlay : "transparent")
    }
}
