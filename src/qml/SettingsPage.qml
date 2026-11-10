// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

FormPage {
    id: page

    heading: qsTr("Settings")

    SectionCard {
        heading: qsTr("Profile")

        RowLayout {
            spacing: Theme.spacingMd

            Avatar {
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                source: QTox.selfAvatar
                name: QTox.selfName
                seed: QTox.selfId
            }

            ColumnLayout {
                spacing: Theme.spacingXs

                AppButton {
                    text: qsTr("Change picture")
                    onClicked: picturePicker.open()
                }

                AppButton {
                    visible: QTox.hasOwnAvatar
                    text: qsTr("Remove picture")
                    flat: true
                    onClicked: QTox.removeAvatar()
                }
            }
        }

        AppTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Name")
            text: QTox.selfName
            onEditingFinished: {
                if (text !== QTox.selfName)
                    QTox.selfName = text;
            }
        }

        AppTextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Status message")
            text: QTox.selfStatusMessage
            onEditingFinished: {
                if (text !== QTox.selfStatusMessage)
                    QTox.selfStatusMessage = text;
            }
        }

        AppButton {
            text: qsTr("Your Tox ID")
            onClicked: {
                if (page.router)
                    page.router.push("toxId");
            }
        }
    }

    SectionCard {
        heading: qsTr("Profile file")

        Label {
            Layout.fillWidth: true
            text: QTox.hasPassword ? qsTr("%1, protected by a password").arg(QTox.profileName)
                                   : qsTr("%1, without a password").arg(QTox.profileName)
            textFormat: Text.PlainText
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        Flow {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            AppButton {
                text: QTox.hasPassword ? qsTr("Change password") : qsTr("Set password")
                onClicked: passwordDialog.open()
            }

            AppButton {
                visible: QTox.hasPassword
                text: qsTr("Remove password")
                onClicked: removePasswordDialog.open()
            }

            AppButton {
                text: qsTr("Rename")
                onClicked: renameDialog.open()
            }

            AppButton {
                text: qsTr("Export")
                onClicked: exportPicker.open()
            }

            AppButton {
                text: qsTr("Delete")
                destructive: true
                onClicked: deleteDialog.open()
            }
        }
    }

    SectionCard {
        heading: qsTr("Privacy")

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Let friends see when you're typing")
            checked: QTox.typingNotification
            onToggled: QTox.typingNotification = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Say in chats when friends' statuses change")
            checked: QTox.statusChangeMessages
            onToggled: QTox.statusChangeMessages = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Keep chat history")
            checked: QTox.keepHistory
            onToggled: {
                QTox.keepHistory = checked;
                if (!checked)
                    eraseHistoryDialog.open();
            }
        }
    }

    SectionCard {
        heading: qsTr("Notifications")

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Show notifications")
            checked: QTox.notify
            onToggled: QTox.notify = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Ring for calls")
            checked: QTox.notifySound
            onToggled: QTox.notifySound = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            enabled: QTox.notifySound
            text: qsTr("Also while you're Busy")
            checked: QTox.busySound
            onToggled: QTox.busySound = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            enabled: QTox.notify
            text: qsTr("For every conference and group message, not only those that mention you")
            checked: QTox.conferenceAlwaysNotify
            onToggled: QTox.conferenceAlwaysNotify = checked
        }
    }

    SectionCard {
        heading: qsTr("Files")

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Save files from every friend without asking")
            checked: QTox.autoSaveFiles
            onToggled: QTox.autoSaveFiles = checked
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                text: qsTr("Up to this size, in MiB (0 for any)")
                color: Theme.onSurface
                wrapMode: Text.Wrap
            }

            AppTextField {
                Layout.preferredWidth: 100
                inputMethodHints: Qt.ImhDigitsOnly
                validator: IntValidator {
                    bottom: 0
                }
                text: Math.round(QTox.maxAutoAcceptSize / (1024 * 1024))
                onEditingFinished: QTox.maxAutoAcceptSize = Number(text) * 1024 * 1024
            }
        }
    }

    SectionCard {
        heading: qsTr("Language")

        ComboBox {
            Layout.fillWidth: true
            model: QTox.languages
            textRole: "name"
            valueRole: "code"
            currentIndex: count > 0 ? indexOfValue(QTox.language) : -1
            onActivated: QTox.language = currentValue
        }
    }

    SectionCard {
        heading: qsTr("Network")
        subtitle: qsTr("Changes apply the next time you log in.")

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Use UDP")
            enabled: QTox.proxyType === 0
            checked: QTox.udpEnabled
            onToggled: QTox.udpEnabled = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Use IPv6")
            checked: QTox.ipv6Enabled
            onToggled: QTox.ipv6Enabled = checked
        }

        WrappingSwitch {
            Layout.fillWidth: true
            text: qsTr("Find friends on the local network")
            enabled: QTox.udpEnabled && QTox.proxyType === 0
            checked: QTox.lanDiscoveryEnabled
            onToggled: QTox.lanDiscoveryEnabled = checked
        }

        Label {
            text: qsTr("Proxy")
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
        }

        ComboBox {
            Layout.fillWidth: true
            model: [qsTr("None"), "SOCKS5", "HTTP"]
            currentIndex: QTox.proxyType
            onActivated: QTox.proxyType = currentIndex
        }

        RowLayout {
            Layout.fillWidth: true
            visible: QTox.proxyType !== 0
            spacing: Theme.spacingSm

            AppTextField {
                Layout.fillWidth: true
                placeholderText: qsTr("Address")
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhUrlCharactersOnly
                text: QTox.proxyAddress
                onEditingFinished: QTox.proxyAddress = text.trim()
            }

            AppTextField {
                Layout.preferredWidth: 100
                placeholderText: qsTr("Port")
                inputMethodHints: Qt.ImhDigitsOnly
                validator: IntValidator {
                    bottom: 0
                    top: 65535
                }
                text: QTox.proxyPort > 0 ? QTox.proxyPort : ""
                onEditingFinished: QTox.proxyPort = Number(text)
            }
        }
    }

    AppButton {
        Layout.fillWidth: true
        text: qsTr("About")
        flat: true
        onClicked: {
            if (page.router)
                page.router.push("about");
        }
    }

    AppButton {
        Layout.fillWidth: true
        text: qsTr("Log out")
        onClicked: QTox.logout()
    }

    FileDialog {
        id: exportPicker

        title: qsTr("Export profile")
        fileMode: FileDialog.SaveFile
        selectedFile: QTox.profileName + ".tox"
        onAccepted: QTox.exportProfile(selectedFile)
    }

    AppDialog {
        id: passwordDialog

        readonly property string problem: newPassword.text.length < 6 ? qsTr("The password is too short.")
            : newPassword.text !== repeatedPassword.text ? qsTr("The password doesn't match.") : ""

        title: QTox.hasPassword ? qsTr("Change password") : qsTr("Set password")
        onOpened: {
            newPassword.clear();
            repeatedPassword.clear();
            newPassword.forceActiveFocus();
        }
        onAccepted: QTox.setPassword(newPassword.text)

        Label {
            Layout.fillWidth: true
            text: qsTr("You need it to log in. Nobody can recover it if you forget it.")
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }

        AppTextField {
            id: newPassword

            Layout.fillWidth: true
            placeholderText: qsTr("New password")
            echoMode: TextInput.Password
        }

        AppTextField {
            id: repeatedPassword

            Layout.fillWidth: true
            placeholderText: qsTr("Repeat password")
            echoMode: TextInput.Password
        }

        Label {
            Layout.fillWidth: true
            visible: newPassword.text.length > 0
            text: passwordDialog.problem
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontCaption
            color: Theme.error
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            AppButton {
                text: qsTr("OK")
                flat: true
                enabled: passwordDialog.problem === ""
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }

    ConfirmDialog {
        id: removePasswordDialog

        heading: qsTr("Remove password")
        message: qsTr("Are you sure you want to remove your password?")
        confirmText: qsTr("Remove")
        destructive: true
        onAccepted: QTox.setPassword("")
    }

    AppDialog {
        id: renameDialog

        title: qsTr("Rename profile")
        onOpened: {
            newName.text = QTox.profileName;
            newName.selectAll();
            newName.forceActiveFocus();
        }
        onAccepted: QTox.renameProfile(newName.text)

        AppTextField {
            id: newName

            Layout.fillWidth: true
            placeholderText: qsTr("Profile name")
            onAccepted: if (newName.text.trim().length > 0) renameDialog.accept()
        }

        footer: DialogButtonBox {
            background: Item {}
            AppButton {
                text: qsTr("Cancel")
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }

            AppButton {
                text: qsTr("Rename")
                flat: true
                enabled: newName.text.trim().length > 0
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }

    ConfirmDialog {
        id: eraseHistoryDialog

        heading: qsTr("Confirmation")
        message: qsTr("Do you want to permanently delete all chat history?")
        cancelText: qsTr("Keep")
        confirmText: qsTr("Delete")
        destructive: true
        onAccepted: QTox.eraseHistory()
    }

    ConfirmDialog {
        id: deleteDialog

        heading: qsTr("Delete profile")
        message: qsTr("This deletes your Tox ID, your friends and your chat history from this device. Export the profile first to keep them.")
        confirmText: qsTr("Delete")
        destructive: true
        onAccepted: QTox.deleteProfile()
    }

    FileDialog {
        id: picturePicker

        title: qsTr("Choose a picture")
        nameFilters: [qsTr("Pictures (*.png *.jpg *.jpeg *.gif *.bmp *.webp)")]
        onAccepted: QTox.setAvatar(selectedFile)
    }
}
