// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Standard confirmation dialog with plain-text title and body enforced.
AppDialog {
    id: dialog

    property string heading: ""
    property string subject: ""
    property string message: ""
    property string confirmText: qsTr("OK")
    property string cancelText: qsTr("Cancel")
    property bool destructive: false
    property bool confirmEnabled: true

    title: heading // qmllint disable Plugin.qTox.untrusted-text

    Label {
        Layout.fillWidth: true
        visible: dialog.subject.length > 0
        text: dialog.subject
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontBody
        font.weight: Font.DemiBold
        color: Theme.onSurface
        wrapMode: Text.Wrap
    }

    Label {
        Layout.fillWidth: true
        visible: dialog.message.length > 0
        text: dialog.message
        textFormat: Text.PlainText
        font.pixelSize: Theme.fontBody
        color: Theme.onSurfaceVariant
        wrapMode: Text.Wrap
    }

    footer: DialogButtonBox {
        background: Item {}
        AppButton {
            text: dialog.cancelText // qmllint disable Plugin.qTox.untrusted-text
            flat: true
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        AppButton {
            text: dialog.confirmText // qmllint disable Plugin.qTox.untrusted-text
            flat: true
            enabled: dialog.confirmEnabled
            destructive: dialog.destructive
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }
}
