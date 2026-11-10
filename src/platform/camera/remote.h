/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include "src/video/videomode.h"

#include <QByteArray>
#include <QPair>
#include <QString>
#include <QVector>

struct AVDictionary;
struct AVFormatContext;

namespace remote {
class Backend
{
public:
    Backend() = default;
    virtual ~Backend();
    Backend(const Backend&) = default;
    Backend& operator=(const Backend&) = default;
    Backend(Backend&&) = default;
    Backend& operator=(Backend&&) = default;

    virtual QVector<QPair<QString, QString>> getDeviceList() = 0;
    virtual QVector<VideoMode> getDeviceModes(const QString& devName) = 0;
    virtual bool openCamera(const QString& devName, int width, int height, double fps) = 0;
    virtual void closeCamera() = 0;
};

void setBackend(Backend* backend);
bool isActive();
void pushFrame(const QByteArray& jpeg);
void failOpen();

QVector<QPair<QString, QString>> getDeviceList();
QVector<VideoMode> getDeviceModes(const QString& devName);
AVFormatContext* openCamera(const QString& devName, AVDictionary** options);
void closeCamera(AVFormatContext** context);
} // namespace remote
