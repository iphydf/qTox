// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Conversation view for friends, conferences, and groups.
Page {
    id: page

    property Router router: null
    property bool inSidePanel: false
    required property int kind
    required property string chatId
    property string draft: ""

    readonly property var chat: QTox.chat(kind, chatId)
    readonly property bool isFriend: kind === ChatKind.Friend
    readonly property bool showBack: page.StackView.view ? Boolean(page.StackView.view.showBack) : true // qmllint disable missing-property

    property bool searching: false
    property int foundRow: -1

    background: Rectangle {
        color: Theme.surface
    }

    function describeDay(day) {
        const date = Date.fromLocaleDateString(Qt.locale("C"), day, "yyyy-MM-dd");
        const today = new Date();
        today.setHours(0, 0, 0, 0);
        // Round to the nearest day, because DST can shift day length.
        switch (Math.round((today - date) / (24 * 60 * 60 * 1000))) {
        case 0:
            return qsTr("Today");
        case 1:
            return qsTr("Yesterday");
        default:
            return date.toLocaleDateString(Qt.locale(), Locale.LongFormat);
        }
    }

    function subtitle() {
        if (chat.typing)
            return qsTr("typing…");
        if (isFriend) {
            if (chat.statusMessage.length > 0)
                return chat.statusMessage;
            switch (chat.status) {
            case UserStatus.Online:
                return qsTr("Online");
            case UserStatus.Away:
                return qsTr("Away");
            case UserStatus.Busy:
                return qsTr("Busy");
            default:
                return qsTr("Offline");
            }
        }
        if (chat.topic.length > 0)
            return chat.topic;
        return qsTr("%n user(s) in chat", "Number of users in chat", chat.peers.length);
    }

    function showDetails() {
        if (page.router)
            page.router.toggleDetails(page.kind, page.chatId);
    }

    function startSearch() {
        page.searching = true;
        searchField.forceActiveFocus();
        if (page.router)
            page.router.closeFirst = () => page.stopSearch();
    }

    function stopSearch() {
        page.searching = false;
        page.foundRow = -1;
        searchField.clear();
        if (page.router && page.router.closeFirst !== null)
            page.router.closeFirst = null;
    }

    function findNext(backward) {
        const from = page.foundRow < 0 ? messages.count - 1 : page.foundRow + (backward ? -1 : 1);
        if (from < 0 || from >= messages.count) {
            QTox.notice(qsTr("No more messages with it"));
            return;
        }
        page.chat.find(searchField.text, from, backward);
    }

    function send(text) {
        messages.following = true;
        if (page.chat.sendMessage(text)) {
            composer.clear();
        }
    }

    function openLink(link) {
        if (link.startsWith("tox:")) {
            if (page.router) {
                page.router.push("addFriend", {
                    startId: link.substring(4)
                });
            }
        } else {
            Qt.openUrlExternally(link);
        }
    }

    Connections {
        target: page.chat

        function onFound(row) {
            if (row < 0) {
                QTox.notice(page.foundRow < 0 ? qsTr("No messages with it") : qsTr("No more messages with it"));
                return;
            }
            page.foundRow = row;
            messages.following = false;
            messages.positionViewAtIndex(messages.count - 1 - row, ListView.Center);
        }
    }

    header: Item {
        implicitHeight: Theme.barHeight
        height: Theme.barHeight

        Rectangle {
            anchors.fill: parent
            color: Theme.surface
        }

        // In-chat search bar.
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacingXs
            anchors.rightMargin: Theme.spacingXs
            visible: page.searching
            spacing: Theme.spacingXs

            BackButton {
                onClicked: page.stopSearch()
            }

            TextField {
                id: searchField

                Layout.fillWidth: true
                placeholderText: qsTr("Search")
                color: Theme.onSurface
                onAccepted: if (searchField.text.length > 0) page.findNext(true)
                onTextChanged: page.foundRow = -1
            }

            IconButton {
                iconName: "expand_less"
                Accessible.name: qsTr("Older match")
                enabled: searchField.text.length > 0
                onClicked: page.findNext(true)
            }

            IconButton {
                iconName: "expand_more"
                Accessible.name: qsTr("Newer match")
                enabled: page.foundRow >= 0
                onClicked: page.findNext(false)
            }
        }

        // Standard chat header.
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: page.showBack ? Theme.spacingXs : Theme.spacingMd
            anchors.rightMargin: Theme.spacingXs
            visible: !page.searching
            spacing: Theme.spacingXs

            BackButton {
                visible: page.showBack
                onClicked: {
                    if (page.router)
                        page.router.pop();
                    else if (page.StackView.view)
                        page.StackView.view.pop();
                }
            }

            ItemDelegate {
                id: chatHeaderButton

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: Theme.spacingXs
                Layout.bottomMargin: Theme.spacingXs
                leftPadding: Theme.spacingXs
                rightPadding: Theme.spacingSm
                topPadding: 0
                bottomPadding: 0
                hoverEnabled: true
                Accessible.name: [page.chat.name, page.subtitle()].filter(p => p.length > 0).join(", ")
                Accessible.description: qsTr("Details")
                Accessible.onPressAction: page.showDetails()
                onClicked: page.showDetails()

                background: Rectangle {
                    radius: Theme.radiusMedium
                    color: chatHeaderButton.hovered ? Theme.hoverOverlay : "transparent"
                }

                contentItem: RowLayout {
                    spacing: Theme.spacingMd

                    Avatar {
                        Layout.preferredWidth: 38
                        Layout.preferredHeight: 38
                        Layout.alignment: Qt.AlignVCenter
                        source: page.chat.avatar
                        name: page.isFriend ? page.chat.name : "#"
                        seed: page.chatId

                        StatusDot {
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            width: 12
                            height: 12
                            visible: page.isFriend
                            border.width: 2
                            border.color: Theme.surface
                            status: page.chat.status
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 0

                        Label {
                            Layout.fillWidth: true
                            text: Theme.singleLine(page.chat.name)
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontHeading
                            font.weight: Font.DemiBold
                            color: Theme.onSurface
                            maximumLineCount: 1
                            elide: Text.ElideRight
                            Accessible.ignored: true
                        }

                        Label {
                            Layout.fillWidth: true
                            text: Theme.singleLine(page.subtitle())
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontCaption
                            font.italic: page.chat.typing
                            color: page.chat.typing ? Theme.primary : Theme.onSurfaceVariant
                            maximumLineCount: 1
                            elide: Text.ElideRight
                            Accessible.ignored: true
                        }
                    }
                }
            }

            IconButton {
                visible: page.isFriend || page.chat.audio
                enabled: (!page.isFriend || page.chat.online) && QTox.callState === CallState.None
                iconName: "call"
                Accessible.name: page.isFriend ? qsTr("Call") : qsTr("Join the call")
                onClicked: page.isFriend ? QTox.startCall(page.chatId) : QTox.joinConferenceCall(page.chatId)
            }

            IconButton {
                visible: page.isFriend
                enabled: page.chat.online && QTox.callState === CallState.None
                iconName: "videocam"
                Accessible.name: qsTr("Video call")
                onClicked: QTox.startCall(page.chatId, true)
            }

            IconButton {
                objectName: "detailsButton"
                iconName: "info"
                iconColor: (page.router && page.router.splitDetails) ? Theme.primary : Theme.onSurfaceVariant
                Accessible.name: qsTr("Details")
                onClicked: page.showDetails()
            }

            IconButton {
                objectName: "chatMenuButton"
                iconName: "more_vert"
                Accessible.name: qsTr("More options")
                onClicked: menu.open()

                AppMenu {
                    id: menu

                    x: parent.width - width
                    y: parent.height

                    MenuItem {
                        text: qsTr("Details")
                        onTriggered: page.showDetails()
                    }

                    MenuItem {
                        text: qsTr("Search")
                        onTriggered: page.startSearch()
                    }

                    MenuItem {
                        visible: !page.isFriend
                        height: visible ? implicitHeight : 0
                        text: qsTr("Leave")
                        onTriggered: leaveDialog.open()
                    }
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.outlineVariant
        }
    }

    Item {
        anchors.fill: parent

        // BottomToTop over newest-first recentMessages so index 0 is the latest message: opening a
        // huge chat never calls positionViewAtEnd() or touches row 0 of the underlying ChatModel.
        ListView {
            id: messages

            property bool following: true

            function pinToBottom() {
                if (following && !moving && !vbar.pressed)
                    positionViewAtBeginning();
            }

            anchors.fill: parent
            anchors.leftMargin: Theme.spacingMd
            anchors.rightMargin: Theme.spacingMd
            topMargin: Theme.spacingMd
            bottomMargin: Theme.spacingMd
            spacing: 0
            clip: true
            verticalLayoutDirection: ListView.BottomToTop
            model: page.chat.recentMessages
            boundsBehavior: Flickable.StopAtBounds
            onMovementEnded: following = atYEnd
            onCountChanged: pinToBottom()
            onHeightChanged: pinToBottom()
            // Re-anchor to index 0 (O(1) in BottomToTop) when a visible row resizes on load.
            onContentHeightChanged: Qt.callLater(pinToBottom)

            ScrollBar.vertical: ScrollBar {
                id: vbar

                policy: ScrollBar.AsNeeded
                onPressedChanged: if (!pressed) messages.following = messages.atYEnd
            }

            delegate: MessageBubble {
                chatKind: page.kind
                width: ListView.view.width
                highlighted: ListView.view.count - 1 - index === page.foundRow
                dayText: firstInDay && day ? page.describeDay(day) : ""
                onMenuRequested: (anchor, pos) => {
                    messageMenu.text = text;
                    messageMenu.filePath = fileStatus === "finished" ? filePath : "";
                    // Offset below or above the pointer so releasing a long-press near the bottom
                    // never immediately triggers the menu item underneath the finger.
                    const menuH = messageMenu.implicitHeight || 112;
                    const inPage = anchor.mapToItem(page, pos.x, pos.y);
                    const y = inPage.y + menuH + Theme.spacingSm > page.height
                        ? pos.y - menuH - Theme.spacingSm
                        : pos.y + Theme.spacingSm;
                    messageMenu.popup(anchor, pos.x, y);
                }
                onLinkActivated: link => page.openLink(link)
                onAcceptFile: num => page.chat.acceptFile(num)
                onPauseFile: num => page.chat.pauseFile(num)
                onCancelFile: (num, sending) => page.chat.cancelFile(num, sending)
                onOpenFile: path => QTox.openFile(path)
            }
        }

        // Empty conversation prompt.
        Label {
            anchors.centerIn: parent
            width: Math.min(parent.width - Theme.spacingXl * 2, 320)
            visible: messages.count === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontBody
            color: Theme.onSurfaceVariant
            textFormat: Text.PlainText
            text: page.isFriend ? qsTr("Say hello to %1.").arg(page.chat.name) : qsTr("No messages yet.")
        }

        // Jump-to-bottom button when scrolled up.
        RoundButton {
            id: jumpButton

            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: Theme.spacingLg
            width: 40
            height: 40
            visible: !messages.following && !messages.atYEnd && messages.count > 0
            display: AbstractButton.IconOnly
            icon.source: Theme.icon("keyboard_arrow_down")
            icon.width: 22
            icon.height: 22
            icon.color: Theme.onSurface
            Accessible.name: qsTr("Jump to latest")
            focusPolicy: Qt.NoFocus
            onClicked: {
                messages.following = true;
                messages.positionViewAtBeginning();
            }

            background: Rectangle {
                radius: width / 2
                color: Theme.surfaceContainer
                border.width: 1
                border.color: Theme.outlineVariant
            }
        }

        // Drag-and-drop files onto a friend chat on desktop.
        DropArea {
            id: dropArea

            anchors.fill: parent
            enabled: page.isFriend
            onDropped: drop => {
                if (drop.hasUrls) {
                    for (let i = 0; i < drop.urls.length; ++i)
                        page.chat.sendFile(drop.urls[i]);
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: Theme.spacingMd
            visible: dropArea.containsDrag
            radius: Theme.radiusLarge
            color: Theme.primaryContainer
            opacity: 0.85
            border.width: 2
            border.color: Theme.primary

            Label {
                anchors.centerIn: parent
                text: qsTr("Drop to send")
                font.pixelSize: Theme.fontTitle
                font.weight: Font.DemiBold
                color: Theme.onPrimaryContainer
            }
        }
    }

    footer: MessageComposer {
        id: composer

        canAttach: page.isFriend
        canWrite: page.chat.canWrite
        privateTo: page.chat.privateTo
        privateToName: page.chat.privateToName
        text: page.draft
        readOnlyReason: page.chat.selfRole === PeerRole.Observer
            ? qsTr("Observers can't write in this group.")
            : page.chat.voiceState === VoiceState.Founder
            ? qsTr("Only the founder can write to everyone in this group. You can write to someone privately from the group's details.")
            : qsTr("Only moderators can write to everyone in this group. You can write to someone privately from the group's details.")
        onSendRequested: text => page.send(text)
        onDraftChanged: text => page.chat.setDraft(text)
        onAttachRequested: filePicker.open()
        onCancelPrivateRequested: page.chat.privateTo = ""
    }

    FileDialog {
        id: filePicker

        title: qsTr("Send a file")
        onAccepted: page.chat.sendFile(selectedFile)
    }

    // Shared menu across messages to keep chat opening fast.
    AppMenu {
        id: messageMenu

        property string text: ""
        property string filePath: ""

        MenuItem {
            text: qsTr("Quote")
            onTriggered: composer.insertText(QTox.quote(messageMenu.text))
        }

        MenuItem {
            text: qsTr("Copy")
            onTriggered: QTox.copyToClipboard(messageMenu.text)
        }

        MenuItem {
            visible: messageMenu.filePath.length > 0
            height: visible ? implicitHeight : 0
            text: qsTr("Save as…")
            onTriggered: {
                fileSaver.source = messageMenu.filePath;
                fileSaver.selectedFile = messageMenu.text;
                fileSaver.open();
            }
        }

        MenuItem {
            visible: messageMenu.filePath.length > 0 && QTox.canShare()
            height: visible ? implicitHeight : 0
            text: qsTr("Share")
            onTriggered: QTox.shareFile(messageMenu.filePath)
        }
    }

    FileDialog {
        id: fileSaver

        property string source: ""

        title: qsTr("Save a file")
        fileMode: FileDialog.SaveFile
        onAccepted: QTox.saveFile(source, selectedFile)
    }

    LeaveDialog {
        id: leaveDialog

        kind: page.kind
        chatId: page.chatId
        onLeft: {
            if (page.router)
                page.router.popToRoot();
            else if (page.StackView.view)
                page.StackView.view.pop();
        }
    }
}
