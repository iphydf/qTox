/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "friendrequestmanager.h"

#include "src/core/core.h"
#include "src/persistence/settings.h"

#include <QDebug>

FriendRequestManager::FriendRequestManager(Settings& settings_, QObject* parent)
    : QObject{parent}
    , settings{settings_}
{
}

void FriendRequestManager::connectToCore(Core& core_)
{
    core = &core_;
    connect(core, &Core::friendRequestReceived, this, &FriendRequestManager::onRequestReceived);
    // Sending a mutual request accepts the incoming request.
    connect(core, &Core::requestSent, this, [this](const ToxPk& friendPk) {
        if (remove(friendPk)) {
            emit removed(friendPk);
        }
    });
}

void FriendRequestManager::accept(const ToxPk& friendPk)
{
    if (core == nullptr || !remove(friendPk)) {
        return;
    }
    core->acceptFriendRequest(friendPk);
    emit removed(friendPk);
}

void FriendRequestManager::reject(const ToxPk& friendPk)
{
    if (remove(friendPk)) {
        emit removed(friendPk);
    }
}

void FriendRequestManager::rejectAll()
{
    const int count = settings.getFriendRequestSize();
    if (count == 0) {
        return;
    }
    for (int row = count - 1; row >= 0; --row) {
        settings.removeFriendRequest(row);
    }
    settings.savePersonal();
    emit cleared();
}

void FriendRequestManager::onRequestReceived(const ToxPk& friendPk, const QString& message)
{
    const QString address = friendPk.toString();
    if (settings.getFriendRequestSize() >= maxPending) {
        bool exists = false;
        for (int row = 0; row < settings.getFriendRequestSize(); ++row) {
            if (settings.getFriendRequest(row).address == address) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            qWarning() << "Ignoring friend request: pending queue reached" << maxPending;
            return;
        }
    }
    if (settings.addFriendRequest(address, message)) {
        emit received(friendPk, message);
    }
}

bool FriendRequestManager::remove(const ToxPk& friendPk)
{
    for (int row = 0; row < settings.getFriendRequestSize(); ++row) {
        if (ToxPk{settings.getFriendRequest(row).address} == friendPk) {
            settings.removeFriendRequest(row);
            settings.savePersonal();
            return true;
        }
    }
    return false;
}
