// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Bottom message composer matching Signal/kTox/hTox: optional private-message banner, read-only
// group notice, attach button, rounded pill TextArea (Enter sends on desktop, Shift+Enter adds a
// newline), and circular filled send button.
Item {
    id: composer

    property bool canAttach: false
    property bool canWrite: true
    property string readOnlyReason: ""
    property string privateTo: ""
    property string privateToName: ""
    property alias text: input.text

    signal sendRequested(string text)
    signal draftChanged(string text)
    signal attachRequested
    signal cancelPrivateRequested

    function clear() {
        input.clear();
    }

    function insertText(value) {
        input.insert(input.length, value);
        input.forceActiveFocus();
    }

    function focusInput() {
        input.forceActiveFocus();
    }

    implicitHeight: root.implicitHeight
    height: implicitHeight

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 1
        color: Theme.outlineVariant
    }

    ColumnLayout {
        id: root

        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 0

        // Private-message target banner.
        Rectangle {
            Layout.fillWidth: true
            visible: composer.privateTo.length > 0
            implicitHeight: 40
            color: Theme.tertiaryContainer

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingLg
                anchors.rightMargin: Theme.spacingXs
                spacing: Theme.spacingSm

                IconButton {
                    enabled: false
                    dimmed: false
                    iconName: "lock"
                    iconSize: 18
                    iconColor: Theme.onTertiaryContainer
                    implicitWidth: 24
                    implicitHeight: 24
                    Accessible.ignored: true
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Privately to %1").arg(composer.privateToName)
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontSecondary
                    font.weight: Font.DemiBold
                    color: Theme.onTertiaryContainer
                    elide: Text.ElideRight
                }

                IconButton {
                    iconName: "close"
                    iconSize: 20
                    iconColor: Theme.onTertiaryContainer
                    implicitWidth: 36
                    implicitHeight: 36
                    focusPolicy: Qt.NoFocus
                    Accessible.name: qsTr("Write to everyone")
                    onClicked: composer.cancelPrivateRequested()
                }
            }
        }

        // Read-only notice (observers / founder-only / moderator-only voice state).
        Label {
            Layout.fillWidth: true
            Layout.margins: Theme.spacingLg
            visible: !composer.canWrite
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            text: composer.readOnlyReason
            textFormat: Text.PlainText
        }

        // Input row.
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.spacingMd
            Layout.rightMargin: Theme.spacingMd
            Layout.topMargin: Theme.spacingSm
            Layout.bottomMargin: Theme.spacingSm
            visible: composer.canWrite
            spacing: Theme.spacingSm

            IconButton {
                Layout.alignment: Qt.AlignBottom
                visible: composer.canAttach
                iconName: "add"
                iconSize: 24
                iconColor: Theme.onSurfaceVariant
                focusPolicy: Qt.NoFocus
                Accessible.name: qsTr("Send a file")
                onClicked: composer.attachRequested()
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.minimumHeight: 44
                Layout.preferredHeight: Math.min(Math.max(44, input.implicitHeight + 4), input.font.pixelSize * 6 + 16)
                radius: Theme.radiusPill
                color: Theme.surfaceContainer
                border.width: input.activeFocus ? 1.5 : 1
                border.color: input.activeFocus ? Theme.primary : Theme.outlineVariant
                clip: true

                ScrollView {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.spacingMd
                    anchors.rightMargin: Theme.spacingMd
                    anchors.topMargin: 2
                    anchors.bottomMargin: 2
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                    TextArea {
                        id: input
                        objectName: "messageInput"

                        function handleEnter(event) {
                            // Insert a newline on mobile keyboards or Shift+Enter. Send on Enter
                            // like desktop.
                            if (Qt.inputMethod.visible || (event.modifiers & Qt.ShiftModifier)) { // qmllint disable missing-property
                                event.accepted = false;
                            } else if (text.trim().length > 0) {
                                composer.sendRequested(text);
                            }
                        }

                        color: Theme.onSurface
                        font.pixelSize: Theme.fontBody
                        wrapMode: TextArea.Wrap
                        background: Item {}
                        topPadding: 10
                        bottomPadding: 10
                        leftPadding: 4
                        rightPadding: 4
                        Accessible.name: qsTr("Message")
                        onTextChanged: composer.draftChanged(text)
                        Keys.onReturnPressed: event => handleEnter(event)
                        Keys.onEnterPressed: event => handleEnter(event)
                    }
                }

                Label {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.spacingMd + 4
                    anchors.verticalCenter: parent.verticalCenter
                    visible: input.length === 0
                    text: qsTr("Message")
                    font.pixelSize: Theme.fontBody
                    color: Theme.onSurfaceVariant
                    Accessible.ignored: true
                }
            }

            RoundButton {
                id: sendBtn
                objectName: "sendButton"

                Layout.alignment: Qt.AlignBottom
                Layout.preferredWidth: 44
                Layout.preferredHeight: 44
                display: AbstractButton.IconOnly
                icon.source: Theme.icon("send")
                icon.width: 20
                icon.height: 20
                icon.color: enabled ? Theme.onPrimary : Theme.onSurfaceVariant
                // Keep the keyboard open for the next message.
                focusPolicy: Qt.NoFocus
                enabled: input.text.trim().length > 0
                Accessible.name: qsTr("Send")
                onClicked: composer.sendRequested(input.text)

                background: Rectangle {
                    radius: width / 2
                    color: sendBtn.enabled ? Theme.primary : Theme.surfaceHigh
                    opacity: sendBtn.down ? 0.85 : 1.0
                }
            }
        }
    }
}
