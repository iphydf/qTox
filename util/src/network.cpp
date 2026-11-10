/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2025-2026 The TokTok team.
 */

#include "util/network.h"

#include <QHostAddress>
#include <QHostInfo>

#include <mutex>
#include <utility>

namespace {
std::mutex& lookupMutex()
{
    static std::mutex mutex;
    return mutex;
}

NetworkUtil::HostLookup& hostLookup()
{
    static NetworkUtil::HostLookup lookup;
    return lookup;
}
} // namespace

QList<QHostAddress> NetworkUtil::ipAddresses(const QHostInfo& hostInfo, bool enableIPv6)
{
    QList<QHostAddress> addresses;
    for (const QHostAddress& address : hostInfo.addresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol) {
            addresses.append(address);
        } else if (enableIPv6 && address.protocol() == QAbstractSocket::IPv6Protocol) {
            addresses.append(address);
        }
    }
    return addresses;
}

QHostInfo NetworkUtil::lookupHost(const QString& hostName)
{
    HostLookup lookup;
    {
        const std::scoped_lock<std::mutex> lock{lookupMutex()};
        lookup = hostLookup();
    }
    if (lookup) {
        return lookup(hostName);
    }
    return QHostInfo::fromName(hostName);
}

void NetworkUtil::setHostLookup(HostLookup lookup)
{
    const std::scoped_lock<std::mutex> lock{lookupMutex()};
    hostLookup() = std::move(lookup);
}
