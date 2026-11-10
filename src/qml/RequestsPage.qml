// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Virtualized pending friend requests and group/conference invites screen. Uses ListView (not
// Repeater) so even hundreds of spam requests stay responsive, with bulk Reject all / Decline all
// actions and a quick link to change NoSpam.
Page {
    id: page

    property Router router: null
    property bool inSidePanel: false

    readonly property bool showBack: inSidePanel || (page.StackView.view ? Boolean(page.StackView.view.showBack) : true) // qmllint disable missing-property

    background: Rectangle {
        color: Theme.surface
    }

    Component.onCompleted: {
        if (QTox.friendRequestCount === 0 && QTox.inviteCount > 0)
            tabs.currentIndex = 1;
    }

    header: ColumnLayout {
        spacing: 0

        AppBar {
            Layout.fillWidth: true
            title: qsTr("Requests")
            showBack: page.showBack
            closeButton: page.inSidePanel
            showDivider: false
            onBackClicked: {
                if (page.router)
                    page.router.pop();
                else if (page.StackView.view)
                    page.StackView.view.pop();
            }
        }

        TabBar {
            id: tabs

            Layout.fillWidth: true
            Material.background: Theme.surface
            Material.accent: Theme.primary

            TabButton {
                text: qsTr("Friend requests (%n)", "", QTox.friendRequestCount)
                font.pixelSize: Theme.fontSecondary
            }

            TabButton {
                text: qsTr("Invites (%n)", "", QTox.inviteCount)
                font.pixelSize: Theme.fontSecondary
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.outlineVariant
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: tabs.currentIndex

        // Friend requests tab (virtualized ListView).
        ColumnLayout {
            spacing: 0

            // Bulk action bar when at least 2 requests are pending.
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                visible: QTox.friendRequestCount >= 2
                color: Theme.surfaceLow

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.spacingLg
                    anchors.rightMargin: Theme.spacingLg
                    spacing: Theme.spacingSm

                    AppButton {
                        text: qsTr("Change NoSpam")
                        flat: true
                        onClicked: {
                            if (page.router)
                                page.router.push("toxId");
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    AppButton {
                        text: qsTr("Reject all")
                        destructive: true
                        onClicked: rejectAllDialog.open()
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
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: requestsList

                    anchors.fill: parent
                    model: QTox.friendRequests
                    clip: true
                    topMargin: Theme.spacingMd
                    bottomMargin: Theme.spacingXl
                    spacing: Theme.spacingSm
                    boundsBehavior: Flickable.StopAtBounds

                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                    }

                    delegate: Item {
                        id: reqRow

                        required property string publicKey
                        required property string message

                        width: ListView.view.width
                        height: Math.max(96, reqCard.implicitHeight)

                        Rectangle {
                            id: reqCard

                            width: Math.min(parent.width - Theme.spacingLg * 2, Theme.formMaxWidth)
                            anchors.horizontalCenter: parent.horizontalCenter
                            implicitHeight: reqCol.implicitHeight + Theme.spacingLg * 2
                            radius: Theme.radiusLarge
                            color: Theme.surfaceLow
                            border.width: 1
                            border.color: Theme.outlineVariant

                            ColumnLayout {
                                id: reqCol

                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    top: parent.top
                                    margins: Theme.spacingLg
                                }
                                spacing: Theme.spacingSm

                                KeyDisplay {
                                    Layout.fillWidth: true
                                    key: reqRow.publicKey
                                    fontSize: Theme.fontMicro
                                    color: Theme.onSurfaceVariant
                                }

                                Label {
                                    Layout.fillWidth: true
                                    visible: reqRow.message.length > 0
                                    text: reqRow.message
                                    textFormat: Text.PlainText
                                    font.pixelSize: Theme.fontBody
                                    color: Theme.onSurface
                                    wrapMode: Text.Wrap
                                }

                                RowLayout {
                                    Layout.alignment: Qt.AlignRight
                                    spacing: Theme.spacingSm

                                    AppButton {
                                        text: qsTr("Reject")
                                        flat: true
                                        onClicked: QTox.rejectFriendRequest(reqRow.publicKey)
                                    }

                                    AppButton {
                                        text: qsTr("Accept")
                                        highlighted: true
                                        onClicked: QTox.acceptFriendRequest(reqRow.publicKey)
                                    }
                                }
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: QTox.friendRequestCount === 0
                    text: qsTr("No friend requests.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.onSurfaceVariant
                }
            }
        }

        // Invites tab (virtualized ListView).
        ColumnLayout {
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                visible: QTox.inviteCount >= 2
                color: Theme.surfaceLow

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.spacingLg
                    anchors.rightMargin: Theme.spacingLg

                    Item {
                        Layout.fillWidth: true
                    }

                    AppButton {
                        text: qsTr("Decline all")
                        destructive: true
                        onClicked: declineAllDialog.open()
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
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: invitesList

                    anchors.fill: parent
                    model: QTox.invites
                    clip: true
                    topMargin: Theme.spacingMd
                    bottomMargin: Theme.spacingXl
                    spacing: Theme.spacingSm
                    boundsBehavior: Flickable.StopAtBounds

                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                    }

                    delegate: Item {
                        id: invRow

                        required property string inviteId
                        required property int kind
                        required property string friendName
                        required property string name

                        width: ListView.view.width
                        height: Math.max(88, invCard.implicitHeight)

                        Rectangle {
                            id: invCard

                            width: Math.min(parent.width - Theme.spacingLg * 2, Theme.formMaxWidth)
                            anchors.horizontalCenter: parent.horizontalCenter
                            implicitHeight: invCol.implicitHeight + Theme.spacingLg * 2
                            radius: Theme.radiusLarge
                            color: Theme.surfaceLow
                            border.width: 1
                            border.color: Theme.outlineVariant

                            ColumnLayout {
                                id: invCol

                                anchors {
                                    left: parent.left
                                    right: parent.right
                                    top: parent.top
                                    margins: Theme.spacingLg
                                }
                                spacing: Theme.spacingSm

                                Label {
                                    Layout.fillWidth: true
                                    text: invRow.kind === ChatKind.Group
                                        ? qsTr("%1 invites you to the group %2.").replace(/%[12]/g, m => m === "%1" ? invRow.friendName : invRow.name)
                                        : qsTr("%1 invites you to a conference.").arg(invRow.friendName)
                                    textFormat: Text.PlainText
                                    font.pixelSize: Theme.fontBody
                                    color: Theme.onSurface
                                    wrapMode: Text.Wrap
                                }

                                RowLayout {
                                    Layout.alignment: Qt.AlignRight
                                    spacing: Theme.spacingSm

                                    AppButton {
                                        text: qsTr("Decline")
                                        flat: true
                                        onClicked: QTox.rejectInvite(invRow.inviteId)
                                    }

                                    AppButton {
                                        text: qsTr("Join")
                                        highlighted: true
                                        onClicked: {
                                            if (invRow.kind === ChatKind.Group)
                                                joinDialog.ask(invRow.inviteId, invRow.name);
                                            else
                                                QTox.acceptInvite(invRow.inviteId);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: QTox.inviteCount === 0
                    text: qsTr("No pending invites.")
                    font.pixelSize: Theme.fontBody
                    color: Theme.onSurfaceVariant
                }
            }
        }
    }

    ConfirmDialog {
        id: rejectAllDialog

        heading: qsTr("Reject all friend requests?")
        message: qsTr("This removes all %n pending friend request(s).", "", QTox.friendRequestCount)
        confirmText: qsTr("Reject all")
        destructive: true
        onAccepted: QTox.rejectAllFriendRequests()
    }

    ConfirmDialog {
        id: declineAllDialog

        heading: qsTr("Decline all invites?")
        message: qsTr("This removes all %n pending invite(s).", "", QTox.inviteCount)
        confirmText: qsTr("Decline all")
        destructive: true
        onAccepted: QTox.rejectAllInvites()
    }

    JoinGroupDialog {
        id: joinDialog
    }
}
