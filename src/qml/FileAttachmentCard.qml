// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Lazily loaded inside MessageBubble for file transfer messages.
ColumnLayout {
    id: card

    required property string fileStatus
    required property real fileSize
    required property real fileTransferred
    required property int fileNum
    required property string filePath
    required property bool filePausedByUser
    required property bool isSelf
    required property color foreground
    required property real maxWidth
    required property string statusDescription

    signal acceptClicked
    signal pauseClicked
    signal cancelClicked
    signal openClicked

    readonly property bool transferring: fileStatus === "transmitting" || fileStatus === "paused"

    width: Math.min(implicitWidth, maxWidth)
    spacing: Theme.spacingXs

    // Inline image preview for completed image transfers.
    Rectangle {
        readonly property int side: 260

        Layout.preferredWidth: Math.min(side, Math.max(0, preview.implicitWidth / Screen.devicePixelRatio), card.maxWidth)
        Layout.preferredHeight: preview.implicitWidth > 0
            ? Layout.preferredWidth * preview.implicitHeight / preview.implicitWidth : 0
        visible: preview.status === Image.Ready
        radius: Theme.radiusMedium
        color: "transparent"
        clip: true

        Image {
            id: preview

            anchors.fill: parent
            asynchronous: true
            fillMode: Image.PreserveAspectFit
            sourceSize: Qt.size(260 * Screen.devicePixelRatio, 260 * Screen.devicePixelRatio)
            source: card.fileStatus === "finished" && card.filePath.length > 0
                ? "image://preview/" + encodeURIComponent(card.filePath) : ""

            TapHandler {
                onTapped: card.openClicked()
            }
        }
    }

    Label {
        text: card.statusDescription
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontCaption
        color: card.foreground
        opacity: 0.8
        Accessible.ignored: true
    }

    ProgressBar {
        Layout.fillWidth: true
        Layout.minimumWidth: 160
        visible: card.transferring
        value: card.fileSize > 0 ? card.fileTransferred / card.fileSize : 0
    }

    RowLayout {
        spacing: Theme.spacingXs

        AppButton {
            visible: card.fileStatus === "waiting" && !card.isSelf
            text: qsTr("Accept")
            highlighted: true
            onClicked: card.acceptClicked()
        }

        AppButton {
            visible: card.transferring
            text: card.fileStatus === "paused" && card.filePausedByUser ? qsTr("Resume") : qsTr("Pause")
            flat: true
            onClicked: card.pauseClicked()
        }

        AppButton {
            visible: card.fileStatus === "waiting" || card.transferring
            text: card.fileStatus === "waiting" && !card.isSelf ? qsTr("Decline") : qsTr("Cancel")
            flat: true
            onClicked: card.cancelClicked()
        }

        AppButton {
            visible: card.fileStatus === "finished" && card.filePath.length > 0
            text: qsTr("Open")
            flat: true
            onClicked: card.openClicked()
        }
    }
}
