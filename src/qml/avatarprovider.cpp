/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "avatarprovider.h"

#include "src/qml/qmlapp.h"

#include <QFuture>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <functional>

namespace {
/**
 * @brief Crop the centre square of @p picture into a circle.
 */
QImage cropToCircle(const QImage& picture, const QSize& requestedSize)
{
    if (picture.isNull()) {
        return {};
    }
    const int side = std::min(picture.width(), picture.height());
    const QRect middle{(picture.width() - side) / 2, (picture.height() - side) / 2, side, side};
    const int target =
        requestedSize.isValid() ? std::min(requestedSize.width(), requestedSize.height()) : side;
    QImage round{target, target, QImage::Format_ARGB32_Premultiplied};
    round.fill(Qt::transparent);
    QPainter painter{&round};
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath circle;
    circle.addEllipse(round.rect());
    painter.setClipPath(circle);
    painter.drawImage(round.rect(), picture, middle);
    painter.end();
    return round;
}

class AvatarResponse : public QQuickImageResponse
{
public:
    AvatarResponse(QmlApp& qtox, const QString& id, const QSize& requestedSize)
    {
        // We can only use the replicas in the thread of QmlApp. Even reading a
        // QAbstractItemModelReplica changes the cache.
        QtFuture::makeReadyVoidFuture()
            .then(&qtox, [&qtox, id] { return qtox.avatar(id); })
            .then(this, [this, requestedSize](const std::function<QImage()>& decode) {
                image = cropToCircle(decode(), requestedSize);
                emit finished();
            });
    }

    QQuickTextureFactory* textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(image);
    }

    QString errorString() const override
    {
        return image.isNull() ? QStringLiteral("No such avatar") : QString{};
    }

    void cancel() override
    {
        // Qt only deletes us after this.
        emit finished();
    }

private:
    QImage image;
};
} // namespace

AvatarProvider::AvatarProvider(QmlApp& qtox_)
    : qtox{qtox_}
{
}

QString AvatarProvider::source(ChatKind::Kind kind, const QString& id, const QString& hash)
{
    // Wait until the replica populates the ID (Qt 6.11 stringifies an unpopulated
    // QAbstractItemModelReplica role as "undefined").
    if (id.isEmpty() || id == QLatin1StringView{"undefined"}) {
        return {};
    }
    return QStringLiteral("image://avatar/%1/%2/%3").arg(static_cast<int>(kind)).arg(id, hash);
}

QQuickImageResponse* AvatarProvider::requestImageResponse(const QString& id, const QSize& requestedSize)
{
    return new AvatarResponse{qtox, id, requestedSize};
}
