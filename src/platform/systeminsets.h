/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QMarginsF>
#include <QObject>

/**
 * @brief System window edge insets beyond the Qt safe area for bars and cutouts. This tracks the
 * on-screen keyboard while open.
 *
 * Values are in device-independent pixels and remain zero on desktop.
 */
class SystemInsets : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal left READ getLeft NOTIFY changed)
    Q_PROPERTY(qreal top READ getTop NOTIFY changed)
    Q_PROPERTY(qreal right READ getRight NOTIFY changed)
    Q_PROPERTY(qreal bottom READ getBottom NOTIFY changed)

public:
    /** Register as the single active instance. */
    explicit SystemInsets(QObject* parent = nullptr);
    ~SystemInsets() override;
    SystemInsets(const SystemInsets&) = delete;
    SystemInsets& operator=(const SystemInsets&) = delete;
    SystemInsets(SystemInsets&&) = delete;
    SystemInsets& operator=(SystemInsets&&) = delete;

    qreal getLeft() const;
    qreal getTop() const;
    qreal getRight() const;
    qreal getBottom() const;
    void set(const QMarginsF& newMargins);

    static SystemInsets* current();

signals:
    void changed();

private:
    QMarginsF margins;
};
