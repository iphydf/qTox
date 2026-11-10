// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Page {
    id: page

    // Group persistent ID.
    required property string chatId
    readonly property var chat: QTox.chat(ChatKind.Group, chatId)
    readonly property bool isFounder: chat.selfRole === PeerRole.Founder

    // Format a peer display name with any non-default group role.
    function describePeer(peer) {
        const name = peer.self ? qsTr("%1 (you)").arg(peer.name) : peer.name || peer.publicKey;
        switch (peer.role) {
        case PeerRole.Founder:
            return qsTr("%1, founder").arg(name);
        case PeerRole.Moderator:
            return qsTr("%1, moderator").arg(name);
        case PeerRole.Observer:
            return qsTr("%1, observer").arg(name);
        default:
            return name;
        }
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            BackButton {
                onClicked: page.StackView.view.pop()
            }

            Label {
                Layout.fillWidth: true
                text: page.chat.name
                // Never HTML, as anyone can choose a name.
                textFormat: Text.PlainText
                font.bold: true
                elide: Text.ElideRight
            }
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: column.implicitHeight + 32

        ColumnLayout {
            id: column

            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: 16
            }
            spacing: 8

            Button {
                text: qsTr("Invite friends")
                onClicked: inviteDialog.open()
            }

            TextField {
                Layout.fillWidth: true
                enabled: page.chat.canSetTopic
                placeholderText: qsTr("Topic")
                text: page.chat.topic
                onEditingFinished: {
                    if (text !== page.chat.topic)
                        page.chat.setTopic(text);
                }
            }

            Label {
                Layout.fillWidth: true
                text: page.chat.canSetTopic ? qsTr("Everyone in the group sees the topic.")
                    : page.chat.topicLocked ? qsTr("Only moderators can change the topic.")
                    : qsTr("Observers can't change the topic.")
                wrapMode: Text.Wrap
                font.pixelSize: 12
                opacity: 0.7
            }

            NameField {
                Layout.fillWidth: true
                placeholder: QTox.selfName
                text: page.chat.nickname
                onEditingFinished: {
                    if (text !== page.chat.nickname)
                        page.chat.setNickname(text);
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Your name in this group. Without one, it's your profile's.")
                wrapMode: Text.Wrap
                font.pixelSize: 12
                opacity: 0.7
            }

            MenuSeparator {
                Layout.fillWidth: true
            }

            Label {
                text: qsTr("Group ID")
                font.bold: true
            }

            Label {
                Layout.fillWidth: true
                text: page.chatId
                textFormat: Text.PlainText
                font.family: "monospace"
                wrapMode: Text.WrapAnywhere
            }

            // The founder sees it in the settings below.
            Label {
                Layout.fillWidth: true
                visible: !page.isFounder
                text: page.chat.isPrivate ? qsTr("This group is private: only the friends its members invite can join.")
                                          : qsTr("This group is public: anyone with its ID can join.")
                wrapMode: Text.Wrap
                font.pixelSize: 12
                opacity: 0.7
            }

            RowLayout {
                visible: !page.chat.isPrivate

                Button {
                    text: qsTr("Copy")
                    onClicked: {
                        QTox.copyToClipboard(page.chatId);
                        QTox.notice(qsTr("Copied"));
                    }
                }

                Button {
                    visible: QTox.canShare()
                    text: qsTr("Share")
                    onClicked: QTox.share(page.chatId)
                }
            }

            // Founder-only group settings.
            ColumnLayout {
                Layout.fillWidth: true
                visible: page.isFounder
                spacing: 8

                MenuSeparator {
                    Layout.fillWidth: true
                }

                Label {
                    text: qsTr("Settings")
                    font.bold: true
                }

                WrappingSwitch {
                    Layout.fillWidth: true
                    text: qsTr("Private: only the friends its members invite can join")
                    checked: page.chat.isPrivate
                    onToggled: page.chat.setPrivate(checked)
                }

                WrappingSwitch {
                    Layout.fillWidth: true
                    text: qsTr("Only moderators can change the topic")
                    checked: page.chat.topicLocked
                    onToggled: page.chat.setTopicLocked(checked)
                }

                Label {
                    text: qsTr("Who can write")
                }

                ComboBox {
                    readonly property var choices: [
                        {
                            value: VoiceState.All,
                            text: qsTr("Everyone but observers")
                        },
                        {
                            value: VoiceState.Moderators,
                            text: qsTr("Moderators")
                        },
                        {
                            value: VoiceState.Founder,
                            text: qsTr("Only you")
                        }
                    ]

                    Layout.fillWidth: true
                    textRole: "text"
                    valueRole: "value"
                    model: choices
                    // Avoid indexOfValue() because it runs before the model
                    // populates.
                    currentIndex: choices.findIndex(choice => choice.value === page.chat.voiceState)
                    onActivated: page.chat.setVoiceState(currentValue)
                }

                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Most people at once")
                        wrapMode: Text.Wrap
                    }

                    SpinBox {
                        from: 1
                        to: 65535
                        editable: true
                        value: page.chat.peerLimit
                        onValueModified: page.chat.setPeerLimit(value)
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: page.chat.passwordSet ? qsTr("Joining needs a password.")
                                                : qsTr("Joining needs no password.")
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true

                    TextField {
                        id: password

                        Layout.fillWidth: true
                        placeholderText: page.chat.passwordSet ? qsTr("New password") : qsTr("Password")
                        echoMode: TextInput.Password
                    }

                    Button {
                        enabled: password.text.length > 0
                        text: qsTr("Set")
                        onClicked: {
                            page.chat.setPassword(password.text);
                            password.clear();
                        }
                    }
                }

                Button {
                    visible: page.chat.passwordSet
                    text: qsTr("Remove password")
                    onClicked: page.chat.setPassword("")
                }
            }

            MenuSeparator {
                Layout.fillWidth: true
            }

            Label {
                text: qsTr("%n user(s) in chat", "Number of users in chat", page.chat.peers.length)
                font.bold: true
            }

            Repeater {
                model: page.chat.peers

                // Allow private messages and moderation for other peers.
                delegate: ListRow {
                    required property var modelData

                    Layout.fillWidth: true
                    leftPadding: 0
                    enabled: !modelData.self
                    text: page.describePeer(modelData)
                    onClicked: peerMenu.show(modelData, this)
                }
            }

            MenuSeparator {
                Layout.fillWidth: true
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("Leave group")
                onClicked: leaveDialog.open()
            }
        }
    }

    // Context menu for actions on another peer.
    Menu {
        id: peerMenu

        property var peer: ({})
        readonly property bool moderated: peer.role !== undefined && page.chat.canModerate(peer.role)

        function offers(role) {
            return moderated && page.chat.canGiveRole(peer.role, role);
        }

        function show(newPeer, item) {
            peer = newPeer;
            popup(item, 0, item.height);
        }

        MenuItem {
            text: qsTr("Write privately")
            onTriggered: {
                page.chat.privateTo = peerMenu.peer.publicKey;
                page.StackView.view.pop();
            }
        }

        MenuItem {
            visible: peerMenu.offers(PeerRole.Moderator)
            height: visible ? implicitHeight : 0
            text: qsTr("Make moderator")
            onTriggered: page.chat.setPeerRole(peerMenu.peer.publicKey, PeerRole.Moderator)
        }

        MenuItem {
            visible: peerMenu.offers(PeerRole.User)
            height: visible ? implicitHeight : 0
            text: peerMenu.peer.role === PeerRole.Observer ? qsTr("Let them write") : qsTr("Make regular user")
            onTriggered: page.chat.setPeerRole(peerMenu.peer.publicKey, PeerRole.User)
        }

        MenuItem {
            visible: peerMenu.offers(PeerRole.Observer)
            height: visible ? implicitHeight : 0
            text: qsTr("Make observer")
            onTriggered: page.chat.setPeerRole(peerMenu.peer.publicKey, PeerRole.Observer)
        }

        MenuItem {
            visible: peerMenu.moderated
            height: visible ? implicitHeight : 0
            text: qsTr("Remove from group")
            onTriggered: kickDialog.ask(peerMenu.peer)
        }
    }

    Dialog {
        id: kickDialog

        property var peer: ({})

        function ask(newPeer) {
            peer = newPeer;
            open();
        }

        anchors.centerIn: parent
        width: Math.min(page.width - 32, 400)
        modal: true
        // Omit the peer name because dialog titles render HTML.
        title: qsTr("Remove from group")
        onAccepted: page.chat.kick(peer.publicKey)

        ColumnLayout {
            width: parent.width

            Label {
                Layout.fillWidth: true
                text: kickDialog.peer.name ?? ""
                textFormat: Text.PlainText
                font.bold: true
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                text: page.chat.isPrivate ? qsTr("They can come back only if someone invites them.")
                                          : qsTr("They can come back with the group's ID.")
                wrapMode: Text.Wrap
            }
        }

        footer: DialogButtonBox {
            Button {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            Button {
                text: qsTr("Remove")
                flat: true
                Material.foreground: Material.color(Material.Red)
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }

    InviteDialog {
        id: inviteDialog

        chat: page.chat
    }

    LeaveDialog {
        id: leaveDialog

        kind: ChatKind.Group
        chatId: page.chatId
        onLeft: page.StackView.view.popToIndex(0)
    }
}
