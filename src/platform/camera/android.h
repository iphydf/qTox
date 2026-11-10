/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QPair>
#include <QString>
#include <QVector>

#ifdef Q_OS_ANDROID
struct VideoMode;

/**
 * @brief Camera enumeration for the FFmpeg android_camera input. Device names use the
 * Android camera list index (camera_index).
 */
namespace androidcamera {
// Return cameras ordered front, back and other.
QVector<QPair<QString, QString>> getDeviceList();
QVector<VideoMode> getDeviceModes(const QString& devName);
} // namespace androidcamera
#endif
