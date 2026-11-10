// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Rounded tonal card grouping related form controls or detail rows.
Rectangle {
    id: card

    property string heading: ""
    property string subtitle: ""
    default property alias content: body.data

    Layout.fillWidth: true
    implicitHeight: inner.implicitHeight + Theme.spacingLg * 2
    radius: Theme.radiusLarge
    color: Theme.surfaceLow
    Material.background: Theme.surfaceLow
    border.width: 1
    border.color: Theme.outlineVariant

    ColumnLayout {
        id: inner

        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: Theme.spacingLg
        }
        spacing: Theme.spacingSm

        Label {
            Layout.fillWidth: true
            visible: card.heading.length > 0
            text: card.heading
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            color: Theme.primary
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            visible: card.subtitle.length > 0
            text: card.subtitle
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        ColumnLayout {
            id: body

            Layout.fillWidth: true
            spacing: Theme.spacingSm
        }
    }
}
