// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Main chat list matching kTox and hTox: drawer menu + self profile/status header, inline friend
// request and invite cards, rounded-pill active selection on wide screens, right-click/long-press
// row menu, welcome empty state, and a "+" FAB to add a friend or group.
Page {
    id: page

    required property Router router
    property bool wide: false
    property bool searching: false

    signal openDrawerRequested

    readonly property int totalPending: QTox.friendRequestCount + QTox.inviteCount
    // Show inline cards for 1-2 pending items; collapse to a single summary banner for 3+ so a
    // spam flood cannot bury the chat list or instantiate unbounded Repeater delegates.
    readonly property bool showInlinePending: QTox.chatFilter.length === 0 && totalPending > 0
                                              && totalPending <= 2
    readonly property bool isEmpty: list.count === 0 && totalPending === 0
                                    && QTox.chatFilter.length === 0

    background: Rectangle {
        color: Theme.surface
    }

    Component.onDestruction: QTox.chatFilter = ""

    function startSearch() {
        page.searching = true;
        searchField.forceActiveFocus();
        page.router.closeFirst = () => page.stopSearch();
    }

    function stopSearch() {
        page.searching = false;
        searchField.clear();
        if (page.router.closeFirst !== null)
            page.router.closeFirst = null;
    }

    function scrollToTop() {
        list.positionViewAtBeginning();
    }

    function connectionText() {
        if (!QTox.online)
            return qsTr("Connecting…");
        switch (QTox.selfStatus) {
        case UserStatus.Away:
            return qsTr("Away");
        case UserStatus.Busy:
            return qsTr("Busy");
        default:
            return qsTr("Online");
        }
    }

    // Format a timestamp as a time today or a date otherwise.
    function describeTime(time) {
        const today = new Date();
        today.setHours(0, 0, 0, 0);
        return time >= today ? time.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
                             : time.toLocaleDateString(Qt.locale(), Locale.ShortFormat);
    }

    header: Item {
        implicitHeight: Theme.barHeight
        height: Theme.barHeight

        Rectangle {
            anchors.fill: parent
            color: Theme.surface
        }

        // Search mode header.
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacingXs
            anchors.rightMargin: Theme.spacingSm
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
                onTextChanged: QTox.chatFilter = text
            }

            IconButton {
                visible: searchField.text.length > 0
                iconName: "close"
                Accessible.name: qsTr("Clear search")
                onClicked: searchField.clear()
            }
        }

        // Default header: menu button, self avatar/name/status selector, search button.
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacingXs
            anchors.rightMargin: Theme.spacingXs
            visible: !page.searching
            spacing: Theme.spacingXs

            IconButton {
                iconName: "menu"
                iconColor: Theme.onSurface
                Accessible.name: qsTr("Menu")
                onClicked: page.openDrawerRequested()
            }

            ItemDelegate {
                id: selfStatusButton

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: Theme.spacingXs
                Layout.bottomMargin: Theme.spacingXs
                leftPadding: Theme.spacingXs
                rightPadding: Theme.spacingSm
                topPadding: 0
                bottomPadding: 0
                hoverEnabled: true
                Accessible.role: Accessible.Button
                Accessible.name: [selfName.text, selfStatus.description].join(", ")
                Accessible.description: qsTr("Change your status")
                Accessible.onPressAction: statusMenu.open()
                onClicked: statusMenu.open()

                background: Rectangle {
                    radius: Theme.radiusMedium
                    color: selfStatusButton.hovered ? Theme.hoverOverlay : "transparent"
                }

                contentItem: RowLayout {
                    spacing: Theme.spacingMd

                    Avatar {
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                        Layout.alignment: Qt.AlignVCenter
                        source: QTox.selfAvatar
                        name: QTox.selfName || "qTox"
                        seed: QTox.selfId

                        StatusDot {
                            id: selfStatus

                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            width: 12
                            height: 12
                            border.width: 2
                            border.color: Theme.surface
                            status: QTox.online ? QTox.selfStatus : UserStatus.Offline
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 0

                        Label {
                            id: selfName

                            Layout.fillWidth: true
                            text: Theme.singleLine(QTox.selfName) || "qTox"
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
                            text: page.connectionText()
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontCaption
                            color: Theme.onSurfaceVariant
                            maximumLineCount: 1
                            elide: Text.ElideRight
                            Accessible.ignored: true
                        }
                    }
                }

                AppMenu {
                    id: statusMenu

                    y: parent.height

                    component StatusItem: MenuItem {
                        id: statusItem

                        required property int status
                        readonly property bool selected: QTox.selfStatus === status

                        implicitHeight: 44
                        leftPadding: Theme.spacingLg
                        rightPadding: Theme.spacingLg
                        Accessible.role: Accessible.RadioButton
                        Accessible.checked: selected
                        onTriggered: QTox.selfStatus = status

                        contentItem: RowLayout {
                            spacing: Theme.spacingMd

                            StatusDot {
                                Layout.alignment: Qt.AlignVCenter
                                status: statusItem.status
                            }

                            Label {
                                Layout.fillWidth: true
                                text: statusItem.text
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontBody
                                font.weight: statusItem.selected ? Font.DemiBold : Font.Normal
                                color: statusItem.selected ? Theme.primary : Theme.onSurface
                                verticalAlignment: Text.AlignVCenter
                                maximumLineCount: 1
                                elide: Text.ElideRight
                                Accessible.ignored: true
                            }

                            Rectangle {
                                Layout.alignment: Qt.AlignVCenter
                                Layout.preferredWidth: 18
                                Layout.preferredHeight: 18
                                radius: 9
                                color: "transparent"
                                border.width: 2
                                border.color: statusItem.selected ? Theme.primary : Theme.onSurfaceVariant

                                Rectangle {
                                    anchors.centerIn: parent
                                    width: 10
                                    height: 10
                                    radius: 5
                                    visible: statusItem.selected
                                    color: Theme.primary
                                }
                            }
                        }
                    }

                    StatusItem {
                        status: UserStatus.Online
                        text: qsTr("Online")
                    }

                    StatusItem {
                        status: UserStatus.Away
                        text: qsTr("Away")
                    }

                    StatusItem {
                        status: UserStatus.Busy
                        text: qsTr("Busy")
                    }

                    MenuSeparator {}

                    MenuItem {
                        text: qsTr("Your Tox ID")
                        onTriggered: page.router.show("toxId")
                    }

                    MenuItem {
                        text: qsTr("Settings")
                        onTriggered: page.router.show("settings")
                    }
                }
            }

            IconButton {
                iconName: "search"
                iconColor: Theme.onSurface
                Accessible.name: qsTr("Search")
                onClicked: page.startSearch()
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

    ListView {
        id: list

        anchors.fill: parent
        visible: !page.isEmpty
        model: QTox.foundChats
        clip: true
        topMargin: Theme.spacingXs
        // Leave room under the last row so the FAB does not cover it.
        bottomMargin: 88
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        // Inline friend request and invite cards for 1-2 items; collapsed banner for 3+.
        header: ColumnLayout {
            width: list.width
            spacing: Theme.spacingSm
            visible: QTox.chatFilter.length === 0 && page.totalPending > 0

            // Collapsed summary banner when 3 or more requests/invites are pending.
            ItemDelegate {
                id: pendingBanner

                Layout.fillWidth: true
                Layout.leftMargin: Theme.spacingMd
                Layout.rightMargin: Theme.spacingMd
                Layout.topMargin: Theme.spacingXs
                visible: QTox.chatFilter.length === 0 && page.totalPending > 2
                implicitHeight: 52
                leftPadding: Theme.spacingLg
                rightPadding: Theme.spacingMd
                topPadding: 0
                bottomPadding: 0
                hoverEnabled: true
                Accessible.name: qsTr("Requests (%n)", "", page.totalPending)
                Accessible.onPressAction: page.router.show("requests")
                onClicked: page.router.show("requests")

                background: Rectangle {
                    radius: Theme.radiusMedium
                    color: pendingBanner.down ? Theme.secondaryContainer : Theme.primaryContainer
                }

                contentItem: RowLayout {
                    spacing: Theme.spacingMd

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Requests and invites (%n)", "", page.totalPending)
                        textFormat: Text.PlainText
                        font.pixelSize: Theme.fontBody
                        font.weight: Font.DemiBold
                        color: Theme.onPrimaryContainer
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }

                    Label {
                        text: qsTr("View")
                        textFormat: Text.PlainText
                        font.pixelSize: Theme.fontSecondary
                        font.weight: Font.Medium
                        color: Theme.primary
                        Accessible.ignored: true
                    }
                }
            }

            Repeater {
                // Unbind the model when collapsed so Repeater creates zero delegates.
                model: page.showInlinePending ? QTox.friendRequests : null

                delegate: Rectangle {
                    id: reqCard

                    required property string publicKey
                    required property string message

                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingMd
                    Layout.rightMargin: Theme.spacingMd
                    Layout.topMargin: Theme.spacingXs
                    implicitHeight: reqCol.implicitHeight + Theme.spacingLg * 2
                    radius: Theme.radiusMedium
                    color: Theme.primaryContainer

                    ColumnLayout {
                        id: reqCol

                        anchors {
                            left: parent.left
                            right: parent.right
                            top: parent.top
                            margins: Theme.spacingLg
                        }
                        spacing: Theme.spacingSm

                        RowLayout {
                            spacing: Theme.spacingMd

                            Avatar {
                                Layout.preferredWidth: 36
                                Layout.preferredHeight: 36
                                name: "?"
                                seed: reqCard.publicKey
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Label {
                                    Layout.fillWidth: true
                                    text: qsTr("Friend request")
                                    font.pixelSize: Theme.fontSecondary
                                    font.weight: Font.DemiBold
                                    color: Theme.onPrimaryContainer
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: Theme.formatKeyShort(reqCard.publicKey)
                                    textFormat: Text.PlainText
                                    font.family: "monospace"
                                    font.pixelSize: Theme.fontMicro
                                    color: Theme.onPrimaryContainer
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            visible: reqCard.message.trim().length > 0
                            text: reqCard.message
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontSecondary
                            color: Theme.onPrimaryContainer
                            wrapMode: Text.Wrap
                        }

                        RowLayout {
                            Layout.alignment: Qt.AlignRight
                            spacing: Theme.spacingSm

                            AppButton {
                                text: qsTr("Reject")
                                flat: true
                                Material.foreground: Theme.onPrimaryContainer
                                onClicked: QTox.rejectFriendRequest(reqCard.publicKey)
                            }

                            AppButton {
                                text: qsTr("Accept")
                                highlighted: true
                                onClicked: QTox.acceptFriendRequest(reqCard.publicKey)
                            }
                        }
                    }
                }
            }

            Repeater {
                model: page.showInlinePending ? QTox.invites : null

                delegate: Rectangle {
                    id: invCard

                    required property string inviteId
                    required property int kind
                    required property string friendName
                    required property string name

                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingMd
                    Layout.rightMargin: Theme.spacingMd
                    Layout.topMargin: Theme.spacingXs
                    implicitHeight: invCol.implicitHeight + Theme.spacingLg * 2
                    radius: Theme.radiusMedium
                    color: Theme.primaryContainer

                    ColumnLayout {
                        id: invCol

                        anchors {
                            left: parent.left
                            right: parent.right
                            top: parent.top
                            margins: Theme.spacingLg
                        }
                        spacing: Theme.spacingSm

                        RowLayout {
                            spacing: Theme.spacingMd

                            Avatar {
                                Layout.preferredWidth: 36
                                Layout.preferredHeight: 36
                                name: "#"
                                seed: invCard.inviteId
                            }

                            Label {
                                Layout.fillWidth: true
                                text: invCard.kind === ChatKind.Group
                                    ? qsTr("%1 invites you to the group %2.").replace(/%[12]/g, m => m === "%1" ? invCard.friendName : invCard.name)
                                    : qsTr("%1 invites you to a conference.").arg(invCard.friendName)
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontSecondary
                                font.weight: Font.Medium
                                color: Theme.onPrimaryContainer
                                wrapMode: Text.Wrap
                            }
                        }

                        RowLayout {
                            Layout.alignment: Qt.AlignRight
                            spacing: Theme.spacingSm

                            AppButton {
                                text: qsTr("Decline")
                                flat: true
                                Material.foreground: Theme.onPrimaryContainer
                                onClicked: QTox.rejectInvite(invCard.inviteId)
                            }

                            AppButton {
                                text: qsTr("Join")
                                highlighted: true
                                onClicked: {
                                    if (invCard.kind === ChatKind.Group)
                                        joinInviteDialog.ask(invCard.inviteId, invCard.name);
                                    else
                                        QTox.acceptInvite(invCard.inviteId);
                                }
                            }
                        }
                    }
                }
            }
        }

        delegate: Item {
            id: chat

            required property int kind
            required property string chatId
            required property string name
            required property string statusMessage
            required property string topic
            required property bool online
            required property int status
            required property string lastMessage
            required property string lastSender
            required property bool lastIsSelf
            required property bool typing
            required property date lastTime
            required property int unread
            required property string avatarHash

            readonly property bool isMultiUser: kind !== ChatKind.Friend
            readonly property bool selected: page.wide && page.router.isChatSelected(kind, chatId)
            readonly property color rowBg: selected ? Theme.secondaryContainer
                : (rowButton.down ? Theme.surfaceHigh
                   : (rowButton.hovered ? Theme.hoverOverlay : "transparent"))

            readonly property string preview: {
                if (typing)
                    return qsTr("typing…");
                if (lastMessage.length === 0)
                    return kind === ChatKind.Group ? topic : statusMessage;
                if (lastIsSelf)
                    return qsTr("You: %1").arg(lastMessage);
                if (isMultiUser && lastSender.length > 0)
                    return qsTr("%1: %2").replace(/%[12]/g, m => m === "%1" ? lastSender : lastMessage);
                return lastMessage;
            }

            width: ListView.view.width
            height: 68

            ItemDelegate {
                id: rowButton

                property bool suppressClick: false

                anchors {
                    fill: parent
                    leftMargin: Theme.spacingSm
                    rightMargin: Theme.spacingSm
                    topMargin: 2
                    bottomMargin: 2
                }
                leftPadding: Theme.spacingMd
                rightPadding: Theme.spacingMd
                topPadding: 0
                bottomPadding: 0
                hoverEnabled: true
                Accessible.role: Accessible.ListItem
                Accessible.name: [Theme.singleLine(chat.name), chat.isMultiUser ? "" : dot.description,
                                  chat.unread > 0 ? qsTr("%n unread", "", chat.unread) : "",
                                  Theme.singleLine(chat.preview), time.text].filter(p => p.length > 0).join(", ")
                Accessible.onPressAction: page.router.openChat(chat.kind, chat.chatId)
                onPressed: suppressClick = false
                onClicked: {
                    if (!suppressClick)
                        page.router.openChat(chat.kind, chat.chatId);
                }

                TapHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    acceptedButtons: Qt.RightButton
                    onTapped: point => rowMenu.show(chat.kind, chat.chatId, chat.name, rowButton, point.position)
                }

                TapHandler {
                    acceptedButtons: Qt.LeftButton
                    onLongPressed: {
                        rowButton.suppressClick = true;
                        rowMenu.show(chat.kind, chat.chatId, chat.name, rowButton, point.position);
                    }
                }

                background: Rectangle {
                    radius: Theme.radiusLarge
                    color: chat.rowBg
                }

                contentItem: RowLayout {
                    spacing: Theme.spacingMd

                    Avatar {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        source: QTox.avatarSource(chat.kind, chat.chatId, chat.avatarHash)
                        name: chat.isMultiUser ? "#" : chat.name
                        seed: chat.chatId

                        StatusDot {
                            id: dot

                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            width: 13
                            height: 13
                            visible: !chat.isMultiUser
                            border.width: 2
                            border.color: chat.selected ? Theme.secondaryContainer : Theme.surface
                            status: chat.status
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 2

                        RowLayout {
                            spacing: Theme.spacingXs

                            Label {
                                Layout.fillWidth: true
                                text: Theme.singleLine(chat.name)
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontHeading
                                font.weight: chat.unread > 0 || chat.selected ? Font.DemiBold : Font.Normal
                                color: chat.selected ? Theme.onSecondaryContainer : Theme.onSurface
                                maximumLineCount: 1
                                elide: Text.ElideRight
                                Accessible.ignored: true
                            }

                            Label {
                                id: time

                                visible: !isNaN(chat.lastTime)
                                text: visible ? page.describeTime(chat.lastTime) : ""
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontCaption
                                color: chat.unread > 0 ? Theme.primary
                                    : (chat.selected ? Theme.onSecondaryContainer : Theme.onSurfaceVariant)
                                Accessible.ignored: true
                            }
                        }

                        RowLayout {
                            visible: chat.preview.length > 0 || chat.unread > 0
                            spacing: Theme.spacingXs

                            Label {
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: Theme.singleLine(chat.preview)
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontBody
                                color: chat.typing ? Theme.primary
                                    : (chat.selected ? Theme.onSecondaryContainer : Theme.onSurfaceVariant)
                                maximumLineCount: 1
                                elide: Text.ElideRight
                                Accessible.ignored: true
                            }

                            Label {
                                Layout.preferredWidth: Math.max(implicitWidth, implicitHeight)
                                visible: chat.unread > 0
                                topPadding: 2
                                bottomPadding: 2
                                leftPadding: 6
                                rightPadding: 6
                                horizontalAlignment: Text.AlignHCenter
                                text: chat.unread
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontMicro
                                font.bold: true
                                color: Theme.onPrimary
                                Accessible.ignored: true

                                background: Rectangle {
                                    radius: height / 2
                                    color: Theme.primary
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Search empty state.
    Label {
        anchors.centerIn: parent
        width: parent.width - Theme.spacingXl * 2
        visible: list.count === 0 && QTox.chatFilter.length > 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        font.pixelSize: Theme.fontBody
        color: Theme.onSurfaceVariant
        text: qsTr("No chats with that name.")
    }

    // Welcome empty state (matching kTox and hTox).
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.spacingXl * 2, 320)
        visible: page.isEmpty
        spacing: Theme.spacingSm

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("No chats yet")
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
            color: Theme.onSurface
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontBody
            color: Theme.onSurfaceVariant
            text: qsTr("Add a friend by Tox ID or share your own.")
        }

        AppButton {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.spacingMd
            text: qsTr("Add friend")
            highlighted: true
            onClicked: page.router.show("add")
        }

        AppButton {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Your Tox ID")
            flat: true
            onClicked: page.router.show("toxId")
        }
    }

    // Floating action button to add a friend, create a group/conference, or join a group.
    RoundButton {
        id: fab

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.spacingLg
        width: 56
        height: 56
        radius: Theme.radiusLarge
        display: AbstractButton.IconOnly
        icon.source: Theme.icon("add")
        icon.width: 24
        icon.height: 24
        icon.color: Theme.onPrimaryContainer
        Accessible.name: qsTr("New chat")
        Material.elevation: 3
        onClicked: page.router.show("add")

        background: Rectangle {
            radius: Theme.radiusLarge
            color: fab.down ? Theme.secondaryContainer : Theme.primaryContainer
        }
    }

    // Shared context menu for chat rows (right-click or long-press).
    AppMenu {
        id: rowMenu

        property int kind: ChatKind.Friend
        property string chatId: ""
        property string chatName: ""

        function show(k, id, name, item, pos) {
            kind = k;
            chatId = id;
            chatName = name;
            popup(item, pos);
        }

        MenuItem {
            text: qsTr("Details")
            onTriggered: {
                page.router.openChat(rowMenu.kind, rowMenu.chatId);
                page.router.openDetails(rowMenu.kind, rowMenu.chatId);
            }
        }

        MenuItem {
            visible: rowMenu.kind !== ChatKind.Friend
            height: visible ? implicitHeight : 0
            text: qsTr("Leave")
            onTriggered: leaveDialog.open()
        }
    }

    LeaveDialog {
        id: leaveDialog

        kind: rowMenu.kind
        chatId: rowMenu.chatId
        onLeft: {
            if (page.router.isChatSelected(rowMenu.kind, rowMenu.chatId))
                page.router.popToRoot();
        }
    }

    JoinGroupDialog {
        id: joinInviteDialog
    }
}
