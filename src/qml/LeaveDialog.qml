// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// Confirm before leaving a conference or group (matching the Widgets UI). Rejoining requires the
// chat ID or a new invite for private groups.
Dialog {
    id: dialog

    // ChatKind and conference or group ID.
    required property int kind
    required property string chatId

    // Once the user left.
    signal left

    anchors.centerIn: parent
    width: Math.min(parent.width - 32, 400)
    modal: true
    title: kind === ChatKind.Group ? qsTr("Leave group") : qsTr("Leave conference")
    onAccepted: {
        if (kind === ChatKind.Group)
            QTox.leaveGroup(chatId);
        else
            QTox.leaveConference(chatId);
        left();
    }

    // Parent page already displays the name.
    Label {
        width: parent.width
        text: dialog.kind === ChatKind.Group ? qsTr("Are you sure you want to leave this group?")
                                             : qsTr("Are you sure you want to leave this conference?")
        wrapMode: Text.Wrap
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Cancel")
            flat: true
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        Button {
            text: qsTr("Leave")
            flat: true
            Material.foreground: Material.color(Material.Red)
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }
}
