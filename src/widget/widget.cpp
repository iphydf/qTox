/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2014-2022 by The qTox Project Contributors
 * Copyright © 2024-2026 The TokTok team.
 */

#include "widget.h"

#include <QActionGroup>
#include <QClipboard>
#include <QDebug>
#include <QDesktopServices>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QShortcut>
#include <QString>
#include <QSvgRenderer>
#include <QWindow>

#include <cassert>
#include <memory>
#ifdef Q_OS_MACOS
#include <QMenuBar>
#include <QSignalMapper>
#endif

#include "circlewidget.h"
#include "conferencewidget.h"
#include "contentdialog.h"
#include "contentlayout.h"
#include "friendlistwidget.h"
#include "friendwidget.h"
#include "groupwidget.h"
#include "maskablepixmapwidget.h"
#include "splitterrestorer.h"

#include "audio/audio.h"
#include "form/conferenceform.h"
#include "form/groupform.h"
#include "src/chatlog/content/filetransferwidget.h"
#include "src/chatlog/documentcache.h"
#include "src/conferencelist.h"
#include "src/core/core.h"
#include "src/core/coreav.h"
#include "src/core/corefile.h"
#include "src/friendlist.h"
#include "src/grouplist.h"
#include "src/ipc.h"
#include "src/model/callmanager.h"
#include "src/model/chathistory.h"
#include "src/model/chatkind.h"
#include "src/model/chatmanager.h"
#include "src/model/chatroom/conferenceroom.h"
#include "src/model/chatroom/friendchatroom.h"
#include "src/model/chatroom/grouproom.h"
#include "src/model/conference.h"
#include "src/model/conferenceinvite.h"
#include "src/model/destination.h"
#include "src/model/filemanager.h"
#include "src/model/friend.h"
#include "src/model/friendrequestmanager.h"
#include "src/model/group.h"
#include "src/model/groupinvite.h"
#include "src/model/groupmessagedispatcher.h"
#include "src/model/invitemanager.h"
#include "src/model/profile/profileinfo.h"
#include "src/model/session.h"
#include "src/model/status.h"
#include "src/net/updatecheck.h"
#include "src/nexus.h"
#include "src/persistence/profile.h"
#include "src/persistence/settings.h"
#include "src/persistence/smileypack.h"
#include "src/platform/androidintents.h"
#include "src/platform/androidnotifier.h"
#include "src/platform/keepalive.h"
#include "src/platform/movetoback.h"
#include "src/platform/systeminsets.h"
#include "src/platform/timer.h"
#include "src/translator.h"
#include "src/widget/contentdialogmanager.h"
#include "src/widget/form/addfriendform.h"
#include "src/widget/form/chatform.h"
#include "src/widget/form/conferenceinviteform.h"
#include "src/widget/form/filesform.h"
#include "src/widget/form/groupinviteform.h"
#include "src/widget/form/profileform.h"
#include "src/widget/form/settingswidget.h"
#include "src/widget/style.h"
#include "src/widget/tool/messageboxmanager.h"
#include "src/widget/tool/toxsave.h"
#include "tool/removechatdialog.h"

namespace {
// Previous minimum window width. At or above this width the layout uses two
// panes.
constexpr int twoPaneMinWidth = 775;

const QString activateHandlerKey("activate");
const QString saveHandlerKey("save");

} // namespace

bool Widget::toxActivateEventHandler(const QByteArray& data, void* userData)
{
    std::ignore = data;

    qDebug() << "Handling" << activateHandlerKey << "event from other instance";
    static_cast<Widget*>(userData)->forceShow();
    return true;
}

Widget* Widget::instance{nullptr};

Widget::Widget(Session& session, CameraSource& cameraSource_, Settings& settings_, Style& style_,
               IPC& ipc_, Nexus& nexus_, QWidget* parent)
    : QMainWindow(parent)
    , profile{session.getProfile()}
    , trayMenu{nullptr}
    , ui(new Ui::MainWindow)
    , activeChatroomWidget{nullptr}
    , eventFlag(false)
    , eventIcon(false)
    , audio(session.getAudio())
    , settings(settings_)
    , smileyPack(new SmileyPack(settings))
    , documentCache(new DocumentCache(*smileyPack, settings))
    , cameraSource{cameraSource_}
    , style{style_}
    , messageBoxManager(new MessageBoxManager(this))
    , friendList(&session.getFriendList())
    , conferenceList(&session.getConferenceList())
    , groupList(&session.getGroupList())
    , contentDialogManager(new ContentDialogManager(*friendList))
    , ipc{ipc_}
    , toxSave(new ToxSave{settings, ipc, this})
    , nexus{nexus_}
{
    chatManager = &session.getChatManager();
    callManager = &session.getCallManager();
    inviteManager = &session.getInviteManager();
    fileManager = &session.getFileManager();
    friendRequestManager = &session.getFriendRequestManager();
    notificationGenerator = &session.getNotificationGenerator();
    profileInfo = &session.getProfileInfo();
    session.setDialogsManager(contentDialogManager.get());

    installEventFilter(this);
    const QString locale = settings.getTranslationInUse();
    Translator::translate(locale);
}

void Widget::init()
{
    keepAlive = std::make_unique<Platform::KeepAlive>();

    ui->setupUi(this);

    const QIcon themeIcon = QIcon::fromTheme("qtox");
    if (!themeIcon.isNull()) {
        setWindowIcon(themeIcon);
    }

    // Initialised once and early. Notifications can happen through system backends
    // before we initialise the tray icon (if that even ever happens).
#ifdef Q_OS_ANDROID
    notifier = std::make_unique<AndroidNotifier>();
#else
    auto desktop = std::make_unique<DesktopNotify>(settings, nullptr);
    desktopNotify = desktop.get();
    notifier = std::move(desktop);
#endif
    notifier->showStatus(tr("Offline"));
    notifications =
        std::make_unique<Notifications>(*notifier, settings, *notificationGenerator, *chatManager,
                                        *callManager, *inviteManager, *friendRequestManager,
                                        *fileManager, *friendList, *conferenceList, *groupList,
                                        [this](const Chat& chat) { return isInFront(chat); });
    // Tapped notifications.
    connect(new AndroidIntents(this), &AndroidIntents::openRequested, this, &Widget::openDestination);
    connect(notifications.get(), &Notifications::answered, this, [this](const Chat& chat) {
        // Mark chat read.
        if (GenericChatroomWidget* widget = chatroomWidget(chat)) {
            widget->resetEventFlags();
            widget->updateStatusLight();
        }
    });

    timer = new QTimer();
    timer->start(1000);

    icon_size = 15;

    actionShow = new QAction(this);
    connect(actionShow, &QAction::triggered, this, &Widget::forceShow);

    // Preparing icons and set their size
    statusOnline = new QAction(this);
    statusOnline->setIcon(
        prepareIcon(Status::getIconPath(Status::Status::Online), icon_size, icon_size));
    connect(statusOnline, &QAction::triggered, this, &Widget::setStatusOnline);

    statusAway = new QAction(this);
    statusAway->setIcon(prepareIcon(Status::getIconPath(Status::Status::Away), icon_size, icon_size));
    connect(statusAway, &QAction::triggered, this, &Widget::setStatusAway);

    statusBusy = new QAction(this);
    statusBusy->setIcon(prepareIcon(Status::getIconPath(Status::Status::Busy), icon_size, icon_size));
    connect(statusBusy, &QAction::triggered, this, &Widget::setStatusBusy);

    actionLogout = new QAction(this);
    actionLogout->setIcon(prepareIcon(":/img/others/logout-icon.svg", icon_size, icon_size));

    actionQuit = new QAction(this);
#ifndef Q_OS_MACOS
    actionQuit->setMenuRole(QAction::QuitRole);
#endif

    actionQuit->setIcon(prepareIcon(style.getImagePath("rejectCall/rejectCall.svg", settings),
                                    icon_size, icon_size));
    connect(actionQuit, &QAction::triggered, qApp, &QApplication::quit);

    layout()->setContentsMargins(0, 0, 0, 0);

    profilePicture = new MaskablePixmapWidget(this, QSize(40, 40), ":/img/avatar_mask.svg");
    profilePicture->setPixmap(QPixmap(":/img/contact_dark.svg"));
    profilePicture->setClickable(true);
    profilePicture->setObjectName("selfAvatar");
    ui->myProfile->insertWidget(0, profilePicture);
    ui->myProfile->insertSpacing(1, 7);

    filterMenu = new QMenu(this);
    filterGroup = new QActionGroup(this);
    filterDisplayGroup = new QActionGroup(this);

    filterDisplayName = new QAction(this);
    filterDisplayName->setCheckable(true);
    filterDisplayName->setChecked(true);
    filterDisplayGroup->addAction(filterDisplayName);
    filterMenu->addAction(filterDisplayName);
    filterDisplayActivity = new QAction(this);
    filterDisplayActivity->setCheckable(true);
    filterDisplayGroup->addAction(filterDisplayActivity);
    filterMenu->addAction(filterDisplayActivity);
    settings.getFriendSortingMode() == FriendListWidget::SortingMode::Name
        ? filterDisplayName->setChecked(true)
        : filterDisplayActivity->setChecked(true);
    filterMenu->addSeparator();

    filterAllAction = new QAction(this);
    filterAllAction->setCheckable(true);
    filterAllAction->setChecked(true);
    filterGroup->addAction(filterAllAction);
    filterMenu->addAction(filterAllAction);
    filterOnlineAction = new QAction(this);
    filterOnlineAction->setCheckable(true);
    filterGroup->addAction(filterOnlineAction);
    filterMenu->addAction(filterOnlineAction);
    filterOfflineAction = new QAction(this);
    filterOfflineAction->setCheckable(true);
    filterGroup->addAction(filterOfflineAction);
    filterMenu->addAction(filterOfflineAction);
    filterFriendsAction = new QAction(this);
    filterFriendsAction->setCheckable(true);
    filterGroup->addAction(filterFriendsAction);
    filterMenu->addAction(filterFriendsAction);
    filterConferencesAction = new QAction(this);
    filterConferencesAction->setCheckable(true);
    filterGroup->addAction(filterConferencesAction);
    filterMenu->addAction(filterConferencesAction);
    filterGroupsAction = new QAction(this);
    filterGroupsAction->setCheckable(true);
    filterGroup->addAction(filterGroupsAction);
    filterMenu->addAction(filterGroupsAction);

    ui->searchContactFilterBox->setMenu(filterMenu);

    core = &profile.getCore();

    connect(chatManager, &ChatManager::messageReceived, this, &Widget::onMessageReceived);
    connect(fileManager, &FileManager::offered, this,
            [this](const ToxFile& file, const ToxPk& friendPk) {
                std::ignore = file;
                newFriendMessageAlert(friendPk, true);
            });
    connect(inviteManager, &InviteManager::added, this, &Widget::onInviteAdded);
    connect(inviteManager, &InviteManager::received, this, [this](const ToxPk& friendPk) {
        updateFriendActivity(*friendList->findFriend(friendPk));
    });
    connect(chatManager, &ChatManager::friendAdded, this, &Widget::onFriendModelAdded);
    connect(chatManager, &ChatManager::conferenceAdded, this, &Widget::onConferenceModelAdded);
    connect(chatManager, &ChatManager::conferenceNeedsName, this, &Widget::onConferenceNeedsName);
    connect(chatManager, &ChatManager::groupAdded, this, &Widget::onGroupModelAdded);

    chatListWidget = new FriendListWidget(*core, this, settings, style, *messageBoxManager,
                                          *friendList, *conferenceList, *groupList, profile,
                                          settings.getConferencePosition());
    connect(chatListWidget, &FriendListWidget::searchCircle, this, &Widget::searchCircle);
    connect(chatListWidget, &FriendListWidget::connectCircleWidget, this, &Widget::connectCircleWidget);
    ui->friendList->setWidget(chatListWidget);
    ui->friendList->setLayoutDirection(Qt::RightToLeft);
    ui->friendList->setContextMenuPolicy(Qt::CustomContextMenu);

    ui->statusLabel->setEditable(true);

    auto* statusButtonMenu = new QMenu(ui->statusButton);
    statusButtonMenu->addAction(statusOnline);
    statusButtonMenu->addAction(statusAway);
    statusButtonMenu->addAction(statusBusy);
    ui->statusButton->setMenu(statusButtonMenu);

    // disable proportional scaling
    ui->mainSplitter->setStretchFactor(0, 0);
    ui->mainSplitter->setStretchFactor(1, 1);

    onStatusSet(Status::Status::Offline);

    // Disable some widgets until we're connected to the DHT
    ui->statusButton->setEnabled(false);

    style.setThemeColor(settings.getThemeColor(), settings.getThemeColor());
    const QString getImagePath(const QString& filename, const Settings& settings);

    CoreFile* coreFile = core->getCoreFile();
    filesForm = new FilesForm(*coreFile, settings, style, *messageBoxManager, *friendList);
    connect(fileManager, &FileManager::updated, filesForm, &FilesForm::onFileUpdated);
    addFriendForm = new AddFriendForm(core->getSelfId(), settings, style, *messageBoxManager, *core);
    conferenceInviteForm = new ConferenceInviteForm(settings, *core);
    groupInviteForm = new GroupInviteForm(settings, *core);

    updateCheck = std::make_unique<UpdateCheck>(settings);
    connect(updateCheck.get(), &UpdateCheck::updateAvailable, this, &Widget::onUpdateAvailable);
    settingsWidget = new SettingsWidget(*updateCheck, audio, core, *smileyPack, cameraSource,
                                        settings, style, *messageBoxManager, profile, this);
    updateCheck->checkForUpdate();

    debugWidget = new DebugWidget(settings.getPaths(), style, this);

    connect(profileInfo, &ProfileInfo::loginRequested, &nexus, &Nexus::showLogin);
    profileForm = new ProfileForm(profileInfo, settings, style, *messageBoxManager);

    ui->debugButton->setVisible(settings.getEnableDebug());

    // connect logout tray menu action
    connect(actionLogout, &QAction::triggered, profileForm, &ProfileForm::onLogoutClicked);

    connect(&profile, &Profile::selfAvatarChanged, profileForm, &ProfileForm::onSelfAvatarLoaded);

    connect(ui->addButton, &QPushButton::clicked, this, &Widget::onAddClicked);
    connect(ui->conferenceButton, &QPushButton::clicked, this, &Widget::onConferenceClicked);
    connect(ui->groupButton, &QPushButton::clicked, this, &Widget::onGroupClicked);
    connect(ui->transferButton, &QPushButton::clicked, this, &Widget::onTransferClicked);
    connect(ui->settingsButton, &QPushButton::clicked, this, &Widget::onShowSettings);
    connect(ui->debugButton, &QPushButton::clicked, this, &Widget::onShowDebug);
    connect(profilePicture, &MaskablePixmapWidget::clicked, this, &Widget::showProfile);
    connect(ui->nameLabel, &CroppingLabel::clicked, this, &Widget::showProfile);
    connect(ui->statusLabel, &CroppingLabel::editFinished, this, &Widget::onStatusMessageChanged);
    connect(ui->mainSplitter, &QSplitter::splitterMoved, this, &Widget::onSplitterMoved);
    connect(addFriendForm, &AddFriendForm::friendRequested, this, &Widget::friendRequested);
    connect(conferenceInviteForm, &ConferenceInviteForm::conferenceCreate, core,
            &Core::createConference);
    connect(groupInviteForm, &GroupInviteForm::groupCreate, core, &Core::createGroup);
    connect(timer, &QTimer::timeout, this, &Widget::onUserAwayCheck);
    connect(timer, &QTimer::timeout, this, &Widget::onEventIconTick);
    connect(timer, &QTimer::timeout, this, &Widget::onTryCreateTrayIcon);
    connect(ui->searchContactText, &QLineEdit::textChanged, this, &Widget::searchChats);
    connect(filterGroup, &QActionGroup::triggered, this, &Widget::searchChats);
    connect(filterDisplayGroup, &QActionGroup::triggered, this, &Widget::changeDisplayMode);
    connect(ui->friendList, &QWidget::customContextMenuRequested, this, &Widget::friendListContextMenu);

    // keyboard shortcuts
    auto* const quitShortcut = new QShortcut(Qt::CTRL | Qt::Key_Q, this);
    connect(quitShortcut, &QShortcut::activated, qApp, &QApplication::quit);
    new QShortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab, this, this, &Widget::previousChat);
    new QShortcut(Qt::CTRL | Qt::Key_Tab, this, this, &Widget::nextChat);
    new QShortcut(Qt::CTRL | Qt::Key_PageUp, this, this, &Widget::previousChat);
    new QShortcut(Qt::CTRL | Qt::Key_PageDown, this, this, &Widget::nextChat);
    new QShortcut(Qt::Key_F11, this, this, &Widget::toggleFullScreen);

#ifdef Q_OS_MACOS
    QMenuBar* globalMenu = nexus.globalMenuBar;
    QAction* windowMenu = nexus.windowMenu->menuAction();
    QAction* viewMenu = nexus.viewMenu->menuAction();
    QAction* frontAction = nexus.frontAction;

    fileMenu = globalMenu->insertMenu(viewMenu, new QMenu(this));

    editProfileAction = fileMenu->menu()->addAction(QString());
    connect(editProfileAction, &QAction::triggered, this, &Widget::showProfile);

    changeStatusMenu = fileMenu->menu()->addMenu(QString());
    fileMenu->menu()->addAction(changeStatusMenu->menuAction());
    changeStatusMenu->addAction(statusOnline);
    changeStatusMenu->addSeparator();
    changeStatusMenu->addAction(statusAway);
    changeStatusMenu->addAction(statusBusy);

    fileMenu->menu()->addSeparator();
    logoutAction = fileMenu->menu()->addAction(QString());
    connect(logoutAction, &QAction::triggered, this, [this]() { nexus.showLogin(); });

    editMenu = globalMenu->insertMenu(viewMenu, new QMenu(this));
    editMenu->menu()->addSeparator();

    viewMenu->menu()->insertMenu(nexus.fullScreenAction, filterMenu);
    viewMenu->menu()->insertSeparator(nexus.fullScreenAction);

    contactMenu = globalMenu->insertMenu(windowMenu, new QMenu(this));

    addContactAction = contactMenu->menu()->addAction(QString());
    connect(addContactAction, &QAction::triggered, this, &Widget::onAddClicked);

    nextConversationAction = new QAction(this);
    nexus.windowMenu->insertAction(frontAction, nextConversationAction);
    nextConversationAction->setShortcut(QKeySequence::SelectNextPage);
    connect(nextConversationAction, &QAction::triggered, this, [this]() {
        if (contentDialogManager->current() == QApplication::activeWindow())
            contentDialogManager->current()->cycleChats(true);
        else if (QApplication::activeWindow() == this)
            cycleChats(true);
    });

    previousConversationAction = new QAction(this);
    nexus.windowMenu->insertAction(frontAction, previousConversationAction);
    previousConversationAction->setShortcut(QKeySequence::SelectPreviousPage);
    connect(previousConversationAction, &QAction::triggered, this, [this] {
        if (contentDialogManager->current() == QApplication::activeWindow())
            contentDialogManager->current()->cycleChats(false);
        else if (QApplication::activeWindow() == this)
            cycleChats(false);
    });

    windowMenu->menu()->insertSeparator(frontAction);

    QAction* preferencesAction = viewMenu->menu()->addAction(QString());
    preferencesAction->setMenuRole(QAction::PreferencesRole);
    connect(preferencesAction, &QAction::triggered, this, &Widget::onShowSettings);

    QAction* aboutAction = viewMenu->menu()->addAction(QString());
    aboutAction->setMenuRole(QAction::AboutRole);
    connect(aboutAction, &QAction::triggered, this, [this]() {
        onShowSettings();
        settingsWidget->showAbout();
    });

    auto* dockChangeStatusMenu = new QMenu(tr("Status"), this);
    dockChangeStatusMenu->addAction(statusOnline);
    statusOnline->setIconVisibleInMenu(true);
    dockChangeStatusMenu->addSeparator();
    dockChangeStatusMenu->addAction(statusAway);
    dockChangeStatusMenu->addAction(statusBusy);
    nexus.dockMenu->addAction(dockChangeStatusMenu->menuAction());

    connect(this, &Widget::windowStateChanged, &nexus, &Nexus::onWindowStateChanged);
#endif

    // Pad the window so the on-screen keyboard pushes content up instead of covering it. Qt
    // already clears system bars.
    auto* systemInsets = new SystemInsets(this);
    connect(systemInsets, &SystemInsets::changed, this, [this, systemInsets] {
        ui->centralwidget->setContentsMargins(qRound(systemInsets->getLeft()),
                                              qRound(systemInsets->getTop()),
                                              qRound(systemInsets->getRight()),
                                              qRound(systemInsets->getBottom()));
    });

    contentLayout = nullptr;
    onSeparateWindowChanged(settings.getSeparateWindow(), false);

    ui->addButton->setCheckable(true);
    ui->conferenceButton->setCheckable(true);
    ui->groupButton->setCheckable(true);
    QIcon groupButtonIcon;
    groupButtonIcon.addPixmap(QPixmap(":/img/group.svg"), QIcon::Normal);
    groupButtonIcon.addPixmap(QPixmap(":/img/group.svg"), QIcon::Disabled);
    ui->groupButton->setIcon(groupButtonIcon);
    ui->transferButton->setCheckable(true);
    ui->settingsButton->setCheckable(true);
    ui->debugButton->setCheckable(true);

    if (contentLayout != nullptr) {
        resetContent();
    }

    // restore window state
    restoreGeometry(settings.getWindowGeometry());
    restoreState(settings.getWindowState());
    SplitterRestorer restorer(ui->mainSplitter);
    restorer.restore(settings.getSplitterState(), size());

    friendRequestsButton = nullptr;
    conferenceInvitesButton = nullptr;
    groupInvitesButton = nullptr;
    unreadConferenceInvites = 0;
    unreadGroupInvites = 0;

    connect(addFriendForm, &AddFriendForm::friendRequested, this, &Widget::friendRequestsUpdate);
    connect(addFriendForm, &AddFriendForm::friendRequestsSeen, this, &Widget::friendRequestsUpdate);
    connect(addFriendForm, &AddFriendForm::friendRequestAccepted, friendRequestManager,
            &FriendRequestManager::accept);
    connect(addFriendForm, &AddFriendForm::friendRequestRejected, friendRequestManager,
            &FriendRequestManager::reject);
    connect(friendRequestManager, &FriendRequestManager::received, this,
            &Widget::onFriendRequestReceived);
    connect(friendRequestManager, &FriendRequestManager::removed, this, &Widget::friendRequestsUpdate);
    connect(conferenceInviteForm, &ConferenceInviteForm::conferenceInvitesSeen, this,
            &Widget::conferenceInvitesClear);
    connect(conferenceInviteForm, &ConferenceInviteForm::conferenceInviteAccepted, this,
            [this](const ConferenceInvite& invite) { inviteManager->accept(invite); });
    connect(conferenceInviteForm, &ConferenceInviteForm::conferenceInviteRejected, this,
            [this](const ConferenceInvite& invite) { inviteManager->reject(invite); });
    connect(groupInviteForm, &GroupInviteForm::groupInviteRejected, this,
            [this](const GroupInvite& invite) { inviteManager->reject(invite); });
    connect(groupInviteForm, &GroupInviteForm::groupInvitesSeen, this, &Widget::groupInvitesClear);
    connect(groupInviteForm, &GroupInviteForm::groupInviteAccepted, this,
            &Widget::onGroupInviteAccepted);

    // settings
    connect(&settings, &Settings::enableDebugChanged, this, &Widget::onEnableDebugChanged);
    connect(&settings, &Settings::showSystemTrayChanged, this, &Widget::onSetShowSystemTray);
    connect(&settings, &Settings::separateWindowChanged, this, &Widget::onSeparateWindowClicked);
    connect(&settings, &Settings::compactLayoutChanged, chatListWidget,
            &FriendListWidget::onCompactChanged);
    connect(&settings, &Settings::conferencePositionChanged, chatListWidget,
            &FriendListWidget::onConferencePositionChanged);

    connect(&style, &Style::themeReload, this, &Widget::reloadTheme);

    reloadTheme();
    updateIcons();
    retranslateUi();
    Translator::registerHandler([this] { retranslateUi(); }, this);

    if (!settings.getShowSystemTray()) {
        show();
    }

#ifdef Q_OS_MACOS
    nexus.updateWindows();
#endif
}

bool Widget::eventFilter(QObject* obj, QEvent* event)
{
    QWindowStateChangeEvent* ce = nullptr;
    const Qt::WindowStates state = windowState();

    switch (event->type()) {
    case QEvent::Close:
        // It's needed if user enable `Close to tray`
        wasMaximized = state.testFlag(Qt::WindowMaximized);
        break;

    case QEvent::WindowStateChange:
        ce = static_cast<QWindowStateChangeEvent*>(event);
        if (state.testFlag(Qt::WindowMinimized) && (obj != nullptr)) {
            wasMaximized = ce->oldState().testFlag(Qt::WindowMaximized);
        }

#ifdef Q_OS_MACOS
        emit windowStateChanged(windowState());
#endif
        break;
    default:
        break;
    }

    return false;
}

void Widget::updateIcons()
{
    if (!icon) {
        return;
    }

    const QString assetSuffix = Status::getAssetSuffix(static_cast<Status::Status>(
                                    ui->statusButton->property("status").toInt()))
                                + (eventIcon ? QStringLiteral("_event") : QString());

    // Some builds of Qt appear to have a bug in icon loading:
    // QIcon::hasThemeIcon is sometimes unaware that the icon returned
    // from QIcon::fromTheme was a fallback icon, causing hasThemeIcon to
    // incorrectly return true.
    //
    // In qTox this leads to the tray and window icons using the static qTox logo
    // icon instead of an icon based on the current presence status.
    //
    // This workaround checks for an icon that definitely does not exist to
    // determine if hasThemeIcon can be trusted.
    //
    // On systems with the Qt bug, this workaround will always use our included
    // icons but user themes will be unable to override them.
    static bool checkedHasThemeIcon = false;
    static bool hasThemeIconBug = false;

    if (!checkedHasThemeIcon) {
        hasThemeIconBug = QIcon::hasThemeIcon("qtox-asjkdfhawjkeghdfjgh");
        checkedHasThemeIcon = true;

        if (hasThemeIconBug) {
            qDebug()
                << "Detected buggy QIcon::hasThemeIcon. Icon overrides from theme will be ignored.";
        }
    }

    QIcon ico;
    if (!hasThemeIconBug && QIcon::hasThemeIcon("qtox-" + assetSuffix)) {
        ico = QIcon::fromTheme("qtox-" + assetSuffix);
    } else {
        const QString color =
            settings.getLightTrayIcon() ? QStringLiteral("light") : QStringLiteral("dark");
        const QString path = ":/img/taskbar/" + color + "/taskbar_" + assetSuffix + ".svg";
        QSvgRenderer renderer(path);

        // Prepare a QImage with desired characteristics
        QImage image = QImage(250, 250, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        renderer.render(&painter);
        ico = QIcon(QPixmap::fromImage(image));
    }

    setWindowIcon(ico);
    if (icon) {
        icon->setIcon(ico);
    }
}

Widget::~Widget()
{
#ifndef ANDROID
    ipc.unregisterEventHandler(activateHandlerKey);
#endif

    const QWidgetList windowList = QApplication::topLevelWidgets();

    for (QWidget* window : windowList) {
        if (window != this) {
            window->close();
        }
    }

    Translator::unregister(this);
    if (icon) {
        icon->hide();
    }

    for (Conference* c : conferenceList->getAllConferences()) {
        removeChat(c, true);
    }

    for (Group* g : groupList->getAllGroups()) {
        removeChat(g, true);
    }

    for (Friend* f : friendList->getAllFriends()) {
        removeChat(f, true);
    }

    for (auto* form : chatForms) {
        delete form;
    }

    delete profileForm;
    delete addFriendForm;
    delete conferenceInviteForm;
    delete groupInviteForm;
    delete filesForm;
    delete timer;
    delete contentLayout;
    delete settingsWidget;
    delete debugWidget;

    friendList->clear();
    conferenceList->clear();
    delete trayMenu;
    delete ui;
    instance = nullptr;
}

/**
 * @brief Switches to the About settings page.
 */
void Widget::showUpdateDownloadProgress()
{
    onShowSettings();
    settingsWidget->showAbout();
}

void Widget::moveEvent(QMoveEvent* event)
{
    if (event->type() == QEvent::Move) {
        saveWindowGeometry();
        saveSplitterGeometry();
    }

    QWidget::moveEvent(event);
}

void Widget::closeEvent(QCloseEvent* event)
{
    if (icon && settings.getShowSystemTray() && settings.getCloseToTray()) {
        QWidget::closeEvent(event);
    } else {
        if (autoAwayActive) {
            emit statusSet(Status::Status::Online);
            autoAwayActive = false;
        }
        saveWindowGeometry();
        saveSplitterGeometry();
        QWidget::closeEvent(event);
        qApp->quit();
    }
}

void Widget::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::WindowStateChange) {
        if (isMinimized() && icon && settings.getShowSystemTray() && settings.getMinimizeToTray()) {
            hide();
        }
    }
}

void Widget::resizeEvent(QResizeEvent* event)
{
    saveWindowGeometry();
    QMainWindow::resizeEvent(event);
    updatePanes();
}

QString Widget::getUsername()
{
    return core->getUsername();
}

void Widget::onSelfAvatarLoaded(const QImage& pic)
{
    profilePicture->setPixmap(QPixmap::fromImage(pic));
}

void Widget::onCoreChanged(Core& core_)
{
    core = &core_;


    // UI-specific Core signal connections.
    connect(core, &Core::connected, this, &Widget::onConnected);
    connect(core, &Core::disconnected, this, &Widget::onDisconnected);
    connect(core, &Core::statusSet, this, &Widget::onStatusSet);
    connect(core, &Core::usernameSet, this, &Widget::setUsername);
    connect(core, &Core::statusMessageSet, this, &Widget::setStatusMessage);
    connect(core, &Core::failedToAddFriend, this, &Widget::addFriendFailed);
    connect(core, &Core::conferencePeerAudioPlaying, this, &Widget::onConferencePeerAudioPlaying);
    connect(core, &Core::friendTypingChanged, this, &Widget::onFriendTypingChanged);
    connect(core, &Core::conferenceSentFailed, this, &Widget::onConferenceSendFailed);
    connect(core, &Core::groupSentFailed, this, &Widget::onGroupSendFailed);
    connect(core, &Core::groupPasswordRejected, this, &Widget::onGroupPasswordRejected);
    connect(core, &Core::groupFull, this, &Widget::onGroupFull);
    connect(core, &Core::groupKicked, this, &Widget::onGroupKicked);
    connect(core, &Core::usernameSet, this, &Widget::refreshPeerListsLocal);

    connect(this, &Widget::statusSet, core, &Core::setStatus);
    connect(this, &Widget::friendRequested, core, &Core::requestFriendship);
    connect(this, &Widget::changeConferenceTitle, core, &Core::changeConferenceTitle);
}

void Widget::onConnected()
{
    ui->statusButton->setEnabled(true);
    emit core->statusSet(core->getStatus());
    notifier->showStatus(tr("Online"));
}

void Widget::onDisconnected()
{
    ui->statusButton->setEnabled(false);
    emit core->statusSet(Status::Status::Offline);
    notifier->showStatus(tr("Offline"));
}

void Widget::onFailedToStartCore()
{
    QMessageBox critical(this);
    critical.setText(tr(
        "Toxcore failed to start, the application will terminate after you close this message."));
    critical.setIcon(QMessageBox::Critical);
    critical.exec();
    qApp->exit(EXIT_FAILURE);
}

void Widget::onBadProxyCore()
{
    qDebug() << "Bad proxy settings, asking user to change settings";
    settings.setProxyType(Settings::ProxyType::ptNone);
    QMessageBox critical(this);
    critical.setText(tr("Toxcore failed to start with your proxy settings. "
                        "qTox cannot run; please modify your "
                        "settings and restart.",
                        "popup text"));
    critical.setIcon(QMessageBox::Critical);
    critical.exec();
    onShowSettings();
}

void Widget::onStatusSet(Status::Status status)
{
    ui->statusButton->setProperty("status", static_cast<int>(status));
    ui->statusButton->setIcon(prepareIcon(getIconPath(status), icon_size, icon_size));
    updateIcons();
}

void Widget::onSeparateWindowClicked(bool separate)
{
    onSeparateWindowChanged(separate, true);
}

void Widget::onSeparateWindowChanged(bool separate, bool clicked)
{
    if (!separate) {
        const QWindowList windowList = QGuiApplication::topLevelWindows();

        for (QWindow* window : windowList) {
            if (window->objectName() == "detachedWindow") {
                window->close();
            }
        }

        auto* contentWidget = new QWidget(this);
        contentWidget->setObjectName("contentWidget");

        contentLayout = new ContentLayout(settings, style, contentWidget);
        connect(contentLayout->backButton, &QPushButton::clicked, this,
                [this] { showContentPane(false); });
        ui->mainSplitter->addWidget(contentWidget);

        SplitterRestorer restorer(ui->mainSplitter);
        restorer.restore(settings.getSplitterState(), size());

        onShowSettings();
    } else {
        const int width = ui->friendList->size().width();
        QSize size;
        QPoint pos;

        if (contentLayout != nullptr) {
            pos = mapToGlobal(ui->mainSplitter->widget(1)->pos());
            size = ui->mainSplitter->widget(1)->size();
        }

        if (contentLayout != nullptr) {
            contentLayout->clear();
            contentLayout->parentWidget()->setParent(nullptr); // Remove from splitter.
            contentLayout->parentWidget()->hide();
            contentLayout->parentWidget()->deleteLater();
            contentLayout->deleteLater();
            contentLayout = nullptr;
        }

        if (clicked) {
            showNormal();
            resize(width, height());

            if (settingsWidget != nullptr) {
                ContentLayout* contentLayout_ = createContentDialog(DialogType::SettingDialog);
                contentLayout_->parentWidget()->resize(size);
                contentLayout_->parentWidget()->move(pos);
                settingsWidget->show(contentLayout_);
                setActiveToolMenuButton(ActiveToolMenuButton::None);
            }
        }

        setWindowTitle(QString());
        setActiveToolMenuButton(ActiveToolMenuButton::None);
    }

    setMinimumWidth(ui->tooliconsZone->sizeHint().width());
    updatePanes();
}

void Widget::setWindowTitle(const QString& title)
{
    if (title.isEmpty()) {
        QMainWindow::setWindowTitle(QApplication::applicationName());
    } else {
        QString tmp = title;
        /// <[^>]*> Regexp to remove HTML tags, in case someone used them in title
        QMainWindow::setWindowTitle(tmp.remove(QRegularExpression("<[^>]*>"))
                                    + QStringLiteral(" - ") + QApplication::applicationName());
    }
}

void Widget::forceShow()
{
    hide(); // Workaround to force minimized window to be restored
    show();
    activateWindow();
}

void Widget::onAddClicked()
{
    if (settings.getSeparateWindow()) {
        if (!addFriendForm->isShown()) {
            addFriendForm->show(createContentDialog(DialogType::AddDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        addFriendForm->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::AddDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::AddButton);
    }
}

void Widget::onConferenceClicked()
{
    if (settings.getSeparateWindow()) {
        if (!conferenceInviteForm->isShown()) {
            conferenceInviteForm->show(createContentDialog(DialogType::ConferenceDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        conferenceInviteForm->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::ConferenceDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::ConferenceButton);
    }
}

void Widget::onGroupClicked()
{
    if (settings.getSeparateWindow()) {
        if (!groupInviteForm->isShown()) {
            groupInviteForm->show(createContentDialog(DialogType::GroupDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        groupInviteForm->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::GroupDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::GroupButton);
    }
}

void Widget::onTransferClicked()
{
    if (settings.getSeparateWindow()) {
        if (!filesForm->isShown()) {
            filesForm->show(createContentDialog(DialogType::TransferDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        filesForm->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::TransferDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::TransferButton);
    }
}

void Widget::onIconClick(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger) {
        if (isHidden() || isMinimized()) {
            if (wasMaximized) {
                showMaximized();
            } else {
                showNormal();
            }

            activateWindow();
        } else if (!isActiveWindow()) {
            activateWindow();
        } else {
            wasMaximized = isMaximized();
            hide();
        }
    } else if (reason == QSystemTrayIcon::Unknown) {
        if (isHidden()) {
            forceShow();
        }
    }
}

void Widget::onShowSettings()
{
    if (settings.getSeparateWindow()) {
        if (!settingsWidget->isShown()) {
            settingsWidget->show(createContentDialog(DialogType::SettingDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        settingsWidget->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::SettingDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::SettingButton);
    }
}

void Widget::onShowDebug()
{
    if (settings.getSeparateWindow()) {
        if (!debugWidget->isShown()) {
            debugWidget->show(createContentDialog(DialogType::DebugDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        debugWidget->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::DebugDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::DebugButton);
    }
}

void Widget::showProfile() // onAvatarClicked, onUsernameClicked
{
    if (settings.getSeparateWindow()) {
        if (!profileForm->isShown()) {
            profileForm->show(createContentDialog(DialogType::ProfileDialog));
        }

        setActiveToolMenuButton(ActiveToolMenuButton::None);
    } else {
        hideMainForms(nullptr);
        profileForm->show(contentLayout);
        setWindowTitle(fromDialogType(DialogType::ProfileDialog));
        setActiveToolMenuButton(ActiveToolMenuButton::None);
    }
}

void Widget::hideMainForms(GenericChatroomWidget* chatroomWidget)
{
    setActiveToolMenuButton(ActiveToolMenuButton::None);

    if (contentLayout != nullptr) {
        contentLayout->clear();
    }

    showContentPane(true);

    if (activeChatroomWidget != nullptr) {
        activeChatroomWidget->setAsInactiveChatroom();
    }

    activeChatroomWidget = chatroomWidget;
}

/**
 * @brief Show the add-friend form or the chat list in single-pane mode.
 */
void Widget::resetContent()
{
    onAddClicked();
    showContentPane(false);
}

bool Widget::isOnePane() const
{
    return contentLayout != nullptr && width() < twoPaneMinWidth;
}

void Widget::showContentPane(bool show)
{
    contentPaneShown = show;
    updatePanes();
}

/**
 * @brief Display chat list and content side by side or switch to a single pane when narrow.
 */
void Widget::updatePanes()
{
    const bool onePane = isOnePane();
    ui->statusPanel->setVisible(!onePane || !contentPaneShown);
    if (contentLayout != nullptr) {
        contentLayout->parentWidget()->setVisible(!onePane || contentPaneShown);
        contentLayout->backButton->setVisible(onePane);
    }
}

/**
 * @brief Return true if @p chat is visible in the active window.
 */
bool Widget::isInFront(const Chat& chat) const
{
    const ChatId& id = chat.getPersistentId();
    if (ContentDialog* dialog = contentDialogManager->getDialog(id)) {
        const QWidget* dialogWindow = dialog->window();
        return dialogWindow->isActiveWindow() && !dialogWindow->isMinimized()
               && contentDialogManager->isChatActive(id);
    }
    return isActiveWindow() && !isMinimized() && activeChatroomWidget != nullptr
           && activeChatroomWidget->getChat() == &chat && (!isOnePane() || contentPaneShown);
}

/**
 * @brief Return the chat list widget for @p chat or nullptr.
 */
GenericChatroomWidget* Widget::chatroomWidget(const Chat& chat) const
{
    const ChatId& id = chat.getPersistentId();
    switch (ChatKind::of(chat)) {
    case ChatKind::Kind::Friend:
        return friendWidgets.value(static_cast<const ToxPk&>(id));
    case ChatKind::Kind::Conference:
        return conferenceWidgets.value(static_cast<const ConferenceId&>(id));
    case ChatKind::Kind::Group:
        return groupWidgets.value(static_cast<const GroupId&>(id));
    }
    return nullptr;
}

/**
 * @brief Open the view identified by a destination.h name.
 */
void Widget::openDestination(const QString& destination)
{
    if (destination == Destination::friendRequests) {
        onAddClicked();
        addFriendForm->setMode(AddFriendForm::Mode::FriendRequest);
    } else if (destination == Destination::invites) {
        if (unreadGroupInvites > 0) {
            onGroupClicked();
        } else {
            onConferenceClicked();
        }
    } else if (const Chat* chat =
                   Destination::findChat(destination, *friendList, *conferenceList, *groupList)) {
        if (GenericChatroomWidget* widget = chatroomWidget(*chat)) {
            onChatroomWidgetClicked(widget);
        }
    }
}

void Widget::setUsername(const QString& username)
{
    if (username.isEmpty()) {
        ui->nameLabel->setText(tr("Your name"));
        ui->nameLabel->setToolTip(tr("Your name"));
    } else {
        ui->nameLabel->setText(username);
        ui->nameLabel->setToolTip(
            Qt::convertFromPlainText(username, Qt::WhiteSpaceNormal)); // for overlength names
    }

    chatManager->getSharedMessageProcessorParams().onUserNameSet(username);
}

void Widget::onStatusMessageChanged(const QString& newStatusMessage)
{
    // Keep old status message until Core tells us to set it.
    core->setStatusMessage(newStatusMessage);
}

void Widget::setStatusMessage(const QString& statusMessage)
{
    ui->statusLabel->setText(statusMessage);
    // escape HTML from tooltips and preserve newlines
    // TODO: move newspace preservation to a generic function
    ui->statusLabel->setToolTip("<p style='white-space:pre'>" + statusMessage.toHtmlEscaped() + "</p>");
}

/**
 * @brief Plays a sound via the audioNotification AudioSink
 * @param sound Sound to play
 */
void Widget::playNotificationSound(IAudioSink::Sound sound)
{
    const bool isBusy = core->getStatus() == Status::Status::Busy;
    const bool busySound = settings.getBusySound();
    const bool notifySound = settings.getNotifySound();

    if (!settings.getAudioOutDevEnabled() || !notifySound || (isBusy && !busySound)) {
        // don't try to play sounds if audio is disabled
        return;
    }

    if (audioNotification == nullptr) {
        audioNotification = std::unique_ptr<IAudioSink>(audio.makeSink());
        if (audioNotification == nullptr) {
            qDebug() << "Failed to allocate AudioSink";
            return;
        }
    }

    audioNotification->connectTo_finishedPlaying(this, [this]() { cleanupNotificationSound(); });

    audioNotification->playMono16Sound(sound);
}

void Widget::cleanupNotificationSound()
{
    audioNotification.reset();
}

void Widget::incomingNotification(uint32_t friendNum)
{
    const auto& friendId = friendList->id2Key(friendNum);
    newFriendMessageAlert(friendId, false);
}

void Widget::onStartConferenceCall(uint32_t conferenceId)
{
    const ConferenceId& confId = conferenceList->id2Key(conferenceId);
    Conference* c = conferenceList->findConference(confId);
    // Check if we have such conference in the list
    // as confId can be a default value.
    if (c == nullptr) {
        return;
    }
    if (conferenceWidgets.contains(confId)) {
        ConferenceWidget* widget = conferenceWidgets[confId];
        widget->startCall();
    }
}

void Widget::onEndConferenceCall(uint32_t conferenceId)
{
    const ConferenceId& confId = conferenceList->id2Key(conferenceId);
    Conference* c = conferenceList->findConference(confId);
    // Check if we have such conference in the list
    // as confId can be a default value.
    if (c == nullptr) {
        return;
    }
    if (conferenceWidgets.contains(confId)) {
        ConferenceWidget* widget = conferenceWidgets[confId];
        widget->stopCall();
    }
}

void Widget::onCallStart(uint32_t friendId)
{
    const ToxPk& toxPk = friendList->id2Key(friendId);
    // Check if we have such friend in the list
    // as toxPk can be a default value.
    Friend* f = friendList->findFriend(toxPk);
    if (f == nullptr) {
        return;
    }
    if (friendWidgets.contains(toxPk)) {
        FriendWidget* widget = friendWidgets[toxPk];
        widget->startCall();
    }
}

void Widget::onCallEnd(uint32_t friendId)
{
    const ToxPk& toxPk = friendList->id2Key(friendId);
    // Check if we have such friend in the list
    // as toxPk can be a default value.
    Friend* f = friendList->findFriend(toxPk);
    if (f == nullptr) {
        return;
    }
    if (friendWidgets.contains(toxPk)) {
        FriendWidget* widget = friendWidgets[toxPk];
        widget->stopCall();
    }
}

void Widget::onFriendModelAdded(Friend* newFriend, std::shared_ptr<FriendChatroom> chatroom,
                                std::shared_ptr<FriendMessageDispatcher> friendMessageDispatcher,
                                std::shared_ptr<ChatHistory> chatHistory)
{
    const ToxPk& friendPk = newFriend->getPublicKey();

    const auto compact = settings.getCompactLayout();
    auto* widget =
        new FriendWidget(chatroom, compact, settings, style, *messageBoxManager, profile, this);
    connectFriendWidget(*widget);

    auto* friendForm =
        new ChatForm(profile, newFriend, *chatHistory, *friendMessageDispatcher, *documentCache,
                     *smileyPack, cameraSource, settings, style, *messageBoxManager,
                     *contentDialogManager, *friendList, *conferenceList, *groupList, *callManager,
                     *fileManager, *chatroom, this);
    connect(friendForm, &ChatForm::updateFriendActivity, this, &Widget::updateFriendActivity);

    friendWidgets[friendPk] = widget;
    chatForms[friendPk] = friendForm;

    const auto activityTime = settings.getFriendActivity(friendPk);
    const auto chatTime = friendForm->getLatestTime();
    if (chatTime > activityTime && chatTime.isValid()) {
        settings.setFriendActivity(friendPk, chatTime);
    }

    chatListWidget->addFriendWidget(widget);

    connect(newFriend, &Friend::aliasChanged, this, &Widget::onFriendAliasChanged);
    connect(newFriend, &Friend::displayedNameChanged, this, &Widget::onFriendDisplayedNameChanged);
    connect(newFriend, &Friend::statusChanged, this, &Widget::onFriendStatusChanged);
    connect(newFriend, &Friend::statusMessageChanged, this, &Widget::onFriendStatusMessageUpdated);

    connect(friendForm, &ChatForm::incomingNotification, this, &Widget::incomingNotification);
    connect(friendForm, &ChatForm::startCallNotification, this, &Widget::onCallStart);
    connect(friendForm, &ChatForm::endCallNotification, this, &Widget::onCallEnd);

    connect(widget, &FriendWidget::newWindowOpened, this, &Widget::openNewDialog);
    connect(widget, &FriendWidget::chatroomWidgetClicked, this, &Widget::onChatroomWidgetClicked);
    connect(widget, &FriendWidget::chatroomWidgetClicked, friendForm, &GenericChatForm::focusInput);
    connect(widget, &FriendWidget::friendHistoryRemoved, friendForm,
            qOverload<>(&GenericChatForm::clearChatArea));
    connect(widget, &FriendWidget::copyFriendIdToClipboard, this, &Widget::copyFriendIdToClipboard);
    connect(widget, &FriendWidget::contextMenuCalled, widget, &FriendWidget::onContextMenuCalled);
    connect(widget, &FriendWidget::removeFriend, this, qOverload<const ToxPk&>(&Widget::removeFriend));

    connect(&profile, &Profile::friendAvatarSet, widget, &FriendWidget::onAvatarSet);
    connect(&profile, &Profile::friendAvatarRemoved, widget, &FriendWidget::onAvatarRemoved);

    // Try to get the avatar from the cache
    const QImage avatar = profile.loadAvatar(friendPk);
    if (!avatar.isNull()) {
        friendForm->onAvatarChanged(friendPk, avatar);
        widget->onAvatarSet(friendPk, avatar);
    }
}

void Widget::addFriendFailed(const ToxPk& userId, const QString& errorInfo)
{
    std::ignore = userId;
    QString info = QString(tr("Couldn't send friend request"));
    if (!errorInfo.isEmpty()) {
        info = info + QStringLiteral(": ") + errorInfo;
    }

    QMessageBox::critical(nullptr, "Error", info);
}

void Widget::onFriendStatusChanged(const ToxPk& friendPk, Status::Status status)
{
    FriendWidget* widget = friendWidgets[friendPk];

    if (Status::isOnline(status)) {
        chatListWidget->moveWidget(widget, Status::Status::Online);
    } else {
        chatListWidget->moveWidget(widget, Status::Status::Offline);
    }

    widget->updateStatusLight();
    if (widget->isActive()) {
        setWindowTitle(widget->getTitle());
    }

    contentDialogManager->updateFriendStatus(friendPk);
}

void Widget::onFriendStatusMessageUpdated(const ToxPk& friendPk, const QString& message)
{
    friendWidgets[friendPk]->setStatusMsg(message);
    chatForms[friendPk]->setStatusMessage(message);
}

void Widget::onFriendDisplayedNameChanged(const QString& displayed)
{
    auto* f = qobject_cast<Friend*>(sender());
    const auto& friendPk = f->getPublicKey();
    for (Conference* c : conferenceList->getAllConferences()) {
        if (c->getPeerList().contains(friendPk)) {
            c->updateUsername(friendPk, displayed);
        }
    }

    FriendWidget* friendWidget = friendWidgets[f->getPublicKey()];
    if (friendWidget->isActive()) {
        formatWindowTitle(displayed);
    }

    chatListWidget->itemsChanged();
}

void Widget::onFriendAliasChanged(const ToxPk& friendId, const QString& alias)
{
    settings.setFriendAlias(friendId, alias);
    settings.savePersonal();
}

void Widget::onChatroomWidgetClicked(GenericChatroomWidget* widget)
{
    openDialog(widget, /* newWindow = */ false);
}

void Widget::openNewDialog(GenericChatroomWidget* widget)
{
    openDialog(widget, /* newWindow = */ true);
}

void Widget::openDialog(GenericChatroomWidget* widget, bool newWindow)
{
    widget->resetEventFlags();
    widget->updateStatusLight();
    notifications->shown(Destination::chat(*widget->getChat()));

    GenericChatForm* form;
    const Friend* frnd = widget->getFriend();
    const Conference* conference = widget->getConference();
    const Group* group = widget->getGroup();
    bool chatFormIsSet;
    if (frnd != nullptr) {
        form = chatForms[frnd->getPublicKey()];
        contentDialogManager->focusChat(frnd->getPersistentId());
        chatFormIsSet = contentDialogManager->chatWidgetExists(frnd->getPersistentId());
    } else if (conference != nullptr) {
        form = conferenceForms[conference->getPersistentId()].data();
        contentDialogManager->focusChat(conference->getPersistentId());
        chatFormIsSet = contentDialogManager->chatWidgetExists(conference->getPersistentId());
    } else {
        form = groupForms[group->getPersistentId()].data();
        contentDialogManager->focusChat(group->getPersistentId());
        chatFormIsSet = contentDialogManager->chatWidgetExists(group->getPersistentId());
    }

    if (!chatFormIsSet && !newWindow && widget == activeChatroomWidget) {
        showContentPane(true);
        return;
    }

    if ((chatFormIsSet || form->isVisible()) && !newWindow) {
        return;
    }

    if (settings.getSeparateWindow() || newWindow) {
        ContentDialog* dialog = nullptr;

        if (!settings.getDontGroupWindows() && !newWindow) {
            dialog = contentDialogManager->current();
        }

        if (dialog == nullptr) {
            dialog = createContentDialog();
        }

        dialog->show();

        if (frnd != nullptr) {
            addFriendDialog(frnd, dialog);
        } else if (conference != nullptr) {
            addConferenceDialog(conference, dialog);
        } else {
            addGroupDialog(group, dialog);
        }

        dialog->raise();
        dialog->activateWindow();
    } else {
        hideMainForms(widget);
        if (frnd != nullptr) {
            chatForms[frnd->getPublicKey()]->show(contentLayout);
        } else if (conference != nullptr) {
            conferenceForms[conference->getPersistentId()]->show(contentLayout);
        } else {
            groupForms[group->getPersistentId()]->show(contentLayout);
        }
        widget->setAsActiveChatroom();
        setWindowTitle(widget->getTitle());
    }
}

void Widget::addFriendDialog(const Friend* frnd, ContentDialog* dialog)
{
    const ToxPk& friendPk = frnd->getPublicKey();
    ContentDialog* contentDialog = contentDialogManager->getFriendDialog(friendPk);
    const bool isSeparate = settings.getSeparateWindow();
    FriendWidget* widget = friendWidgets[friendPk];
    const bool isCurrent = activeChatroomWidget == widget;
    if ((contentDialog == nullptr) && !isSeparate && isCurrent) {
        resetContent();
    }

    auto* form = chatForms[friendPk];
    auto chatroom = chatManager->getFriendChatroom(friendPk);
    FriendWidget* friendWidget = contentDialogManager->addFriendToDialog(dialog, chatroom, form);

    friendWidget->setStatusMsg(widget->getStatusMsg());

    auto widgetRemoveFriend = QOverload<const ToxPk&>::of(&Widget::removeFriend);
    connect(friendWidget, &FriendWidget::removeFriend, this, widgetRemoveFriend);
    connect(friendWidget, &FriendWidget::middleMouseClicked, dialog,
            [=]() { dialog->removeFriend(friendPk); });
    connect(friendWidget, &FriendWidget::copyFriendIdToClipboard, this,
            &Widget::copyFriendIdToClipboard);
    connect(friendWidget, &FriendWidget::newWindowOpened, this, &Widget::openNewDialog);

    // Signal transmission from the created `friendWidget` (which shown in
    // ContentDialog) to the `widget` (which shown in main widget)
    // FIXME: emit should be removed
    connect(friendWidget, &FriendWidget::contextMenuCalled, widget,
            [=](QContextMenuEvent* event) { emit widget->contextMenuCalled(event); });

    connect(friendWidget, &FriendWidget::chatroomWidgetClicked, widget,
            [widget](GenericChatroomWidget* w) {
                std::ignore = w;
                emit widget->chatroomWidgetClicked(widget);
            });
    connect(friendWidget, &FriendWidget::newWindowOpened, widget, [widget](GenericChatroomWidget* w) {
        std::ignore = w;
        emit widget->newWindowOpened(widget);
    });
    // FIXME: emit should be removed
    emit widget->chatroomWidgetClicked(widget);

    connect(&profile, &Profile::friendAvatarSet, friendWidget, &FriendWidget::onAvatarSet);
    connect(&profile, &Profile::friendAvatarRemoved, friendWidget, &FriendWidget::onAvatarRemoved);

    const QImage avatar = profile.loadAvatar(frnd->getPublicKey());
    if (!avatar.isNull()) {
        friendWidget->onAvatarSet(frnd->getPublicKey(), avatar);
    }
}

void Widget::addConferenceDialog(const Conference* conference, ContentDialog* dialog)
{
    const ConferenceId& conferenceId = conference->getPersistentId();
    ContentDialog* conferenceDialog = contentDialogManager->getConferenceDialog(conferenceId);
    const bool separated = settings.getSeparateWindow();
    Q_ASSERT(conferenceWidgets.contains(conferenceId));
    ConferenceWidget* widget = conferenceWidgets[conferenceId];
    const bool isCurrentWindow = activeChatroomWidget == widget;
    if ((conferenceDialog == nullptr) && !separated && isCurrentWindow) {
        resetContent();
    }

    auto* chatForm = conferenceForms[conferenceId].data();
    auto chatroom = chatManager->getConferenceRoom(conferenceId);
    auto* conferenceWidget = contentDialogManager->addConferenceToDialog(dialog, chatroom, chatForm);

    auto removeConference = qOverload<const ConferenceId&>(&Widget::removeConference);
    connect(conferenceWidget, &ConferenceWidget::removeConference, this, removeConference);
    connect(conferenceWidget, &ConferenceWidget::chatroomWidgetClicked, chatForm,
            &GenericChatForm::focusInput);
    connect(conferenceWidget, &ConferenceWidget::middleMouseClicked, dialog,
            [=]() { dialog->removeConference(conferenceId); });
    connect(conferenceWidget, &ConferenceWidget::chatroomWidgetClicked, chatForm,
            &GenericChatForm::focusInput);
    connect(conferenceWidget, &ConferenceWidget::newWindowOpened, this, &Widget::openNewDialog);

    // Signal transmission from the created `conferenceWidget` (which shown in
    // ContentDialog) to the `widget` (which shown in main widget)
    // FIXME: emit should be removed
    connect(conferenceWidget, &ConferenceWidget::chatroomWidgetClicked, widget,
            [widget](GenericChatroomWidget* w) {
                std::ignore = w;
                emit widget->chatroomWidgetClicked(widget);
            });

    connect(conferenceWidget, &ConferenceWidget::newWindowOpened, widget,
            [widget](GenericChatroomWidget* w) {
                std::ignore = w;
                emit widget->newWindowOpened(widget);
            });

    // FIXME: emit should be removed
    emit widget->chatroomWidgetClicked(widget);
}

void Widget::addGroupDialog(const Group* group, ContentDialog* dialog)
{
    const GroupId& groupId = group->getPersistentId();
    ContentDialog* groupDialog = contentDialogManager->getGroupDialog(groupId);
    const bool separated = settings.getSeparateWindow();
    Q_ASSERT(groupWidgets.contains(groupId));
    GroupWidget* widget = groupWidgets[groupId];
    const bool isCurrentWindow = activeChatroomWidget == widget;
    if ((groupDialog == nullptr) && !separated && isCurrentWindow) {
        resetContent();
    }

    auto* chatForm = groupForms[groupId].data();
    auto chatroom = chatManager->getGroupRoom(groupId);
    auto* groupWidget = contentDialogManager->addGroupToDialog(dialog, chatroom, chatForm);

    auto removeGroup = qOverload<const GroupId&>(&Widget::removeGroup);
    connect(groupWidget, &GroupWidget::removeGroup, this, removeGroup);
    connect(groupWidget, &GroupWidget::chatroomWidgetClicked, chatForm, &GenericChatForm::focusInput);
    connect(groupWidget, &GroupWidget::middleMouseClicked, dialog,
            [=]() { dialog->removeGroup(groupId); });
    connect(groupWidget, &GroupWidget::newWindowOpened, this, &Widget::openNewDialog);

    // Signal transmission from the created `groupWidget` (which shown in
    // ContentDialog) to the `widget` (which shown in main widget)
    // FIXME: emit should be removed
    connect(groupWidget, &GroupWidget::chatroomWidgetClicked, widget,
            [widget](GenericChatroomWidget* w) {
                std::ignore = w;
                emit widget->chatroomWidgetClicked(widget);
            });

    connect(groupWidget, &GroupWidget::newWindowOpened, widget, [widget](GenericChatroomWidget* w) {
        std::ignore = w;
        emit widget->newWindowOpened(widget);
    });

    // FIXME: emit should be removed
    emit widget->chatroomWidgetClicked(widget);
}

bool Widget::newFriendMessageAlert(const ToxPk& friendId, bool sound)
{
    bool hasActive;
    QWidget* currentWindow;
    ContentDialog* contentDialog = contentDialogManager->getFriendDialog(friendId);
    Friend* f = friendList->findFriend(friendId);

    if (contentDialog != nullptr) {
        currentWindow = contentDialog->window();
        hasActive = contentDialogManager->isChatActive(friendId);
    } else {
        if (settings.getSeparateWindow() && settings.getShowWindow()) {
            if (settings.getDontGroupWindows()) {
                contentDialog = createContentDialog();
            } else {
                contentDialog = contentDialogManager->current();
                if (contentDialog == nullptr) {
                    contentDialog = createContentDialog();
                }
            }

            addFriendDialog(f, contentDialog);
            currentWindow = contentDialog->window();
            hasActive = contentDialogManager->isChatActive(friendId);
        } else {
            currentWindow = window();
            FriendWidget* widget = friendWidgets[friendId];
            hasActive = widget == activeChatroomWidget;
        }
    }

    if (newMessageAlert(currentWindow, hasActive, sound)) {
        FriendWidget* widget = friendWidgets[friendId];
        f->setEventFlag(true);
        widget->updateStatusLight();
        ui->friendList->trackWidget(settings, style, widget);

        if (contentDialog == nullptr) {
            if (hasActive) {
                setWindowTitle(widget->getTitle());
            }
        } else {
            contentDialogManager->updateFriendStatus(friendId);
        }

        return true;
    }

    return false;
}

/**
 * Handle a new conference or group message. Mark the chat and alert unless visible.
 * Notifications displays the system notification.
 */
bool Widget::newChatMessageAlert(Chat& chat, GenericChatroomWidget* widget,
                                 ContentDialog* contentDialog, bool notify)
{
    QWidget* currentWindow;
    bool hasActive;
    if (contentDialog != nullptr) {
        currentWindow = contentDialog->window();
        hasActive = contentDialogManager->isChatActive(chat.getPersistentId());
    } else {
        currentWindow = window();
        hasActive = widget == activeChatroomWidget;
    }

    if (!newMessageAlert(currentWindow, hasActive, true, notify)) {
        return false;
    }

    chat.setEventFlag(true);
    widget->updateStatusLight();
    if (contentDialog == nullptr && hasActive) {
        setWindowTitle(widget->getTitle());
    }
    return true;
}

QString Widget::fromDialogType(DialogType type)
{
    switch (type) {
    case DialogType::AddDialog:
        return tr("Add friend", "title of the window");
    case DialogType::ConferenceDialog:
        return tr("Conference invites", "title of the window");
    case DialogType::GroupDialog:
        return tr("Group invites", "title of the window");
    case DialogType::TransferDialog:
        return tr("File transfers", "title of the window");
    case DialogType::SettingDialog:
        return tr("Settings", "title of the window");
    case DialogType::ProfileDialog:
        return tr("My profile", "title of the window");
    case DialogType::DebugDialog:
        return tr("Debug", "title of the window");
    }

    assert(false);
    return {};
}

bool Widget::newMessageAlert(QWidget* currentWindow, bool isActive, bool sound, bool notify)
{
    const bool inactiveWindow = isMinimized() || !currentWindow->isActiveWindow();

    if (!inactiveWindow && isActive) {
        return false;
    }

    if (notify) {
        if (settings.getShowWindow()) {
            currentWindow->show();
        }

        if (settings.getNotify()) {
            if (inactiveWindow) {
                if (!settings.getDesktopNotify()) {
                    QApplication::alert(currentWindow);
                }
                eventFlag = true;
            }

            if (sound) {
                playNotificationSound(IAudioSink::Sound::NewMessage);
            }
        }
    }

    return true;
}

void Widget::onFriendRequestReceived(const ToxPk& friendPk, const QString& message)
{
    addFriendForm->showFriendRequest(friendPk.toString(), message);
    friendRequestsUpdate();
    newMessageAlert(window(), isActiveWindow(), true, true);
}

void Widget::updateFriendActivity(const Friend& frnd)
{
    const ToxPk& pk = frnd.getPublicKey();
    const auto oldTime = settings.getFriendActivity(pk);
    const auto newTime = QDateTime::currentDateTime();
    settings.setFriendActivity(pk, newTime);
    FriendWidget* widget = friendWidgets[frnd.getPublicKey()];
    chatListWidget->moveWidget(widget, frnd.getStatus());
    chatListWidget->updateActivityTime(oldTime); // update old category widget
}

/**
 * Remove a chat from the UI and unregister it from the chat manager. @param
 * fake Close only the UI without leaving the chat.
 */
void Widget::removeChat(Chat* chat, bool fake)
{
    assert(chat);
    if (!fake) {
        // The chat may close while the dialog is open.
        const QPointer<Chat> asked{chat};
        RemoveChatDialog ask(this, *chat);
        ask.exec();

        if (!ask.accepted() || asked.isNull()) {
            return;
        }

        if (ask.removeHistory()) {
            chatManager->removeHistory(*chat);
        }
    }

    const auto deactivate = [this](GenericChatroomWidget* widget) {
        widget->setAsInactiveChatroom();
        if (widget == activeChatroomWidget) {
            activeChatroomWidget = nullptr;
            resetContent();
        }
    };

    // Destroy chat forms before unregistering the chat. Forms reference chat messages and
    // conference or group forms emit a final message on close.
    if (const auto* f = qobject_cast<const Friend*>(chat)) {
        const ToxPk friendPk = f->getPublicKey();
        FriendWidget* widget = friendWidgets.take(friendPk);
        if (widget == nullptr) {
            qWarning() << "Tried to remove a friend who has no FriendWidget";
            return;
        }
        deactivate(widget);
        chatListWidget->removeFriendWidget(widget);
        if (ContentDialog* dialog = contentDialogManager->getFriendDialog(friendPk)) {
            dialog->removeFriend(friendPk);
        }
        delete chatForms.take(friendPk);
    } else if (const auto* conference = qobject_cast<const Conference*>(chat)) {
        const ConferenceId conferenceId = conference->getPersistentId();
        ConferenceWidget* widget = conferenceWidgets.take(conferenceId);
        if (widget == nullptr) {
            qWarning() << "Tried to remove a conference that has no ConferenceWidget";
            return;
        }
        deactivate(widget);
        if (ContentDialog* dialog = contentDialogManager->getConferenceDialog(conferenceId)) {
            dialog->removeConference(conferenceId);
        }
        chatListWidget->removeConferenceWidget(widget); // deletes widget
        conferenceForms.remove(conferenceId);
    } else if (const auto* group = qobject_cast<const Group*>(chat)) {
        const GroupId groupId = group->getPersistentId();
        GroupWidget* widget = groupWidgets.take(groupId);
        if (widget == nullptr) {
            qWarning() << "Tried to remove a group that has no GroupWidget";
            return;
        }
        deactivate(widget);
        if (ContentDialog* dialog = contentDialogManager->getGroupDialog(groupId)) {
            dialog->removeGroup(groupId);
        }
        chatListWidget->removeGroupWidget(widget); // deletes widget
        groupForms.remove(groupId);
    }

    chatManager->removeChat(*chat, !fake);
    if ((contentLayout != nullptr) && contentLayout->mainHead->layout()->isEmpty()) {
        resetContent();
    }
}

void Widget::removeFriend(const ToxPk& friendId)
{
    removeChat(friendList->findFriend(friendId), false);
}

void Widget::onDialogShown(GenericChatroomWidget* widget)
{
    widget->resetEventFlags();
    widget->updateStatusLight();
    notifications->shown(Destination::chat(*widget->getChat()));

    ui->friendList->updateTracking(widget);
    resetIcon();
}

void Widget::onFriendDialogShown(const Friend* f)
{
    onDialogShown(friendWidgets[f->getPublicKey()]);
}

void Widget::onConferenceDialogShown(Conference* c)
{
    const ConferenceId& conferenceId = c->getPersistentId();
    onDialogShown(conferenceWidgets[conferenceId]);
}

void Widget::onGroupDialogShown(Group* g)
{
    const GroupId& groupId = g->getPersistentId();
    onDialogShown(groupWidgets[groupId]);
}

void Widget::toggleFullScreen()
{
    if (windowState().testFlag(Qt::WindowFullScreen)) {
        setWindowState(windowState() & ~Qt::WindowFullScreen);
    } else {
        setWindowState(windowState() | Qt::WindowFullScreen);
    }
}

void Widget::onUpdateAvailable()
{
    ui->settingsButton->setProperty("update-available", true);
    ui->settingsButton->style()->unpolish(ui->settingsButton);
    ui->settingsButton->style()->polish(ui->settingsButton);
}

ContentDialog* Widget::createContentDialog() const
{
    auto* contentDialog = new ContentDialog(*core, settings, style, *messageBoxManager, *friendList,
                                            *conferenceList, *groupList, profile);
    registerContentDialog(*contentDialog);
    return contentDialog;
}

void Widget::registerContentDialog(ContentDialog& contentDialog) const
{
    contentDialogManager->addContentDialog(contentDialog);
    connect(&contentDialog, &ContentDialog::friendDialogShown, this, &Widget::onFriendDialogShown);
    connect(&contentDialog, &ContentDialog::conferenceDialogShown, this,
            &Widget::onConferenceDialogShown);
    connect(&contentDialog, &ContentDialog::groupDialogShown, this, &Widget::onGroupDialogShown);
    connect(core, &Core::usernameSet, &contentDialog, &ContentDialog::setUsername);
    connect(&settings, &Settings::conferencePositionChanged, &contentDialog,
            &ContentDialog::reorderLayouts);
    connect(&contentDialog, &ContentDialog::addFriendDialog, this, &Widget::addFriendDialog);
    connect(&contentDialog, &ContentDialog::addConferenceDialog, this, &Widget::addConferenceDialog);
    connect(&contentDialog, &ContentDialog::addGroupDialog, this, &Widget::addGroupDialog);
    connect(&contentDialog, &ContentDialog::connectFriendWidget, this, &Widget::connectFriendWidget);

#ifdef Q_OS_MACOS
    connect(&contentDialog, &ContentDialog::destroyed, &nexus, &Nexus::updateWindowsClosed);
    connect(&contentDialog, &ContentDialog::windowStateChanged, &nexus, &Nexus::onWindowStateChanged);
    QWindow* window = contentDialog.windowHandle();
    if (window != nullptr) {
        connect(window, &QWindow::windowTitleChanged, &nexus, &Nexus::updateWindows);
    } else {
        qWarning() << "Null window handle for ContentDialog";
    }
    nexus.updateWindows();
#endif
}

ContentLayout* Widget::createContentDialog(DialogType type) const
{
    class Dialog : public ActivateDialog
    {
    public:
        explicit Dialog(DialogType type_, Settings& settings_, Core* core_, Style& style_)
            : ActivateDialog(style_, nullptr, Qt::Window)
            , type(type_)
            , settings(settings_)
            , core{core_}
            , style{style_}
        {
            restoreGeometry(settings.getDialogSettingsGeometry());
            Translator::registerHandler([this] { retranslateUi(); }, this);
            retranslateUi();
            setWindowIcon(QIcon(":/img/icons/qtox.svg"));
            reloadTheme();

            connect(core, &Core::usernameSet, this, &Dialog::retranslateUi);
        }

        ~Dialog() override
        {
            Translator::unregister(this);
        }

    public slots:

        void retranslateUi()
        {
            setWindowTitle(core->getUsername() + QStringLiteral(" - ") + Widget::fromDialogType(type));
        }

        void reloadTheme() final
        {
            setStyleSheet(style.getStylesheet("window/general.qss", settings));
        }

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            settings.setDialogSettingsGeometry(saveGeometry());
            QDialog::resizeEvent(event);
        }

        void moveEvent(QMoveEvent* event) override
        {
            settings.setDialogSettingsGeometry(saveGeometry());
            QDialog::moveEvent(event);
        }

    private:
        DialogType type;
        Settings& settings;
        Core* core;
        Style& style;
    };

    auto* dialog = new Dialog(type, settings, core, style);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto* contentLayoutDialog = new ContentLayout(settings, style, dialog);

    dialog->setObjectName("detached");
    dialog->setLayout(contentLayoutDialog);
    dialog->layout()->setContentsMargins(0, 0, 0, 0);
    dialog->layout()->setSpacing(0);
    dialog->setMinimumSize(720, 400);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();

#ifdef Q_OS_MACOS
    connect(dialog, &Dialog::destroyed, &nexus, &Nexus::updateWindowsClosed);
    connect(dialog, &ActivateDialog::windowStateChanged, &nexus, &Nexus::updateWindowsStates);
    connect(dialog->windowHandle(), &QWindow::windowTitleChanged, &nexus, &Nexus::updateWindows);
    nexus.updateWindows();
#endif

    return contentLayoutDialog;
}

void Widget::copyFriendIdToClipboard(const ToxPk& friendId)
{
    Friend* f = friendList->findFriend(friendId);
    if (f != nullptr) {
        QClipboard* clipboard = QApplication::clipboard();
        clipboard->setText(friendId.toString(), QClipboard::Clipboard);
    }
}

void Widget::onInviteAdded(const InviteManager::Invite& invite, const ToxPk& friendPk)
{
    std::ignore = friendPk;
    if (const auto* conference = std::get_if<ConferenceInvite>(&invite)) {
        if (!conferenceInviteForm->addConferenceInvite(*conference)) {
            return;
        }
        ++unreadConferenceInvites;
        conferenceInvitesUpdate();
    } else {
        if (!groupInviteForm->addGroupInvite(std::get<GroupInvite>(invite))) {
            return;
        }
        ++unreadGroupInvites;
        groupInvitesUpdate();
    }

    newMessageAlert(window(), isActiveWindow(), true, true);
}

void Widget::onMessageReceived(Chat& chat, const ToxPk& sender, const Message& message, bool notify)
{
    // Handled by Notifications.
    std::ignore = sender;
    std::ignore = message;
    if (const auto* f = qobject_cast<const Friend*>(&chat)) {
        newFriendMessageAlert(f->getPublicKey());
    } else if (const auto* conference = qobject_cast<const Conference*>(&chat)) {
        const ConferenceId& id = conference->getPersistentId();
        ContentDialog* dialog = contentDialogManager->getConferenceDialog(id);
        if (newChatMessageAlert(chat, conferenceWidgets[id], dialog, notify) && dialog != nullptr) {
            contentDialogManager->updateConferenceStatus(id);
        }
    } else if (const auto* group = qobject_cast<const Group*>(&chat)) {
        const GroupId& id = group->getPersistentId();
        ContentDialog* dialog = contentDialogManager->getGroupDialog(id);
        if (newChatMessageAlert(chat, groupWidgets[id], dialog, notify) && dialog != nullptr) {
            contentDialogManager->updateGroupStatus(id);
        }
    }
}

void Widget::onGroupInviteAccepted(const GroupInvite& inviteInfo)
{
    bool okPassword = false;
    const QString password =
        QInputDialog::getText(this, tr("Group password (optional)"), tr("Password:"),
                              QLineEdit::Password, QString(), &okPassword);
    if (!okPassword) {
        return;
    }
    inviteManager->accept(inviteInfo, password);
    groupInviteForm->removeGroupInvite(inviteInfo);
}

void Widget::titleChangedByUser(const QString& title)
{
    const auto* conference = qobject_cast<Conference*>(sender());
    assert(conference != nullptr);
    emit changeConferenceTitle(conference->getId(), title);
}

void Widget::onConferencePeerAudioPlaying(uint32_t conferencenumber, ToxPk peerPk)
{
    const ConferenceId& conferenceId = conferenceList->id2Key(conferencenumber);
    assert(conferenceList->findConference(conferenceId));

    auto* form = conferenceForms[conferenceId].data();
    form->peerAudioPlaying(peerPk);
}


void Widget::removeConference(const ConferenceId& conferenceId)
{
    removeChat(conferenceList->findConference(conferenceId), false);
}


void Widget::removeGroup(const GroupId& groupId)
{
    // A second click can come after the group is gone.
    Group* g = groupList->findGroup(groupId);
    if (g != nullptr) {
        removeChat(g, false);
    }
}

void Widget::onGroupModelAdded(Group* newGroup, std::shared_ptr<GroupRoom> chatroom,
                               std::shared_ptr<GroupMessageDispatcher> messageDispatcher,
                               std::shared_ptr<IChatLog> chatHistory)
{
    const GroupId& groupId = newGroup->getPersistentId();

    const auto compact = settings.getCompactLayout();
    auto* widget = new GroupWidget(chatroom, compact, settings, style, this);

    auto* form = new GroupForm(*core, newGroup, *chatHistory, *messageDispatcher, settings,
                               *documentCache, *smileyPack, style, *messageBoxManager, *friendList,
                               *conferenceList, *groupList);
    connect(&settings, &Settings::nameColorsChanged, form, &GenericChatForm::setColorizedNames);
    form->setColorizedNames(settings.getEnableConferencesColor());
    groupWidgets[groupId] = widget;
    groupForms[groupId] = QSharedPointer<GroupForm>(form);

    chatListWidget->addGroupWidget(widget);
    widget->updateStatusLight();
    chatListWidget->activateWindow();

    connect(widget, &GroupWidget::chatroomWidgetClicked, this, &Widget::onChatroomWidgetClicked);
    connect(widget, &GroupWidget::newWindowOpened, this, &Widget::openNewDialog);
    auto widgetRemoveGroup = QOverload<const GroupId&>::of(&Widget::removeGroup);
    connect(widget, &GroupWidget::removeGroup, this, widgetRemoveGroup);
    connect(
        widget, &GroupWidget::middleMouseClicked, this, [this, groupId]() { removeGroup(groupId); },
        Qt::QueuedConnection);
    connect(widget, &GroupWidget::chatroomWidgetClicked, form, &GenericChatForm::focusInput);
    connect(newGroup, &Group::titleChanged, this,
            [this, groupId](const QString& /* author */, const QString& title) {
                GroupWidget* w = groupWidgets[groupId];
                if (w->isActive()) {
                    formatWindowTitle(title);
                }
                chatListWidget->itemsChanged();
            });
}

void Widget::onConferenceModelAdded(Conference* newConference, std::shared_ptr<ConferenceRoom> chatroom,
                                    std::shared_ptr<ConferenceMessageDispatcher> messageDispatcher,
                                    std::shared_ptr<IChatLog> chatHistory)
{
    const ConferenceId& conferenceId = newConference->getPersistentId();

    const auto compact = settings.getCompactLayout();
    auto* widget = new ConferenceWidget(chatroom, compact, settings, style, this);

    auto* form = new ConferenceForm(*core, newConference, *chatHistory, *messageDispatcher,
                                    settings, *documentCache, *smileyPack, style, *messageBoxManager,
                                    *friendList, *conferenceList, *groupList, *callManager);
    connect(&settings, &Settings::nameColorsChanged, form, &GenericChatForm::setColorizedNames);
    form->setColorizedNames(settings.getEnableConferencesColor());
    conferenceWidgets[conferenceId] = widget;
    conferenceForms[conferenceId] = QSharedPointer<ConferenceForm>(form);

    chatListWidget->addConferenceWidget(widget);
    widget->updateStatusLight();
    chatListWidget->activateWindow();

    connect(widget, &ConferenceWidget::chatroomWidgetClicked, this, &Widget::onChatroomWidgetClicked);
    connect(widget, &ConferenceWidget::newWindowOpened, this, &Widget::openNewDialog);
    auto widgetRemoveConference = QOverload<const ConferenceId&>::of(&Widget::removeConference);
    connect(widget, &ConferenceWidget::removeConference, this, widgetRemoveConference);
    connect(widget, &ConferenceWidget::middleMouseClicked, this,
            [this, conferenceId]() { removeConference(conferenceId); });
    connect(widget, &ConferenceWidget::chatroomWidgetClicked, form, &GenericChatForm::focusInput);
    connect(newConference, &Conference::titleChangedByUser, this, &Widget::titleChangedByUser);
    connect(newConference, &Conference::titleChanged, this,
            [this, conferenceId](const QString& /* author */, const QString& title) {
                ConferenceWidget* w = conferenceWidgets[conferenceId];
                if (w->isActive()) {
                    formatWindowTitle(title);
                }
                chatListWidget->itemsChanged();
            });

    connect(form, &ConferenceForm::startConferenceCallNotification, this,
            &Widget::onStartConferenceCall);
    connect(form, &ConferenceForm::endConferenceCallNotification, this, &Widget::onEndConferenceCall);
}

void Widget::onConferenceNeedsName(const ConferenceId& conferenceId)
{
    if (conferencesVisible()) {
        auto it = conferenceWidgets.find(conferenceId);
        if (it != conferenceWidgets.end()) {
            it.value()->editName();
        }
    }
}

/**
 * @brief Used to reset the blinking icon.
 */
void Widget::resetIcon()
{
    eventIcon = false;
    eventFlag = false;
    updateIcons();
}

bool Widget::event(QEvent* e)
{
    switch (e->type()) {
    case QEvent::KeyPress:
        if (static_cast<QKeyEvent*>(e)->key() == Qt::Key_Back) {
            if (isOnePane() && contentPaneShown) {
                showContentPane(false);
            } else {
                // Closing would quit and disconnect Tox.
                Platform::moveToBack();
            }
            e->accept();
            return true;
        }
        break;
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        focusChatInput();
        break;
    case QEvent::Paint:
        ui->friendList->updateVisualTracking();
        break;
    case QEvent::WindowActivate:
        if (activeChatroomWidget != nullptr) {
            activeChatroomWidget->resetEventFlags();
            activeChatroomWidget->updateStatusLight();
            setWindowTitle(activeChatroomWidget->getTitle());
            const Chat& chat = *activeChatroomWidget->getChat();
            if (isInFront(chat)) {
                notifications->shown(Destination::chat(chat));
            }
        }

        if (eventFlag) {
            resetIcon();
        }

        focusChatInput();

#ifdef Q_OS_MACOS
        emit windowStateChanged(windowState());

    case QEvent::WindowStateChange:
        nexus.updateWindowsStates();
#endif
        break;
    default:
        break;
    }

    return QMainWindow::event(e);
}

void Widget::onUserAwayCheck()
{
#ifdef QTOX_PLATFORM_EXT
    const uint32_t autoAwayTime = settings.getAutoAwayTime() * 60 * 1000;
    const bool online = static_cast<Status::Status>(ui->statusButton->property("status").toInt())
                        == Status::Status::Online;
    const bool away = (autoAwayTime != 0u) && Platform::getIdleTime() >= autoAwayTime;

    if (online && away) {
        qDebug() << "auto away activated at" << QTime::currentTime().toString();
        emit statusSet(Status::Status::Away);
        autoAwayActive = true;
    } else if (autoAwayActive && !away) {
        qDebug() << "auto away deactivated at" << QTime::currentTime().toString();
        emit statusSet(Status::Status::Online);
        autoAwayActive = false;
    }
#endif
}

void Widget::onEventIconTick()
{
    if (eventFlag) {
        eventIcon ^= 1;
        updateIcons();
    }
}

void Widget::onTryCreateTrayIcon()
{
    static int32_t tries = 15;
    if (!icon && ((tries--) != 0)) {
        if (QSystemTrayIcon::isSystemTrayAvailable()) {
            icon = std::make_unique<QSystemTrayIcon>(this);
            updateIcons();
            trayMenu = new QMenu(this);

            // adding activate to the top, avoids accidentally clicking quit
            trayMenu->addAction(actionShow);
            trayMenu->addSeparator();
            trayMenu->addAction(statusOnline);
            trayMenu->addAction(statusAway);
            trayMenu->addAction(statusBusy);
            trayMenu->addSeparator();
            trayMenu->addAction(actionLogout);
            trayMenu->addAction(actionQuit);
            icon->setContextMenu(trayMenu);

            connect(icon.get(), &QSystemTrayIcon::activated, this, &Widget::onIconClick);

            if (settings.getShowSystemTray()) {
                icon->show();
                setHidden(settings.getAutostartInTray());
            } else {
                show();
            }

#ifdef Q_OS_MACOS
            nexus.dockMenu->setAsDockMenu();
#endif
        } else if (!isVisible()) {
            show();
        }
    } else {
        disconnect(timer, &QTimer::timeout, this, &Widget::onTryCreateTrayIcon);
        if (!icon) {
            qWarning() << "No system tray detected";
            show();
        }
    }

    if (desktopNotify != nullptr) {
        desktopNotify->setIcon(icon.get());
    }
}

void Widget::setStatusOnline()
{
    if (!ui->statusButton->isEnabled()) {
        return;
    }

    core->setStatus(Status::Status::Online);
}

void Widget::setStatusAway()
{
    if (!ui->statusButton->isEnabled()) {
        return;
    }

    core->setStatus(Status::Status::Away);
}

void Widget::setStatusBusy()
{
    if (!ui->statusButton->isEnabled()) {
        return;
    }

    core->setStatus(Status::Status::Busy);
}

void Widget::onConferenceSendFailed(uint32_t conferencenumber)
{
    const auto& conferenceId = conferenceList->id2Key(conferencenumber);
    assert(conferenceList->findConference(conferenceId));

    const auto curTime = QDateTime::currentDateTime();
    auto* form = conferenceForms[conferenceId].data();
    form->addSystemInfoMessage(curTime, SystemMessageType::messageSendFailed, {});
}

void Widget::onGroupSendFailed(uint32_t groupNumber)
{
    addGroupSystemMessage(groupNumber, SystemMessageType::messageSendFailed);
}

void Widget::onGroupPasswordRejected(uint32_t groupNumber)
{
    addGroupSystemMessage(groupNumber, SystemMessageType::groupPasswordRejected);
}

void Widget::onGroupFull(uint32_t groupNumber)
{
    addGroupSystemMessage(groupNumber, SystemMessageType::groupFull);
}

void Widget::onGroupKicked(uint32_t groupNumber)
{
    addGroupSystemMessage(groupNumber, SystemMessageType::groupKicked);
}

void Widget::addGroupSystemMessage(uint32_t groupNumber, SystemMessageType type)
{
    const GroupId& groupId = groupList->id2Key(groupNumber);
    auto groupFormIt = groupForms.find(groupId);
    if (groupFormIt == groupForms.end()) {
        return;
    }

    const auto curTime = QDateTime::currentDateTime();
    auto* form = groupFormIt.value().data();
    form->addSystemInfoMessage(curTime, type, {});
}

void Widget::onFriendTypingChanged(uint32_t friendNumber, bool isTyping)
{
    const auto& friendId = friendList->id2Key(friendNumber);
    Friend* f = friendList->findFriend(friendId);
    if (f == nullptr) {
        return;
    }

    chatForms[f->getPublicKey()]->setFriendTyping(isTyping);
}

void Widget::onEnableDebugChanged(bool newValue)
{
    ui->debugButton->setVisible(newValue);
}

void Widget::onSetShowSystemTray(bool newValue)
{
    if (icon) {
        icon->setVisible(newValue);
    }
}

void Widget::saveWindowGeometry()
{
    settings.setWindowGeometry(saveGeometry());
    settings.setWindowState(saveState());
}

void Widget::saveSplitterGeometry()
{
    if (!settings.getSeparateWindow() && !isOnePane()) {
        settings.setSplitterState(ui->mainSplitter->saveState());
    }
}

void Widget::onSplitterMoved(int pos, int index)
{
    std::ignore = pos;
    std::ignore = index;
    saveSplitterGeometry();
}

void Widget::cycleChats(bool forward)
{
    chatListWidget->cycleChats(activeChatroomWidget, forward);
}

bool Widget::filterConferences(FilterCriteria index)
{
    switch (index) {
    case FilterCriteria::Offline:
    case FilterCriteria::Friends:
    case FilterCriteria::Groups:
        return true;
    default:
        return false;
    }
}

bool Widget::filterGroups(FilterCriteria index)
{
    switch (index) {
    case FilterCriteria::Offline:
    case FilterCriteria::Friends:
    case FilterCriteria::Conferences:
        return true;
    default:
        return false;
    }
}

bool Widget::filterOffline(FilterCriteria index)
{
    switch (index) {
    case FilterCriteria::Online:
    case FilterCriteria::Conferences:
    case FilterCriteria::Groups:
        return true;
    default:
        return false;
    }
}

bool Widget::filterOnline(FilterCriteria index)
{
    switch (index) {
    case FilterCriteria::Offline:
    case FilterCriteria::Conferences:
    case FilterCriteria::Groups:
        return true;
    default:
        return false;
    }
}

void Widget::clearAllReceipts()
{
    const QList<Friend*> friends = friendList->getAllFriends();
    for (Friend* f : friends) {
        auto* dispatcher = chatManager->getFriendDispatcher(f->getPublicKey());
        if (dispatcher != nullptr) {
            dispatcher->clearOutgoingMessages();
        }
    }
}

void Widget::reloadTheme()
{
    setStyleSheet("");
    const QWidgetList wgts = findChildren<QWidget*>();
    for (auto* x : wgts) {
        x->setStyleSheet("");
    }

    setStyleSheet(style.getStylesheet("window/general.qss", settings));
    const QString statusPanelStyle = style.getStylesheet("window/statusPanel.qss", settings);
    ui->tooliconsZone->setStyleSheet(style.getStylesheet("tooliconsZone/tooliconsZone.qss", settings));
    ui->statusPanel->setStyleSheet(statusPanelStyle);
    ui->statusHead->setStyleSheet(statusPanelStyle);
    ui->friendList->setStyleSheet(style.getStylesheet("friendList/friendList.qss", settings));
    ui->statusButton->setStyleSheet(style.getStylesheet("statusButton/statusButton.qss", settings));

    profilePicture->setStyleSheet(style.getStylesheet("window/profile.qss", settings));

    if (contentLayout != nullptr) {
        contentLayout->reloadTheme();
    }
}

void Widget::nextChat()
{
    cycleChats(true);
}

void Widget::previousChat()
{
    cycleChats(false);
}

// Preparing needed to set correct size of icons for GTK tray backend
inline QIcon Widget::prepareIcon(QString path, int w, int h)
{
#ifdef Q_OS_LINUX

    QString desktop = QString::fromUtf8(getenv("XDG_CURRENT_DESKTOP"));
    if (desktop.isEmpty()) {
        desktop = QString::fromUtf8(getenv("DESKTOP_SESSION"));
    }

    desktop = desktop.toLower();
    if (desktop == "xfce" || desktop.contains("gnome") || desktop == "mate" || desktop == "x-cinnamon") {
        if (w > 0 && h > 0) {
            QSvgRenderer renderer(path);

            QPixmap pm(w, h);
            pm.fill(Qt::transparent);
            QPainter painter(&pm);
            renderer.render(&painter, pm.rect());

            return pm;
        }
    }
#else
    std::ignore = w;
    std::ignore = h;
#endif
    return QIcon(path);
}

void Widget::searchChats()
{
    const QString searchString = ui->searchContactText->text();
    const FilterCriteria filter = getFilterCriteria();

    chatListWidget->searchChatRooms(searchString, filterOnline(filter), filterOffline(filter),
                                    filterConferences(filter), filterGroups(filter));

    updateFilterText();
}

void Widget::changeDisplayMode()
{
    filterDisplayGroup->setEnabled(false);

    if (filterDisplayGroup->checkedAction() == filterDisplayActivity) {
        chatListWidget->setMode(FriendListWidget::SortingMode::Activity);
    } else if (filterDisplayGroup->checkedAction() == filterDisplayName) {
        chatListWidget->setMode(FriendListWidget::SortingMode::Name);
    }

    searchChats();
    filterDisplayGroup->setEnabled(true);

    updateFilterText();
}

void Widget::updateFilterText()
{
    const QString action = filterDisplayGroup->checkedAction()->text();
    QString text = filterGroup->checkedAction()->text();
    text = action + QStringLiteral(" | ") + text;
    ui->searchContactFilterBox->setText(text);
}

Widget::FilterCriteria Widget::getFilterCriteria() const
{
    QAction* checked = filterGroup->checkedAction();

    if (checked == filterOnlineAction)
        return FilterCriteria::Online;
    if (checked == filterOfflineAction)
        return FilterCriteria::Offline;
    if (checked == filterFriendsAction)
        return FilterCriteria::Friends;
    if (checked == filterConferencesAction)
        return FilterCriteria::Conferences;
    if (checked == filterGroupsAction)
        return FilterCriteria::Groups;

    return FilterCriteria::All;
}

void Widget::searchCircle(CircleWidget& circleWidget)
{
    if (chatListWidget->getMode() == FriendListWidget::SortingMode::Name) {
        const FilterCriteria filter = getFilterCriteria();
        const QString text = ui->searchContactText->text();
        circleWidget.search(text, true, filterOnline(filter), filterOffline(filter));
    }
}

bool Widget::conferencesVisible() const
{
    const FilterCriteria filter = getFilterCriteria();
    return !filterConferences(filter);
}

void Widget::friendListContextMenu(const QPoint& pos)
{
    QMenu menu(this);
    QAction* createConferenceAction = menu.addAction(tr("Create new conference..."));
    QAction* createCircleAction = menu.addAction(tr("Create new circle..."));
    QAction* chosenAction = menu.exec(ui->friendList->mapToGlobal(pos));

    if (chosenAction == createCircleAction) {
        chatListWidget->addCircleWidget();
    } else if (chosenAction == createConferenceAction) {
        core->createConference();
    }
}

void Widget::friendRequestsUpdate()
{
    const unsigned int unreadFriendRequests = settings.getUnreadFriendRequests();

    if (unreadFriendRequests == 0) {
        delete friendRequestsButton;
        friendRequestsButton = nullptr;
    } else if (friendRequestsButton == nullptr) {
        friendRequestsButton = new QPushButton(this);
        friendRequestsButton->setObjectName("green");
        ui->statusLayout->insertWidget(2, friendRequestsButton);

        connect(friendRequestsButton, &QPushButton::released, this, [this]() {
            onAddClicked();
            addFriendForm->setMode(AddFriendForm::Mode::FriendRequest);
        });
    }

    if (friendRequestsButton != nullptr) {
        friendRequestsButton->setText(tr("%n new friend request(s)", "", unreadFriendRequests));
    }
}

void Widget::conferenceInvitesUpdate()
{
    if (unreadConferenceInvites == 0) {
        delete conferenceInvitesButton;
        conferenceInvitesButton = nullptr;
    } else if (conferenceInvitesButton == nullptr) {
        conferenceInvitesButton = new QPushButton(this);
        conferenceInvitesButton->setObjectName("green");
        ui->statusLayout->insertWidget(2, conferenceInvitesButton);

        connect(conferenceInvitesButton, &QPushButton::released, this, &Widget::onConferenceClicked);
    }

    if (conferenceInvitesButton != nullptr) {
        conferenceInvitesButton->setText(tr("%n new conference invite(s)", "", unreadConferenceInvites));
    }
}

void Widget::conferenceInvitesClear()
{
    unreadConferenceInvites = 0;
    conferenceInvitesUpdate();
}

void Widget::groupInvitesUpdate()
{
    if (unreadGroupInvites == 0) {
        delete groupInvitesButton;
        groupInvitesButton = nullptr;
    } else if (groupInvitesButton == nullptr) {
        groupInvitesButton = new QPushButton(this);
        groupInvitesButton->setObjectName("green");
        ui->statusLayout->insertWidget(3, groupInvitesButton);

        connect(groupInvitesButton, &QPushButton::released, this, &Widget::onGroupClicked);
    }

    if (groupInvitesButton != nullptr) {
        groupInvitesButton->setText(tr("%n new group invite(s)", "", unreadGroupInvites));
    }
}

void Widget::groupInvitesClear()
{
    unreadGroupInvites = 0;
    groupInvitesUpdate();
}

void Widget::setActiveToolMenuButton(ActiveToolMenuButton newActiveButton)
{
    ui->addButton->setChecked(newActiveButton == ActiveToolMenuButton::AddButton);
    ui->addButton->setDisabled(newActiveButton == ActiveToolMenuButton::AddButton);
    ui->conferenceButton->setChecked(newActiveButton == ActiveToolMenuButton::ConferenceButton);
    ui->conferenceButton->setDisabled(newActiveButton == ActiveToolMenuButton::ConferenceButton);
    ui->groupButton->setChecked(newActiveButton == ActiveToolMenuButton::GroupButton);
    ui->groupButton->setDisabled(newActiveButton == ActiveToolMenuButton::GroupButton);
    ui->transferButton->setChecked(newActiveButton == ActiveToolMenuButton::TransferButton);
    ui->transferButton->setDisabled(newActiveButton == ActiveToolMenuButton::TransferButton);
    ui->settingsButton->setChecked(newActiveButton == ActiveToolMenuButton::SettingButton);
    ui->settingsButton->setDisabled(newActiveButton == ActiveToolMenuButton::SettingButton);
    ui->debugButton->setChecked(newActiveButton == ActiveToolMenuButton::DebugButton);
    ui->debugButton->setDisabled(newActiveButton == ActiveToolMenuButton::DebugButton);
}

void Widget::retranslateUi()
{
    ui->retranslateUi(this);
    setUsername(core->getUsername());
    setStatusMessage(core->getStatusMessage());

    filterDisplayName->setText(tr("By Name"));
    filterDisplayActivity->setText(tr("By Activity"));
    filterAllAction->setText(tr("All"));
    filterOnlineAction->setText(tr("Online"));
    filterOfflineAction->setText(tr("Offline"));
    filterFriendsAction->setText(tr("Friends"));
    filterConferencesAction->setText(tr("Conferences"));
    filterGroupsAction->setText(tr("Groups"));
    ui->searchContactText->setPlaceholderText(tr("Search Contacts"));
    updateFilterText();

    statusOnline->setText(tr("Online", "Button to set your status to 'Online'"));
    statusAway->setText(tr("Away", "Button to set your status to 'Away'"));
    statusBusy->setText(tr("Busy", "Button to set your status to 'Busy'"));
    actionLogout->setText(tr("Logout", "Tray action menu to logout user"));
    actionQuit->setText(tr("Exit", "Tray action menu to exit qTox"));
    actionShow->setText(tr("Show", "Tray action menu to show qTox window"));

    if (!settings.getSeparateWindow() && ((settingsWidget != nullptr) && settingsWidget->isShown())) {
        setWindowTitle(fromDialogType(DialogType::SettingDialog));
    }

    friendRequestsUpdate();
    conferenceInvitesUpdate();
    groupInvitesUpdate();


#ifdef Q_OS_MACOS
    nexus.retranslateUi();

    filterMenu->menuAction()->setText(tr("Filter..."));

    fileMenu->setText(tr("File"));
    editMenu->setText(tr("Edit"));
    contactMenu->setText(tr("Contacts"));
    changeStatusMenu->menuAction()->setText(tr("Change status"));
    editProfileAction->setText(tr("Edit profile"));
    logoutAction->setText(tr("Logout"));
    addContactAction->setText(tr("Add contact..."));
    nextConversationAction->setText(tr("Next conversation"));
    previousConversationAction->setText(tr("Previous conversation"));
#endif
}

void Widget::focusChatInput()
{
    if (activeChatroomWidget != nullptr) {
        if (const Friend* f = activeChatroomWidget->getFriend()) {
            chatForms[f->getPublicKey()]->focusInput();
        } else if (Conference* c = activeChatroomWidget->getConference()) {
            conferenceForms[c->getPersistentId()]->focusInput();
        }
    }
}

void Widget::refreshPeerListsLocal(const QString& username)
{
    for (Conference* c : conferenceList->getAllConferences()) {
        c->updateUsername(core->getSelfPublicKey(), username);
    }
}

void Widget::connectCircleWidget(CircleWidget& circleWidget) const
{
    connect(&circleWidget, &CircleWidget::newContentDialog, this, &Widget::registerContentDialog);
}

void Widget::connectFriendWidget(FriendWidget& friendWidget) const
{
    connect(&friendWidget, &FriendWidget::updateFriendActivity, this, &Widget::updateFriendActivity);
}

/**
 * @brief Change the title of the main window.
 * @param title Title to set.
 *
 * This is usually always visible to the user.
 */
void Widget::formatWindowTitle(const QString& content)
{
    if (content.isEmpty()) {
        setWindowTitle("qTox");
    } else {
        setWindowTitle(content + " - qTox");
    }
}

void Widget::registerIpcHandlers()
{
    ipc.registerEventHandler(activateHandlerKey, &toxActivateEventHandler, this);
    ipc.registerEventHandler(saveHandlerKey, &ToxSave::toxSaveEventHandler, toxSave.get());
}

bool Widget::handleToxSave(const QString& path)
{
    return toxSave->handleToxSave(path);
}
