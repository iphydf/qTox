// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

// Centered login / onboarding screen. When no profiles exist yet, shows only the "New profile" card
// with an import button below.
Page {
    id: page

    property string preferredProfile: ""

    readonly property bool hasProfiles: QTox.profiles.length > 0

    title: "qTox"

    background: Rectangle {
        color: Theme.surface
    }

    function selectPreferred() {
        if (preferredProfile.length === 0)
            return;
        const idx = QTox.profiles.indexOf(preferredProfile);
        if (idx >= 0) {
            profiles.currentIndex = idx;
            if (QTox.isEncrypted(preferredProfile))
                password.forceActiveFocus();
        }
    }

    Component.onCompleted: selectPreferred()
    onPreferredProfileChanged: selectPreferred()

    FileDialog {
        id: importPicker

        title: qsTr("Import profile")
        onAccepted: {
            const name = QTox.importedProfileName(selectedFile);
            if (name === "")
                return;
            if (QTox.profiles.includes(name)) {
                replaceDialog.file = selectedFile;
                replaceDialog.profileName = name;
                replaceDialog.open();
            } else {
                QTox.importProfile(selectedFile);
            }
        }
    }

    ConfirmDialog {
        id: replaceDialog

        property url file
        property string profileName: ""

        heading: qsTr("Profile already exists")
        message: qsTr("A profile named \"%1\" already exists. Do you want to erase it?").arg(profileName)
        confirmText: qsTr("Erase")
        destructive: true
        onAccepted: QTox.importProfile(file)
    }

    Flickable {
        id: flick

        anchors.fill: parent
        contentWidth: width
        contentHeight: Math.max(height, column.implicitHeight + Theme.spacingXl * 2)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: column

            width: Math.min(flick.width - Theme.spacingLg * 2, 420)
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(Theme.spacingXl, (flick.height - implicitHeight) / 2)
            spacing: Theme.spacingLg

            // Brand header.
            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: Theme.spacingSm

                AppLogo {
                    Layout.alignment: Qt.AlignHCenter
                    iconSize: 56
                    badgeSize: 72
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "qTox"
                    font.pixelSize: Theme.fontDisplay
                    font.weight: Font.DemiBold
                    color: Theme.onSurface
                }
            }

            SectionCard {
                visible: page.hasProfiles
                heading: qsTr("Log in")

                ComboBox {
                    id: profiles

                    Layout.fillWidth: true
                    model: QTox.profiles
                    onCountChanged: page.selectPreferred()
                }

                AppTextField {
                    id: password

                    visible: page.hasProfiles && QTox.isEncrypted(profiles.currentText)
                    Layout.fillWidth: true
                    placeholderText: qsTr("Password")
                    echoMode: TextInput.Password
                    onAccepted: login.clicked()
                }

                // Password protected profiles can't log in by themselves.
                CheckBox {
                    id: autoLogin

                    visible: page.hasProfiles && !password.visible
                    text: qsTr("Log in automatically")
                    checked: true
                }

                AppButton {
                    id: login

                    Layout.fillWidth: true
                    text: qsTr("Log in")
                    highlighted: true
                    onClicked: QTox.loadProfile(profiles.currentText, password.text, autoLogin.checked)
                }
            }

            SectionCard {
                heading: qsTr("New profile")

                AppTextField {
                    id: newName

                    Layout.fillWidth: true
                    placeholderText: qsTr("Profile name")
                }

                AppTextField {
                    id: newPassword

                    Layout.fillWidth: true
                    placeholderText: qsTr("Password (optional)")
                    echoMode: TextInput.Password
                }

                AppTextField {
                    id: repeatedPassword

                    visible: newPassword.text.length > 0
                    Layout.fillWidth: true
                    placeholderText: qsTr("Repeat password")
                    echoMode: TextInput.Password
                }

                Label {
                    id: newProfileProblem

                    readonly property string problem: QTox.profiles.includes(newName.text.trim())
                        ? qsTr("A profile with this name already exists.")
                        : newPassword.text.length > 0 && newPassword.text.length < 6
                        ? qsTr("The password must be at least 6 characters long.")
                        : newPassword.text !== repeatedPassword.text
                        ? qsTr("The passwords you've entered are different.") : ""

                    visible: text.length > 0 && (newName.text.length > 0 || newPassword.text.length > 0)
                    Layout.fillWidth: true
                    text: problem
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontCaption
                    color: Theme.error
                }

                AppButton {
                    Layout.fillWidth: true
                    text: qsTr("Create profile")
                    highlighted: !page.hasProfiles
                    enabled: newName.text.trim().length > 0 && newProfileProblem.problem === ""
                    onClicked: QTox.createProfile(newName.text.trim(), newPassword.text, true)
                }
            }

            AppButton {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Import profile")
                flat: true
                onClicked: importPicker.open()
            }
        }
    }
}
