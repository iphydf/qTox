// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Select a target chat for shared content.
Page {
    id: page

    property Router router: null
    property bool inSidePanel: false
    property url file
    property string text: ""

    readonly property bool isFile: file.toString().length > 0

    background: Rectangle {
        color: Theme.surface
    }

    function choose(kind, chatId) {
        if (page.isFile)
            QTox.chat(kind, chatId).sendFile(page.file);
        if (page.router) {
            page.router.replaceTop("chat", {
                kind: kind,
                chatId: chatId,
                draft: page.isFile ? "" : page.text
            });
        }
    }

    header: AppBar {
        title: qsTr("Send to")
        showBack: true
        onBackClicked: {
            if (page.router)
                page.router.pop();
            else if (page.StackView.view)
                page.StackView.view.pop();
        }
    }

    ListView {
        anchors.fill: parent
        model: QTox.chats
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        delegate: ListRow {
            id: chat

            required property int kind
            required property string chatId
            required property string name
            required property string avatarHash

            readonly property bool takes: !page.isFile || kind === ChatKind.Friend

            width: ListView.view.width
            height: takes ? 60 : 0
            visible: takes
            leftPadding: Theme.spacingLg
            rightPadding: Theme.spacingLg
            topPadding: 0
            bottomPadding: 0
            Accessible.name: name
            onClicked: page.choose(kind, chatId)

            contentItem: RowLayout {
                spacing: Theme.spacingMd

                Avatar {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    source: QTox.avatarSource(chat.kind, chat.chatId, chat.avatarHash)
                    name: chat.kind === ChatKind.Friend ? chat.name : "#"
                    seed: chat.chatId
                }

                Label {
                    Layout.fillWidth: true
                    text: chat.name
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontHeading
                    color: Theme.onSurface
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }
    }
}
