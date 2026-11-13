/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "src/model/group.h"

#include "mock/mockcoreidhandler.h"
#include "mock/mockgroupquery.h"
#include "src/friendlist.h"

#include <QHash>
#include <QtTest/QtTest>

#include <limits>

namespace {
/**
 * @brief Toxcore's peer numbers as they are now. Toxcore gives a new peer the
 * lowest free number, so a number can belong to someone else by the time
 * qTox handles an event about it.
 */
class RenumberingGroupQuery : public MockGroupQuery
{
public:
    ToxPk getGroupPeerPk(int groupNumber, int peerId) const override
    {
        std::ignore = groupNumber;
        return peers.value(peerId);
    }

    QHash<int, ToxPk> peers;
};

ToxPk peerKey(uint8_t first)
{
    uint8_t key[ToxPk::size] = {first};
    return ToxPk(key);
}
} // namespace

class TestGroup : public QObject
{
    Q_OBJECT

private slots:
    void privateMessageNotToNewHolderOfNumber();
};

/**
 * @brief Alice leaves and Bob joins with her number before qTox handles either
 * event. A private message to Alice must not go to that number, now Bob's.
 */
void TestGroup::privateMessageNotToNewHolderOfNumber()
{
    const ToxPk alice = peerKey(1);
    const ToxPk bob = peerKey(2);
    RenumberingGroupQuery query;
    MockCoreIdHandler idHandler;
    FriendList friendList;
    Group group(0, GroupId{}, QStringLiteral("group"), QStringLiteral("self"), query, idHandler,
                friendList);

    query.peers[3] = alice;
    group.onPeerJoin(3);

    query.peers[3] = bob;

    const uint32_t target = group.getPeerId(alice);
    const bool none = target == std::numeric_limits<uint32_t>::max();
    QVERIFY2(none || query.getGroupPeerPk(0, static_cast<int>(target)) == alice,
             "Alice's private message would go to Bob");
}

QTEST_GUILESS_MAIN(TestGroup)
#include "group_test.moc"
