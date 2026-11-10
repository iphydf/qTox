/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2020 by The qTox Project Contributors
 * Copyright © 2024-2026 The TokTok team.
 */

#pragma once

#include <QImage>

class QString;

/** Load an orientation-corrected chat preview image. Return a null QImage if invalid. */
QImage loadPreviewImage(const QString& filename);
