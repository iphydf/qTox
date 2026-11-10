// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Consistent top bar used across pages, with a subtle bottom hairline and plain-text title.
Item {
    id: bar

    property string title: ""
    property bool showBack: true
    property bool closeButton: false
    property bool showDivider: true
    default property alias actions: actionsRow.data
    property alias titleItem: titleSlot.data

    signal backClicked

    implicitHeight: Theme.barHeight
    height: Theme.barHeight

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: bar.showBack ? Theme.spacingXs : Theme.spacingLg
        anchors.rightMargin: Theme.spacingXs
        spacing: Theme.spacingXs

        BackButton {
            visible: bar.showBack
            close: bar.closeButton
            onClicked: bar.backClicked()
        }

        Item {
            id: titleSlot

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: children.length > 0
        }

        Label {
            Layout.fillWidth: true
            visible: titleSlot.children.length === 0
            text: Theme.singleLine(bar.title)
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontTitle
            font.weight: Font.Medium
            color: Theme.onSurface
            maximumLineCount: 1
            elide: Text.ElideRight
        }

        RowLayout {
            id: actionsRow

            spacing: 0
        }
    }

    Rectangle {
        visible: bar.showDivider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.outlineVariant
    }
}
