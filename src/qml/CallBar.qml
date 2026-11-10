// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Slim banner shown across the top of the window while a call is minimized. Tapping it returns to
// CallPage.
Item {
    id: bar

    signal expandRequested

    readonly property var chat: QTox.callChat ? QTox.chat(QTox.callKind, QTox.callChat) : null
    readonly property bool isActive: QTox.callState === CallState.Active
    property int seconds: 0

    function describeDuration(total) {
        const hours = Math.floor(total / 3600);
        const minutes = Math.floor(total / 60) % 60;
        const secs = String(total % 60).padStart(2, "0");
        return hours > 0 ? "%1:%2:%3".arg(hours).arg(String(minutes).padStart(2, "0")).arg(secs)
                         : "%1:%2".arg(minutes).arg(secs);
    }

    implicitHeight: 44
    height: 44

    Timer {
        interval: 1000
        repeat: true
        triggeredOnStart: true
        running: bar.isActive
        onTriggered: bar.seconds = Math.max(0, Math.floor((Date.now() - QTox.callStarted.getTime()) / 1000))
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.callGreen
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingSm
        spacing: Theme.spacingSm

        ItemDelegate {
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 0
            Accessible.name: qsTr("Return to call")
            Accessible.onPressAction: bar.expandRequested()
            onClicked: bar.expandRequested()

            background: null

            contentItem: RowLayout {
                spacing: Theme.spacingSm

                Label {
                    Layout.fillWidth: true
                    text: bar.chat ? bar.chat.name : qsTr("Call")
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                    color: Theme.callOnGreen
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }

                Label {
                    text: QTox.callState === CallState.Incoming ? qsTr("Incoming call")
                        : QTox.callState === CallState.Outgoing ? qsTr("Calling…")
                        : bar.describeDuration(bar.seconds)
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontSecondary
                    color: Theme.callOnGreen
                    Accessible.ignored: true
                }
            }
        }

        IconButton {
            iconName: "call_end"
            iconColor: Theme.callOnGreen
            implicitWidth: 36
            implicitHeight: 36
            Accessible.name: qsTr("End")
            onClicked: QTox.endCall()
        }
    }
}
