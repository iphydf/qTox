// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls.Material

// Status indicator matching the Widgets UI colours (grey when offline).
Rectangle {
    // A UserStatus.Status.
    property int status: UserStatus.Offline
    // Accessible text description of the status colour.
    readonly property string description: {
        switch (status) {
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

    width: 10
    height: 10
    radius: width / 2
    color: {
        switch (status) {
        case UserStatus.Online:
            return "#6fc062";
        case UserStatus.Away:
            return "#cdbe41";
        case UserStatus.Busy:
            return "#c94f50";
        default:
            return Material.color(Material.Grey);
        }
    }
}
