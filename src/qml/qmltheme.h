/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QColor>
#include <QObject>
#include <QUrl>

#include <QtQml/qqmlregistration.h>

/**
 * @brief Centralised design tokens (palette, spacing, radii, typography, and
 * responsive breakpoints) for the QML UI.
 *
 * Registered as a C++ QML_SINGLETON rather than a `pragma Singleton` QML file
 * because Bazel's `qt_qml_module` emits `qmldir` without `singleton` entries.
 */
class QmlTheme : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_NAMED_ELEMENT(Theme)

    Q_PROPERTY(bool dark READ isDark WRITE setDark NOTIFY changed)

    // Tonal color palette (aligned with kTox / Material 3).
    Q_PROPERTY(QColor primary READ primary NOTIFY changed)
    Q_PROPERTY(QColor onPrimary READ onPrimary NOTIFY changed)
    Q_PROPERTY(QColor primaryContainer READ primaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onPrimaryContainer READ onPrimaryContainer NOTIFY changed)
    Q_PROPERTY(QColor secondary READ secondary NOTIFY changed)
    Q_PROPERTY(QColor secondaryContainer READ secondaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onSecondaryContainer READ onSecondaryContainer NOTIFY changed)
    Q_PROPERTY(QColor tertiaryContainer READ tertiaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onTertiaryContainer READ onTertiaryContainer NOTIFY changed)

    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surfaceLow READ surfaceLow NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainer READ surfaceContainer NOTIFY changed)
    Q_PROPERTY(QColor surfaceHigh READ surfaceHigh NOTIFY changed)
    Q_PROPERTY(QColor surfaceHighest READ surfaceHighest NOTIFY changed)
    Q_PROPERTY(QColor outline READ outline NOTIFY changed)
    Q_PROPERTY(QColor outlineVariant READ outlineVariant NOTIFY changed)
    Q_PROPERTY(QColor onSurface READ onSurface NOTIFY changed)
    Q_PROPERTY(QColor onSurfaceVariant READ onSurfaceVariant NOTIFY changed)
    Q_PROPERTY(QColor error READ error NOTIFY changed)
    Q_PROPERTY(QColor onError READ onError NOTIFY changed)

    // Presence and call colors.
    Q_PROPERTY(QColor online READ online NOTIFY changed)
    Q_PROPERTY(QColor away READ away NOTIFY changed)
    Q_PROPERTY(QColor busy READ busy NOTIFY changed)
    Q_PROPERTY(QColor offline READ offline NOTIFY changed)
    Q_PROPERTY(QColor callBackground READ callBackground CONSTANT)
    Q_PROPERTY(QColor callGreen READ callGreen NOTIFY changed)
    Q_PROPERTY(QColor callOnGreen READ callOnGreen NOTIFY changed)
    Q_PROPERTY(QColor callRed READ callRed CONSTANT)
    Q_PROPERTY(QColor callOnRed READ callOnRed CONSTANT)
    Q_PROPERTY(QColor scrim READ scrim CONSTANT)
    Q_PROPERTY(QColor videoScrim READ videoScrim CONSTANT)
    Q_PROPERTY(QColor hoverOverlay READ hoverOverlay NOTIFY changed)

    // Responsive breakpoints and layout widths.
    Q_PROPERTY(int twoPaneWidth READ twoPaneWidth CONSTANT)
    Q_PROPERTY(int threePaneWidth READ threePaneWidth CONSTANT)
    Q_PROPERTY(int listWidth READ listWidth CONSTANT)
    Q_PROPERTY(int detailsWidth READ detailsWidth CONSTANT)
    Q_PROPERTY(int bubbleMaxWidth READ bubbleMaxWidth CONSTANT)
    Q_PROPERTY(int formMaxWidth READ formMaxWidth CONSTANT)
    Q_PROPERTY(int dialogMaxWidth READ dialogMaxWidth CONSTANT)
    Q_PROPERTY(int drawerMaxWidth READ drawerMaxWidth CONSTANT)
    Q_PROPERTY(int barHeight READ barHeight CONSTANT)

    // Radii.
    Q_PROPERTY(int radiusSmall READ radiusSmall CONSTANT)
    Q_PROPERTY(int radiusMedium READ radiusMedium CONSTANT)
    Q_PROPERTY(int radiusLarge READ radiusLarge CONSTANT)
    Q_PROPERTY(int radiusBubble READ radiusBubble CONSTANT)
    Q_PROPERTY(int radiusBubbleTight READ radiusBubbleTight CONSTANT)
    Q_PROPERTY(int radiusPill READ radiusPill CONSTANT)

    // Spacing.
    Q_PROPERTY(int spacingXs READ spacingXs CONSTANT)
    Q_PROPERTY(int spacingSm READ spacingSm CONSTANT)
    Q_PROPERTY(int spacingMd READ spacingMd CONSTANT)
    Q_PROPERTY(int spacingLg READ spacingLg CONSTANT)
    Q_PROPERTY(int spacingXl READ spacingXl CONSTANT)

    // Typography (pixel sizes).
    Q_PROPERTY(int fontDisplay READ fontDisplay CONSTANT)
    Q_PROPERTY(int fontTitle READ fontTitle CONSTANT)
    Q_PROPERTY(int fontHeading READ fontHeading CONSTANT)
    Q_PROPERTY(int fontBody READ fontBody CONSTANT)
    Q_PROPERTY(int fontSecondary READ fontSecondary CONSTANT)
    Q_PROPERTY(int fontCaption READ fontCaption CONSTANT)
    Q_PROPERTY(int fontMicro READ fontMicro CONSTANT)

public:
    explicit QmlTheme(QObject* parent = nullptr);

    bool isDark() const
    {
        return dark;
    }
    void setDark(bool value);

    QColor primary() const
    {
        return dark ? QColor{0x97, 0xCC, 0xF8} : QColor{0x2B, 0x6A, 0x8F};
    }
    QColor onPrimary() const
    {
        return dark ? QColor{0x00, 0x34, 0x4E} : QColor{0xFF, 0xFF, 0xFF};
    }
    QColor primaryContainer() const
    {
        return dark ? QColor{0x0B, 0x4D, 0x6F} : QColor{0xC9, 0xE6, 0xFF};
    }
    QColor onPrimaryContainer() const
    {
        return dark ? QColor{0xC9, 0xE6, 0xFF} : QColor{0x00, 0x1E, 0x2F};
    }
    QColor secondary() const
    {
        return dark ? QColor{0xB7, 0xC9, 0xD9} : QColor{0x50, 0x60, 0x6E};
    }
    QColor secondaryContainer() const
    {
        return dark ? QColor{0x38, 0x49, 0x56} : QColor{0xD3, 0xE5, 0xF5};
    }
    QColor onSecondaryContainer() const
    {
        return dark ? QColor{0xD3, 0xE5, 0xF5} : QColor{0x0C, 0x1D, 0x29};
    }
    QColor tertiaryContainer() const
    {
        return dark ? QColor{0x4D, 0x41, 0x62} : QColor{0xEB, 0xDD, 0xFF};
    }
    QColor onTertiaryContainer() const
    {
        return dark ? QColor{0xEB, 0xDD, 0xFF} : QColor{0x21, 0x16, 0x34};
    }

    QColor surface() const
    {
        return dark ? QColor{0x0F, 0x14, 0x18} : QColor{0xF7, 0xF9, 0xFC};
    }
    QColor surfaceLow() const
    {
        return dark ? QColor{0x17, 0x1C, 0x20} : QColor{0xF1, 0xF4, 0xF8};
    }
    QColor surfaceContainer() const
    {
        return dark ? QColor{0x1B, 0x20, 0x24} : QColor{0xEB, 0xEE, 0xF3};
    }
    QColor surfaceHigh() const
    {
        return dark ? QColor{0x26, 0x2A, 0x2F} : QColor{0xE5, 0xE8, 0xED};
    }
    QColor surfaceHighest() const
    {
        return dark ? QColor{0x30, 0x35, 0x3A} : QColor{0xDF, 0xE3, 0xE7};
    }
    QColor outline() const
    {
        return dark ? QColor{0x8B, 0x91, 0x98} : QColor{0x72, 0x78, 0x7E};
    }
    QColor outlineVariant() const
    {
        return dark ? QColor{0x41, 0x47, 0x4D} : QColor{0xC2, 0xC7, 0xCE};
    }
    QColor onSurface() const
    {
        return dark ? QColor{0xDF, 0xE3, 0xE8} : QColor{0x18, 0x1C, 0x20};
    }
    QColor onSurfaceVariant() const
    {
        return dark ? QColor{0xC2, 0xC7, 0xCE} : QColor{0x41, 0x47, 0x4D};
    }
    QColor error() const
    {
        return dark ? QColor{0xFF, 0xB4, 0xAB} : QColor{0xBA, 0x1A, 0x1A};
    }
    QColor onError() const
    {
        return dark ? QColor{0x69, 0x00, 0x05} : QColor{0xFF, 0xFF, 0xFF};
    }

    QColor online() const
    {
        return dark ? QColor{0x3D, 0xBB, 0x5D} : QColor{0x21, 0xA6, 0x4B};
    }
    QColor away() const
    {
        return dark ? QColor{0xF2, 0xB3, 0x3D} : QColor{0xBE, 0x86, 0x08};
    }
    QColor busy() const
    {
        return QColor{0xE5, 0x48, 0x4D};
    }
    QColor offline() const
    {
        return outline();
    }
    static QColor callBackground()
    {
        return QColor{0x12, 0x17, 0x1B};
    }
    QColor callGreen() const
    {
        return dark ? QColor{0x1B, 0x5E, 0x20} : QColor{0x00, 0x6E, 0x2C};
    }
    QColor callOnGreen() const
    {
        return QColor{0xFF, 0xFF, 0xFF};
    }
    static QColor callRed()
    {
        return QColor{0xD9, 0x30, 0x25};
    }
    static QColor callOnRed()
    {
        return QColor{0xFF, 0xFF, 0xFF};
    }
    static QColor scrim()
    {
        return QColor{0, 0, 0, 0x52};
    }
    static QColor videoScrim()
    {
        return QColor{0, 0, 0, 0x8A};
    }
    QColor hoverOverlay() const
    {
        return dark ? QColor{255, 255, 255, 0x10} : QColor{0, 0, 0, 0x0A};
    }

    static int twoPaneWidth()
    {
        return 720;
    }
    static int threePaneWidth()
    {
        return 1100;
    }
    static int listWidth()
    {
        return 360;
    }
    static int detailsWidth()
    {
        return 340;
    }
    static int bubbleMaxWidth()
    {
        return 560;
    }
    static int formMaxWidth()
    {
        return 600;
    }
    static int dialogMaxWidth()
    {
        return 400;
    }
    static int drawerMaxWidth()
    {
        return 320;
    }
    static int barHeight()
    {
        return 56;
    }

    static int radiusSmall()
    {
        return 6;
    }
    static int radiusMedium()
    {
        return 12;
    }
    static int radiusLarge()
    {
        return 16;
    }
    static int radiusBubble()
    {
        return 18;
    }
    static int radiusBubbleTight()
    {
        return 4;
    }
    static int radiusPill()
    {
        return 24;
    }

    static int spacingXs()
    {
        return 4;
    }
    static int spacingSm()
    {
        return 8;
    }
    static int spacingMd()
    {
        return 12;
    }
    static int spacingLg()
    {
        return 16;
    }
    static int spacingXl()
    {
        return 24;
    }

    static int fontDisplay()
    {
        return 28;
    }
    static int fontTitle()
    {
        return 20;
    }
    static int fontHeading()
    {
        return 16;
    }
    static int fontBody()
    {
        return 14;
    }
    static int fontSecondary()
    {
        return 13;
    }
    static int fontCaption()
    {
        return 12;
    }
    static int fontMicro()
    {
        return 11;
    }

    /** Helper for qTox QML monochrome icons stored in res.qrc under /themes/qml/. */
    Q_INVOKABLE static QUrl icon(const QString& name);

    /** Format a hex key or Tox ID into 4-character space-separated chunks for display. */
    Q_INVOKABLE static QString formatKey(const QString& key);

    /** Format a hex key abbreviated on 4-character chunk boundaries (e.g. `AAAA BBBB CCCC … XXXX YYYY ZZZZ`). */
    Q_INVOKABLE static QString formatKeyShort(const QString& key, int edgeChunks = 3);

    /** Collapse line breaks into spaces so single-line name/preview labels never expand vertically. */
    Q_INVOKABLE static QString singleLine(const QString& text);

signals:
    void changed();

private:
    bool dark{false};
};
