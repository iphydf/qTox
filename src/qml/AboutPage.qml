// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// About page with build info and bug-reporting links.
FormPage {
    id: page

    readonly property var versions: QTox.versions

    heading: qsTr("About")

    SectionCard {
        RowLayout {
            spacing: Theme.spacingMd

            AppLogo {
                iconSize: 44
                badgeSize: 56
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    text: "qTox"
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.DemiBold
                    color: Theme.onSurface
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("You are using qTox version %1.").arg(page.versions.version)
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontSecondary
                    color: Theme.onSurfaceVariant
                    wrapMode: Text.Wrap
                }
            }
        }

        Label {
            Layout.fillWidth: true
            textFormat: Text.StyledText
            color: Theme.onSurface
            linkColor: Theme.primary
            text: qsTr("Commit hash: %1").arg(
                "<a href=\"https://github.com/TokTok/qTox/commit/%1\">%2</a>"
                    .arg(page.versions.commit)
                    .arg(page.versions.commit.slice(0, 12)))
            wrapMode: Text.Wrap
            onLinkActivated: link => Qt.openUrlExternally(link)
        }

        Label {
            text: qsTr("toxcore version: %1").arg(page.versions.toxcore)
            textFormat: Text.PlainText
            color: Theme.onSurface
        }

        Label {
            text: qsTr("Qt version: %1").arg(page.versions.qt)
            textFormat: Text.PlainText
            color: Theme.onSurface
        }

        Label {
            Layout.fillWidth: true
            text: page.versions.serviceCompiler && page.versions.serviceCompiler !== page.versions.compiler
                ? qsTr("Compiler: %1 (service: %2)").arg(page.versions.compiler).arg(page.versions.serviceCompiler)
                : qsTr("Compiler: %1").arg(page.versions.compiler)
            textFormat: Text.PlainText
            color: Theme.onSurface
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("This version of qTox is being maintained by the TokTok team following the archiving of the original qTox project.")
            font.pixelSize: Theme.fontSecondary
            color: Theme.onSurfaceVariant
            wrapMode: Text.Wrap
        }
    }

    SectionCard {
        heading: qsTr("Device details")

        // Leave bug-report environment details untranslated so maintainers see consistent text.
        Label {
            id: details

            readonly property var appWindow: page.ApplicationWindow.window

            Layout.fillWidth: true
            textFormat: Text.PlainText
            font.family: "monospace"
            font.pixelSize: Theme.fontCaption
            color: Theme.onSurfaceVariant
            wrapMode: Text.WrapAnywhere
            text: !appWindow ? "" : [
                "qTox " + page.versions.version + ", Qt " + page.versions.qtRuntime
                    + " (built with " + page.versions.qt + ")",
                "compiler " + page.versions.compiler
                    + (page.versions.serviceCompiler && page.versions.serviceCompiler !== page.versions.compiler
                        ? " (service " + page.versions.serviceCompiler + ")" : ""),
                page.versions.system + ", " + page.versions.device,
                "screen " + Screen.width + "x" + Screen.height + " @" + Screen.devicePixelRatio,
                "window " + appWindow.width + "x" + appWindow.height
                    + " flags 0x" + appWindow.flags.toString(16),
                "safe area padding " + appWindow.leftPadding + " " + appWindow.topPadding
                    + " " + appWindow.rightPadding + " " + appWindow.bottomPadding,
                "keyboard insets " + SystemInsets.left + " " + SystemInsets.top + " "
                    + SystemInsets.right + " " + SystemInsets.bottom,
                "page " + page.width + "x" + page.height,
            ].join("\n")
        }

        Flow {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            AppButton {
                text: qsTr("Copy details")
                onClicked: {
                    QTox.copyToClipboard(details.text);
                    QTox.notice(qsTr("Copied"));
                }
            }

            AppButton {
                text: qsTr("Known issues")
                onClicked: Qt.openUrlExternally("https://github.com/TokTok/qTox/issues")
            }

            AppButton {
                text: qsTr("Report a bug")
                onClicked: Qt.openUrlExternally("https://github.com/TokTok/qTox/issues/new?labels=bug&template=bug.yml"
                    + "&qtox_version=" + encodeURIComponent(page.versions.version)
                    + "&commit_hash=" + encodeURIComponent(page.versions.commit)
                    + "&toxcore_version=" + encodeURIComponent(page.versions.toxcore)
                    + "&qt_version=" + encodeURIComponent(page.versions.qt))
            }
        }
    }
}
