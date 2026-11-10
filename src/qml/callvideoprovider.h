/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QQuickImageProvider>

class QmlApp;

/**
 * @brief Provide QmlApp callVideo and selfVideo streams for remote and local call video.
 */
class CallVideoProvider : public QQuickImageProvider
{
public:
    explicit CallVideoProvider(const QmlApp& qtox);

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

private:
    const QmlApp& qtox;
};
