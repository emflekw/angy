#include "MainWindow.h"

#include "AdBlocker.h"
#include "BrowserTab.h"
#include "DownloadManager.h"
#ifndef ANGY_NO_EXTENSIONS
#include "ExtensionInstaller.h"
#include "ExtensionPopup.h"
#include "ExtensionCompat.h"
#include "ExtensionUtils.h"
#include "ExtensionsDialog.h"
#endif
#include "FunMode.h"
#include "Settings.h"
#include "SettingsDialog.h"
#include "Theme.h"
#include "TitleBar.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QDateTime>
#include <QDir>
#include <QEasingCurve>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScreen>
#include <QSet>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#ifndef ANGY_NO_EXTENSIONS
#include <QWebEngineExtensionInfo>
#include <QWebEngineExtensionManager>
#endif
#include <QWebEngineScriptCollection>
#include <QWebEngineCookieStore>
#include <QWebEngineHistory>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineView>
#include <QWindow>

#include <atomic>

namespace {

constexpr int kMaxHistoryEntries = 1000;
constexpr int kMaxHistoryMenuEntries = 40;
constexpr int kMaxTabTitleLength = 30;

std::atomic_bool g_blockThirdPartyCookies{false};

// Components shipped with Chromium. They are loaded by Qt but are not user
// extensions and must not get a toolbar button.
#ifndef ANGY_NO_EXTENSIONS
bool isBuiltInExtension(const QString &id)
{
    return id == QLatin1String("mhjfbmdgcfjbbpaeojofohoefgiehjai")   // PDF viewer
           || id == QLatin1String("nkeimhogjdpnpccoofpliimaahmaaome"); // Hangouts
}

QString findExtensionRoot(const QString &directory)
{
    if (QFileInfo::exists(directory + QStringLiteral("/manifest.json")))
        return directory;

    const QDir root(directory);
    const QFileInfoList entries =
        root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &entry : entries) {
        if (QFileInfo::exists(entry.absoluteFilePath()
                              + QStringLiteral("/manifest.json"))) {
            return entry.absoluteFilePath();
        }
    }
    return QString();
}
#endif

QString elidedText(const QString &text, int maxLength)
{
    const QString trimmed = text.trimmed();
    if (trimmed.size() <= maxLength)
        return trimmed;
    return trimmed.left(maxLength - 1) + QChar(0x2026);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Angy"));
    resize(1280, 820);
    setMinimumSize(640, 480);

    // Angy draws its own title bar so the tab strip can live in it. The
    // window remains resizable through the thin border handled by
    // MainWindow::eventFilter().
    setWindowFlag(Qt::FramelessWindowHint, true);
    if (windowIcon().isNull()) {
        QIcon icon = QIcon::fromTheme(QStringLiteral("web-browser"));
        if (icon.isNull())
            icon = QIcon::fromTheme(QStringLiteral("applications-internet"));
        if (icon.isNull())
            icon = style()->standardIcon(QStyle::SP_ComputerIcon);
        setWindowIcon(icon);
    }
    qApp->installEventFilter(this);

    // Extensions are only available for persistent (not off-the-record)
    // profiles, so Angy uses its own on-disk profile. Qt also scans the
    // profile's default extension directory during construction, so the
    // persistent storage path must not be overridden afterwards.
    m_profile = new QWebEngineProfile(QStringLiteral("Angy"), this);
    m_profile->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
    m_profile->setPersistentCookiesPolicy(QWebEngineProfile::AllowPersistentCookies);

    // Qt WebEngine can load extensions but does not make their
    // chrome-extension:// pages navigable by default. The scheme is registered
    // in main.cpp; here Angy installs the page-side compatibility script and
    // wraps already installed service workers so their settings pages can
    // finish initialising.
#ifndef ANGY_NO_EXTENSIONS
    if (QWebEngineExtensionManager *manager = m_profile->extensionManager())
        ExtensionCompat::prepareInstalledExtensions(manager->installPath());
    m_profile->scripts()->insert(ExtensionCompat::pageCompatScript());
#endif

    g_blockThirdPartyCookies.store(Settings::instance().blockThirdPartyCookies());
    m_profile->cookieStore()->setCookieFilter(
        [](const QWebEngineCookieStore::FilterRequest &request) {
            if (!g_blockThirdPartyCookies.load())
                return true;
            return !request.thirdParty;
        });

    loadPersistentData();
    setupUi();
    setupActions();
    setupMenus();
    applyTheme();

    m_adBlocker = new AdBlocker(m_profile, this);
    m_profile->setUrlRequestInterceptor(m_adBlocker);

#ifndef ANGY_NO_EXTENSIONS
    m_extensionPopup = new ExtensionPopup(m_profile, this);
    m_extensionPopup->setNewTabPageFactory([this]() -> QWebEnginePage * {
        m_extensionPopup->hide();
        BrowserTab *tab = createTab(QUrl(), true);
        return tab ? tab->page() : nullptr;
    });
    connect(m_extensionPopup, &ExtensionPopup::openUrlRequested, this,
            [this](const QUrl &url) {
                if (url.isValid() && !url.isEmpty())
                    createTab(url, true);
            });
#endif

    connect(&FunMode::instance(), &FunMode::changed, this,
            &MainWindow::updateFunStyles);

    m_downloadManager = new DownloadManager(m_profile, this);
#ifndef ANGY_NO_EXTENSIONS
    connectExtensionManager();
    loadLocalExtensions();
#endif

    connect(m_adBlocker, &AdBlocker::statusChanged, this,
            [this](const QString &message) {
                statusBar()->showMessage(message, 6000);
            });

    connect(&Settings::instance(), &Settings::changed, this,
            &MainWindow::applySettings);
    applySettings();

#ifndef ANGY_NO_EXTENSIONS
    connect(m_downloadManager, &DownloadManager::extensionArchiveDownloaded,
            this, [this](const QString &path) {
                if (path.isEmpty())
                    return;
                if (!m_extensionInstaller) {
                    QFile::remove(path);
                    return;
                }
                showExtensions();
                m_extensionInstaller->installFromInput(path);
                // installFromInput() reads a local CRX synchronously, so the
                // downloaded temporary container can be removed right away.
                QFile::remove(path);
            });
#endif

    connect(m_tabBar, &QTabBar::currentChanged, this, &MainWindow::handleCurrentChanged);
    connect(m_tabBar, &QTabBar::tabCloseRequested, this, &MainWindow::handleTabCloseRequested);
    connect(m_tabBar, &QTabBar::tabMoved, this, &MainWindow::handleTabMoved);

    if (Settings::instance().startupMode() == Settings::StartupMode::RestoreSession)
        restoreSession();
    if (m_tabBar->count() == 0)
        createTab(Settings::instance().startupMode() == Settings::StartupMode::HomePage
                      ? homePage()
                      : QUrl(),
                  true);

#ifndef ANGY_NO_EXTENSIONS
    QTimer::singleShot(1800, this, &MainWindow::maybeInstallUblockLite);
#endif
}

MainWindow::~MainWindow()
{
    qApp->removeEventFilter(this);
}

void MainWindow::setupUi()
{
    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("pageStack"));
    setCentralWidget(m_stack);

    m_tabBar = new QTabBar(this);
    m_tabBar->setObjectName(QStringLiteral("browserTabs"));
    m_tabBar->setTabsClosable(true);
    m_tabBar->setMovable(true);
    m_tabBar->setDocumentMode(true);
    m_tabBar->setElideMode(Qt::ElideRight);
    m_tabBar->setUsesScrollButtons(true);
    m_tabBar->setExpanding(false);
    m_tabBar->setDrawBase(false);

    m_titleBar = new TitleBar(this, this);
    m_titleBar->addTabBar(m_tabBar);

    // QMainWindow reserves its menu widget for a QMenuBar, so the title bar is
    // hosted in a thin, non-movable toolbar pinned above the navigation row.
    m_titleBarToolBar = addToolBar(tr("Заголовок окна"));
    m_titleBarToolBar->setObjectName(QStringLiteral("titleBarToolBar"));
    m_titleBarToolBar->setMovable(false);
    m_titleBarToolBar->setFloatable(false);
    m_titleBarToolBar->setContextMenuPolicy(Qt::PreventContextMenu);
    m_titleBarToolBar->setFixedHeight(32);
    m_titleBarToolBar->setContentsMargins(0, 0, 0, 0);
    m_titleBarToolBar->addWidget(m_titleBar);
    addToolBarBreak(Qt::TopToolBarArea);

    m_navigationToolBar = addToolBar(tr("Навигация"));
    m_navigationToolBar->setObjectName(QStringLiteral("navigationToolBar"));
    m_navigationToolBar->setMovable(false);
    m_navigationToolBar->setFloatable(false);
    m_navigationToolBar->setIconSize(QSize(14, 14));
    m_navigationToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_navigationToolBar->setContextMenuPolicy(Qt::PreventContextMenu);
    m_navigationToolBar->setFixedHeight(32);
    m_navigationToolBar->setContentsMargins(3, 1, 3, 1);

    m_addressBar = new QLineEdit(m_navigationToolBar);
    m_addressBar->setObjectName(QStringLiteral("addressBar"));
    m_addressBar->setClearButtonEnabled(true);
    m_addressBar->setPlaceholderText(tr("Введите адрес или поисковый запрос…"));
    m_addressBar->setMinimumWidth(180);
    m_addressBar->setFixedHeight(24);
    m_addressBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_addressBar, &QLineEdit::returnPressed, this, &MainWindow::navigateFromAddressBar);

    m_newTabButton = new QToolButton(m_navigationToolBar);
    m_newTabButton->setObjectName(QStringLiteral("newTabButton"));
    m_newTabButton->setText(QStringLiteral("+"));
    m_newTabButton->setAutoRaise(true);
    m_newTabButton->setToolTip(tr("Новая вкладка (Ctrl+T)"));
    m_newTabButton->setFixedSize(22, 22);
    connect(m_newTabButton, &QToolButton::clicked, this, &MainWindow::newTab);
    m_titleBar->addToolButton(m_newTabButton);

#ifndef ANGY_NO_EXTENSIONS
    m_extensionButtons = new QWidget(m_navigationToolBar);
    m_extensionButtons->setObjectName(QStringLiteral("extensionButtons"));
    m_extensionButtonsLayout = new QHBoxLayout(m_extensionButtons);
    m_extensionButtonsLayout->setContentsMargins(0, 0, 0, 0);
    m_extensionButtonsLayout->setSpacing(1);
#endif
    m_statusLabel = new QLabel(tr("Готово"), this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->setSizeGripEnabled(true);
    statusBar()->setFixedHeight(20);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("loadProgressBar"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setFixedWidth(240);
    m_progressBar->setTextVisible(true);
    m_progressBar->setVisible(false);
    statusBar()->addPermanentWidget(m_progressBar);
}

void MainWindow::setupActions()
{
    const QIcon bookmarkIcon = QIcon::fromTheme(QStringLiteral("bookmark-new"),
                                                style()->standardIcon(QStyle::SP_DialogSaveButton));

    m_backAction = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), tr("Назад"), this);
    m_backAction->setShortcut(QKeySequence(QStringLiteral("Alt+Left")));
    m_backAction->setToolTip(tr("Назад (Alt+Left)"));
    connect(m_backAction, &QAction::triggered, this, [this] {
        if (BrowserTab *tab = currentTab())
            tab->back();
    });

    m_forwardAction = new QAction(style()->standardIcon(QStyle::SP_ArrowForward), tr("Вперёд"), this);
    m_forwardAction->setShortcut(QKeySequence(QStringLiteral("Alt+Right")));
    m_forwardAction->setToolTip(tr("Вперёд (Alt+Right)"));
    connect(m_forwardAction, &QAction::triggered, this, [this] {
        if (BrowserTab *tab = currentTab())
            tab->forward();
    });

    m_reloadAction = new QAction(style()->standardIcon(QStyle::SP_BrowserReload), tr("Обновить"), this);
    m_reloadAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    m_reloadAction->setToolTip(tr("Обновить страницу (Ctrl+R)"));
    connect(m_reloadAction, &QAction::triggered, this, &MainWindow::reloadOrStop);

    m_homeAction = new QAction(style()->standardIcon(QStyle::SP_DirHomeIcon), tr("Домой"), this);
    m_homeAction->setShortcut(QKeySequence(QStringLiteral("Alt+Home")));
    m_homeAction->setToolTip(tr("Домашняя страница (Alt+Home)"));
    connect(m_homeAction, &QAction::triggered, this, &MainWindow::goHome);

    m_newTabAction = new QAction(style()->standardIcon(QStyle::SP_FileDialogNewFolder),
                                 tr("Новая вкладка"), this);
    m_newTabAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+T")));
    connect(m_newTabAction, &QAction::triggered, this, &MainWindow::newTab);

    m_closeTabAction = new QAction(style()->standardIcon(QStyle::SP_DialogCloseButton),
                                   tr("Закрыть вкладку"), this);
    m_closeTabAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+W")));
    connect(m_closeTabAction, &QAction::triggered, this, &MainWindow::closeCurrentTab);

    m_bookmarkAction = new QAction(bookmarkIcon, tr("Добавить в закладки"), this);
    m_bookmarkAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    m_bookmarkAction->setToolTip(tr("Добавить страницу в закладки (Ctrl+D)"));
    connect(m_bookmarkAction, &QAction::triggered, this, &MainWindow::addBookmark);

    m_settingsAction = new QAction(
        QIcon::fromTheme(QStringLiteral("preferences-system"),
                         style()->standardIcon(QStyle::SP_FileDialogDetailedView)),
        tr("Настройки…"), this);
    m_settingsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+,")));
    m_settingsAction->setToolTip(tr("Настройки (Ctrl+,)"));
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::showSettings);

#ifndef ANGY_NO_EXTENSIONS
    m_extensionsAction = new QAction(
        QIcon::fromTheme(QStringLiteral("preferences-plugin"),
                         style()->standardIcon(QStyle::SP_FileDialogListView)),
        tr("Расширения"), this);
    m_extensionsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+E")));
    m_extensionsAction->setToolTip(tr("Расширения (Ctrl+Shift+E)"));
    connect(m_extensionsAction, &QAction::triggered, this, &MainWindow::showExtensions);

    m_installExtensionAction = new QAction(
        QIcon::fromTheme(QStringLiteral("document-open-remote"),
                         style()->standardIcon(QStyle::SP_DialogOpenButton)),
        tr("Установить расширение с сайта…"), this);
    m_installExtensionAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+I")));
    m_installExtensionAction->setToolTip(
        tr("Установить расширение по ссылке (Ctrl+Shift+I)"));
    connect(m_installExtensionAction, &QAction::triggered,
            this, &MainWindow::installExtensionFromUrl);

    m_installSiteExtensionAction = new QAction(
        QIcon::fromTheme(QStringLiteral("document-save"),
                         style()->standardIcon(QStyle::SP_ArrowDown)),
        tr("Установить расширение с этой страницы"), this);
    m_installSiteExtensionAction->setToolTip(
        tr("Установить расширение с открытой страницы Chrome Web Store"));
    m_installSiteExtensionAction->setVisible(false);
    connect(m_installSiteExtensionAction, &QAction::triggered,
            this, &MainWindow::installCurrentSiteExtension);
#endif

    m_devToolsAction = new QAction(style()->standardIcon(QStyle::SP_ComputerIcon),
                                   tr("Инструменты разработчика"), this);
    m_devToolsAction->setShortcut(QKeySequence(QStringLiteral("F12")));
    connect(m_devToolsAction, &QAction::triggered, this, &MainWindow::openDevTools);

    m_clearHistoryAction = new QAction(tr("Очистить историю…"), this);
    m_clearHistoryAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+Delete")));
    connect(m_clearHistoryAction, &QAction::triggered, this, &MainWindow::clearHistory);

    m_navigationToolBar->addAction(m_backAction);
    m_navigationToolBar->addAction(m_forwardAction);
    m_navigationToolBar->addAction(m_reloadAction);
    m_navigationToolBar->addAction(m_homeAction);
    m_navigationToolBar->addSeparator();
    m_navigationToolBar->addWidget(m_addressBar);
#ifndef ANGY_NO_EXTENSIONS
    m_navigationToolBar->addWidget(m_extensionButtons);
#endif
    m_navigationToolBar->addAction(m_bookmarkAction);
#ifndef ANGY_NO_EXTENSIONS
    m_navigationToolBar->addAction(m_extensionsAction);
#endif
    m_navigationToolBar->addAction(m_settingsAction);
#ifndef ANGY_NO_EXTENSIONS
    m_navigationToolBar->addAction(m_installSiteExtensionAction);
#endif

    updateNavigationState();
}

void MainWindow::setupMenus()
{
    // Compact top panel: instead of a full menu bar, all commands live in the
    // hamburger menu at the right edge of the toolbar.
    auto *appMenu = new QMenu(this);

    appMenu->addAction(m_newTabAction);
    appMenu->addAction(m_closeTabAction);
    appMenu->addSeparator();
    appMenu->addAction(m_backAction);
    appMenu->addAction(m_forwardAction);
    appMenu->addAction(m_reloadAction);
    appMenu->addAction(m_homeAction);
    appMenu->addSeparator();

    m_bookmarksMenu = new QMenu(tr("Закладки"), this);
    connect(m_bookmarksMenu, &QMenu::aboutToShow, this, &MainWindow::rebuildBookmarksMenu);
    m_historyMenu = new QMenu(tr("История"), this);
    connect(m_historyMenu, &QMenu::aboutToShow, this, &MainWindow::rebuildHistoryMenu);
    appMenu->addMenu(m_bookmarksMenu);
    appMenu->addMenu(m_historyMenu);
    appMenu->addSeparator();
    appMenu->addAction(m_settingsAction);
#ifndef ANGY_NO_EXTENSIONS
    appMenu->addAction(m_installExtensionAction);
    appMenu->addAction(m_extensionsAction);
#endif
    appMenu->addAction(m_devToolsAction);
    appMenu->addAction(m_clearHistoryAction);
    appMenu->addSeparator();

    auto *focusAddressAction = new QAction(tr("Адресная строка"), this);
    focusAddressAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+L")));
    connect(focusAddressAction, &QAction::triggered, this, [this] {
        m_addressBar->setFocus();
        m_addressBar->selectAll();
    });
    appMenu->addAction(focusAddressAction);

    auto *aboutAction = new QAction(tr("О программе"), this);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    appMenu->addAction(aboutAction);

    auto *quitAction = new QAction(tr("Выход"), this);
    quitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);
    appMenu->addAction(quitAction);

    // Popup-menu actions need to be registered on the window as well, otherwise
    // their shortcuts only work while the menu is open.
    addAction(m_newTabAction);
    addAction(m_closeTabAction);
    addAction(m_settingsAction);
#ifndef ANGY_NO_EXTENSIONS
    addAction(m_installExtensionAction);
#endif
    addAction(m_devToolsAction);
    addAction(m_clearHistoryAction);
    addAction(focusAddressAction);
    addAction(quitAction);

    m_menuButton = new QToolButton(m_navigationToolBar);
    m_menuButton->setObjectName(QStringLiteral("menuButton"));
    m_menuButton->setText(QStringLiteral("☰"));
    m_menuButton->setToolTip(tr("Меню Angy"));
    m_menuButton->setPopupMode(QToolButton::InstantPopup);
    m_menuButton->setAutoRaise(true);
    m_menuButton->setFixedSize(24, 24);
    m_menuButton->setMenu(appMenu);
    m_navigationToolBar->addWidget(m_menuButton);
}

void MainWindow::applyTheme()
{
    Theme::apply(Settings::instance().useDarkTheme());
}

void MainWindow::applySettings()
{
    Settings &settings = Settings::instance();

    Theme::apply(settings.useDarkTheme());
    statusBar()->setVisible(settings.showStatusBar());
    g_blockThirdPartyCookies.store(settings.blockThirdPartyCookies());

    if (m_adBlocker) {
        m_adBlocker->setDoNotTrack(settings.doNotTrack());
        m_adBlocker->setWhitelist(settings.adBlockWhitelist());
        m_adBlocker->setActiveLists(settings.adBlockLists());
        m_adBlocker->setEnabled(settings.adBlockEnabled());
    }

    updateFunStyles();
#ifndef ANGY_NO_EXTENSIONS
    rebuildExtensionButtons();
#endif
}

#ifndef ANGY_NO_EXTENSIONS
void MainWindow::rebuildExtensionButtons()
{
    if (!m_extensionButtonsLayout || !m_extensionButtons)
        return;

    while (QLayoutItem *item = m_extensionButtonsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    QWebEngineExtensionManager *manager =
        m_profile ? m_profile->extensionManager() : nullptr;
    if (!manager)
        return;

    // One real toolbar button per loaded extension, using the extension's own
    // manifest icon and name. No synthetic or hand-drawn extension menus.
    const QList<QWebEngineExtensionInfo> extensions = manager->extensions();
    for (const QWebEngineExtensionInfo &info : extensions) {
        if (!info.isEnabled() || !info.isLoaded()
            || isBuiltInExtension(info.id())) {
            continue;
        }

        const QString name = ExtensionUtils::displayName(info);
        auto *button = new QToolButton(m_extensionButtons);
        button->setObjectName(QStringLiteral("extensionButton"));
        button->setAutoRaise(true);
        button->setFixedSize(22, 22);
        button->setIconSize(QSize(16, 16));
        button->setToolTip(name);
        button->setContextMenuPolicy(Qt::CustomContextMenu);

        const QIcon icon = ExtensionUtils::icon(info);
        if (icon.isNull()) {
            button->setText(name.left(1).toUpper());
            button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        } else {
            button->setIcon(icon);
            button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        }

        connect(button, &QToolButton::clicked, this,
                [this, info, button] { openExtensionPopup(info, button); });

        connect(button, &QWidget::customContextMenuRequested, this,
                [this, button, info, name](const QPoint &position) {
                    QMenu menu(button);
                    QAction *settings = menu.addAction(tr("Настройки расширения"));
                    settings->setEnabled(!ExtensionUtils::settingsUrl(info).isEmpty());
                    menu.addSeparator();
                    QAction *toggle = menu.addAction(
                        info.isEnabled() ? tr("Выключить расширение")
                                         : tr("Включить расширение"));

                    QAction *chosen = menu.exec(button->mapToGlobal(position));
                    if (!chosen)
                        return;

                    if (chosen == settings) {
                        openExtensionSettings(info.id());
                    } else if (chosen == toggle) {
                        if (QWebEngineExtensionManager *manager =
                                m_profile ? m_profile->extensionManager() : nullptr) {
                            manager->setExtensionEnabled(info, !info.isEnabled());
                            handleExtensionEnabledChanged(info.id(), !info.isEnabled());
                        }
                    }
                });

        m_extensionButtonsLayout->addWidget(button);
    }
}

void MainWindow::loadLocalExtensions()
{
    QWebEngineExtensionManager *manager =
        m_profile ? m_profile->extensionManager() : nullptr;
    if (!manager)
        return;

    QStringList roots;
    const auto addRoot = [&roots](const QString &path) {
        const QString clean = QDir::cleanPath(path);
        if (clean.isEmpty() || roots.contains(clean)
            || !QFileInfo(clean).isDir()) {
            return;
        }
        roots.append(clean);
    };

    // Unpacked extensions live next to the binary or in ./extensions, which
    // makes local development and portable installs work without the store.
    const QString appDirectory = QCoreApplication::applicationDirPath();
    addRoot(QDir::current().filePath(QStringLiteral("extensions")));
    addRoot(QDir(appDirectory).filePath(QStringLiteral("extensions")));
    addRoot(QDir(appDirectory).filePath(QStringLiteral("../extensions")));
    const QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    addRoot(QDir(dataDirectory).filePath(QStringLiteral("extensions")));
    if (roots.isEmpty())
        return;

    QSet<QString> knownPaths;
    for (const QWebEngineExtensionInfo &info : manager->extensions()) {
        const QString path =
            QFileInfo(ExtensionUtils::directory(info)).canonicalFilePath();
        if (!path.isEmpty())
            knownPaths.insert(path);
    }

    // Archives are unpacked into a temporary directory and loaded from there.
    const QString tempRoot =
        QDir(QDir::tempPath()).filePath(QStringLiteral("angy-extensions"));
    QDir(tempRoot).removeRecursively();

    for (const QString &root : roots) {
        const QDir directory(root);
        const QFileInfoList entries = directory.entryInfoList(
            QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo &entry : entries) {
            QString extensionDirectory;
            if (entry.isDir()) {
                if (!QFileInfo::exists(entry.absoluteFilePath()
                                       + QStringLiteral("/manifest.json"))) {
                    continue;
                }
                extensionDirectory = entry.absoluteFilePath();
            } else {
                const QString suffix = entry.suffix().toLower();
                if (suffix != QLatin1String("crx")
                    && suffix != QLatin1String("xpi")
                    && suffix != QLatin1String("zip")) {
                    continue;
                }

                const QString target =
                    QDir(tempRoot).filePath(entry.completeBaseName());
                QDir(target).removeRecursively();
                QString error;
                if (!ExtensionInstaller::extractArchive(
                        entry.absoluteFilePath(), target, &error)) {
                    statusBar()->showMessage(
                        tr("Не удалось распаковать «%1»: %2")
                            .arg(entry.fileName(), error),
                        6000);
                    continue;
                }
                extensionDirectory = findExtensionRoot(target);
                if (extensionDirectory.isEmpty()) {
                    statusBar()->showMessage(
                        tr("В архиве «%1» нет manifest.json")
                            .arg(entry.fileName()),
                        6000);
                    continue;
                }
            }

            const QString canonical =
                QFileInfo(extensionDirectory).canonicalFilePath();
            if (canonical.isEmpty() || knownPaths.contains(canonical))
                continue;
            knownPaths.insert(canonical);
            manager->loadExtension(extensionDirectory);
        }
    }
}

void MainWindow::openExtensionPopup(const QWebEngineExtensionInfo &info,
                                    QWidget *anchor)
{
    BrowserTab *tab = currentTab();
    const QUrl pageUrl = tab ? tab->url() : QUrl();
    const QString title = tab ? tab->title() : QString();

    if (m_extensionPopup
        && m_extensionPopup->openFor(info, anchor, pageUrl, title)) {
        return;
    }

    // No action popup: fall back to the options page (or a message when the
    // extension exposes neither).
    openExtensionSettings(info.id());
}

void MainWindow::openExtensionSettings(const QString &id)
{
    QWebEngineExtensionManager *manager =
        m_profile ? m_profile->extensionManager() : nullptr;
    if (!manager || id.isEmpty())
        return;

    const QList<QWebEngineExtensionInfo> extensions = manager->extensions();
    for (const QWebEngineExtensionInfo &info : extensions) {
        if (info.id() != id)
            continue;

        const QString url = ExtensionUtils::settingsUrl(info);
        if (!url.isEmpty()) {
            createTab(QUrl(url), true);
        } else {
            statusBar()->showMessage(
                tr("У расширения «%1» нет страницы настроек")
                    .arg(ExtensionUtils::displayName(info)),
                4000);
            showExtensions();
        }
        return;
    }
}
#endif // !ANGY_NO_EXTENSIONS

void MainWindow::applyCosmeticFiltering(BrowserTab *tab)
{
    if (!tab || !m_adBlocker || !m_adBlocker->isEnabled())
        return;

    const QString css = m_adBlocker->cosmeticCssForUrl(tab->url());
    if (css.isEmpty())
        return;

    const QByteArray payload =
        QJsonDocument(QJsonArray{css}).toJson(QJsonDocument::Compact);
    const QString script =
        QStringLiteral(
            "(function(){var css=%1[0];var id='angy-adblock-style';"
            "var el=document.getElementById(id);"
            "if(!el){el=document.createElement('style');el.id=id;"
            "(document.head||document.documentElement).appendChild(el);}"
            "el.textContent=css;})();")
            .arg(QString::fromUtf8(payload));
    tab->page()->runJavaScript(script);
}

#ifndef ANGY_NO_EXTENSIONS
void MainWindow::maybeInstallUblockLite()
{
    if (!m_extensionInstaller || !m_profile)
        return;
    if (!Settings::instance().preinstallUblockLite()
        || Settings::instance().ublockLiteAttempted()) {
        return;
    }

    QWebEngineExtensionManager *manager = m_profile->extensionManager();
    if (!manager)
        return;

    const auto hasUblock = [manager] {
        for (const QWebEngineExtensionInfo &info : manager->extensions()) {
            if (info.name().contains(QStringLiteral("uBlock"), Qt::CaseInsensitive))
                return true;
        }

        // Installed packages are loaded asynchronously; also inspect the
        // install directory so a second copy is not installed on startup.
        QDir directory(manager->installPath());
        const QFileInfoList entries =
            directory.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            QFile manifest(entry.absoluteFilePath() + QStringLiteral("/manifest.json"));
            if (!manifest.open(QIODevice::ReadOnly))
                continue;
            const QJsonDocument document = QJsonDocument::fromJson(manifest.readAll());
            const QString name =
                document.object().value(QStringLiteral("name")).toString();
            if (name.contains(QStringLiteral("uBlock"), Qt::CaseInsensitive))
                return true;
        }
        return false;
    };

    if (hasUblock())
        return;

    Settings::instance().setUblockLiteAttempted(true);
    Settings::instance().sync();
    statusBar()->showMessage(tr("Установка uBlock Origin Lite…"), 8000);
    m_extensionInstaller->installFromInput(
        QStringLiteral("https://chromewebstore.google.com/detail/"
                       "ublock-origin-lite/ddkjiahejlhfcafbddmgiahcphecmpfh"));
}
#endif // !ANGY_NO_EXTENSIONS

void MainWindow::saveSession() const
{
    QJsonArray urls;
    for (int i = 0; i < m_stack->count(); ++i) {
        auto *tab = qobject_cast<BrowserTab *>(m_stack->widget(i));
        if (!tab)
            continue;
        const QUrl url = tab->url();
        if (!url.isValid() || url.isEmpty())
            continue;
        const QString scheme = url.scheme();
        if (scheme == QLatin1String("about") || scheme == QLatin1String("chrome")
            || scheme == QLatin1String("data")) {
            continue;
        }
        urls.append(url.toString());
    }

    QSaveFile file(dataFilePath(QStringLiteral("session.json")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    file.write(QJsonDocument(urls).toJson(QJsonDocument::Indented));
    file.commit();
}

void MainWindow::restoreSession()
{
    QFile file(dataFilePath(QStringLiteral("session.json")));
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray())
        return;

    bool first = true;
    for (const QJsonValue &value : document.array()) {
        const QUrl url(value.toString());
        if (!url.isValid() || url.isEmpty())
            continue;
        createTab(url, first);
        first = false;
    }
}

void MainWindow::connectTab(BrowserTab *tab)
{
    connect(tab, &BrowserTab::titleUpdated, this, [this, tab](const QString &title) {
        const int index = m_stack->indexOf(tab);
        if (index < 0)
            return;

        QString displayTitle = title.trimmed();
        if (displayTitle.isEmpty())
            displayTitle = tr("Новая вкладка");

        m_tabBar->setTabText(index, elidedText(displayTitle, kMaxTabTitleLength));
        m_tabBar->setTabToolTip(index, displayTitle);

        if (tab == currentTab())
            setWindowTitle(tr("%1 — Angy").arg(displayTitle));
    });

    connect(tab, &BrowserTab::iconUpdated, this, [this, tab](const QIcon &icon) {
        const int index = m_stack->indexOf(tab);
        if (index >= 0 && !icon.isNull())
            m_tabBar->setTabIcon(index, icon);
    });

    connect(tab, &BrowserTab::urlUpdated, this, [this, tab](const QUrl &url) {
        if (tab != currentTab())
            return;
        updateAddressBar(url);
        updateNavigationState();
    });

    connect(tab, &BrowserTab::loadProgressUpdated, this, [this, tab](int progress) {
        if (tab == currentTab())
            updateLoadProgress(progress);
    });

    connect(tab, &QWebEngineView::loadStarted, this, [this, tab] {
        if (tab != currentTab())
            return;
        m_progressBar->setValue(0);
        m_progressBar->setVisible(true);
        m_statusLabel->setText(tr("Загрузка…"));
        updateNavigationState();
    });

    connect(tab, &QWebEngineView::loadFinished, this, [this, tab](bool ok) {
        if (tab == currentTab()) {
            m_progressBar->setValue(100);
            m_progressBar->setVisible(false);
            m_statusLabel->setText(ok ? tr("Готово") : tr("Не удалось загрузить страницу"));
            updateTabInfo();
            updateNavigationState();
        }

        if (ok) {
            addHistoryEntry(tab->title(), tab->url());
            applyCosmeticFiltering(tab);
            if (tab == currentTab()) {
                if (FunMode::instance().nyaOnLoad()) {
                    m_statusLabel->setText(tr("ня~"));
                    m_statusLabel->setStyleSheet(
                        QStringLiteral("color: #ff69b4;"));
                    QTimer::singleShot(2200, this, [this] {
                        m_statusLabel->setStyleSheet(QString());
                    });
                }
            }
        } else if (tab == currentTab()) {
            if (FunMode::instance().shakeOnError())
                shakeWindow();
        }
    });

    connect(tab->page(), &QWebEnginePage::linkHovered, this, [this, tab](const QString &link) {
        if (tab != currentTab())
            return;
        m_statusLabel->setText(link.isEmpty() ? tr("Готово") : link);
    });

    connect(tab, &QWebEngineView::renderProcessTerminated, this,
            [this, tab](QWebEnginePage::RenderProcessTerminationStatus status, int exitCode) {
                if (tab != currentTab() || status == QWebEnginePage::NormalTerminationStatus)
                    return;
                m_statusLabel->setText(tr("Процесс страницы завершился (код %1)").arg(exitCode));
            });
}

BrowserTab *MainWindow::createTab(const QUrl &url, bool switchToTab)
{
    auto *tab = new BrowserTab(this, m_profile, m_stack);
    m_stack->addWidget(tab);
    const int index = m_tabBar->addTab(tr("Новая вкладка"));
    m_tabBar->setTabToolTip(index, tr("Новая вкладка"));
    m_tabBar->setTabIcon(index, style()->standardIcon(QStyle::SP_FileIcon));

    connectTab(tab);

    if (switchToTab)
        m_tabBar->setCurrentIndex(index);

    if (url.isValid() && !url.isEmpty())
        tab->load(url);

    if (switchToTab)
        tab->setFocus();

    return tab;
}

void MainWindow::newTab()
{
    createTab(QUrl(), true);
    m_addressBar->setFocus();
    m_addressBar->selectAll();
}

void MainWindow::closeCurrentTab()
{
    handleTabCloseRequested(m_tabBar->currentIndex());
}

void MainWindow::handleTabCloseRequested(int index)
{
    if (index < 0 || index >= m_tabBar->count())
        return;

    QWidget *view = m_stack->widget(index);
    m_stack->removeWidget(view);
    m_tabBar->removeTab(index);

    if (view)
        view->deleteLater();

    if (m_tabBar->count() == 0)
        close();
}

void MainWindow::handleTabMoved(int from, int to)
{
    if (from == to || from < 0 || to < 0
        || from >= m_stack->count() || to >= m_stack->count()) {
        return;
    }

    QWidget *view = m_stack->widget(from);
    if (!view)
        return;

    m_stack->removeWidget(view);
    m_stack->insertWidget(to, view);
    m_stack->setCurrentIndex(m_tabBar->currentIndex());
}

void MainWindow::handleCurrentChanged(int index)
{
    if (index >= 0 && index < m_stack->count())
        m_stack->setCurrentIndex(index);

    BrowserTab *tab = currentTab();
    if (!tab)
        return;

    m_addressBar->clearFocus();
    m_addressBar->setText(tab->url().toString());
    m_addressBar->setCursorPosition(0);

#ifndef ANGY_NO_EXTENSIONS
    if (m_installSiteExtensionAction) {
        m_installSiteExtensionAction->setVisible(
            !ExtensionInstaller::chromeWebStoreId(tab->url()).isEmpty());
    }
#endif

    const bool loading = tab->page()->isLoading();
    m_progressBar->setVisible(loading);
    m_progressBar->setValue(loading ? 0 : 100);

    updateTabInfo();
    updateNavigationState();
    tab->setFocus();
}

void MainWindow::navigateFromAddressBar()
{
    const QString text = m_addressBar->text().trimmed();
    if (text.isEmpty())
        return;

    const QString lower = text.toLower();
    if (lower == QStringLiteral("ня") || lower == QStringLiteral("nya")
        || lower == QStringLiteral("мяу") || lower == QStringLiteral("meow")) {
        sayNya();
        m_addressBar->selectAll();
        return;
    }

    BrowserTab *tab = currentTab();
    if (!tab)
        tab = createTab(QUrl(), true);

    const QUrl url = smartInputToUrl(text);
    if (!url.isValid() || url.isEmpty()) {
        statusBar()->showMessage(tr("Некорректный адрес"), 3000);
        return;
    }

    m_addressBar->clearFocus();
    m_addressBar->setText(url.toString());
    m_addressBar->setCursorPosition(0);

    tab->load(url);
    tab->setFocus();
}

void MainWindow::updateAddressBar(const QUrl &url)
{
#ifndef ANGY_NO_EXTENSIONS
    if (m_installSiteExtensionAction) {
        m_installSiteExtensionAction->setVisible(
            !ExtensionInstaller::chromeWebStoreId(url).isEmpty());
    }
#endif

    // Do not overwrite text while the user is editing the address bar.
    if (m_addressBar->hasFocus() && !m_addressBar->text().trimmed().isEmpty())
        return;

    m_addressBar->setText(url.toString());
    m_addressBar->setCursorPosition(0);
}

void MainWindow::updateTabInfo()
{
    BrowserTab *tab = currentTab();
    if (!tab) {
        setWindowTitle(tr("Angy"));
        return;
    }

    QString title = tab->title().trimmed();
    if (title.isEmpty()) {
        const QUrl url = tab->url();
        if (url.isEmpty() || url == QUrl(QStringLiteral("about:blank")))
            title = tr("Новая вкладка");
        else
            title = url.toString();
    }

    const int index = m_stack->indexOf(tab);
    if (index >= 0) {
        m_tabBar->setTabText(index, elidedText(title, kMaxTabTitleLength));
        m_tabBar->setTabToolTip(index, title);
    }

    setWindowTitle(tr("%1 — Angy").arg(title));
    updateAddressBar(tab->url());
    updateNavigationState();
}

void MainWindow::updateNavigationState()
{
    BrowserTab *tab = currentTab();
    const bool hasTab = tab != nullptr;

    if (m_backAction)
        m_backAction->setEnabled(hasTab && tab->history()->canGoBack());
    if (m_forwardAction)
        m_forwardAction->setEnabled(hasTab && tab->history()->canGoForward());
    if (m_homeAction)
        m_homeAction->setEnabled(hasTab);
    if (m_closeTabAction)
        m_closeTabAction->setEnabled(hasTab);

    if (m_reloadAction) {
        const bool loading = hasTab && tab->page()->isLoading();
        m_reloadAction->setText(loading ? tr("Остановить") : tr("Обновить"));
        m_reloadAction->setIcon(style()->standardIcon(loading ? QStyle::SP_BrowserStop
                                                              : QStyle::SP_BrowserReload));
        m_reloadAction->setToolTip(loading ? tr("Остановить загрузку (Ctrl+R)")
                                           : tr("Обновить страницу (Ctrl+R)"));
    }

    if (m_bookmarkAction) {
        const QUrl url = hasTab ? tab->url() : QUrl();
        const bool bookmarkable = hasTab && url.isValid() && !url.isEmpty()
                                  && url.scheme() != QLatin1String("about")
                                  && url.scheme() != QLatin1String("chrome");
        m_bookmarkAction->setEnabled(bookmarkable);
    }
}

void MainWindow::updateLoadProgress(int progress)
{
    if (!currentTab())
        return;

    m_progressBar->setValue(qBound(0, progress, 100));
    m_progressBar->setVisible(progress < 100);
}

void MainWindow::reloadOrStop()
{
    BrowserTab *tab = currentTab();
    if (!tab)
        return;

    if (tab->page()->isLoading())
        tab->stop();
    else
        tab->reload();
}

void MainWindow::goHome()
{
    BrowserTab *tab = currentTab();
    if (!tab)
        tab = createTab(QUrl(), true);

    tab->load(homePage());
    tab->setFocus();
}

void MainWindow::openDevTools()
{
    BrowserTab *tab = currentTab();
    if (!tab)
        return;

    auto *devTools = new QWebEngineView(this);
    devTools->setWindowFlag(Qt::Window, true);
    devTools->setAttribute(Qt::WA_DeleteOnClose);
    devTools->setAttribute(Qt::WA_QuitOnClose, false);
    devTools->setWindowTitle(tr("Инструменты разработчика — %1")
                                 .arg(tab->title().isEmpty() ? tr("Без названия") : tab->title()));
    devTools->resize(1100, 720);

    tab->page()->setDevToolsPage(devTools->page());
    devTools->show();
}

void MainWindow::addBookmark()
{
    BrowserTab *tab = currentTab();
    if (!tab)
        return;

    const QUrl url = tab->url();
    if (!url.isValid() || url.isEmpty()
        || url.scheme() == QLatin1String("about")
        || url.scheme() == QLatin1String("chrome")) {
        statusBar()->showMessage(tr("Эту страницу нельзя добавить в закладки"), 3000);
        return;
    }

    for (qsizetype i = 0; i < m_bookmarks.size(); ++i) {
        if (m_bookmarks.at(i).toObject().value(QStringLiteral("url")).toString() == url.toString()) {
            statusBar()->showMessage(tr("Страница уже есть в закладках"), 3000);
            return;
        }
    }

    QJsonObject entry;
    entry.insert(QStringLiteral("title"),
                 tab->title().trimmed().isEmpty() ? url.toString() : tab->title().trimmed());
    entry.insert(QStringLiteral("url"), url.toString());
    entry.insert(QStringLiteral("added"),
                 QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    m_bookmarks.append(entry);
    saveBookmarks();

    statusBar()->showMessage(tr("Закладка добавлена: %1")
                                 .arg(entry.value(QStringLiteral("title")).toString()),
                             3000);
}

void MainWindow::clearHistory()
{
    if (m_history.isEmpty())
        return;

    const auto answer = QMessageBox::question(this,
                                              tr("Очистить историю"),
                                              tr("Удалить всю историю посещений?"),
                                              QMessageBox::Yes | QMessageBox::No,
                                              QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    m_history = QJsonArray();
    saveHistory();
    statusBar()->showMessage(tr("История очищена"), 3000);
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        tr("О программе"),
        tr("<h3>Angy %1</h3>"
           "<p>Кроссплатформенный веб-браузер на C++17 и Qt %2.</p>"
           "<p>Вкладки в заголовке окна, умная адресная строка, закладки и "
           "история в JSON, менеджер загрузок, настоящие Chrome-расширения "
           "с popup-окнами, блокировка рекламы на списках uBlock Origin/"
           "EasyList, темы оформления и смешнявки.</p>"
           "<p>Сделано по приколу с DeepSeek V4.1 Flash.</p>")
            .arg(QCoreApplication::applicationVersion(),
                 QString::fromLatin1(qVersion())));
}

void MainWindow::showSettings()
{
    if (!m_settingsDialog) {
        m_settingsDialog = new SettingsDialog(this);
        m_settingsDialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_settingsDialog, &QObject::destroyed, this, [this] {
            m_settingsDialog = nullptr;
        });
#ifndef ANGY_NO_EXTENSIONS
        connect(m_settingsDialog, &SettingsDialog::openExtensionsRequested, this,
                &MainWindow::showExtensions);
#endif
        connect(m_settingsDialog, &SettingsDialog::clearCacheRequested, this, [this] {
            if (m_profile)
                m_profile->clearHttpCache();
            statusBar()->showMessage(tr("Кэш очищен"), 4000);
        });
        connect(m_settingsDialog, &SettingsDialog::clearCookiesRequested, this, [this] {
            if (m_profile)
                m_profile->cookieStore()->deleteAllCookies();
            statusBar()->showMessage(
                tr("Все куки удалены. Активные сессии завершены."), 6000);
        });
        connect(m_settingsDialog, &SettingsDialog::clearHistoryRequested, this,
                &MainWindow::clearHistory);
        connect(m_settingsDialog, &SettingsDialog::funNyaRequested, this,
                &MainWindow::sayNya);
    }

    m_settingsDialog->show();
    m_settingsDialog->raise();
    m_settingsDialog->activateWindow();
}

#ifndef ANGY_NO_EXTENSIONS
void MainWindow::showExtensions()
{
    if (!m_profile)
        return;

    QWebEngineExtensionManager *manager = m_profile->extensionManager();
    if (!manager) {
        QMessageBox::information(
            this, tr("Расширения"),
            tr("Менеджер расширений недоступен в этой сборке Qt WebEngine."));
        return;
    }

    if (!m_extensionsDialog) {
        m_extensionsDialog = new ExtensionsDialog(manager, m_extensionInstaller, this);
        m_extensionsDialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_extensionsDialog, &QObject::destroyed, this, [this] {
            m_extensionsDialog = nullptr;
        });
        connect(m_extensionsDialog, &ExtensionsDialog::extensionEnabledChanged,
                this, &MainWindow::handleExtensionEnabledChanged);
        connect(m_extensionsDialog, &ExtensionsDialog::extensionOptionsRequested,
                this, &MainWindow::openExtensionSettings);
    }

    m_extensionsDialog->show();
    m_extensionsDialog->raise();
    m_extensionsDialog->activateWindow();
}

void MainWindow::installExtensionFromUrl()
{
    if (!m_extensionInstaller) {
        QMessageBox::information(
            this, tr("Расширения"),
            tr("Менеджер расширений недоступен в этой сборке Qt WebEngine."));
        return;
    }

    showExtensions();
    if (!m_extensionsDialog)
        return;

    BrowserTab *tab = currentTab();
    m_extensionsDialog->promptInstallFromUrl(tab ? tab->url() : QUrl());
}

void MainWindow::installCurrentSiteExtension()
{
    BrowserTab *tab = currentTab();
    if (!tab || !m_extensionInstaller)
        return;

    const QString extensionId = ExtensionInstaller::chromeWebStoreId(tab->url());
    if (extensionId.isEmpty()) {
        statusBar()->showMessage(
            tr("Откройте страницу расширения в Chrome Web Store."), 5000);
        return;
    }

    showExtensions();
    m_extensionInstaller->installFromInput(tab->url().toString());
}
#endif // !ANGY_NO_EXTENSIONS

#ifndef ANGY_NO_EXTENSIONS
void MainWindow::connectExtensionManager()
{
    if (!m_profile)
        return;

    QWebEngineExtensionManager *manager = m_profile->extensionManager();
    if (!manager) {
        if (m_extensionsAction) {
            m_extensionsAction->setEnabled(false);
            m_extensionsAction->setToolTip(
                tr("Расширения недоступны в этой сборке Qt WebEngine"));
        }
        return;
    }

    connect(manager, &QWebEngineExtensionManager::loadFinished,
            this, &MainWindow::handleExtensionLoaded);
    connect(manager, &QWebEngineExtensionManager::installFinished,
            this, &MainWindow::handleExtensionInstalled);
    connect(manager, &QWebEngineExtensionManager::uninstallFinished,
            this, &MainWindow::handleExtensionUninstalled);

    if (!m_extensionInstaller) {
        m_extensionInstaller = new ExtensionInstaller(manager, this);
        connect(m_extensionInstaller, &ExtensionInstaller::statusChanged, this,
                [this](const QString &message) {
                    statusBar()->showMessage(message, 8000);
                });
        connect(m_extensionInstaller, &ExtensionInstaller::finished, this,
                [this](const QString &name, const QString &error) {
                    if (!error.isEmpty()) {
                        statusBar()->showMessage(error, 8000);
                    } else if (!name.isEmpty()) {
                        statusBar()->showMessage(
                            tr("Расширение установлено: %1").arg(name), 5000);
                    }
                });
    }

    loadExtensionState();
    applySavedExtensionState();
}

void MainWindow::handleExtensionLoaded(const QWebEngineExtensionInfo &info)
{
    if (!info.error().isEmpty()) {
        statusBar()->showMessage(
            tr("Не удалось загрузить расширение: %1").arg(info.error()), 5000);
        return;
    }

    // Rewrite the service worker entry point before the extension is enabled,
    // so the compatibility shim is in place when the worker starts.
    ExtensionCompat::prepareExtensionDirectory(ExtensionUtils::directory(info));

    // Installed extensions are auto-loaded asynchronously at startup in a
    // disabled state. Restore the user's saved enabled/disabled choice here,
    // because applySavedExtensionState() runs before they are available.
    // Extensions discovered in ./extensions have no saved state yet and are
    // enabled by default so their toolbar popup is available immediately.
    bool enabled = true;
    const auto it = m_extensionStates.constFind(info.id());
    if (it != m_extensionStates.constEnd())
        enabled = it.value();
    else
        m_extensionStates.insert(info.id(), true);

    if (info.isEnabled() != enabled) {
        if (QWebEngineExtensionManager *manager =
                m_profile ? m_profile->extensionManager() : nullptr) {
            manager->setExtensionEnabled(info, enabled);
        }
    }

    rebuildExtensionButtons();
    statusBar()->showMessage(tr("Расширение загружено: %1").arg(info.name()), 3000);
}

void MainWindow::handleExtensionInstalled(const QWebEngineExtensionInfo &info)
{
    if (!info.error().isEmpty()) {
        statusBar()->showMessage(
            tr("Не удалось установить расширение: %1").arg(info.error()), 5000);
        return;
    }

    // Installed extensions are loaded disabled by Qt WebEngine. Enable newly
    // installed extensions right away and remember the user's choice.
    QWebEngineExtensionManager *manager = m_profile ? m_profile->extensionManager() : nullptr;
    ExtensionCompat::prepareExtensionDirectory(ExtensionUtils::directory(info));
    if (manager && !info.isEnabled()) {
        manager->setExtensionEnabled(info, true);
        handleExtensionEnabledChanged(info.id(), true);
    }

    // Keep the advertised uBlock Origin Lite one click away after the
    // automatic first-run installation.
    const QString name = ExtensionUtils::displayName(info);
    if (name.contains(QStringLiteral("uBlock"), Qt::CaseInsensitive)
        && !Settings::instance().isExtensionPinned(info.id())) {
        Settings::instance().setExtensionPinned(info.id(), true);
        Settings::instance().sync();
    }

    rebuildExtensionButtons();
    statusBar()->showMessage(tr("Расширение установлено: %1").arg(info.name()), 3000);
}

void MainWindow::handleExtensionUninstalled(const QWebEngineExtensionInfo &info)
{
    if (!info.error().isEmpty()) {
        statusBar()->showMessage(
            tr("Не удалось удалить расширение: %1").arg(info.error()), 5000);
        return;
    }

    m_extensionStates.remove(info.id());
    Settings::instance().setExtensionPinned(info.id(), false);
    saveExtensionState();
    rebuildExtensionButtons();
    statusBar()->showMessage(tr("Расширение удалено: %1").arg(info.name()), 3000);
}

void MainWindow::handleExtensionEnabledChanged(const QString &id, bool enabled)
{
    if (id.isEmpty())
        return;

    m_extensionStates.insert(id, enabled);
    saveExtensionState();
    rebuildExtensionButtons();

    statusBar()->showMessage(
        enabled ? tr("Расширение включено") : tr("Расширение выключено"), 3000);
}
#endif // !ANGY_NO_EXTENSIONS

void MainWindow::loadExtensionState()
{
    m_extensionStates.clear();

    QFile file(dataFilePath(QStringLiteral("extensions.json")));
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return;

    const QJsonObject root = document.object();
    for (auto it = root.constBegin(); it != root.constEnd(); ++it)
        m_extensionStates.insert(it.key(), it.value().toBool());
}

void MainWindow::saveExtensionState() const
{
    QJsonObject root;
    for (auto it = m_extensionStates.constBegin(); it != m_extensionStates.constEnd(); ++it)
        root.insert(it.key(), it.value());

    QSaveFile file(dataFilePath(QStringLiteral("extensions.json")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.commit();
}

#ifndef ANGY_NO_EXTENSIONS
void MainWindow::applySavedExtensionState()
{
    if (!m_profile)
        return;

    QWebEngineExtensionManager *manager = m_profile->extensionManager();
    if (!manager)
        return;

    const QList<QWebEngineExtensionInfo> extensions = manager->extensions();
    for (const QWebEngineExtensionInfo &info : extensions) {
        const auto it = m_extensionStates.constFind(info.id());
        if (it == m_extensionStates.constEnd())
            continue;
        if (info.isEnabled() != it.value())
            manager->setExtensionEnabled(info, it.value());
    }
}
#endif // !ANGY_NO_EXTENSIONS

void MainWindow::rebuildBookmarksMenu()
{
    if (!m_bookmarksMenu)
        return;

    m_bookmarksMenu->clear();
    m_bookmarksMenu->addAction(m_bookmarkAction);
    m_bookmarksMenu->addSeparator();

    if (m_bookmarks.isEmpty()) {
        QAction *emptyAction = m_bookmarksMenu->addAction(tr("Закладок пока нет"));
        emptyAction->setEnabled(false);
        return;
    }

    for (qsizetype i = m_bookmarks.size() - 1; i >= 0; --i) {
        const QJsonObject entry = m_bookmarks.at(i).toObject();
        const QString urlString = entry.value(QStringLiteral("url")).toString();
        QString title = entry.value(QStringLiteral("title")).toString().trimmed();
        if (title.isEmpty())
            title = urlString;

        QAction *action = m_bookmarksMenu->addAction(elidedText(title, 60));
        action->setToolTip(urlString);
        connect(action, &QAction::triggered, this, [this, urlString] {
            openUrl(QUrl(urlString));
        });
    }
}

void MainWindow::rebuildHistoryMenu()
{
    if (!m_historyMenu)
        return;

    m_historyMenu->clear();

    if (m_history.isEmpty()) {
        QAction *emptyAction = m_historyMenu->addAction(tr("История пуста"));
        emptyAction->setEnabled(false);
    } else {
        int shown = 0;
        for (qsizetype i = m_history.size() - 1; i >= 0 && shown < kMaxHistoryMenuEntries;
             --i, ++shown) {
            const QJsonObject entry = m_history.at(i).toObject();
            const QString urlString = entry.value(QStringLiteral("url")).toString();
            QString title = entry.value(QStringLiteral("title")).toString().trimmed();
            if (title.isEmpty())
                title = urlString;

            QAction *action = m_historyMenu->addAction(elidedText(title, 70));
            action->setToolTip(urlString);
            connect(action, &QAction::triggered, this, [this, urlString] {
                openUrl(QUrl(urlString));
            });
        }
    }

    m_historyMenu->addSeparator();
    m_historyMenu->addAction(m_clearHistoryAction);
}

void MainWindow::openUrl(const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return;

    BrowserTab *tab = currentTab();
    if (!tab)
        tab = createTab(QUrl(), true);

    tab->load(url);
    tab->setFocus();
}

void MainWindow::openExternalUrl(const QString &input)
{
    const QUrl url = smartInputToUrl(input);
    if (!url.isEmpty())
        openUrl(url);
}

QUrl MainWindow::smartInputToUrl(const QString &text) const
{
    const QString input = text.trimmed();
    if (input.isEmpty())
        return QUrl();

    const QString lower = input.toLower();

    const bool hasExplicitScheme = input.contains(QStringLiteral("://"))
                                   || lower.startsWith(QStringLiteral("about:"))
                                   || lower.startsWith(QStringLiteral("file:"))
                                   || lower.startsWith(QStringLiteral("mailto:"))
                                   || lower.startsWith(QStringLiteral("data:"))
                                   || lower.startsWith(QStringLiteral("view-source:"))
                                   || lower.startsWith(QStringLiteral("chrome:"));

    if (hasExplicitScheme) {
        const QUrl url = QUrl::fromUserInput(input);
        if (url.isValid())
            return url;
    }

    static const QRegularExpression hostPattern(
        QStringLiteral(R"(^(?:[A-Za-z0-9-]+\.)+[A-Za-z]{2,63}(?::\d{1,5})?(?:[/?#].*)?$)"));
    static const QRegularExpression ipv4Pattern(
        QStringLiteral(R"(^\d{1,3}(?:\.\d{1,3}){3}(?::\d{1,5})?(?:[/?#].*)?$)"));
    static const QRegularExpression localhostPattern(
        QStringLiteral(R"(^localhost(?::\d{1,5})?(?:[/?#].*)?$)"),
        QRegularExpression::CaseInsensitiveOption);

    if (hostPattern.match(input).hasMatch()
        || ipv4Pattern.match(input).hasMatch()
        || localhostPattern.match(input).hasMatch()) {
        const QUrl url(QStringLiteral("https://") + input);
        if (url.isValid())
            return url;
    }

    if (QFileInfo::exists(input)) {
        const QUrl url = QUrl::fromLocalFile(QFileInfo(input).absoluteFilePath());
        if (url.isValid())
            return url;
    }

    if (input.startsWith(QLatin1Char('/'))
        || input.startsWith(QStringLiteral("./"))
        || input.startsWith(QStringLiteral("../"))) {
        const QUrl url = QUrl::fromLocalFile(QFileInfo(input).absoluteFilePath());
        if (url.isValid())
            return url;
    }

    return QUrl(Settings::instance().searchUrl(input));
}

QString MainWindow::dataFilePath(const QString &fileName) const
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (directory.isEmpty())
        directory = QDir::homePath() + QStringLiteral("/.mybrowser");

    QDir dir(directory);
    if (!dir.exists())
        dir.mkpath(QStringLiteral("."));

    return dir.filePath(fileName);
}

QUrl MainWindow::homePage() const
{
    const QUrl url(Settings::instance().homePage());
    if (url.isValid() && !url.isEmpty())
        return url;
    return QUrl(QStringLiteral("https://duckduckgo.com/"));
}

BrowserTab *MainWindow::currentTab() const
{
    return qobject_cast<BrowserTab *>(m_stack->currentWidget());
}

void MainWindow::loadPersistentData()
{
    const auto loadArray = [this](const QString &fileName, QJsonArray &target) {
        QFile file(dataFilePath(fileName));
        if (!file.open(QIODevice::ReadOnly))
            return;

        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if (parseError.error == QJsonParseError::NoError && document.isArray())
            target = document.array();
    };

    loadArray(QStringLiteral("bookmarks.json"), m_bookmarks);
    loadArray(QStringLiteral("history.json"), m_history);
}

void MainWindow::saveBookmarks() const
{
    QSaveFile file(dataFilePath(QStringLiteral("bookmarks.json")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    file.write(QJsonDocument(m_bookmarks).toJson(QJsonDocument::Indented));
    file.commit();
}

void MainWindow::saveHistory() const
{
    QSaveFile file(dataFilePath(QStringLiteral("history.json")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    file.write(QJsonDocument(m_history).toJson(QJsonDocument::Indented));
    file.commit();
}

void MainWindow::addHistoryEntry(const QString &title, const QUrl &url)
{
    if (!url.isValid() || url.isEmpty())
        return;

    const QString scheme = url.scheme();
    if (scheme == QLatin1String("about")
        || scheme == QLatin1String("chrome")
        || scheme == QLatin1String("view-source")) {
        return;
    }

    QJsonObject entry;
    entry.insert(QStringLiteral("title"),
                 title.trimmed().isEmpty() ? url.toString() : title.trimmed());
    entry.insert(QStringLiteral("url"), url.toString());
    entry.insert(QStringLiteral("visitedAt"),
                 QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    if (!m_history.isEmpty()
        && m_history.last().toObject().value(QStringLiteral("url")).toString() == url.toString()) {
        m_history.replace(m_history.size() - 1, entry);
        saveHistory();
        return;
    }

    m_history.append(entry);
    while (m_history.size() > kMaxHistoryEntries)
        m_history.removeFirst();

    saveHistory();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // A Qt::Popup is a separate top-level window; hide it explicitly so it
    // cannot keep the application alive after the main window is gone.
#ifndef ANGY_NO_EXTENSIONS
    if (m_extensionPopup)
        m_extensionPopup->hide();
#endif
    saveBookmarks();
    saveHistory();
    saveExtensionState();
    saveSession();
    QMainWindow::closeEvent(event);
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);

    if (event->type() == QEvent::WindowStateChange && m_titleBar)
        m_titleBar->updateMaximizeButton();
}

Qt::Edges MainWindow::resizeEdgesAt(const QPoint &position) const
{
    if (isMaximized() || isFullScreen())
        return {};

    constexpr int kBorder = 4;
    Qt::Edges edges;

    if (position.x() < kBorder)
        edges |= Qt::LeftEdge;
    if (position.y() < kBorder)
        edges |= Qt::TopEdge;
    if (position.y() >= height() - kBorder)
        edges |= Qt::BottomEdge;

    // The right edge is deliberately left to the size grip and the web
    // page scrollbar; intercepting it would break scrollbar dragging.
    if (position.x() >= width() - kBorder
        && position.y() >= height() - kBorder) {
        edges |= Qt::RightEdge;
    }

    return edges;
}

void MainWindow::updateFunStyles()
{
    if (!m_addressBar)
        return;

    if (FunMode::instance().pinkAddressBar()) {
        m_addressBar->setStyleSheet(QStringLiteral(
            "QLineEdit#addressBar { border: 1px solid #ff69b4;"
            " color: #ff8fc7; }"));
    } else {
        m_addressBar->setStyleSheet(QString());
    }
}

void MainWindow::shakeWindow()
{
    if (m_shaking || isMaximized() || isFullScreen())
        return;
    m_shaking = true;

    const QPoint origin = pos();
    auto *animation = new QPropertyAnimation(this, "pos", this);
    animation->setDuration(360);
    animation->setKeyValueAt(0.0, origin);
    animation->setKeyValueAt(0.15, origin + QPoint(9, 0));
    animation->setKeyValueAt(0.3, origin + QPoint(-8, 0));
    animation->setKeyValueAt(0.45, origin + QPoint(7, 0));
    animation->setKeyValueAt(0.6, origin + QPoint(-6, 0));
    animation->setKeyValueAt(0.75, origin + QPoint(4, 0));
    animation->setKeyValueAt(1.0, origin);
    connect(animation, &QPropertyAnimation::finished, this, [this, origin] {
        m_shaking = false;
        move(origin);
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::sayNya()
{
    auto *label = new QLabel(QStringLiteral("ня~"), this);
    label->setStyleSheet(QStringLiteral(
        "color: #ff69b4; font-size: 30px; font-weight: 700;"
        " background: transparent;"));
    label->adjustSize();
    const QPoint start =
        rect().center() - QPoint(label->width() / 2, label->height() / 2);
    label->move(start);
    label->show();
    label->raise();

    auto *effect = new QGraphicsOpacityEffect(label);
    label->setGraphicsEffect(effect);

    auto *rise = new QPropertyAnimation(label, "pos", label);
    rise->setDuration(1500);
    rise->setStartValue(start);
    rise->setEndValue(start - QPoint(0, 80));
    rise->setEasingCurve(QEasingCurve::OutCubic);

    auto *fade = new QPropertyAnimation(effect, "opacity", label);
    fade->setDuration(1500);
    fade->setStartValue(1.0);
    fade->setKeyValueAt(0.55, 0.95);
    fade->setEndValue(0.0);

    connect(rise, &QPropertyAnimation::finished, label, &QLabel::deleteLater);
    rise->start(QAbstractAnimation::DeleteWhenStopped);
    fade->start(QAbstractAnimation::DeleteWhenStopped);

    statusBar()->showMessage(QStringLiteral("ня~"), 1500);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        auto *widget = qobject_cast<QWidget *>(watched);
        if (widget && widget->window() == this) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton) {
                const Qt::Edges edges =
                    resizeEdgesAt(mapFromGlobal(mouse->globalPosition().toPoint()));
                if (edges != Qt::Edges()) {
                    if (QWindow *handle = windowHandle())
                        handle->startSystemResize(edges);
                    return true;
                }
            }
        }
    }

    if (event->type() == QEvent::MouseMove
        && FunMode::instance().windowRunsAway() && isActiveWindow()
        && !isMaximized() && !isFullScreen() && !m_shaking
        && QApplication::activePopupWidget() == nullptr) {
        const QPoint global = QCursor::pos();
        const QRect frame = frameGeometry();
        // Only the title strip reacts, so the menu and address bar stay
        // reachable while the joke is on.
        if (frame.contains(global) && global.y() <= frame.top() + 34) {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (now - m_lastRunAwayMs > 240) {
                m_lastRunAwayMs = now;
                const QPoint center = frame.center();
                QPoint next = pos();
                next.setX(next.x() + (global.x() < center.x() ? 30 : -30));
                next.setY(next.y() + (global.y() < center.y() ? 24 : -24));
                if (QScreen *currentScreen = screen()) {
                    const QRect available =
                        currentScreen->availableGeometry();
                    next.setX(qBound(available.left(), next.x(),
                                     available.right() - width()));
                    next.setY(qBound(available.top(), next.y(),
                                     available.bottom() - height()));
                }
                move(next);
            }
        }
    }

    return QMainWindow::eventFilter(watched, event);
}
