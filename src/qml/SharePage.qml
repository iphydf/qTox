// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Select a target chat for shared content.
Page {
    id: page

    // Shared file URL or prefilled message text.
    property url file
    property string text

    readonly property bool isFile: file.toString().length > 0

    function choose(kind, chatId) {
        if (page.isFile) {
            QTox.chat(kind, chatId).sendFile(page.file);
        }
        page.StackView.view.replace(page, chatPage, {
            kind: kind,
            chatId: chatId,
            draft: page.isFile ? "" : page.text
        });
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            BackButton {
                onClicked: page.StackView.view.pop()
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Send to")
                font.bold: true
            }
        }
    }

    ListView {
        anchors.fill: parent
        model: QTox.chats

        delegate: ListRow {
            id: chat

            required property int kind
            required property string chatId
            required property string name
            required property string avatarHash

            // Friends accept file transfers.
            readonly property bool takes: !page.isFile || kind === ChatKind.Friend

            width: ListView.view.width
            height: takes ? implicitHeight : 0
            visible: takes
            Accessible.name: name
            onClicked: page.choose(kind, chatId)

            contentItem: RowLayout {
                spacing: 12

                Avatar {
                    source: QTox.avatarSource(chat.kind, chat.chatId, chat.avatarHash)
                    name: chat.kind === ChatKind.Friend ? chat.name : "#"
                }

                Label {
                    Layout.fillWidth: true
                    text: chat.name
                    // Never HTML, as anyone can choose a name.
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }
    }

    Component {
        id: chatPage

        ChatPage {}
    }
}
