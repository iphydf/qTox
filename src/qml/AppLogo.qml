// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// qTox brand mark sized for headers and empty states.
Rectangle {
    id: logo

    property int iconSize: 56
    property int badgeSize: iconSize + 16
    property real iconOpacity: 1.0

    implicitWidth: badgeSize
    implicitHeight: badgeSize
    radius: Math.round(badgeSize / 4)
    // NOTE: Keeping the bright badge on dark mode for now; consider tinting the
    // monochrome logo to Theme.onSurface or using a softer tonal badge later.
    color: Theme.dark ? Theme.onSurface : "transparent"

    Image {
        anchors.centerIn: parent
        width: logo.iconSize
        height: logo.iconSize
        source: "qrc:/img/icons/qtox.svg"
        sourceSize: Qt.size(logo.iconSize * Screen.devicePixelRatio,
                            logo.iconSize * Screen.devicePixelRatio)
        fillMode: Image.PreserveAspectFit
        opacity: logo.iconOpacity
    }
}
