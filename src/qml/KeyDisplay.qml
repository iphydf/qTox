// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright © 2026 The TokTok team.

import QtQuick
import QtQuick.Controls

// Monospace display of a hex public key, group ID, or Tox ID in 4-character chunks.
// Uses balanced rows: 2 rows of 8 chunks when 8 fit, otherwise 4 rows of 4 chunks (or rows of 2
// on very narrow surfaces), never ragged orphan splits. For Tox IDs (76 hex chars), the public key
// (first 64 chars) is followed by a separate line for the colored NoSpam and muted checksum.
Label {
    id: label

    property string key: ""
    property bool isToxId: false
    property int fontSize: Theme.fontCaption

    readonly property real innerWidth: width - leftPadding - rightPadding
    readonly property int chunksPerRow: innerWidth >= Math.ceil(Math.max(metrics8.width, metrics8.advanceWidth)) ? 8
        : (innerWidth >= Math.ceil(Math.max(metrics4.width, metrics4.advanceWidth)) ? 4 : 2)

    function formatRows(hex, sep) {
        const chunks = [];
        for (let i = 0; i < hex.length; i += 4)
            chunks.push(hex.substring(i, i + 4));
        const rows = [];
        for (let i = 0; i < chunks.length; i += chunksPerRow)
            rows.push(chunks.slice(i, i + chunksPerRow).join(" "));
        return rows.join(sep);
    }

    TextMetrics {
        id: metrics8

        font: label.font
        text: "0000 0000 0000 0000 0000 0000 0000 0000"
    }

    TextMetrics {
        id: metrics4

        font: label.font
        text: "0000 0000 0000 0000"
    }

    readonly property bool formattedToxId: isToxId && /^[0-9A-Fa-f]{76}$/.test(key)

    font.family: "monospace"
    font.pixelSize: fontSize
    color: Theme.onSurface
    lineHeight: 1.25
    wrapMode: Text.WordWrap
    textFormat: formattedToxId ? Text.StyledText : Text.PlainText
    text: {
        if (formattedToxId) {
            const pk = formatRows(key.substring(0, 64), "<br>");
            const nospam = Theme.formatKey(key.substring(64, 72));
            const checksum = key.substring(72);
            return pk + "<br><font color=\"" + Theme.primary + "\">" + nospam
                   + "</font> <font color=\"" + Theme.onSurfaceVariant + "\">" + checksum
                   + "</font>";
        }
        return formatRows(key, "\n");
    }
}
