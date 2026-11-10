/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QQuickImageProvider>

/**
 * @brief Image provider for sent and received picture previews.
 *
 * An image://preview/ source contains the percent-encoded file path.
 */
class PreviewProvider : public QQuickImageProvider
{
public:
    PreviewProvider();

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;
};
