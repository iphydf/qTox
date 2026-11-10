/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2025-2026 The TokTok team.
 */

#pragma once

#include <QHostInfo>
#include <QList>

#include <functional>

class QHostAddress;
class QString;

namespace NetworkUtil {
using HostLookup = std::function<QHostInfo(const QString&)>;

QList<QHostAddress> ipAddresses(const QHostInfo& hostInfo, bool enableIPv6);
QHostInfo lookupHost(const QString& hostName);
void setHostLookup(HostLookup lookup);
} // namespace NetworkUtil
