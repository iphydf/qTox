// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// Presence indicator dot with light/dark-tuned colors and accessible description.
Rectangle {
    property int status: UserStatus.Offline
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

    width: 12
    height: 12
    radius: width / 2
    color: {
        switch (status) {
        case UserStatus.Online:
            return Theme.online;
        case UserStatus.Away:
            return Theme.away;
        case UserStatus.Busy:
            return Theme.busy;
        default:
            return Theme.offline;
        }
    }
}
