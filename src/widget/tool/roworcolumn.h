/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QObject>

class QBoxLayout;
class QWidget;

/**
 * @brief Switch a box layout between row and column depending on available width.
 *
 * Watch the parent widget so narrow windows stack items vertically while wide windows align them
 * in a row.
 */
class RowOrColumn : public QObject
{
    Q_OBJECT
public:
    RowOrColumn(QBoxLayout& layout, QWidget& container);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    int rowWidth() const;
    void update();

    QBoxLayout& layout;
};
