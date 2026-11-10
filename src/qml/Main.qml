// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: window

    // Responsive breakpoints matching kTox/hTox (2 panes at 720) plus an optional 3rd details
    // panel on wide desktop windows (1100).
    readonly property bool wide: width >= Theme.twoPaneWidth
    readonly property bool superWide: width >= Theme.threePaneWidth

    // Dedicated full-screen call view; back minimizes it to the top CallBar.
    property bool callMinimized: false
    readonly property bool hasCall: QTox.callState !== CallState.None
    readonly property bool callFullscreen: hasCall && !callMinimized

    // Currently synced route keys in detailStack.
    property var renderedKeys: []
    property var lastShownChat: null

    width: Qt.platform.os === "android" ? 420 : 1000
    height: Qt.platform.os === "android" ? 760 : 700
    minimumWidth: 360
    minimumHeight: 480
    visible: true
    color: Theme.surface
    // Draw behind system bars while Qt insets the content.
    flags: Qt.Window | Qt.ExpandedClientAreaHint
    title: "qTox"
    Material.theme: Theme.dark ? Material.Dark : Material.Light
    Material.accent: Theme.primary
    Material.primary: Theme.primary
    Material.background: Theme.surface
    Material.foreground: Theme.onSurface

    onHasCallChanged: {
        if (!hasCall)
            callMinimized = false;
    }

    onCallFullscreenChanged: syncActiveChat()

    Component.onCompleted: {
        QTox.installBackKeyFilter(window);
        if (QTox.loggedIn)
            handleOpenRequest();
    }

    // Close popup/call/drawer/page/search, or background the app on Android.
    function goBack() {
        if (QTox.closeTopPopup()) {
            return true;
        }
        if (callFullscreen) {
            callMinimized = true;
            return true;
        }
        if (drawer.opened) {
            drawer.close();
            return true;
        }
        if (navRouter.back()) {
            return true;
        }
        if (friendsPane && friendsPane.searching) {
            friendsPane.stopSearch();
            return true;
        }
        if (Qt.platform.os === "android") {
            QTox.moveToBack();
            return true;
        }
        return false;
    }

    function urlFor(page) {
        switch (page) {
        case "friendDetails":
            return "qrc:/qt/qml/qTox/FriendDetailsPage.qml";
        case "groupDetails":
            return "qrc:/qt/qml/qTox/GroupDetailsPage.qml";
        case "conferenceDetails":
            return "qrc:/qt/qml/qTox/ConferenceDetailsPage.qml";
        default:
            return "";
        }
    }

    function componentFor(page) {
        switch (page) {
        case "chat":
            return chatPageComponent;
        case "friendDetails":
            return friendDetailsComponent;
        case "groupDetails":
            return groupDetailsComponent;
        case "conferenceDetails":
            return conferenceDetailsComponent;
        case "add":
            return addPageComponent;
        case "addFriend":
            return addFriendComponent;
        case "requests":
            return requestsComponent;
        case "settings":
            return settingsComponent;
        case "toxId":
            return toxIdComponent;
        case "about":
            return aboutComponent;
        case "share":
            return shareComponent;
        default:
            return null;
        }
    }

    function makeProps(route, isSidePanel) {
        const p = Object.assign({}, route.props || {});
        p.router = navRouter;
        p.inSidePanel = isSidePanel;
        return p;
    }

    function clearDetailStack() {
        if (detailStack.depth > 0) {
            // Finish any in-flight transition before clearing so StackView.busy cannot stay true.
            detailStack.replace(null, emptyPageComponent, {}, StackView.Immediate);
            detailStack.clear(StackView.Immediate);
        }
        renderedKeys = [];
    }

    function syncDetailStack() {
        if (!QTox.loggedIn) {
            clearDetailStack();
            return;
        }
        const routes = navRouter.mainRoutes;
        const nextKeys = routes.map(r => navRouter.routeKey(r));
        const prevKeys = renderedKeys;
        const transition = window.wide ? StackView.Immediate : StackView.PushTransition;
        const popTransition = window.wide ? StackView.Immediate : StackView.PopTransition;

        if (nextKeys.length === 0) {
            clearDetailStack();
            return;
        }

        // Check common prefix.
        let common = 0;
        while (common < prevKeys.length && common < nextKeys.length && prevKeys[common] === nextKeys[common]) {
            ++common;
        }

        if (common === prevKeys.length && nextKeys.length === prevKeys.length) {
            return;
        }

        if (common === prevKeys.length && nextKeys.length > prevKeys.length) {
            for (let i = common; i < routes.length; ++i) {
                const comp = componentFor(routes[i].page);
                if (comp) {
                    const tr = (i === routes.length - 1) ? transition : StackView.Immediate;
                    detailStack.push(comp, makeProps(routes[i], false), tr);
                }
            }
        } else if (common === nextKeys.length && nextKeys.length < prevKeys.length) {
            detailStack.pop(detailStack.get(nextKeys.length - 1), popTransition);
        } else {
            const firstComp = componentFor(routes[0].page);
            if (firstComp) {
                detailStack.replace(null, firstComp, makeProps(routes[0], false), StackView.Immediate);
                for (let i = 1; i < routes.length; ++i) {
                    const comp = componentFor(routes[i].page);
                    if (comp) {
                        detailStack.push(comp, makeProps(routes[i], false), StackView.Immediate);
                    }
                }
            }
        }
        renderedKeys = nextKeys;
    }

    function syncActiveChat() {
        const next = (QTox.loggedIn && !callFullscreen) ? navRouter.activeChat : null;
        const prev = lastShownChat;
        const same = (prev === null && next === null)
                     || (prev !== null && next !== null && prev.kind === next.kind && prev.chatId === next.chatId);
        if (same)
            return;
        if (prev !== null)
            QTox.hidingChat(prev.kind, prev.chatId);
        lastShownChat = next;
        if (next !== null)
            QTox.showingChat(next.kind, next.chatId);
    }

    function handleOpenRequest() {
        if (!QTox.loggedIn)
            return;
        const request = QTox.takeOpenRequest();
        if (request.page === undefined)
            return;
        if (request.page === "chat") {
            navRouter.openChat(request.kind, request.chatId);
        } else if (request.page === "share") {
            navRouter.show("share", {
                file: request.file,
                text: request.text
            });
        } else if (QTox.friendRequestCount + QTox.inviteCount > 2) {
            navRouter.show("requests");
        } else {
            // 1-2 requests/invites are shown inline at the top of the chat list.
            navRouter.popToRoot();
            if (friendsPane)
                friendsPane.scrollToTop();
        }
    }

    // Handle Android back button and desktop keyboard shortcuts.
    Shortcut {
        sequence: "Back"
        onActivated: window.goBack()
    }

    Shortcut {
        sequence: "Escape"
        enabled: !QTox.hasOpenPopup && (window.callFullscreen || drawer.opened
                                        || !navRouter.atRoot || navRouter.closeFirst !== null
                                        || (QTox.loggedIn && friendsPane && friendsPane.searching))
        onActivated: window.goBack()
    }

    Shortcut {
        sequence: "Ctrl+K"
        enabled: QTox.loggedIn && !window.callFullscreen
        onActivated: {
            if (friendsPane) {
                if (!window.wide)
                    navRouter.popToRoot();
                friendsPane.startSearch();
            }
        }
    }

    Shortcut {
        sequence: "Ctrl+F"
        enabled: QTox.loggedIn && !window.callFullscreen
        onActivated: {
            if (detailStack.currentItem && typeof detailStack.currentItem.startSearch === "function") { // qmllint disable missing-property
                detailStack.currentItem.startSearch(); // qmllint disable missing-property
            } else if (friendsPane) {
                friendsPane.startSearch();
            }
        }
    }

    onClosing: close => close.accepted = !window.goBack()

    Router {
        id: navRouter
        objectName: "router"

        superWide: window.superWide
        onMainRoutesChanged: window.syncDetailStack()
        onActiveChatChanged: window.syncActiveChat()
        onSideDetailsRouteChanged: {
            const route = navRouter.sideDetailsRoute;
            if (!route) {
                detailsLoader.setSource("");
            } else {
                const url = window.urlFor(route.page);
                if (url.length > 0) {
                    detailsLoader.setSource(url, window.makeProps(route, true));
                }
            }
        }
    }

    Connections {
        target: QTox

        function onLoggedInChanged() {
            drawer.close();
            if (friendsPane && friendsPane.searching)
                friendsPane.stopSearch();
            else
                QTox.chatFilter = "";
            navRouter.waitingForKind = -1;
            navRouter.popToRoot();
            window.callMinimized = false;
            window.syncDetailStack();
            window.syncActiveChat();
            if (QTox.loggedIn) {
                navRouter.preferredLoginProfile = "";
                navRouter.pendingAutoSwitchProfile = "";
                window.handleOpenRequest();
            } else if (navRouter.pendingAutoSwitchProfile.length > 0) {
                const next = navRouter.pendingAutoSwitchProfile;
                navRouter.pendingAutoSwitchProfile = "";
                Qt.callLater(() => QTox.loadProfile(next, "", true));
            }
        }

        function onOpenRequested() {
            window.handleOpenRequest();
        }

        function onChatAdded(kind, id) {
            if (kind !== navRouter.waitingForKind)
                return;
            navRouter.waitingForKind = -1;
            navRouter.openChat(kind, id);
        }

        function onError(title, text) {
            navRouter.waitingForKind = -1;
            // Service messages are trusted text despite the lint warning.
            errorDialog.title = title; // qmllint disable Plugin.qTox.untrusted-text
            errorDialog.text = text;
            errorDialog.open();
        }

        function onNotice(text) {
            notice.show(text, 2200);
        }
    }

    AppDrawer {
        id: drawer

        router: navRouter
        safeTop: SystemInsets.top
        safeBottom: SystemInsets.bottom
        interactive: QTox.loggedIn && !window.callFullscreen && (drawer.opened || (!window.wide && navRouter.atRoot))
    }

    // Persistent slim call banner when a call is minimized.
    CallBar {
        id: callBar

        x: SystemInsets.left
        y: SystemInsets.top
        width: window.width - SystemInsets.left - SystemInsets.right
        visible: window.hasCall && window.callMinimized
        z: 2
        onExpandRequested: window.callMinimized = false
    }

    // Main inset-aware content area (matches TestPages::systemInsets expectations).
    Item {
        id: contentArea
        objectName: "contentArea"

        anchors.fill: parent
        anchors.leftMargin: SystemInsets.left
        anchors.topMargin: SystemInsets.top + (callBar.visible ? callBar.height : 0)
        anchors.rightMargin: SystemInsets.right
        anchors.bottomMargin: SystemInsets.bottom

        // Startup spinner before ToxService connects.
        Item {
            anchors.fill: parent
            visible: !QTox.connected

            BusyIndicator {
                anchors.centerIn: parent
                running: parent.visible
            }
        }

        // Login / create profile page when logged out.
        Loader {
            id: loginLoader
            objectName: "loginLoader"

            anchors.fill: parent
            active: QTox.connected && !QTox.loggedIn
            sourceComponent: LoginPage {
                preferredProfile: navRouter.preferredLoginProfile
            }
        }

        // Logged-in adaptive workspace (1, 2, or 3 panes).
        Item {
            id: workspace

            anchors.fill: parent
            visible: QTox.connected && QTox.loggedIn

            // Persistent chat list so scroll position and search survive narrow <-> wide resizes.
            FriendsPage {
                id: friendsPane
                objectName: "friendsPage"

                router: navRouter
                wide: window.wide
                x: 0
                y: 0
                width: window.wide ? Theme.listWidth : parent.width
                height: parent.height
                visible: window.wide || detailStack.depth === 0 || detailStack.busy
                onOpenDrawerRequested: drawer.open()
            }

            // Divider between chat list and detail pane.
            Rectangle {
                visible: window.wide
                x: Theme.listWidth
                y: 0
                width: 1
                height: parent.height
                color: Theme.outlineVariant
            }

            // Placeholder shown on wide screens when no chat or page is open.
            Item {
                visible: window.wide && detailStack.depth === 0
                x: Theme.listWidth + 1
                y: 0
                width: parent.width - Theme.listWidth - 1
                height: parent.height

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: Theme.spacingMd

                    AppLogo {
                        Layout.alignment: Qt.AlignHCenter
                        iconSize: 60
                        badgeSize: 80
                        iconOpacity: 0.9
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: "qTox"
                        font.pixelSize: Theme.fontDisplay
                        font.weight: Font.DemiBold
                        color: Theme.primary
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: friendsPane.isEmpty ? qsTr("Add a friend or create a group to start chatting.")
                                                  : qsTr("Pick a chat on the left.")
                        font.pixelSize: Theme.fontBody
                        color: Theme.onSurfaceVariant
                    }
                }
            }

            // Primary detail StackView.
            StackView {
                id: detailStack
                objectName: "detailStack"

                x: window.wide ? Theme.listWidth + 1 : 0
                y: 0
                width: (window.wide ? parent.width - Theme.listWidth - 1 : parent.width)
                       - (detailsLoader.visible ? Theme.detailsWidth + 1 : 0)
                height: parent.height
                visible: depth > 0 || busy
                clip: true

                // Keep a single wide-pane flag accessible from pushed pages via StackView.
                readonly property bool isWide: window.wide
                readonly property bool showBack: !window.wide || depth > 1
            }

            // Divider before the optional third-pane details panel.
            Rectangle {
                visible: detailsLoader.visible
                x: detailStack.x + detailStack.width
                y: 0
                width: 1
                height: parent.height
                color: Theme.outlineVariant
            }

            // Optional third-pane details panel on wide desktops (>= 1100 px).
            Loader {
                id: detailsLoader
                objectName: "detailsLoader"

                x: parent.width - Theme.detailsWidth
                y: 0
                width: Theme.detailsWidth
                height: parent.height
                visible: navRouter.splitDetails && status === Loader.Ready
                clip: true
            }
        }
    }

    // Dedicated full-screen call view.
    Loader {
        anchors.fill: parent
        z: 3
        active: window.callFullscreen
        sourceComponent: CallPage {
            topInset: SystemInsets.top
            bottomInset: SystemInsets.bottom
            onMinimizeRequested: window.callMinimized = true
        }
    }

    // Transient toast messages.
    ToolTip {
        id: notice

        x: (window.width - width) / 2
        y: window.height - window.bottomPadding - SystemInsets.bottom - height - 48
        padding: Theme.spacingMd

        background: Rectangle {
            radius: Theme.radiusPill
            color: Theme.dark ? Theme.surfaceHighest : Theme.onSurface
        }

        // Never HTML, as notices can contain names.
        contentItem: Label {
            text: notice.text
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSecondary
            color: Theme.dark ? Theme.onSurface : Theme.surface
        }
    }

    AppDialog {
        id: errorDialog

        property alias text: errorText.text

        Label {
            id: errorText

            Layout.fillWidth: true
            // Never HTML, as errors can name files and profiles.
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.onSurface
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("OK")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }

    // Route components (centralized so pages don't duplicate Component blocks).
    Component {
        id: emptyPageComponent
        Item {}
    }
    Component {
        id: chatPageComponent
        ChatPage {}
    }
    Component {
        id: friendDetailsComponent
        FriendDetailsPage {}
    }
    Component {
        id: groupDetailsComponent
        GroupDetailsPage {}
    }
    Component {
        id: conferenceDetailsComponent
        ConferenceDetailsPage {}
    }
    Component {
        id: addPageComponent
        AddPage {}
    }
    Component {
        id: addFriendComponent
        AddFriendPage {}
    }
    Component {
        id: requestsComponent
        RequestsPage {}
    }
    Component {
        id: settingsComponent
        SettingsPage {}
    }
    Component {
        id: toxIdComponent
        ToxIdPage {}
    }
    Component {
        id: aboutComponent
        AboutPage {}
    }
    Component {
        id: shareComponent
        SharePage {}
    }
}
