/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "qmltheme.h"

#include <QGuiApplication>
#include <QStyleHints>

QmlTheme::QmlTheme(QObject* parent)
    : QObject(parent)
{
    if (auto* hints = QGuiApplication::styleHints()) {
        dark = hints->colorScheme() == Qt::ColorScheme::Dark;
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme scheme) {
            const bool next = scheme == Qt::ColorScheme::Dark;
            if (next != dark) {
                dark = next;
                emit changed();
            }
        });
    }
}

void QmlTheme::setDark(bool value)
{
    if (value != dark) {
        dark = value;
        emit changed();
    }
}

QUrl QmlTheme::icon(const QString& name)
{
    return QUrl{QStringLiteral("qrc:/themes/qml/%1.svg").arg(name)};
}

QString QmlTheme::formatKey(const QString& key)
{
    QString out;
    out.reserve(key.size() + key.size() / 4);
    for (qsizetype i = 0; i < key.size(); ++i) {
        if (i > 0 && i % 4 == 0) {
            out += QLatin1Char(' ');
        }
        out += key[i];
    }
    return out;
}

QString QmlTheme::formatKeyShort(const QString& key, int edgeChunks)
{
    const qsizetype edgeLen = static_cast<qsizetype>(edgeChunks) * 4;
    if (edgeChunks <= 0 || key.size() <= edgeLen * 2) {
        return formatKey(key);
    }
    return formatKey(key.left(edgeLen)) + QStringLiteral(" \u2026 ") + formatKey(key.right(edgeLen));
}

QString QmlTheme::singleLine(const QString& text)
{
    QString out;
    out.reserve(text.size());
    bool pendingSpace = false;
    for (const QChar ch : text) {
        const ushort code = ch.unicode();
        if (code == '\r' || code == '\n' || code == '\v' || code == '\f' || code == 0x0085
            || code == 0x2028 || code == 0x2029) {
            pendingSpace = !out.isEmpty();
            continue;
        }
        if (pendingSpace) {
            if (!out.endsWith(QLatin1Char(' ')) && ch != QLatin1Char(' ')) {
                out += QLatin1Char(' ');
            }
            pendingSpace = false;
        }
        out += ch;
    }
    return out.trimmed();
}
