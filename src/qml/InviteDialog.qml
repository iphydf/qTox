// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Dialog to invite online friends to a conference or group.
AppDialog {
    id: dialog

    required property var chat
    readonly property var present: chat.peers.map(peer => peer.publicKey)
    readonly property bool anyone: {
        for (let row = 0; row < invitable.count; ++row) {
            if (invitable.itemAt(row)?.visible)
                return true;
        }
        return false;
    }

    title: qsTr("Invite friends")

    Label {
        Layout.fillWidth: true
        visible: !dialog.anyone
        text: qsTr("Friends can be invited when they're online.")
        color: Theme.onSurfaceVariant
        wrapMode: Text.Wrap
    }

    Repeater {
        id: invitable

        model: QTox.chats

        delegate: ListRow {
            required property int kind
            required property string chatId
            required property string name
            required property bool online

            visible: kind === ChatKind.Friend && online && !dialog.present.includes(chatId)
            height: visible ? implicitHeight : 0
            Layout.fillWidth: true
            text: name
            onClicked: {
                dialog.chat.invite(chatId);
                QTox.notice(qsTr("Invited %1").arg(name));
                dialog.close();
            }
        }
    }

    footer: DialogButtonBox {
        background: Item {}
        AppButton {
            text: qsTr("Close")
            flat: true
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
