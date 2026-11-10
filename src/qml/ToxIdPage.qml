// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

FormPage {
    id: page

    heading: qsTr("Your Tox ID")

    SectionCard {
        Label {
            Layout.fillWidth: true
            text: qsTr("Friends add you with this ID. They can scan the code or you can send them the text.")
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        Rectangle {
            readonly property int side: Math.min(parent.width, 280)

            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.spacingSm
            Layout.bottomMargin: Theme.spacingSm
            Layout.preferredWidth: side + Theme.spacingLg
            Layout.preferredHeight: side + Theme.spacingLg
            radius: Theme.radiusLarge
            color: "white"

            Image {
                anchors.centerIn: parent
                width: parent.side
                height: parent.side
                source: QTox.selfId ? "image://qr/" + encodeURIComponent("tox:" + QTox.selfId) : ""
                sourceSize: Qt.size(parent.side, parent.side)
                fillMode: Image.PreserveAspectFit
                smooth: false
                Accessible.role: Accessible.Graphic
                Accessible.name: qsTr("QR code of your Tox ID")
            }
        }

        // Colour the public key (2x8 or 4x4), NoSpam and checksum to match the Widgets UI.
        KeyDisplay {
            Layout.fillWidth: true
            key: QTox.selfId
            isToxId: true
            fontSize: Theme.fontCaption
        }

        RowLayout {
            spacing: Theme.spacingSm

            AppButton {
                text: qsTr("Copy")
                highlighted: true
                onClicked: {
                    QTox.copyToClipboard(QTox.selfId);
                    QTox.notice(qsTr("Copied"));
                }
            }

            AppButton {
                visible: QTox.canShare()
                text: qsTr("Share")
                onClicked: QTox.share(QTox.selfId)
            }
        }
    }

    SectionCard {
        heading: qsTr("NoSpam")

        Label {
            Layout.fillWidth: true
            text: qsTr("If people you don't want to hear from have your ID, a new NoSpam stops their friend requests. Your friends stay.")
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        Flow {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            AppButton {
                text: qsTr("New NoSpam")
                onClicked: nospamDialog.open()
            }

            AppButton {
                text: qsTr("Edit NoSpam")
                onClicked: editNospamDialog.openWithCurrent()
            }
        }
    }

    ConfirmDialog {
        id: nospamDialog

        heading: qsTr("New NoSpam?")
        message: qsTr("Friend requests to your current ID won't arrive anymore. Give people your new ID instead.")
        confirmText: qsTr("Change")
        onAccepted: QTox.newNospam()
    }

    AppDialog {
        id: editNospamDialog

        readonly property string currentNospam: QTox.selfId.length >= 72
            ? QTox.selfId.substring(64, 72).toUpperCase() : ""
        readonly property string cleaned: nospamField.text.replace(/\s+/g, "").toUpperCase()
        readonly property bool valid: /^[0-9A-F]{8}$/.test(cleaned)
        readonly property bool canSave: valid && cleaned !== currentNospam

        function openWithCurrent() {
            nospamField.text = Theme.formatKey(currentNospam);
            open();
        }

        title: qsTr("Edit NoSpam")
        onOpened: {
            nospamField.forceActiveFocus();
            nospamField.selectAll();
        }
        onAccepted: {
            if (canSave)
                QTox.setNospam(cleaned);
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Enter 8 hexadecimal digits (0–9, A–F). Friend requests to your current ID won't arrive anymore.")
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        AppTextField {
            id: nospamField

            Layout.fillWidth: true
            font.family: "monospace"
            font.pixelSize: Theme.fontBody
            placeholderText: qsTr("E.g. DEAD BEEF")
            maximumLength: 16
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            Accessible.name: qsTr("NoSpam")
            onAccepted: {
                if (editNospamDialog.canSave)
                    editNospamDialog.accept();
            }
        }

        Label {
            Layout.fillWidth: true
            text: editNospamDialog.cleaned.length > 0 && !editNospamDialog.valid
                ? qsTr("Must be exactly 8 hexadecimal digits. Spaces are ignored.")
                : qsTr("Spaces are ignored.")
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontCaption
            color: editNospamDialog.cleaned.length > 0 && !editNospamDialog.valid
                ? Theme.error : Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            AppButton {
                text: qsTr("Save")
                flat: true
                enabled: editNospamDialog.canSave
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }
}
