// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Modal dialog with an explicit opaque surface and plain-text header so dialogs stay solid and
// crisp under both GPU and software renderers (Qt 6.12's Material RoundedElevationEffect drops to
// transparent on the software backend).
Dialog {
    id: dialog

    default property alias content: column.data

    anchors.centerIn: Overlay.overlay
    // Keep clear of the system bars and the keyboard.
    topMargin: SystemInsets.top + Theme.spacingXl
    bottomMargin: SystemInsets.bottom + Theme.spacingXl
    width: Math.min((ApplicationWindow.window?.width ?? 400) - Theme.spacingXl * 2, Theme.dialogMaxWidth)
    modal: true

    onOpened: QTox.registerPopup(dialog)
    onClosed: QTox.unregisterPopup(dialog)

    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.surfaceHigh
        border.width: 1
        border.color: Theme.outlineVariant
    }

    header: Label {
        visible: dialog.title.length > 0
        text: dialog.title // qmllint disable Plugin.qTox.untrusted-text
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontTitle
        font.weight: Font.Medium
        color: Theme.onSurface
        leftPadding: Theme.spacingXl
        rightPadding: Theme.spacingXl
        topPadding: Theme.spacingXl
        bottomPadding: Theme.spacingMd
        wrapMode: Text.Wrap
    }

    contentItem: Flickable {
        implicitHeight: column.implicitHeight
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: column

            width: parent.width
            spacing: Theme.spacingSm
        }
    }
}
