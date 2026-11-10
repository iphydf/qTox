// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// Single message row (text, file, or system message) with grouped single-sender runs, asymmetric
// bubble corners, tonal colors, and capped width for desktop readability.
//
// Plain-text bubbles intentionally contain no AbstractButton or Popup children so opening large
// chats stays fast (verified by TestPages::messages).
Item {
    id: row

    required property int chatKind
    required property int index
    required property string kind
    required property string text
    required property string sender
    required property bool isSelf
    required property date time
    required property bool pending
    required property bool broken
    required property bool isAction
    required property string day
    required property string fileStatus
    required property real fileSize
    required property real fileTransferred
    required property int fileNum
    required property string filePath
    required property bool filePausedByUser
    required property string html
    required property bool isPrivate
    required property string recipient
    required property bool firstInRun
    required property bool lastInRun
    required property bool firstInDay
    required property bool highlighted
    property string dayText: ""

    signal menuRequested(Item anchor, point position)
    signal linkActivated(string link)
    signal acceptFile(int fileNum)
    signal pauseFile(int fileNum)
    signal cancelFile(int fileNum, bool sending)
    signal openFile(string path)

    property bool showTimeOverride: false

    readonly property bool isSystem: kind === "system"
    readonly property bool isMessage: kind === "message"
    readonly property bool isFile: kind === "file"
    readonly property bool runFirst: firstInRun || !isMessage
    readonly property bool runLast: lastInRun || !isMessage
    readonly property bool showSender: chatKind !== ChatKind.Friend && isMessage && (!isSelf || isPrivate) && runFirst
    readonly property bool showDelivery: chatKind === ChatKind.Friend && isSelf && isMessage
    readonly property bool showStamp: runLast || showTimeOverride || pending || broken
    readonly property real topGap: isSystem ? Theme.spacingSm : (runFirst ? Theme.spacingSm : 2)
    readonly property real maxBubbleInner: Math.max(80, Math.min(width * 0.78, Theme.bubbleMaxWidth) - 24)
    readonly property color fg: isSystem ? Theme.onSurfaceVariant
        : (isSelf ? Theme.onPrimaryContainer : Theme.onSurface)

    function describeSize(bytes) {
        const units = ["B", "KiB", "MiB", "GiB", "TiB"];
        let unit = 0;
        while (bytes >= 1024 && unit < units.length - 1) {
            bytes /= 1024;
            ++unit;
        }
        return "%1 %2".arg(Number(bytes).toLocaleString(Qt.locale(), "f", unit === 0 ? 0 : 1)).arg(units[unit]);
    }

    function describeFile() {
        switch (fileStatus) {
        case "waiting":
            return isSelf ? qsTr("Waiting for them to accept") : describeSize(fileSize);
        case "transmitting":
            return qsTr("%1 of %2").arg(describeSize(fileTransferred)).arg(describeSize(fileSize));
        case "paused":
            return qsTr("Paused");
        case "broken":
            return qsTr("Failed");
        case "canceled":
            return qsTr("Cancelled");
        default:
            return describeSize(fileSize);
        }
    }

    function describeStamp(spoken) {
        const t = isNaN(time) ? "" : time.toLocaleTimeString(Qt.locale(), Locale.ShortFormat);
        if (broken)
            return qsTr("Not sent, %1").arg(t);
        if (!showDelivery)
            return t;
        if (pending)
            return qsTr("Sending, %1").arg(t);
        return spoken ? qsTr("%1, delivered").arg(t) : t + " ✓";
    }

    function describeMessage() {
        const who = isSystem ? "" : showSender ? senderName.text : isSelf ? qsTr("You") : sender;
        const what = isFile ? [text, describeFile()] : [text];
        return [who, ...what, describeStamp(true)].filter(p => p.length > 0).join(", ");
    }

    readonly property real dayHeaderHeight: dayText.length > 0 ? dayPill.height + Theme.spacingMd * 2 : 0

    // Use a realistic fallback height before FetchRootSize delivers row data so ListView does not
    // instantiate dozens of tiny empty delegates.
    height: kind.length > 0 ? bubble.y + bubble.height : 48

    Rectangle {
        id: dayPill

        visible: row.dayText.length > 0
        y: Theme.spacingMd
        anchors.horizontalCenter: parent.horizontalCenter
        width: dayLabel.implicitWidth + Theme.spacingLg * 2
        height: dayLabel.implicitHeight + Theme.spacingXs * 2
        radius: height / 2
        color: Theme.surfaceContainer

        Label {
            id: dayLabel

            anchors.centerIn: parent
            Accessible.role: Accessible.Heading
            font.pixelSize: Theme.fontCaption
            font.weight: Font.Medium
            color: Theme.onSurfaceVariant
            text: row.dayText
            textFormat: Text.PlainText
        }
    }

    Rectangle {
        id: bubble

        visible: row.kind.length > 0
        y: row.dayHeaderHeight + row.topGap
        anchors.right: row.isSelf && !row.isSystem ? parent.right : undefined
        anchors.horizontalCenter: row.isSystem ? parent.horizontalCenter : undefined
        width: Math.min(Math.max(body.implicitWidth,
                                 row.showSender ? senderName.implicitWidth : 0,
                                 row.showStamp ? stamp.implicitWidth : 0,
                                 file.active ? file.implicitWidth : 0),
                        row.maxBubbleInner) + 24
        height: (row.showStamp ? stamp.y + stamp.implicitHeight : file.y + file.height) + 6
        color: row.isSystem ? "transparent"
            : row.isSelf ? Theme.primaryContainer : Theme.surfaceHighest
        border.width: row.highlighted ? 2 : 0
        border.color: Theme.primary

        topLeftRadius: row.isSystem ? 0
            : (row.isSelf ? Theme.radiusBubble
               : (row.runFirst ? Theme.radiusBubble : Theme.radiusBubbleTight))
        bottomLeftRadius: row.isSystem ? 0
            : (row.isSelf ? Theme.radiusBubble
               : (row.runLast ? Theme.radiusBubble : Theme.radiusBubbleTight))
        topRightRadius: row.isSystem ? 0
            : (!row.isSelf ? Theme.radiusBubble
               : (row.runFirst ? Theme.radiusBubble : Theme.radiusBubbleTight))
        bottomRightRadius: row.isSystem ? 0
            : (!row.isSelf ? Theme.radiusBubble
               : (row.runLast ? Theme.radiusBubble : Theme.radiusBubbleTight))

        Accessible.role: Accessible.ListItem
        Accessible.name: row.describeMessage()
        Accessible.onPressAction: {
            if (!row.isSystem)
                row.menuRequested(bubble, Qt.point(width / 2, height / 2));
        }

        // Tap toggles timestamp on earlier bubbles in a run; long-press opens the menu.
        TapHandler {
            enabled: !row.isSystem
            acceptedButtons: Qt.LeftButton
            onTapped: {
                if (!row.runLast)
                    row.showTimeOverride = !row.showTimeOverride;
            }
            onLongPressed: row.menuRequested(bubble, point.position)
        }

        // Right-click opens the context menu on desktop (mouse/touchpad only; on touchscreens
        // TapHandler ignores acceptedButtons and would fire on every tap).
        TapHandler {
            enabled: !row.isSystem
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            acceptedButtons: Qt.RightButton
            onTapped: point => row.menuRequested(bubble, point.position)
        }

        Label {
            id: senderName

            x: 12
            y: 6
            width: Math.min(implicitWidth, row.maxBubbleInner)
            visible: row.showSender
            height: visible ? implicitHeight : 0
            maximumLineCount: 1
            elide: Text.ElideRight
            font.pixelSize: Theme.fontCaption
            font.weight: Font.DemiBold
            color: row.isSelf ? Theme.onPrimaryContainer : Theme.primary
            textFormat: Text.PlainText
            Accessible.ignored: true
            text: !row.isPrivate ? Theme.singleLine(row.sender)
                : row.isSelf ? qsTr("Privately to %1").arg(Theme.singleLine(row.recipient))
                : qsTr("%1, privately").arg(Theme.singleLine(row.sender))
        }

        Label {
            id: body

            x: 12
            y: senderName.y + senderName.height + (senderName.visible ? 2 : 0)
            width: Math.min(implicitWidth, row.maxBubbleInner)
            wrapMode: Text.Wrap
            font.pixelSize: row.isSystem ? Theme.fontCaption : Theme.fontBody
            textFormat: row.isMessage ? Text.StyledText : Text.PlainText
            font.italic: row.isAction || row.isSystem
            font.weight: row.isFile ? Font.DemiBold : Font.Normal
            horizontalAlignment: row.isSystem ? Text.AlignHCenter : Text.AlignLeft
            color: row.fg
            linkColor: row.isSelf ? Theme.onPrimaryContainer : Theme.primary
            Accessible.ignored: true
            text: row.isMessage ? row.html : row.text
            onLinkActivated: link => row.linkActivated(link)
        }

        Loader {
            id: file

            x: 12
            y: body.y + body.implicitHeight + (active ? 4 : 0)
            active: row.isFile

            sourceComponent: FileAttachmentCard {
                fileStatus: row.fileStatus
                fileSize: row.fileSize
                fileTransferred: row.fileTransferred
                fileNum: row.fileNum
                filePath: row.filePath
                filePausedByUser: row.filePausedByUser
                isSelf: row.isSelf
                foreground: row.fg
                maxWidth: row.maxBubbleInner
                statusDescription: row.describeFile()
                onAcceptClicked: row.acceptFile(row.fileNum)
                onPauseClicked: row.pauseFile(row.fileNum)
                onCancelClicked: row.cancelFile(row.fileNum, row.isSelf)
                onOpenClicked: row.openFile(row.filePath)
            }
        }

        Label {
            id: stamp

            anchors.right: row.isSystem ? undefined : parent.right
            anchors.rightMargin: 12
            anchors.horizontalCenter: row.isSystem ? parent.horizontalCenter : undefined
            y: file.y + file.height + (row.showStamp ? 2 : 0)
            visible: row.showStamp
            font.pixelSize: Theme.fontMicro
            color: row.broken ? Theme.error : row.fg
            opacity: row.broken ? 1.0 : 0.72
            Accessible.ignored: true
            text: row.showStamp ? row.describeStamp(false) : ""
            textFormat: Text.PlainText
        }
    }
}
