/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QQuickImageProvider>

/**
 * @brief Render percent-encoded text from image://qr/ URLs as QR codes.
 */
class QrProvider : public QQuickImageProvider
{
public:
    QrProvider();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;
};
