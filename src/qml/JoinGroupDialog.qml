// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Prompt for an optional group password when joining.
AppDialog {
    id: dialog

    property string inviteId: ""
    property string name: ""

    function ask(id, newName) {
        inviteId = id;
        name = newName;
        password.clear();
        open();
    }

    title: qsTr("Join the group")
    onOpened: password.forceActiveFocus()
    onAccepted: QTox.acceptInvite(inviteId, password.text)

    Label {
        Layout.fillWidth: true
        text: dialog.name
        textFormat: Text.PlainText
        font.weight: Font.DemiBold
        color: Theme.onSurface
        wrapMode: Text.Wrap
    }

    AppTextField {
        id: password

        Layout.fillWidth: true
        placeholderText: qsTr("Password, if it has one")
        echoMode: TextInput.Password
        onAccepted: dialog.accept()
    }

    footer: DialogButtonBox {
        background: Item {}
        AppButton {
            text: qsTr("Cancel")
            flat: true
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        AppButton {
            text: qsTr("Join")
            flat: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }
}
