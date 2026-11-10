// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Dedicated dark full-screen call screen (matching Signal, kTox, and hTox). Tapping Back minimizes
// it into the slim CallBar above the panes.
Item {
    id: callPage

    property real topInset: 0
    property real bottomInset: 0

    signal minimizeRequested

    readonly property var chat: QTox.callChat ? QTox.chat(QTox.callKind, QTox.callChat) : null
    readonly property string peerName: chat ? chat.name : ""
    readonly property bool isActive: QTox.callState === CallState.Active
    readonly property bool isIncoming: QTox.callState === CallState.Incoming
    readonly property bool hasRemoteVideo: QTox.callVideo.length > 0
    property int seconds: 0

    function describeDuration(total) {
        const hours = Math.floor(total / 3600);
        const minutes = Math.floor(total / 60) % 60;
        const secs = String(total % 60).padStart(2, "0");
        return hours > 0 ? "%1:%2:%3".arg(hours).arg(String(minutes).padStart(2, "0")).arg(secs)
                         : "%1:%2".arg(minutes).arg(secs);
    }

    function statusText() {
        if (isIncoming)
            return QTox.callOffersVideo ? qsTr("Incoming video call") : qsTr("Incoming call");
        if (QTox.callState === CallState.Outgoing)
            return qsTr("Calling…");
        return describeDuration(seconds);
    }

    component CircleAction: ColumnLayout {
        id: circleAction

        required property string iconName
        required property string label
        property color circleColor: Qt.rgba(1, 1, 1, 0.16)
        property color iconColor: "white"
        property int circleSize: 56

        signal clicked

        spacing: Theme.spacingXs

        RoundButton {
            id: btn

            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: circleAction.circleSize
            Layout.preferredHeight: circleAction.circleSize
            display: AbstractButton.IconOnly
            icon.source: Theme.icon(circleAction.iconName)
            icon.width: 24
            icon.height: 24
            icon.color: circleAction.iconColor
            Accessible.name: circleAction.label
            onClicked: circleAction.clicked()

            background: Rectangle {
                radius: width / 2
                color: circleAction.circleColor
                opacity: btn.down ? 0.8 : 1.0
            }
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: 84
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: circleAction.label
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontCaption
            color: Qt.rgba(1, 1, 1, 0.85)
            Accessible.ignored: true
        }
    }

    Timer {
        interval: 1000
        repeat: true
        triggeredOnStart: true
        running: callPage.isActive
        onTriggered: callPage.seconds = Math.max(0, Math.floor((Date.now() - QTox.callStarted.getTime()) / 1000))
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.callBackground
    }

    // Remote video feed.
    Image {
        anchors.fill: parent
        visible: callPage.hasRemoteVideo
        fillMode: Image.PreserveAspectFit
        cache: false
        source: QTox.callVideo
    }

    // Top scrim for readability over bright remote video.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: callPage.topInset + 110
        visible: callPage.hasRemoteVideo
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: Theme.videoScrim
            }
            GradientStop {
                position: 1.0
                color: "transparent"
            }
        }
    }

    // Top bar (minimize button + peer info when remote video is shown).
    RowLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: callPage.topInset + Theme.spacingSm
        anchors.leftMargin: Theme.spacingSm
        anchors.rightMargin: Theme.spacingMd
        spacing: Theme.spacingSm

        IconButton {
            iconName: "arrow_back"
            iconColor: "white"
            Accessible.name: qsTr("Back")
            onClicked: callPage.minimizeRequested()
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: callPage.hasRemoteVideo
            spacing: 0

            Label {
                Layout.fillWidth: true
                text: Theme.singleLine(callPage.peerName)
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontHeading
                font.weight: Font.DemiBold
                color: "white"
                maximumLineCount: 1
                elide: Text.ElideRight
            }

            Label {
                Layout.fillWidth: true
                text: callPage.statusText()
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontCaption
                color: Qt.rgba(1, 1, 1, 0.8)
            }
        }
    }

    // Centered avatar & status for voice calls (or while waiting for remote video).
    ColumnLayout {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -36
        width: Math.min(parent.width - Theme.spacingXl * 2, 360)
        visible: !callPage.hasRemoteVideo
        spacing: Theme.spacingMd

        Avatar {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 120
            Layout.preferredHeight: 120
            source: callPage.chat ? callPage.chat.avatar : ""
            name: QTox.callKind === ChatKind.Conference ? "#" : callPage.peerName
            seed: QTox.callChat
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: callPage.peerName
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontDisplay
            font.weight: Font.Medium
            color: "white"
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: callPage.statusText()
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontHeading
            color: Qt.rgba(1, 1, 1, 0.8)
        }
    }

    // Rounded local camera preview in the corner.
    Rectangle {
        visible: QTox.selfVideo.length > 0
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: Theme.spacingLg
        anchors.topMargin: callPage.topInset + 72
        width: Math.min(140, Math.max(96, parent.width / 4))
        height: width * 4 / 3
        radius: Theme.radiusMedium
        color: "black"
        clip: true

        Image {
            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            cache: false
            source: QTox.selfVideo
        }
    }

    // Bottom scrim + circular call controls.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: controlsBox.implicitHeight + callPage.bottomInset + Theme.spacingXl * 2
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: "transparent"
            }
            GradientStop {
                position: 1.0
                color: Theme.videoScrim
            }
        }

        ColumnLayout {
            id: controlsBox

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: callPage.bottomInset + Theme.spacingXl
            spacing: Theme.spacingLg

            // Incoming call controls.
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: callPage.isIncoming
                spacing: Theme.spacingXl

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    iconName: "call_end"
                    label: qsTr("Decline")
                    circleColor: Theme.callRed
                    circleSize: 64
                    onClicked: QTox.endCall()
                }

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    iconName: QTox.callOffersVideo ? "videocam" : "call"
                    label: qsTr("Answer")
                    circleColor: Theme.callGreen
                    circleSize: 64
                    onClicked: QTox.answerCall(QTox.callOffersVideo)
                }

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    visible: QTox.callOffersVideo
                    iconName: "call"
                    label: qsTr("Audio only")
                    circleColor: Theme.callGreen
                    onClicked: QTox.answerCall(false)
                }
            }

            // Active / outgoing toggle controls (fit 360px phones without clipping).
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: !callPage.isIncoming
                         && (callPage.isActive || QTox.hasLoudspeakerChoice
                             || (QTox.callSendsVideo && QTox.canSwitchCamera))
                spacing: callPage.width >= 480 ? Theme.spacingXl : Theme.spacingMd

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    visible: callPage.isActive
                    iconName: QTox.callMicMuted ? "mic_off" : "mic"
                    label: QTox.callMicMuted ? qsTr("Unmute") : qsTr("Mute")
                    circleColor: QTox.callMicMuted ? "white" : Qt.rgba(1, 1, 1, 0.16)
                    iconColor: QTox.callMicMuted ? Theme.callBackground : "white"
                    onClicked: QTox.toggleCallMic()
                }

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    visible: callPage.isActive
                    iconName: QTox.callSpeakerMuted ? "volume_off" : "volume_up"
                    label: QTox.callSpeakerMuted ? qsTr("Sound on") : qsTr("Sound off")
                    circleColor: QTox.callSpeakerMuted ? "white" : Qt.rgba(1, 1, 1, 0.16)
                    iconColor: QTox.callSpeakerMuted ? Theme.callBackground : "white"
                    onClicked: QTox.toggleCallSpeaker()
                }

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    visible: QTox.hasLoudspeakerChoice
                    iconName: "volume_up"
                    label: QTox.callLoudspeaker ? qsTr("Earpiece") : qsTr("Speaker")
                    circleColor: QTox.callLoudspeaker ? "white" : Qt.rgba(1, 1, 1, 0.16)
                    iconColor: QTox.callLoudspeaker ? Theme.callBackground : "white"
                    onClicked: QTox.toggleCallLoudspeaker()
                }

                CircleAction {
                    Layout.alignment: Qt.AlignBottom
                    visible: QTox.callSendsVideo && QTox.canSwitchCamera
                    iconName: "cameraswitch"
                    label: qsTr("Switch camera")
                    onClicked: QTox.switchCamera()
                }
            }

            // Primary hangup action centered beneath the toggles.
            CircleAction {
                Layout.alignment: Qt.AlignHCenter
                visible: !callPage.isIncoming
                iconName: "call_end"
                label: qsTr("End")
                circleColor: Theme.callRed
                circleSize: 64
                onClicked: QTox.endCall()
            }
        }
    }
}
