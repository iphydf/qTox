// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

FormPage {
    id: page

    required property string chatId
    readonly property var chat: QTox.chat(ChatKind.Group, chatId)
    readonly property bool isFounder: chat.selfRole === PeerRole.Founder

    heading: page.chat.name

    function describePeer(peer) {
        const name = peer.self ? qsTr("%1 (you)").arg(peer.name)
                               : peer.name || Theme.formatKeyShort(peer.publicKey);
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

    SectionCard {
        AppButton {
            text: qsTr("Invite friends")
            highlighted: true
            onClicked: inviteDialog.open()
        }

        AppTextField {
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
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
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
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
        }
    }

    SectionCard {
        heading: qsTr("Group ID")

        KeyDisplay {
            Layout.fillWidth: true
            key: page.chatId
            fontSize: Theme.fontMicro
        }

        Label {
            Layout.fillWidth: true
            visible: !page.isFounder
            text: page.chat.isPrivate ? qsTr("This group is private: only the friends its members invite can join.")
                                      : qsTr("This group is public: anyone with its ID can join.")
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
        }

        RowLayout {
            visible: !page.chat.isPrivate
            spacing: Theme.spacingSm

            AppButton {
                text: qsTr("Copy")
                onClicked: {
                    QTox.copyToClipboard(page.chatId);
                    QTox.notice(qsTr("Copied"));
                }
            }

            AppButton {
                visible: QTox.canShare()
                text: qsTr("Share")
                onClicked: QTox.share(page.chatId)
            }
        }
    }

    SectionCard {
        visible: page.isFounder
        heading: qsTr("Settings")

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
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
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
            currentIndex: choices.findIndex(choice => choice.value === page.chat.voiceState)
            onActivated: page.chat.setVoiceState(currentValue)
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                text: qsTr("Most people at once")
                color: Theme.onSurface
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
            color: Theme.onSurfaceVariant
            font.pixelSize: Theme.fontSecondary
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacingSm
            spacing: Theme.spacingSm

            AppTextField {
                id: password

                Layout.fillWidth: true
                Layout.topMargin: 0
                placeholderText: page.chat.passwordSet ? qsTr("New password") : qsTr("Password")
                echoMode: TextInput.Password
            }

            AppButton {
                enabled: password.text.length > 0
                text: qsTr("Set")
                onClicked: {
                    page.chat.setPassword(password.text);
                    password.clear();
                }
            }
        }

        AppButton {
            visible: page.chat.passwordSet
            text: qsTr("Remove password")
            onClicked: page.chat.setPassword("")
        }
    }

    SectionCard {
        heading: qsTr("%n user(s) in chat", "Number of users in chat", page.chat.peers.length)

        Repeater {
            model: page.chat.peers

            delegate: ListRow {
                required property var modelData

                Layout.fillWidth: true
                leftPadding: Theme.spacingXs
                rightPadding: Theme.spacingXs
                enabled: !modelData.self
                text: page.describePeer(modelData)
                onClicked: peerMenu.show(modelData, this)
            }
        }
    }

    AppButton {
        Layout.fillWidth: true
        text: qsTr("Leave group")
        destructive: true
        onClicked: leaveDialog.open()
    }

    AppMenu {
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
                if (!page.inSidePanel && page.router)
                    page.router.pop();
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

    ConfirmDialog {
        id: kickDialog

        property var peer: ({})

        function ask(newPeer) {
            peer = newPeer;
            open();
        }

        heading: qsTr("Remove from group")
        subject: peer.name ?? ""
        message: page.chat.isPrivate ? qsTr("They can come back only if someone invites them.")
                                     : qsTr("They can come back with the group's ID.")
        confirmText: qsTr("Remove")
        destructive: true
        onAccepted: page.chat.kick(peer.publicKey)
    }

    InviteDialog {
        id: inviteDialog

        chat: page.chat
    }

    LeaveDialog {
        id: leaveDialog

        kind: ChatKind.Group
        chatId: page.chatId
        onLeft: {
            if (page.router)
                page.router.popToRoot();
            else if (page.StackView.view)
                page.StackView.view.popToIndex(0);
        }
    }
}
