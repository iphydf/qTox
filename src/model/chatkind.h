/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#pragma once

#include <QObject>

#include <optional>

class Chat;

/**
 * @brief Supported chat types: friend, conference or group.
 */
namespace ChatKind {
Q_NAMESPACE

enum class Kind
{
    Friend,
    Conference,
    Group,
};
Q_ENUM_NS(Kind)

/** Convert an int from the Tox service interface to a Kind. */
inline std::optional<Kind> fromInt(int kind)
{
    switch (static_cast<Kind>(kind)) {
    case Kind::Friend:
    case Kind::Conference:
    case Kind::Group:
        return static_cast<Kind>(kind);
    }
    return std::nullopt;
}

/** The kind of @p chat. */
Kind of(const Chat& chat);
} // namespace ChatKind
