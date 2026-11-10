// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Focused add-friend page opened by tox: links (the FAB opens the unified AddPage).
FormPage {
    id: page

    property string startId: ""

    heading: qsTr("Add friend")

    SectionCard {
        AppTextField {
            id: toxId

            Layout.fillWidth: true
            placeholderText: qsTr("Tox ID")
            text: page.startId
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        }

        TextArea {
            id: message

            Layout.fillWidth: true
            Layout.topMargin: Theme.spacingSm
            placeholderText: qsTr("Message (optional)")
            wrapMode: TextEdit.Wrap
        }

        Label {
            id: problem

            Layout.fillWidth: true
            visible: text.length > 0
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontCaption
            color: Theme.error
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Send friend request")
            highlighted: true
            enabled: toxId.text.trim().length > 0
            onClicked: {
                problem.text = QTox.addFriend(toxId.text, message.text);
                if (problem.text.length === 0) {
                    if (page.router)
                        page.router.pop();
                    else if (page.StackView.view)
                        page.StackView.view.pop();
                }
            }
        }
    }
}
