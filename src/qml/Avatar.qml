// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Circular avatar image or deterministic fallback initial (matching kTox).
Item {
    id: avatar

    // An image://avatar/ source.
    property string source
    property string name
    // Optional hex ID used to pick a stable fallback hue.
    property string seed

    readonly property real hue: {
        const s = seed.length >= 6 ? parseInt(seed.substring(0, 6), 16) : 0;
        if (!isNaN(s) && seed.length >= 6)
            return (s % 360) / 360.0;
        let hash = 0;
        for (let i = 0; i < name.length; ++i)
            hash = ((hash << 5) - hash) + name.charCodeAt(i);
        return (Math.abs(hash) % 360) / 360.0;
    }

    implicitWidth: 44
    implicitHeight: 44

    Rectangle {
        anchors.fill: parent
        visible: picture.status !== Image.Ready
        radius: width / 2
        color: Qt.hsla(avatar.hue, 0.42, Theme.dark ? 0.42 : 0.48, 1.0)

        Label {
            anchors.centerIn: parent
            text: {
                const trimmed = avatar.name.trim();
                return trimmed.length > 0
                    ? String.fromCodePoint(trimmed.codePointAt(0)).toLocaleUpperCase() : "?";
            }
            textFormat: Text.PlainText
            color: "white"
            font.pixelSize: Math.round(avatar.height * 0.42)
            font.weight: Font.DemiBold
            Accessible.ignored: true
        }
    }

    Image {
        id: picture

        anchors.fill: parent
        source: avatar.source
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize: Qt.size(Math.max(1, width * Screen.devicePixelRatio),
                            Math.max(1, height * Screen.devicePixelRatio))
    }
}
