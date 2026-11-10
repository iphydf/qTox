/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QByteArray>
#include <QString>

#include <functional>
#include <optional>

class QObject;
class QUrl;

namespace Files {
/** Convert a FileDialog URL to a QFile path (or content: URL on Android). */
QString path(const QUrl& file);

/** The name the user sees of a file that a FileDialog chose. */
QString name(const QUrl& file);

/**
 * @brief Read a file off the GUI thread because content: providers may be slow.
 * Invokes @p done on @p context thread with nullopt on error.
 */
void read(const QString& path, QObject* context, std::function<void(std::optional<QByteArray>)> done);

/** Replace file contents with @p data off the GUI thread and report success. */
void write(const QString& path, const QByteArray& data, QObject* context,
           std::function<void(bool)> done);

/** Copy @p source in chunks off the GUI thread to handle large files. */
void copy(const QString& source, const QString& target, QObject* context,
          std::function<void(bool)> done);
} // namespace Files
