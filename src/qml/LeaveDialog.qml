// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick

// Confirm before leaving a conference or group.
ConfirmDialog {
    required property int kind
    required property string chatId

    signal left

    heading: kind === ChatKind.Group ? qsTr("Leave group") : qsTr("Leave conference")
    message: kind === ChatKind.Group ? qsTr("Are you sure you want to leave this group?")
                                     : qsTr("Are you sure you want to leave this conference?")
    confirmText: qsTr("Leave")
    destructive: true
    onAccepted: {
        if (kind === ChatKind.Group)
            QTox.leaveGroup(chatId);
        else
            QTox.leaveConference(chatId);
        left();
    }
}
