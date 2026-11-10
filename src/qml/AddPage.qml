// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Unified "New chat" screen opened from the FAB: add a friend, create a group, join a group by ID,
// or create a conference.
FormPage {
    id: page

    property string startId: ""

    heading: qsTr("Add")

    SectionCard {
        heading: qsTr("Add friend")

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
            id: friendProblem

            Layout.fillWidth: true
            visible: text.length > 0
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.error
        }

        AppButton {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Send friend request")
            highlighted: true
            enabled: toxId.text.trim().length > 0
            onClicked: {
                friendProblem.text = QTox.addFriend(toxId.text, message.text);
                if (friendProblem.text.length === 0) {
                    QTox.notice(qsTr("Friend request sent"));
                    toxId.clear();
                    message.clear();
                    if (page.router)
                        page.router.pop();
                }
            }
        }
    }

    SectionCard {
        heading: qsTr("New group")
        subtitle: qsTr("Anyone with its ID can join a public group.")

        AppTextField {
            id: groupName

            Layout.fillWidth: true
            placeholderText: qsTr("Name")
            onAccepted: {
                if (text.trim().length > 0)
                    createGroupButton.clicked();
            }
        }

        AppButton {
            id: createGroupButton

            Layout.alignment: Qt.AlignRight
            text: qsTr("Create")
            enabled: groupName.text.trim().length > 0
            onClicked: {
                if (page.router)
                    page.router.waitingForKind = ChatKind.Group;
                QTox.createGroup(groupName.text.trim(), "");
            }
        }
    }

    SectionCard {
        heading: qsTr("Join a group")

        AppTextField {
            id: groupId

            Layout.fillWidth: true
            placeholderText: qsTr("Group ID")
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        }

        AppTextField {
            id: groupPassword

            Layout.fillWidth: true
            placeholderText: qsTr("Password, if it has one")
            echoMode: TextInput.Password
            onAccepted: {
                if (groupId.text.trim().length > 0)
                    joinGroupButton.clicked();
            }
        }

        Label {
            id: joinError

            Layout.fillWidth: true
            visible: text.length > 0
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.error
        }

        AppButton {
            id: joinGroupButton

            Layout.alignment: Qt.AlignRight
            text: qsTr("Join")
            enabled: groupId.text.trim().length > 0
            onClicked: {
                if (page.router)
                    page.router.waitingForKind = ChatKind.Group;
                joinError.text = QTox.joinGroup(groupId.text, groupPassword.text);
                if (joinError.text.length > 0 && page.router)
                    page.router.waitingForKind = -1;
            }
        }
    }

    SectionCard {
        heading: qsTr("New conference")

        AppTextField {
            id: conferenceTitle

            Layout.fillWidth: true
            placeholderText: qsTr("Title")
            onAccepted: createConferenceButton.clicked()
        }

        AppButton {
            id: createConferenceButton

            Layout.alignment: Qt.AlignRight
            text: qsTr("Create")
            onClicked: {
                if (page.router)
                    page.router.waitingForKind = ChatKind.Conference;
                QTox.createConference(conferenceTitle.text, "");
            }
        }
    }
}
