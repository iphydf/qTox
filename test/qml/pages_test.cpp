/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "src/model/chatkind.h"
#include "src/platform/androidnotifier.h"
#include "src/platform/systeminsets.h"
#include "src/qml/avatarprovider.h"
#include "src/qml/callvideoprovider.h"
#include "src/qml/chatlistmodel.h"
#include "src/qml/previewprovider.h"
#include "src/qml/qmlchat.h"
#include "src/qml/qmltheme.h"
#include "src/qml/qrprovider.h"
#include "src/qml/remotemodels.h"
#include "src/qml/reversedmodel.h"
#include "test/qml/testservice.h"

#include <QAbstractItemModelReplica>
#include <QAbstractListModel>
#include <QAccessible>
#include <QClipboard>
#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QQmlExpression>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QRemoteObjectHost>
#include <QRemoteObjectNode>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>

#include <algorithm>
#include <memory>
#include <tox/tox.h>
#include <utility>

Q_IMPORT_QML_PLUGIN(qToxPlugin)

namespace {
/**
 * Check if @p list shows the bottom. The atYEnd property lags content height.
 */
bool showsEnd(const QObject& list)
{
    const qreal bottom = list.property("contentY").toReal() + list.property("height").toReal();
    const qreal end = list.property("originY").toReal() + list.property("contentHeight").toReal();
    return bottom >= end - 1;
}

// Public key not in friend list.
const QString strangerPk = QString{"AB"}.repeated(32);
// Offline friend key. Toxcore requires the last byte to be below 128. Repeating 32 equal bytes
// with zero nospam yields checksum 0.
const QString friendPk = QString{"12"}.repeated(32);
const QString friendId = friendPk + "00000000" + "0000";
} // namespace

/**
 * @brief Integration tests for the QML pages and Tox service.
 */
class TestPages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void followingListView();
    void systemInsets();
    void tapBeforeLogin();
    void pages();
    void tapAfterLogin();
    void backKey();
    void sendKeepsKeyboard();
    void messages();
    void longDialog();
    void responsiveLayout();
    void accessibility();
    void formattedMessage();
    void removeFriend();
    void selfAvatar();
    void noAvatar();
    void toxId();
    void newChatPreview();
    void sharedText();
    void search();
    void searchChats();
    void untrustedText();
    void picturePreview();
    void about();
    void friendRequestCollapse();
    void logout();

private:
    QQuickWindow* rootWindow() const;
    QQuickItem* currentPage() const;
    bool showing(const char* page) const;
    bool runOnRouter(const QString& code);
    QQuickItem* findText(const QRegularExpression& text) const;
    bool shownAsText(const QString& text) const;
    bool click(const QString& text) const;
    bool clickAccessible(const QString& name) const;
    QList<QAccessibleInterface*> accessibleNodes() const;
    bool warned();

    AndroidNotifier notifier;
    SystemInsets insets;
    std::unique_ptr<TestService> service;
    QQmlApplicationEngine engine;
    QList<QQmlError> warnings;
    QObject* router{nullptr};
    QQuickItem* contentArea{nullptr};
    QObject* stack{nullptr};
    QQuickItem* friendsPage{nullptr};
    QQuickItem* loginLoader{nullptr};
    QQuickItem* detailsLoader{nullptr};
};

void TestPages::initTestCase()
{
    // No remote listener is active.
    service = std::make_unique<TestService>(notifier, strangerPk, 1);
    QmlAppForeign::instance = service->qtox.get();
    QQuickStyle::setStyle("Material");
    // Enable accessibility because Qt Quick controls only expose accessible names
    // when active.
    QAccessible::setActive(true);
    connect(&engine, &QQmlEngine::warnings, this,
            [this](const QList<QQmlError>& newWarnings) { warnings += newWarnings; });
    engine.addImageProvider(QStringLiteral("avatar"), new AvatarProvider{*service->qtox});
    engine.addImageProvider(QStringLiteral("qr"), new QrProvider);
    engine.addImageProvider(QStringLiteral("preview"), new PreviewProvider);
    engine.addImageProvider(QStringLiteral("callvideo"), new CallVideoProvider{*service->qtox});
    engine.loadFromModule("qTox", "Main");
    QCOMPARE(engine.rootObjects().size(), 1);

    // Start in narrow phone geometry for single-pane navigation tests; responsiveLayout() checks
    // 2-pane and 3-pane desktop sizes explicitly.
    auto* root = engine.rootObjects().first();
    rootWindow()->resize(420, 760);
    router = root->findChild<QObject*>("router");
    contentArea = root->findChild<QQuickItem*>("contentArea");
    stack = root->findChild<QObject*>("detailStack");
    friendsPage = root->findChild<QQuickItem*>("friendsPage");
    loginLoader = root->findChild<QQuickItem*>("loginLoader");
    detailsLoader = root->findChild<QQuickItem*>("detailsLoader");
    QVERIFY(router != nullptr && contentArea != nullptr && stack != nullptr
            && friendsPage != nullptr && loginLoader != nullptr && detailsLoader != nullptr);
    QTRY_VERIFY(showing("LoginPage"));
    QVERIFY(!warned());
}

void TestPages::init()
{
    // Such as calls to the service that it never gets.
    QTest::failOnWarning(QRegularExpression{"remoteobjects|connectionToSource"});
}

void TestPages::cleanup()
{
    QVERIFY(!warned());
}

/** Whether QML warned since the last call, and what about. */
bool TestPages::warned()
{
    const QList<QQmlError> newWarnings = std::exchange(warnings, {});
    for (const QQmlError& warning : newWarnings) {
        qWarning() << warning;
    }
    return !newWarnings.isEmpty();
}

QQuickWindow* TestPages::rootWindow() const
{
    return qobject_cast<QQuickWindow*>(engine.rootObjects().first());
}

QQuickItem* TestPages::currentPage() const
{
    if (loginLoader->property("active").toBool()) {
        return loginLoader->property("item").value<QQuickItem*>();
    }
    if (detailsLoader->isVisible()) {
        return detailsLoader->property("item").value<QQuickItem*>();
    }
    if (stack->property("depth").toInt() > 0) {
        return stack->property("currentItem").value<QQuickItem*>();
    }
    return friendsPage;
}

bool TestPages::showing(const char* page) const
{
    // QML prefixes generated class names with the filename.
    const QQuickItem* current = currentPage();
    return current != nullptr && QByteArray{current->metaObject()->className()}.startsWith(page);
}

/** Evaluate @p code in the Router QML context. */
bool TestPages::runOnRouter(const QString& code)
{
    QQmlExpression expression{qmlContext(router), router, code};
    expression.evaluate();
    if (expression.hasError()) {
        qWarning() << expression.error();
        return false;
    }
    return true;
}

/** Find a visible label, text field or control matching @p text (including popups). */
QQuickItem* TestPages::findText(const QRegularExpression& text) const
{
    QList<QQuickItem*> items{qobject_cast<QQuickWindow*>(engine.rootObjects().first())->contentItem()};
    while (!items.isEmpty()) {
        QQuickItem* item = items.takeLast();
        if (!item->isVisible()) {
            continue;
        }
        if ((item->inherits("QQuickText") || item->inherits("QQuickTextInput")
             || item->inherits("QQuickControl"))
            && text.match(item->property("text").toString()).hasMatch()) {
            return item;
        }
        items += item->childItems();
    }
    return nullptr;
}

/**
 * @brief Return true if the window displays @p text verbatim rather than HTML. HTML could
 * load external images.
 */
bool TestPages::shownAsText(const QString& text) const
{
    bool shown = false;
    QList<QQuickItem*> items{qobject_cast<QQuickWindow*>(engine.rootObjects().first())->contentItem()};
    while (!items.isEmpty()) {
        QQuickItem* item = items.takeLast();
        if (!item->isVisible()) {
            continue;
        }
        if (item->inherits("QQuickText") && item->property("text").toString().contains(text)) {
            if (item->property("textFormat").toInt() != Qt::PlainText) {
                qWarning() << "As HTML:" << item->property("text").toString() << "in"
                           << item->parentItem();
                return false;
            }
            shown = true;
        }
        items += item->childItems();
    }
    return shown;
}

/**
 * @brief Click the visible label or control matching @p text exactly.
 *
 * Do not call this inside QTRY_VERIFY() because it re-evaluates after succeeding.
 */
bool TestPages::click(const QString& text) const
{
    const QRegularExpression pattern{
        QRegularExpression::anchoredPattern(QRegularExpression::escape(text))};
    QQuickItem* item = nullptr;
    if (!QTest::qWaitFor([&] { return (item = findText(pattern)) != nullptr; })) {
        return false;
    }
    // Scroll the item into view.
    for (QQuickItem* parent = item->parentItem(); parent != nullptr; parent = parent->parentItem()) {
        if (parent->inherits("QQuickFlickable")) {
            const auto* content = parent->property("contentItem").value<QQuickItem*>();
            const qreal top = item->mapToItem(content, QPointF{}).y();
            const qreal end =
                std::max(0.0, parent->property("contentHeight").toReal() - parent->height());
            parent->setProperty("contentY", std::clamp(top - parent->height() / 2, 0.0, end));
            break;
        }
    }
    QTest::mouseClick(item->window(), Qt::LeftButton, {},
                      item->mapToScene(item->boundingRect().center()).toPoint());
    return true;
}

/** Click the first visible button/control whose accessible name or description matches @p name. */
bool TestPages::clickAccessible(const QString& name) const
{
    QQuickItem* target = nullptr;
    const bool found = QTest::qWaitFor([&] {
        for (QAccessibleInterface* node : accessibleNodes()) {
            if (node->role() == QAccessible::Button
                && (node->text(QAccessible::Name) == name
                    || node->text(QAccessible::Description) == name)) {
                auto* item = qobject_cast<QQuickItem*>(node->object());
                if (item != nullptr && item->isVisible()) {
                    target = item;
                    return true;
                }
            }
        }
        return false;
    });
    if (!found || target == nullptr) {
        return false;
    }
    QTest::mouseClick(target->window(), Qt::LeftButton, {},
                      target->mapToScene(target->boundingRect().center()).toPoint());
    return true;
}

/** Return all visible accessible nodes in the window (including popups). */
QList<QAccessibleInterface*> TestPages::accessibleNodes() const
{
    QList<QAccessibleInterface*> nodes;
    QList<QAccessibleInterface*> todo{
        QAccessible::queryAccessibleInterface(qobject_cast<QWindow*>(engine.rootObjects().first()))};
    while (!todo.isEmpty()) {
        QAccessibleInterface* node = todo.takeLast();
        if (node == nullptr || node->state().invisible) {
            continue;
        }
        nodes += node;
        for (int i = 0; i < node->childCount(); ++i) {
            todo += node->child(i);
        }
    }
    return nodes;
}

void TestPages::followingListView()
{
    // Append-only 20,000-row source behind FetchRootSize + client-side ReversedModel, matching
    // ChatPage's BottomToTop ListView: opening and reopening must stay at the latest row without
    // fetching row 0 (oldest).
    struct SizedRows final : QAbstractListModel
    {
        int count = 20000;
        int rowCount(const QModelIndex& parent = {}) const override
        {
            return parent.isValid() ? 0 : count;
        }
        QVariant data(const QModelIndex& idx, int role) const override
        {
            return idx.isValid() && role == Qt::UserRole ? QVariant{40} : QVariant{};
        }
        QHash<int, QByteArray> roleNames() const override
        {
            return {{Qt::UserRole, "size"}};
        }
        void appendOne()
        {
            beginInsertRows({}, count, count);
            ++count;
            endInsertRows();
        }
    };
    SizedRows rows;
    const QUrl url{QStringLiteral("local:%1/rows").arg(service->dir.path())};
    QRemoteObjectHost host{url};
    host.enableRemoting(&rows, "rows", {Qt::UserRole});
    QRemoteObjectNode node;
    node.connectToNode(url);
    const std::unique_ptr<QAbstractItemModelReplica> replica{
        node.acquireModel("rows", QtRemoteObjects::FetchRootSize)};
    QTRY_COMPARE(replica->rowCount(), 20000);
    ReversedModel reversed{*replica};

    QQmlComponent component{&engine};
    component.setData(R"(
        import QtQuick

        Window {
            property alias list: list
            property alias model: list.model

            width: 100
            height: 400
            visible: true

            ListView {
                id: list

                property bool following: true

                function pinToBottom() {
                    if (following && !moving)
                        positionViewAtBeginning();
                }

                anchors.fill: parent
                verticalLayoutDirection: ListView.BottomToTop
                onMovementEnded: following = atYEnd
                onCountChanged: pinToBottom()
                onHeightChanged: pinToBottom()
                onContentHeightChanged: Qt.callLater(pinToBottom)
                delegate: Item {
                    required property int size

                    width: 100
                    height: size > 0 ? size : 48
                }
            }
        }
    )",
                      QUrl{});
    const auto describe = [](const QObject& list) {
        return QStringLiteral("contentY=%1 h=%2 originY=%3 contentH=%4 atYEnd=%5 atYBeg=%6")
            .arg(list.property("contentY").toReal())
            .arg(list.property("height").toReal())
            .arg(list.property("originY").toReal())
            .arg(list.property("contentHeight").toReal())
            .arg(list.property("atYEnd").toBool())
            .arg(list.property("atYBeginning").toBool());
    };
    const auto openAndCheck = [&](std::unique_ptr<QObject>& out) {
        out.reset(component.create());
        auto* window = qobject_cast<QQuickWindow*>(out.get());
        QVERIFY2(window != nullptr, qPrintable(component.errorString()));
        QVERIFY(QTest::qWaitForWindowExposed(window));
        out->setProperty("model", QVariant::fromValue(&reversed));
        const QObject& list = *out->property("list").value<QObject*>();
        QTRY_COMPARE(list.property("count").toInt(), rows.count);
        QTRY_VERIFY(replica->hasData(replica->index(rows.count - 1, 0), Qt::UserRole));
        QTRY_VERIFY2(showsEnd(list), qPrintable(describe(list)));
        // Oldest row (index 0 in the source model) must stay untouched until scrolling up.
        QVERIFY(!replica->hasData(replica->index(0, 0), Qt::UserRole));
    };

    // First open and reopen against an already-initialized 20,000-row replica.
    std::unique_ptr<QObject> first;
    openAndCheck(first);
    first.reset();
    std::unique_ptr<QObject> root;
    openAndCheck(root);
    if (QTest::currentTestFailed()) {
        return;
    }
    auto* window = qobject_cast<QQuickWindow*>(root.get());
    const QObject& list = *root->property("list").value<QObject*>();

    // As when the keyboard opens.
    window->setHeight(200);
    QTRY_COMPARE(list.property("height").toReal(), 200.0);
    QTRY_VERIFY2(showsEnd(list), qPrintable(describe(list)));

    // A new message appended at the tail of the source model appears at index 0 (newest).
    rows.appendOne();
    QTRY_COMPARE(list.property("count").toInt(), 20001);
    QTest::qWait(100);
    QTRY_VERIFY2(showsEnd(list), qPrintable(describe(list)));
}

void TestPages::systemInsets()
{
    const auto& page = *contentArea;
    const int windowHeight = rootWindow()->height();

    // As with the keyboard open under the status bar.
    insets.set({0, 24, 0, 300});
    QTRY_COMPARE(page.y(), 24.0);
    QCOMPARE(page.y() + page.height(), windowHeight - 300.0);

    insets.set({});
    QTRY_COMPARE(page.height(), qreal(windowHeight));
}

void TestPages::tapBeforeLogin()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, strangerPk));
    service->qtox->createProfile("pages", "", false);
    QTRY_VERIFY(showing("ChatPage"));
    QCOMPARE(currentPage()->property("chatId").toString(), strangerPk);
    QCOMPARE(router->property("depth").toInt(), 1);

    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::pages()
{
    // Top-level routes that open without arguments.
    struct Route
    {
        const char* name;
        const char* type;
    };
    for (const Route route : {Route{"add", "AddPage"}, Route{"addFriend", "AddFriendPage"},
                              Route{"requests", "RequestsPage"}, Route{"settings", "SettingsPage"}}) {
        QVERIFY(runOnRouter(QStringLiteral("show('%1')").arg(route.name)));
        QTRY_VERIFY2(showing(route.type), route.type);
        QVERIFY(runOnRouter("pop()"));
        QTRY_VERIFY(showing("FriendsPage"));
    }
}

void TestPages::tapAfterLogin()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, strangerPk));
    QTRY_VERIFY(showing("ChatPage"));

    // Requests and invites are inline at the top of FriendsPage, so tapping a request notification
    // returns to the root chat list.
    service->qtox->open(RemoteModels::friendRequests);
    QTRY_VERIFY(showing("FriendsPage"));
    QCOMPARE(router->property("depth").toInt(), 0);
}

void TestPages::backKey()
{
    QCOMPARE(QmlTheme::singleLine(QStringLiteral(" \U0001F4BE\n\n\r\n\U0001F345 ")),
             QStringLiteral("\U0001F4BE \U0001F345"));

    QVERIFY(runOnRouter("show('settings')"));
    QTRY_VERIFY(showing("SettingsPage"));
    QWindow* window = rootWindow();
    // Activate the window to receive shortcuts.
    window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(window));

    // Back with an AppMenu open must close only the menu and accept KeyRelease(Key_Back) so
    // Qt's Android plugin never backgrounds the app right after closing a popup.
    QTest::keyClick(window, Qt::Key_Back);
    QTRY_VERIFY(showing("FriendsPage"));

    QVERIFY(clickAccessible(QStringLiteral("Change your status")) || click(QStringLiteral("Online")));
    QTRY_VERIFY(service->qtox->hasOpenPopup());
    QVERIFY(findText(QRegularExpression{QStringLiteral("^Away$")}) != nullptr);
    QKeyEvent press{QEvent::KeyPress, Qt::Key_Back, Qt::NoModifier};
    QKeyEvent release{QEvent::KeyRelease, Qt::Key_Back, Qt::NoModifier};
    QCoreApplication::sendEvent(window, &press);
    QCoreApplication::sendEvent(window, &release);
    QVERIFY(release.isAccepted());
    QTRY_VERIFY(!service->qtox->hasOpenPopup());
    QVERIFY(showing("FriendsPage"));
}

void TestPages::sendKeepsKeyboard()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, strangerPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    auto* input = currentPage()->findChild<QQuickItem*>("messageInput");
    auto* send = currentPage()->findChild<QQuickItem*>("sendButton");
    QVERIFY(input != nullptr && send != nullptr);
    input->forceActiveFocus();
    input->setProperty("text", "Hello");

    // Retain focus on the text field so the keyboard stays open. Closing it on press would
    // shift the button before release.
    QTest::mouseClick(send->window(), Qt::LeftButton, {},
                      send->mapToScene(send->boundingRect().center()).toPoint());
    QTRY_COMPARE(input->property("text").toString(), QString{});
    QVERIFY(input->hasActiveFocus());
}

void TestPages::messages()
{
    QCOMPARE(service->qtox->addFriend(friendId, {}), QString{});
    QTRY_COMPARE(service->qtox->getChats()->rowCount(), 1);
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(QMetaObject::invokeMethod(currentPage()->property("chat").value<QObject*>(),
                                      "sendMessage", QString{"Hello"}));

    QQuickItem* message = nullptr;
    QTRY_VERIFY((message = findText(QRegularExpression{"^Hello$"})) != nullptr);
    // A text message makes no buttons or menu: making them for each message slowed opening a chat.
    const QObject& bubble = *message->parentItem();
    for (const QObject* child : bubble.findChildren<QObject*>()) {
        QVERIFY2(!child->inherits("QQuickAbstractButton") && !child->inherits("QQuickPopup"),
                 child->metaObject()->className());
    }
    QTRY_VERIFY(findText(QRegularExpression{"^Today$"}));
    // The friend is offline.
    const QQuickItem* state = findText(QRegularExpression{"^Sending, "});
    QVERIFY(state != nullptr);
    // Inside the bubble, also when wider than the message.
    QVERIFY(state->x() >= 0);

    const QPoint point = message->mapToScene(message->boundingRect().center()).toPoint();
    QTest::mousePress(message->window(), Qt::LeftButton, {}, point);
    QQuickItem* copy = nullptr;
    QTRY_VERIFY((copy = findText(QRegularExpression{"^Copy$"})) != nullptr);
    QTest::mouseRelease(message->window(), Qt::LeftButton, {}, point);
    QTest::mouseClick(copy->window(), Qt::LeftButton, {},
                      copy->mapToScene(copy->boundingRect().center()).toPoint());
    QTRY_COMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("Hello"));
    QTRY_VERIFY(findText(QRegularExpression{"^Copy$"}) == nullptr);

    // Quote puts the message in the message box, followed by a line break.
    QTest::mousePress(message->window(), Qt::LeftButton, {}, point);
    QQuickItem* quote = nullptr;
    QTRY_VERIFY((quote = findText(QRegularExpression{"^Quote$"})) != nullptr);
    QTest::mouseRelease(message->window(), Qt::LeftButton, {}, point);
    QTest::mouseClick(quote->window(), Qt::LeftButton, {},
                      quote->mapToScene(quote->boundingRect().center()).toPoint());
    auto* input = currentPage()->findChild<QQuickItem*>("messageInput");
    QVERIFY(input != nullptr);
    QTRY_COMPARE(input->property("text").toString(), QStringLiteral("> Hello\n"));
    QVERIFY(input->hasActiveFocus());
    input->setProperty("text", QString{});

    // Verify the chat list displays the last message.
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(findText(QRegularExpression{"^You: Hello$"}));
}

void TestPages::longDialog()
{
    QAbstractItemModel& chats = *service->qtox->getChats();
    const int before = chats.rowCount();
    constexpr int conferences = 20;
    for (int i = 0; i < conferences; ++i) {
        service->qtox->createConference(QStringLiteral("Conference %1").arg(i), {});
    }
    QTRY_COMPARE(chats.rowCount(), before + conferences);

    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(clickAccessible("Details"));
    QTRY_VERIFY(showing("FriendDetailsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());

    // As with the keyboard open under the status bar.
    insets.set({0, 24, 0, 300});
    // The button for it is disabled because the friend is offline.
    QObject* dialog = nullptr;
    for (QObject* child : currentPage()->findChildren<QObject*>()) {
        if (child->inherits("QQuickDialog")
            && child->property("title").toString() == "Invite to a conference or group") {
            dialog = child;
        }
    }
    QVERIFY(dialog != nullptr);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("opened").toBool());
    const auto* background = dialog->property("background").value<QQuickItem*>();
    const QRectF shown = background->mapRectToScene(background->boundingRect());
    QVERIFY2(shown.top() >= 24 && shown.bottom() <= rootWindow()->height() - 300,
             qPrintable(QStringLiteral("from %1 to %2").arg(shown.top()).arg(shown.bottom())));

    // This is the last row.
    QVERIFY(click("New conference"));
    QTRY_COMPARE(chats.rowCount(), before + conferences + 1);
    QTRY_VERIFY(!dialog->property("visible").toBool());

    insets.set({});
    for (int row = chats.rowCount() - 1; row >= 0; --row) {
        const QModelIndex chat = chats.index(row, 0);
        if (chat.data(ChatListModel::KindRole).value<ChatKind::Kind>() == ChatKind::Kind::Conference) {
            service->qtox->leaveConference(chat.data(ChatListModel::IdRole).toString());
        }
    }
    QTRY_COMPARE(chats.rowCount(), before);
    QVERIFY(runOnRouter("popToRoot()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    // Wait until the notice no longer covers any buttons.
    QTRY_VERIFY(findText(QRegularExpression{"^Invited "}) == nullptr);
}

void TestPages::responsiveLayout()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());

    // Phone (1 pane): chat list hidden behind the chat.
    QVERIFY(!rootWindow()->property("wide").toBool());
    QVERIFY(!friendsPage->isVisible());

    // Tablet / narrow desktop (2 panes): chat list and chat visible side by side.
    rootWindow()->resize(1000, 700);
    QTRY_VERIFY(rootWindow()->property("wide").toBool());
    QVERIFY(!rootWindow()->property("superWide").toBool());
    QVERIFY(friendsPage->isVisible());
    QCOMPARE(friendsPage->width(), 360.0);
    QVERIFY(!detailsLoader->isVisible());

    // Opening details in 2-pane mode replaces the right pane.
    QVERIFY(clickAccessible("Details"));
    QTRY_VERIFY(showing("FriendDetailsPage"));
    QVERIFY(!detailsLoader->isVisible());

    // Wide desktop (3 panes): chat stays open beside the 340 px details panel.
    rootWindow()->resize(1200, 700);
    QTRY_VERIFY(rootWindow()->property("superWide").toBool());
    QTRY_VERIFY(detailsLoader->isVisible());
    QCOMPARE(detailsLoader->width(), 340.0);
    QVERIFY(showing("FriendDetailsPage"));
    auto* under = stack->property("currentItem").value<QQuickItem*>();
    QVERIFY(under != nullptr && QByteArray{under->metaObject()->className()}.startsWith("ChatPage"));

    // Escape closes the details panel first while keeping the chat open.
    rootWindow()->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(rootWindow()));
    QTest::keyClick(rootWindow(), Qt::Key_Escape);
    QTRY_VERIFY(!detailsLoader->isVisible());
    QTRY_VERIFY(showing("ChatPage"));

    // Restore narrow phone geometry for remaining tests.
    rootWindow()->resize(420, 760);
    QTRY_VERIFY(!rootWindow()->property("wide").toBool());
    QVERIFY(runOnRouter("popToRoot()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::accessibility()
{
    // Reopen the chat from messages() with a single undelivered message.
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());

    // Every button and row must have a worded accessible name instead of a bare
    // symbol like ⋮.
    const QRegularExpression word{QStringLiteral("\\p{L}")};
    // Find the first button or row lacking letters in the accessible name.
    const auto unnamed = [&] {
        for (QAccessibleInterface* node : accessibleNodes()) {
            const QString name = node->text(QAccessible::Name);
            if ((node->role() == QAccessible::Button || node->role() == QAccessible::ListItem)
                && !word.match(name).hasMatch()) {
                return QStringLiteral("\"%1\" in %2")
                    .arg(name, node->object()->parent()->metaObject()->className());
            }
        }
        return QString{};
    };
    QCOMPARE(unnamed(), QString{});

    // Verify a message is read as a single unit and tapping opens the context
    // menu.
    QAccessibleInterface* message = nullptr;
    QTRY_VERIFY([&] {
        for (QAccessibleInterface* node : accessibleNodes()) {
            if (node->role() == QAccessible::ListItem
                && node->text(QAccessible::Name).startsWith("You, Hello, Sending, ")) {
                message = node;
            }
        }
        return message != nullptr;
    }());
    QVERIFY(message->actionInterface() != nullptr);
    QVERIFY(message->actionInterface()->actionNames().contains(
        QAccessibleActionInterface::pressAction()));
    message->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_VERIFY(findText(QRegularExpression{"^Copy$"}));
    QTest::keyClick(qobject_cast<QWindow*>(engine.rootObjects().first()), Qt::Key_Escape);
    QTRY_VERIFY(!findText(QRegularExpression{"^Copy$"}));

    // Verify a chat row is read as a single unit.
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QCOMPARE(unnamed(), QString{});
    const QList<QAccessibleInterface*> rows = accessibleNodes();
    const auto row = std::find_if(rows.begin(), rows.end(), [](QAccessibleInterface* node) {
        return node->role() == QAccessible::ListItem
               && node->text(QAccessible::Name).contains("Offline, You: Hello, ");
    });
    QVERIFY(row != rows.end());

    // Verify screen readers can activate the row. Qt only exposes pressAction
    // on controls declaring it.
    QVERIFY(
        (*row)->actionInterface()->actionNames().contains(QAccessibleActionInterface::pressAction()));
    (*row)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_VERIFY(showing("ChatPage"));
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::formattedMessage()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    const QString toxId = strangerPk + QStringLiteral("0000000000AB");
    QVERIFY(QMetaObject::invokeMethod(currentPage()->property("chat").value<QObject*>(),
                                      "sendMessage", QStringLiteral("*Add* tox:%1").arg(toxId)));

    // Match the Widgets UI message formatting.
    QQuickItem* message = nullptr;
    QTRY_VERIFY((message = findText(QRegularExpression{"^<b>\\*Add\\*</b> <a href="})) != nullptr);
    QVERIFY(QMetaObject::invokeMethod(message, "linkActivated", QStringLiteral("tox:%1").arg(toxId)));
    QTRY_VERIFY(showing("AddFriendPage"));
    QVERIFY(findText(QRegularExpression{QRegularExpression::anchoredPattern(toxId)}) != nullptr);

    QVERIFY(runOnRouter("popToRoot()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
}

void TestPages::removeFriend()
{
    service->qtox->open(RemoteModels::chat(ChatKind::Kind::Friend, friendPk));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(clickAccessible("Details"));
    QTRY_VERIFY(showing("FriendDetailsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(findText(QRegularExpression{QStringLiteral("1212([ \\n]1212){15}")}));

    QVERIFY(click("Remove friend"));
    QVERIFY(click("Remove"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_COMPARE(service->qtox->getChats()->rowCount(), 0);
    QTRY_VERIFY(!stack->property("busy").toBool());
}

void TestPages::selfAvatar()
{
    QTemporaryFile picture;
    QVERIFY(picture.open());
    QImage image{64, 64, QImage::Format_RGB32};
    image.fill(Qt::blue);
    QVERIFY(image.save(&picture, "PNG"));
    picture.close();
    service->qtox->setAvatar(QUrl::fromLocalFile(picture.fileName()));
    QTRY_VERIFY(service->qtox->hasOwnAvatar());

    QVERIFY(runOnRouter("show('settings')"));
    QTRY_VERIFY(showing("SettingsPage"));
    const auto shown = [this] {
        for (auto* item : currentPage()->findChildren<QQuickItem*>()) {
            if (item->inherits("QQuickImage")
                && item->property("source").toString().startsWith("image://avatar/self/")) {
                return item->property("status").toInt() == 1;
            }
        }
        return false;
    };
    QTRY_VERIFY(shown());
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::noAvatar()
{
    QQmlComponent component{&engine, "qTox", "Avatar"};
    const std::unique_ptr<QObject> avatar{
        component.createWithInitialProperties({{"source", "image://avatar/0/nobody/"}})};
    QVERIFY(avatar != nullptr);
    QTRY_VERIFY(!warnings.isEmpty());
    QVERIFY(warned());
    // The letter stays visible.
    QVERIFY(qobject_cast<QQuickItem*>(avatar.get())->childItems().first()->isVisible());
}

void TestPages::toxId()
{
    QVERIFY(runOnRouter("show('toxId')"));
    QTRY_VERIFY(showing("ToxIdPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    const auto qr = [this]() -> QQuickItem* {
        for (auto* item : currentPage()->findChildren<QQuickItem*>()) {
            if (item->inherits("QQuickImage")
                && item->property("source").toString().startsWith("image://qr/")) {
                return item;
            }
        }
        return nullptr;
    };
    QTRY_VERIFY(qr() != nullptr && qr()->property("status").toInt() == 1);

    // The top left finder pattern, 7 modules wide, after a blank border of 4.
    QrProvider provider;
    QSize size;
    const QImage code =
        provider.requestImage(qr()->property("source").toString().remove("image://qr/"), &size,
                              QSize{400, 400});
    QCOMPARE(size, code.size());
    int border = 0;
    while (border < code.width() && code.pixelColor(border, border) == Qt::white) {
        ++border;
    }
    const int module = border / 4;
    QVERIFY(module > 1);
    QCOMPARE(border % 4, 0);
    QCOMPARE(code.pixelColor(border + 7 * module - 1, border), QColor{Qt::black});
    QCOMPARE(code.pixelColor(border + 7 * module, border), QColor{Qt::white});

    const QString selfId = service->qtox->getSelfId();
    QVERIFY(click("New NoSpam"));
    QVERIFY(click("Change"));
    QTRY_VERIFY(service->qtox->getSelfId() != selfId);
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("^Change$")}) == nullptr);

    // Edit NoSpam manually (accepts lowercase and spaces, rejects invalid values).
    QVERIFY(!service->qtox->setNospam("1234"));
    QVERIFY(!service->qtox->setNospam("+1234567"));
    QVERIFY(!service->qtox->setNospam("0x123456"));
    QVERIFY(!service->qtox->setNospam("ZZZZZZZZ"));
    QVERIFY(click("Edit NoSpam"));
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("^Spaces are ignored\\.$")}) != nullptr);
    QTRY_VERIFY(rootWindow()->activeFocusItem() != nullptr
                && rootWindow()->activeFocusItem()->inherits("QQuickTextInput"));
    rootWindow()->activeFocusItem()->setProperty("text", "dead beef");
    QVERIFY(click("Save"));
    QTRY_COMPARE(service->qtox->getSelfId().mid(64, 8), QStringLiteral("DEADBEEF"));
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("DEAD BEEF")}) != nullptr);

    // Restore the previous NoSpam (e.g. after an accidental reset).
    QVERIFY(service->qtox->setNospam(selfId.mid(64, 8)));
    QTRY_COMPARE(service->qtox->getSelfId(), selfId);

    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::newChatPreview()
{
    QVERIFY(showing("FriendsPage"));
    const QSignalSpy created{service->qtox.get(), &QmlApp::chatAdded};
    service->qtox->createConference("Plans", {});
    QTRY_COMPARE(created.count(), 1);
    QTRY_VERIFY(findText(QRegularExpression{"^Plans$"}) != nullptr);

    // This row was added after initial display. Verify the preview belongs to this row.
    service->qtox->chat(ChatKind::Kind::Conference, created[0][1].toString())->sendMessage("Agenda");
    QTRY_VERIFY(findText(QRegularExpression{"Agenda"}) != nullptr);

    // A new row that moves to the top, above one with a message.
    service->qtox->createConference("Later", {});
    QTRY_COMPARE(created.count(), 2);
    QTRY_VERIFY(findText(QRegularExpression{"^Later$"}) != nullptr);
    service->qtox->chat(ChatKind::Kind::Conference, created[1][1].toString())->sendMessage("Tomorrow");
    QTRY_VERIFY(findText(QRegularExpression{"Tomorrow"}) != nullptr);
    QVERIFY(findText(QRegularExpression{"Agenda"}) != nullptr);
}

void TestPages::sharedText()
{
    QVERIFY(showing("FriendsPage"));
    service->qtox->receiveShare({}, "Look at this");
    QTRY_VERIFY(showing("SharePage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(click("Plans"));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    const auto* input = currentPage()->findChild<QQuickItem*>("messageInput");
    QVERIFY(input != nullptr);
    QCOMPARE(input->property("text").toString(), QStringLiteral("Look at this"));

    // Return to the chat list instead of the chooser.
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::search()
{
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(click("Plans"));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(clickAccessible("More options"));
    QVERIFY(click("Search"));
    QQuickItem* field = nullptr;
    for (auto* item : currentPage()->findChildren<QQuickItem*>()) {
        if (item->inherits("QQuickTextField") && item->property("placeholderText") == "Search") {
            field = item;
        }
    }
    QVERIFY(field != nullptr);
    QTRY_VERIFY(field->isVisible());
    field->setProperty("text", "agen");
    QVERIFY(QMetaObject::invokeMethod(field, "forceActiveFocus"));
    QTest::keyClick(field->window(), Qt::Key_Return);
    QTRY_COMPARE(currentPage()->property("foundRow").toInt(), 0);

    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
}

void TestPages::searchChats()
{
    QVERIFY(showing("FriendsPage"));
    QTRY_VERIFY(findText(QRegularExpression{"^Plans$"}) != nullptr);
    QTRY_VERIFY(findText(QRegularExpression{"^Later$"}) != nullptr);
    QVERIFY(clickAccessible("Search"));
    service->qtox->setChatFilter("pla");
    QTRY_VERIFY(findText(QRegularExpression{"^Later$"}) == nullptr);
    QVERIFY(findText(QRegularExpression{"^Plans$"}) != nullptr);
    service->qtox->setChatFilter("nobody");
    QTRY_VERIFY(findText(QRegularExpression{"^No chats with that name.$"}) != nullptr);
    service->qtox->setChatFilter({});
    QTRY_VERIFY(findText(QRegularExpression{"^Later$"}) != nullptr);

    // Pressing back on Android closes the search first.
    QVERIFY(currentPage()->property("searching").toBool());
    QVERIFY(QMetaObject::invokeMethod(engine.rootObjects().first(), "close"));
    QTRY_VERIFY(!currentPage()->property("searching").toBool());
    QVERIFY(showing("FriendsPage"));
}

void TestPages::untrustedText()
{
    // Test an HTML-like user or conference name.
    const QString name = QStringLiteral("<b>Bold</b>");
    QVERIFY(showing("FriendsPage"));
    const QSignalSpy created{service->qtox.get(), &QmlApp::chatAdded};
    service->qtox->createConference(name, {});
    QTRY_COMPARE(created.count(), 1);
    QTRY_VERIFY(shownAsText(name));

    QVERIFY(click(name));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(shownAsText(name));
    QVERIFY(clickAccessible("Details"));
    QTRY_VERIFY(showing("ConferenceDetailsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(shownAsText(name));
    QVERIFY(QMetaObject::invokeMethod(service->qtox.get(), "notice", name));
    QTRY_VERIFY(shownAsText(name));
    QVERIFY(QMetaObject::invokeMethod(service->qtox.get(), "error", name, QStringLiteral("Text")));
    QTRY_VERIFY(shownAsText(name));
    QVERIFY(click("OK"));
    QTRY_VERIFY(findText(QRegularExpression{"^Text$"}) == nullptr);

    // Require confirmation before leaving like the Widgets UI.
    QVERIFY(click("Leave conference"));
    QVERIFY(click("Leave"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(findText(QRegularExpression{QRegularExpression::escape(name)}) == nullptr);
    QTRY_VERIFY(!stack->property("busy").toBool());

    // Test HTML escaping for the self name displayed in groups.
    const QString selfName = service->qtox->getSelfName();
    service->qtox->setSelfName(name);
    QTRY_VERIFY(shownAsText(name));
    service->qtox->createGroup(QStringLiteral("Group"), {});
    QTRY_COMPARE(created.count(), 2);
    QVERIFY(click("Group"));
    QTRY_VERIFY(showing("ChatPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(clickAccessible("Details"));
    QTRY_VERIFY(showing("GroupDetailsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    QVERIFY(shownAsText(name));

    QVERIFY(click("Leave group"));
    QVERIFY(click("Leave"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(!stack->property("busy").toBool());
    service->qtox->setSelfName(selfName);
}

void TestPages::picturePreview()
{
    QTemporaryDir dir;
    QImage picture{800, 600, QImage::Format_RGB32};
    picture.fill(Qt::green);
    QVERIFY(picture.save(dir.filePath("photo.jpg")));
    PreviewProvider provider;
    QSize size;
    const QImage shown = provider.requestImage(QString::fromLatin1(QUrl::toPercentEncoding(
                                                   dir.filePath("photo.jpg"))),
                                               &size, QSize{240, 240});
    QCOMPARE(shown.size(), (QSize{240, 180}));
    QCOMPARE(size, shown.size());

    // Reject non-image file extensions.
    QVERIFY(QFile::copy(dir.filePath("photo.jpg"), dir.filePath("photo.txt")));
    QVERIFY(
        provider
            .requestImage(QString::fromLatin1(QUrl::toPercentEncoding(dir.filePath("photo.txt"))),
                          &size, {})
            .isNull());
}

void TestPages::about()
{
    QVERIFY(runOnRouter("show('about')"));
    QTRY_VERIFY(showing("AboutPage"));
    QVERIFY(findText(QRegularExpression{QStringLiteral("^toxcore version: %1\\.%2\\.%3$")
                                            .arg(tox_version_major())
                                            .arg(tox_version_minor())
                                            .arg(tox_version_patch())}));
    QVERIFY(findText(QRegularExpression{QStringLiteral("^Qt version: %1$").arg(QT_VERSION_STR)}));
    QVERIFY(runOnRouter("pop()"));
    QTRY_VERIFY(showing("FriendsPage"));
}

void TestPages::friendRequestCollapse()
{
    // Seed 3 pending friend requests in the profile INI, then log back in.
    service->qtox->logout();
    QTRY_VERIFY(showing("LoginPage"));

    QStringList keys;
    {
        QSettings ini{service->dir.filePath("pages.ini"), QSettings::IniFormat};
        ini.beginGroup("Requests");
        ini.beginWriteArray("Request", 3);
        for (int i = 0; i < 3; ++i) {
            const QString key =
                QStringLiteral("%1").arg(i + 1, 2, 16, QLatin1Char('0')).repeated(32).toUpper();
            keys.append(key);
            ini.setArrayIndex(i);
            ini.setValue("addr", key);
            ini.setValue("message", QStringLiteral("Hello %1").arg(i + 1));
            ini.setValue("read", false);
        }
        ini.endArray();
        ini.endGroup();
        ini.sync();
    }

    service->qtox->loadProfile("pages", "", false);
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_COMPARE(service->qtox->getFriendRequestCount(), 3);

    // At 3+ pending items, FriendsPage collapses inline cards into a summary banner.
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("^Requests and invites \\(3\\)$")})
                != nullptr);
    QCOMPARE(findText(QRegularExpression{QStringLiteral("^Accept$")}), nullptr);

    // Tapping a request notification at 3+ opens the virtualized RequestsPage directly.
    service->qtox->open(RemoteModels::friendRequests);
    QTRY_VERIFY(showing("RequestsPage"));
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("^Reject all$")}) != nullptr);

    // Dropping back to 2 pending items restores inline cards and hides the banner.
    service->qtox->rejectFriendRequest(keys.first());
    QTRY_COMPARE(service->qtox->getFriendRequestCount(), 2);
    QVERIFY(runOnRouter("popToRoot()"));
    QTRY_VERIFY(showing("FriendsPage"));
    QTRY_VERIFY(findText(QRegularExpression{QStringLiteral("^Accept$")}) != nullptr);
    QCOMPARE(findText(QRegularExpression{QStringLiteral("^Requests and invites \\(")}), nullptr);

    // Bulk reject clears the remaining requests.
    service->qtox->rejectAllFriendRequests();
    QTRY_COMPARE(service->qtox->getFriendRequestCount(), 0);
    QCOMPARE(findText(QRegularExpression{QStringLiteral("^Accept$")}), nullptr);
}

void TestPages::logout()
{
    const QAbstractItemModel& chats = *service->qtox->getChats();
    service->qtox->createConference("Conference", {});
    QTRY_VERIFY(chats.rowCount() > 0);
    const QSignalSpy resets{&chats, &QAbstractItemModel::modelReset};

    service->qtox->logout();
    QTRY_VERIFY(showing("LoginPage"));
    QCOMPARE(router->property("depth").toInt(), 0);
    QTRY_COMPARE(chats.rowCount(), 0);
    QCOMPARE(resets.count(), 0);
}

QTEST_MAIN(TestPages)
#include "pages_test.moc"
