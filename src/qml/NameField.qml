// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// TextField with a plain-text placeholder. The default Qt style renders HTML-like placeholder
// text as rich text.
TextField {
    property string placeholder

    // Seed a non-empty placeholder so the style reserves floating-label space at construction.
    placeholderText: " "

    Component.onCompleted: {
        // Set PlainText on the unnamed placeholder Text child.
        for (const child of children) {
            if (child instanceof Text)
                child.textFormat = Text.PlainText;
        }
        // Bind placeholderText after enforcing PlainText so names never render as
        // HTML. qmllint cannot infer this.
        placeholderText = Qt.binding(() => placeholder); // qmllint disable Plugin.qTox.untrusted-text
    }
}
