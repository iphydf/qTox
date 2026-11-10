// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

FormPage {
    id: page

    required property string chatId
    readonly property var chat: QTox.chat(ChatKind.Friend, chatId)

    heading: page.chat.name

    // Identity summary card.
    SectionCard {
        RowLayout {
            spacing: Theme.spacingMd

            Avatar {
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                source: page.chat.avatar
                name: page.chat.name
                seed: page.chatId
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: Theme.singleLine(page.chat.name)
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.DemiBold
                    color: Theme.onSurface
                    maximumLineCount: 1
                    elide: Text.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    visible: page.chat.userName.length > 0 && page.chat.userName !== page.chat.name
                             && page.chat.userName !== page.chatId
                    text: Theme.singleLine(page.chat.userName)
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontSecondary
                    color: Theme.onSurfaceVariant
                    maximumLineCount: 1
                    elide: Text.ElideRight
                }

                RowLayout {
                    spacing: Theme.spacingXs

                    StatusDot {
                        id: statusDot

                        status: page.chat.status
                    }

                    Label {
                        text: statusDot.description
                        textFormat: Text.PlainText
                        font.pixelSize: Theme.fontSecondary
                        color: Theme.onSurfaceVariant
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: page.chat.statusMessage
            textFormat: Text.PlainText
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }
    }

    SectionCard {
        heading: qsTr("Alias")
        subtitle: qsTr("Shown instead of their name. Only you see it.")

        NameField {
            Layout.fillWidth: true
            placeholder: (page.chat.userName.length > 0 && page.chat.userName !== page.chatId)
                ? page.chat.userName : qsTr("Alias")
            text: page.chat.alias
            onEditingFinished: {
                if (text !== page.chat.alias)
                    page.chat.setAlias(text);
            }
        }
    }

    SectionCard {
        heading: qsTr("Public key")

        KeyDisplay {
            Layout.fillWidth: true
            key: page.chatId
            fontSize: Theme.fontMicro
        }

        AppButton {
            text: qsTr("Copy")
            onClicked: {
                QTox.copyToClipboard(page.chatId);
                QTox.notice(qsTr("Copied"));
            }
        }
    }

    SectionCard {
        heading: qsTr("Note")
        subtitle: qsTr("Only you see it.")

        TextArea {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacingSm
            placeholderText: qsTr("Note")
            text: page.chat.note
            wrapMode: TextEdit.Wrap
            onEditingFinished: {
                if (text !== page.chat.note)
                    page.chat.setNote(text);
            }
        }
    }

    SectionCard {
        heading: qsTr("Files")

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Save the files they send without asking")
            checked: page.chat.autoAcceptFiles
            onToggled: page.chat.setAutoAcceptFiles(checked)
        }
    }

    SectionCard {
        heading: qsTr("Conferences and groups")

        AppButton {
            enabled: page.chat.online
            text: qsTr("Invite to a conference or group")
            onClicked: inviteDialog.open()
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Join the conferences and groups they invite you to without asking")
            checked: page.chat.autoAcceptInvites
            onToggled: page.chat.setAutoAcceptInvites(checked)
        }
    }

    SectionCard {
        AppButton {
            Layout.fillWidth: true
            text: qsTr("Remove chat history")
            onClicked: removeHistoryDialog.open()
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Remove friend")
            destructive: true
            onClicked: removeDialog.open()
        }
    }

    AppDialog {
        id: inviteDialog

        title: qsTr("Invite to a conference or group")

        Repeater {
            model: QTox.chats

            delegate: ListRow {
                required property int kind
                required property string chatId
                required property string name

                visible: kind !== ChatKind.Friend
                height: visible ? implicitHeight : 0
                Layout.fillWidth: true
                text: name
                onClicked: {
                    QTox.chat(kind, chatId).invite(page.chatId);
                    QTox.notice(qsTr("Invited %1").arg(page.chat.name));
                    inviteDialog.close();
                }
            }
        }

        ListRow {
            Layout.fillWidth: true
            text: qsTr("New conference")
            onClicked: {
                QTox.createConference("", page.chatId);
                QTox.notice(qsTr("Invited %1").arg(page.chat.name));
                inviteDialog.close();
            }
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
        }
    }

    ConfirmDialog {
        id: removeHistoryDialog

        heading: qsTr("Confirmation")
        message: qsTr("Are you sure to remove %1 chat history?").arg(page.chat.name)
        confirmText: qsTr("Remove")
        destructive: true
        onAccepted: page.chat.removeHistory()
    }

    AppDialog {
        id: removeDialog

        title: qsTr("Remove friend")
        onAccepted: {
            QTox.removeFriend(page.chatId, removeHistory.checked);
            if (page.router)
                page.router.popToRoot();
            else if (page.StackView.view)
                page.StackView.view.popToIndex(0);
        }

        Label {
            Layout.fillWidth: true
            text: page.chat.name
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
            color: Theme.onSurface
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("You can't message each other until one of you adds the other again.")
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        CheckBox {
            id: removeHistory

            text: qsTr("Also remove the chat history")
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            AppButton {
                text: qsTr("Remove")
                flat: true
                destructive: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }
}
