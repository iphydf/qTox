/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/model/chatkind.h"

#include <QQuickImageProvider>

class QmlApp;

/**
 * @brief Render circular avatars requested by QmlApp.
 */
class AvatarProvider : public QQuickImageProvider
{
public:
    explicit AvatarProvider(const QmlApp& qtox);

    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

    /**
     * @brief Build the avatar image source for @p id with ChatListModel::avatarHash() @p hash.
     * Empty without @p id.
     */
    static QString source(ChatKind::Kind kind, const QString& id, const QString& hash);

private:
    const QmlApp& qtox;
};
