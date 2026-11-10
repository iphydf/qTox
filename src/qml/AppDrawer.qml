// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Navigation drawer listing the current profile, optional profile switcher, and top-level
// destinations (matching kTox and hTox).
Drawer {
    id: drawer

    required property Router router
    property real safeTop: 0
    property real safeBottom: 0

    readonly property bool hasMultipleProfiles: QTox.profiles.length > 1

    width: Math.min(Theme.drawerMaxWidth, (ApplicationWindow.window?.width ?? 400) * 0.82)
    height: ApplicationWindow.window?.height ?? 600
    edge: Qt.LeftEdge
    modal: true
    dim: true
    padding: 0
    clip: true

    Overlay.modal: Rectangle {
        color: Theme.scrim
    }

    background: Rectangle {
        color: Theme.surfaceLow
        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            color: Theme.outlineVariant
        }
    }

    function statusLabel() {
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

    function switchProfile(profile) {
        drawer.close();
        if (profile === QTox.profileName)
            return;
        if (QTox.isEncrypted(profile)) {
            router.preferredLoginProfile = profile;
        } else {
            router.pendingAutoSwitchProfile = profile;
        }
        QTox.logout();
    }

    component DrawerItem: ItemDelegate {
        id: item

        property string iconName: ""
        property bool selected: false
        property bool destructive: false
        property bool untrusted: false

        Layout.fillWidth: true
        Layout.leftMargin: Theme.spacingMd
        Layout.rightMargin: Theme.spacingMd
        implicitHeight: 48
        leftPadding: Theme.spacingLg
        rightPadding: Theme.spacingLg
        topPadding: 0
        bottomPadding: 0
        hoverEnabled: true
        Accessible.name: item.text
        Accessible.onPressAction: if (enabled)
            clicked()

        background: Rectangle {
            radius: Theme.radiusPill
            color: item.selected ? Theme.secondaryContainer : (item.hovered ? Theme.hoverOverlay : "transparent")
        }

        contentItem: RowLayout {
            spacing: Theme.spacingMd

            IconButton {
                visible: item.iconName.length > 0
                enabled: false
                dimmed: false
                iconName: item.iconName
                iconColor: item.destructive ? Theme.error
                    : item.selected ? Theme.onSecondaryContainer : Theme.onSurfaceVariant
                implicitWidth: 24
                implicitHeight: 24
                Accessible.ignored: true
            }

            Label {
                Layout.fillWidth: true
                text: item.text
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontBody
                font.weight: item.selected ? Font.DemiBold : Font.Medium
                color: item.destructive ? Theme.error
                    : item.selected ? Theme.onSecondaryContainer : Theme.onSurface
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }

    Flickable {
        anchors.fill: parent
        anchors.topMargin: drawer.safeTop
        anchors.bottomMargin: drawer.safeBottom
        contentHeight: column.implicitHeight + Theme.spacingLg * 2
        clip: true

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: column

            width: parent.width
            y: Theme.spacingLg
            spacing: Theme.spacingXs

            // Self profile summary header.
            ItemDelegate {
                id: selfHeader

                Layout.fillWidth: true
                Layout.leftMargin: Theme.spacingMd
                Layout.rightMargin: Theme.spacingMd
                Layout.bottomMargin: Theme.spacingSm
                padding: Theme.spacingMd
                hoverEnabled: true
                Accessible.name: [QTox.selfName || "qTox", drawer.statusLabel()].join(", ")
                Accessible.onPressAction: clicked()
                onClicked: {
                    drawer.close();
                    drawer.router.show("toxId");
                }

                background: Rectangle {
                    radius: Theme.radiusLarge
                    color: selfHeader.hovered ? Theme.hoverOverlay : "transparent"
                }

                contentItem: RowLayout {
                    spacing: Theme.spacingMd

                    Avatar {
                        Layout.preferredWidth: 48
                        Layout.preferredHeight: 48
                        source: QTox.selfAvatar
                        name: QTox.selfName || "qTox"
                        seed: QTox.selfId

                        StatusDot {
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            width: 14
                            height: 14
                            border.width: 2
                            border.color: Theme.surfaceLow
                            status: QTox.online ? QTox.selfStatus : UserStatus.Offline
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Label {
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
                            text: drawer.statusLabel()
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontCaption
                            color: Theme.onSurfaceVariant
                            maximumLineCount: 1
                            elide: Text.ElideRight
                            Accessible.ignored: true
                        }
                    }
                }
            }

            // Show profile switcher only when more than one saved profile exists.
            ColumnLayout {
                Layout.fillWidth: true
                visible: drawer.hasMultipleProfiles
                spacing: Theme.spacingXs

                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingLg
                    Layout.rightMargin: Theme.spacingLg
                    Layout.topMargin: Theme.spacingXs
                    Layout.bottomMargin: Theme.spacingXs
                    Layout.preferredHeight: 1
                    color: Theme.outlineVariant
                }

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingLg + Theme.spacingMd
                    Layout.rightMargin: Theme.spacingLg
                    Layout.bottomMargin: Theme.spacingXs
                    text: qsTr("Profiles")
                    font.pixelSize: Theme.fontCaption
                    font.weight: Font.DemiBold
                    color: Theme.onSurfaceVariant
                }

                Repeater {
                    model: QTox.profiles

                    delegate: ItemDelegate {
                        id: profileRow

                        required property string modelData
                        readonly property bool isCurrent: modelData === QTox.profileName

                        Layout.fillWidth: true
                        Layout.leftMargin: Theme.spacingMd
                        Layout.rightMargin: Theme.spacingMd
                        implicitHeight: 44
                        leftPadding: Theme.spacingLg
                        rightPadding: Theme.spacingLg
                        topPadding: 0
                        bottomPadding: 0
                        hoverEnabled: true
                        Accessible.name: profileRow.modelData
                        Accessible.onPressAction: clicked()
                        onClicked: drawer.switchProfile(profileRow.modelData)

                        background: Rectangle {
                            radius: Theme.radiusPill
                            color: profileRow.isCurrent ? Theme.secondaryContainer
                                : (profileRow.hovered ? Theme.hoverOverlay : "transparent")
                        }

                        contentItem: RowLayout {
                            spacing: Theme.spacingMd

                            Avatar {
                                Layout.preferredWidth: 28
                                Layout.preferredHeight: 28
                                name: profileRow.modelData
                                source: profileRow.isCurrent ? QTox.selfAvatar : ""
                            }

                            Label {
                                Layout.fillWidth: true
                                text: profileRow.modelData
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontBody
                                font.weight: profileRow.isCurrent ? Font.DemiBold : Font.Normal
                                color: profileRow.isCurrent ? Theme.onSecondaryContainer : Theme.onSurface
                                elide: Text.ElideRight
                                Accessible.ignored: true
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: Theme.spacingLg
                Layout.rightMargin: Theme.spacingLg
                Layout.topMargin: Theme.spacingSm
                Layout.bottomMargin: Theme.spacingSm
                Layout.preferredHeight: 1
                color: Theme.outlineVariant
            }

            DrawerItem {
                iconName: "qr_code"
                text: qsTr("Your Tox ID")
                selected: drawer.router.current?.page === "toxId"
                onClicked: {
                    drawer.close();
                    drawer.router.show("toxId");
                }
            }

            DrawerItem {
                iconName: "settings"
                text: qsTr("Settings")
                selected: drawer.router.current?.page === "settings"
                onClicked: {
                    drawer.close();
                    drawer.router.show("settings");
                }
            }

            DrawerItem {
                iconName: "info"
                text: qsTr("About")
                selected: drawer.router.current?.page === "about"
                onClicked: {
                    drawer.close();
                    drawer.router.show("about");
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: Theme.spacingLg
                Layout.rightMargin: Theme.spacingLg
                Layout.topMargin: Theme.spacingSm
                Layout.bottomMargin: Theme.spacingSm
                Layout.preferredHeight: 1
                color: Theme.outlineVariant
            }

            DrawerItem {
                iconName: "logout"
                text: qsTr("Log out")
                onClicked: {
                    drawer.close();
                    QTox.logout();
                }
            }
        }
    }
}
