// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// Logical navigation stack above the root chat list. Main.qml projects this onto one pane
// (phone), two panes (tablet / narrow desktop), or three panes (wide desktop with chat details).
QtObject {
    id: router

    // Set by Main.qml so activeChat knows whether the chat stays visible beside details.
    property bool superWide: false

    // Array of { page: string, props: object } above the root chat list.
    property var stack: []

    // Optional callback run on back() before popping (e.g. close an active search bar).
    property var closeFirst: null

    // ChatKind currently being created or joined (-1 when idle).
    property int waitingForKind: -1

    // Profile switching helpers populated by AppDrawer before logging out.
    property string preferredLoginProfile: ""
    property string pendingAutoSwitchProfile: ""

    readonly property int depth: stack.length
    readonly property bool atRoot: stack.length === 0
    readonly property var current: stack.length > 0 ? stack[stack.length - 1] : null

    readonly property bool currentIsDetails: isDetails(current)

    // True when a details route sits directly above a chat and the window is wide enough to show
    // both side by side.
    readonly property bool splitDetails: superWide && currentIsDetails && stack.length >= 2
                                         && stack[stack.length - 2].page === "chat"

    // Routes rendered inside the primary detail StackView.
    readonly property var mainRoutes: splitDetails ? stack.slice(0, -1) : stack

    // Route rendered inside the optional third-pane details panel, or null.
    readonly property var sideDetailsRoute: splitDetails ? stack[stack.length - 1] : null

    // Chat currently visible for marking messages read / suppressing notifications.
    readonly property var activeChat: {
        if (current && current.page === "chat") {
            return {
                kind: current.props.kind,
                chatId: current.props.chatId
            };
        }
        if (splitDetails) {
            const under = stack[stack.length - 2];
            return {
                kind: under.props.kind,
                chatId: under.props.chatId
            };
        }
        return null;
    }

    // Chat highlighted in the left chat list (stays highlighted while viewing its details).
    readonly property var selectedChat: {
        for (let i = stack.length - 1; i >= 0; --i) {
            const r = stack[i];
            if (r.page === "chat") {
                return {
                    kind: r.props.kind,
                    chatId: r.props.chatId
                };
            }
            if (r.page === "friendDetails") {
                return {
                    kind: ChatKind.Friend,
                    chatId: r.props.chatId
                };
            }
            if (r.page === "conferenceDetails") {
                return {
                    kind: ChatKind.Conference,
                    chatId: r.props.chatId
                };
            }
            if (r.page === "groupDetails") {
                return {
                    kind: ChatKind.Group,
                    chatId: r.props.chatId
                };
            }
        }
        return null;
    }

    function isDetails(route) {
        if (!route)
            return false;
        return route.page === "friendDetails" || route.page === "groupDetails"
               || route.page === "conferenceDetails";
    }

    function detailsPageFor(kind) {
        if (kind === ChatKind.Friend)
            return "friendDetails";
        if (kind === ChatKind.Conference)
            return "conferenceDetails";
        return "groupDetails";
    }

    function routeKey(route) {
        if (!route)
            return "";
        const p = route.props || {};
        return [route.page, p.kind ?? "", p.chatId ?? "", p.startId ?? "", p.tab ?? ""].join(":");
    }

    function sameRoute(a, b) {
        return routeKey(a) === routeKey(b);
    }

    function isChatSelected(kind, chatId) {
        const s = selectedChat;
        return s !== null && s.kind === kind && s.chatId === chatId;
    }

    // Replace everything above the root chat list.
    function show(page, props) {
        closeFirst = null;
        stack = [{
                page: page,
                props: props || {}
            }];
    }

    // Push a page on top of the current one.
    function push(page, props) {
        const next = {
            page: page,
            props: props || {}
        };
        if (sameRoute(current, next))
            return;
        closeFirst = null;
        stack = stack.concat([next]);
    }

    // Replace the top route (or push if empty).
    function replaceTop(page, props) {
        closeFirst = null;
        const next = {
            page: page,
            props: props || {}
        };
        if (stack.length === 0) {
            stack = [next];
        } else {
            stack = stack.slice(0, -1).concat([next]);
        }
    }

    function pop() {
        if (stack.length === 0)
            return false;
        closeFirst = null;
        stack = stack.slice(0, -1);
        return true;
    }

    function popToRoot() {
        closeFirst = null;
        if (stack.length > 0)
            stack = [];
    }

    function openChat(kind, chatId, draft) {
        const props = {
            kind: kind,
            chatId: chatId
        };
        if (draft && draft.length > 0)
            props.draft = draft;
        show("chat", props);
    }

    function openDetails(kind, chatId) {
        push(detailsPageFor(kind), {
            chatId: chatId
        });
    }

    function toggleDetails(kind, chatId) {
        const page = detailsPageFor(kind);
        if (current && current.page === page && current.props.chatId === chatId) {
            pop();
        } else {
            push(page, {
                chatId: chatId
            });
        }
    }

    function back() {
        if (closeFirst !== null) {
            const fn = closeFirst;
            closeFirst = null;
            fn();
            return true;
        }
        return pop();
    }
}
