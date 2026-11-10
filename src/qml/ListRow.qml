// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Tappable list row accessible to screen readers. Qt exposes press actions for button
// roles.
ItemDelegate {
    id: row

    Accessible.onPressAction: {
        if (enabled)
            clicked();
    }

    // Force plain text because rows display names and the default label parses HTML.
    contentItem: Label {
        text: row.text
        textFormat: Text.PlainText
        font: row.font
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }
}
