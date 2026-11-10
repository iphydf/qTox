// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Scrollable page with a standard AppBar and a horizontally centered column capped at
// Theme.formMaxWidth so forms remain readable on wide desktop screens.
Page {
    id: page

    property Router router: null
    property bool inSidePanel: false
    property string heading: ""
    property int maxContentWidth: Theme.formMaxWidth
    property alias headerActions: appBar.actions
    default property alias content: column.data

    readonly property bool isWide: page.StackView.view ? Boolean(page.StackView.view.isWide) : false // qmllint disable missing-property
    readonly property bool showBack: inSidePanel || (page.StackView.view ? Boolean(page.StackView.view.showBack) : true) // qmllint disable missing-property

    background: Rectangle {
        color: Theme.surface
    }

    header: AppBar {
        id: appBar

        title: page.heading
        showBack: page.showBack
        closeButton: page.inSidePanel
        onBackClicked: {
            if (page.router)
                page.router.pop();
            else if (page.StackView.view)
                page.StackView.view.pop();
        }
    }

    Flickable {
        id: flick

        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + Theme.spacingXl * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: column

            width: Math.min(flick.width - Theme.spacingLg * 2, page.maxContentWidth)
            anchors.horizontalCenter: parent.horizontalCenter
            y: Theme.spacingLg
            spacing: Theme.spacingMd
        }
    }
}
