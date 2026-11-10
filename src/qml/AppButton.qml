// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Material 3-style pill button with explicit background and label styling so it renders
// consistently across GPU and software backends and Qt 6 versions.
Button {
    id: control

    // "filled" (or highlighted: true), "tonal", "outlined" (default), or "text" (or flat: true).
    property string variant: highlighted ? "filled" : (flat ? "text" : "outlined")
    property bool destructive: false

    implicitWidth: Math.max(64, label.implicitWidth + leftPadding + rightPadding)
    implicitHeight: 40
    leftPadding: variant === "text" ? 12 : 20
    rightPadding: variant === "text" ? 12 : 20
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true

    readonly property color fillColor: {
        if (variant === "text") {
            return control.down ? Theme.surfaceHigh
                : (control.hovered && control.enabled ? Theme.hoverOverlay : "transparent");
        }
        if (!control.enabled)
            return variant === "outlined" ? "transparent" : Theme.surfaceHigh;
        if (variant === "filled")
            return destructive ? Theme.callRed : Theme.primary;
        if (variant === "tonal")
            return Theme.secondaryContainer;
        return control.down ? Theme.surfaceHigh
            : (control.hovered ? Theme.hoverOverlay : Theme.surface);
    }

    readonly property color textColor: {
        if (!control.enabled)
            return Theme.outline;
        if (variant === "filled")
            return destructive ? Theme.callOnRed : Theme.onPrimary;
        if (destructive)
            return Theme.error;
        if (variant === "tonal")
            return Theme.onSecondaryContainer;
        if (variant === "text")
            return Theme.primary;
        return Theme.onSurface;
    }

    background: Rectangle {
        radius: height / 2
        color: control.fillColor
        opacity: control.variant === "filled" && control.down ? 0.88 : 1.0
        border.width: control.variant === "outlined" ? 1 : 0
        border.color: control.enabled
            ? (control.destructive ? Theme.error : Theme.outlineVariant)
            : Theme.surfaceHigh
    }

    contentItem: Label {
        id: label

        text: control.text
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontBody
        font.weight: Font.Medium
        color: control.textColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
