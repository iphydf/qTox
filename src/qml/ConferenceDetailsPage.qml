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
    readonly property var chat: QTox.chat(ChatKind.Conference, chatId)

    heading: page.chat.name

    SectionCard {
        AppButton {
            text: qsTr("Invite friends")
            highlighted: true
            onClicked: inviteDialog.open()
        }

        AppTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Title")
            text: page.chat.name
            onEditingFinished: {
                if (text.trim() !== "" && text !== page.chat.name)
                    page.chat.setTitle(text);
            }
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Everyone in the conference sees the title and can change it.")
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
        }
    }

    SectionCard {
        heading: qsTr("%n user(s) in chat", "Number of users in chat", page.chat.peers.length)

        Repeater {
            model: page.chat.peers

            delegate: Label {
                required property var modelData

                Layout.fillWidth: true
                text: Theme.singleLine(modelData.self ? qsTr("%1 (you)").arg(modelData.name)
                                                      : modelData.name || Theme.formatKeyShort(modelData.publicKey))
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontBody
                color: Theme.onSurface
                maximumLineCount: 1
                elide: Text.ElideRight
            }
        }
    }

    AppButton {
        Layout.fillWidth: true
        text: qsTr("Leave conference")
        destructive: true
        onClicked: leaveDialog.open()
    }

    InviteDialog {
        id: inviteDialog

        chat: page.chat
    }

    LeaveDialog {
        id: leaveDialog

        kind: ChatKind.Conference
        chatId: page.chatId
        onLeft: {
            if (page.router)
                page.router.popToRoot();
            else if (page.StackView.view)
                page.StackView.view.popToIndex(0);
        }
    }
}
