#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QHash>
#include <QJsonArray>
#include <QMainWindow>
#include <QUrl>

class QAction;
class QCloseEvent;
class QElapsedTimer;
class QEvent;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QProgressBar;
class QStackedWidget;
class QTabBar;
class QTimer;
class QToolBar;
class QToolButton;

class AdBlocker;
class BrowserTab;
class DownloadManager;
#ifndef ANGY_NO_EXTENSIONS
class ExtensionInstaller;
class ExtensionPopup;
class ExtensionsDialog;
class QWebEngineExtensionInfo;
#endif
class SettingsDialog;
class TitleBar;
class QWebEnginePage;
class QWebEngineProfile;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Creates a browser tab. Returns the new tab so QWebEngineView::createWindow()
    // can hand the underlying view back to Chromium.
    BrowserTab *createTab(const QUrl &url = QUrl(), bool switchToTab = true);
    void openExternalUrl(const QString &input);

protected:
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void newTab();
    void closeCurrentTab();
    void handleTabCloseRequested(int index);
    void handleTabMoved(int from, int to);
    void handleCurrentChanged(int index);
    void navigateFromAddressBar();
    void updateAddressBar(const QUrl &url);
    void updateTabInfo();
    void updateNavigationState();
    void updateLoadProgress(int progress);
    void reloadOrStop();
    void goHome();
    void openDevTools();
    void addBookmark();
    void clearHistory();
    void showAbout();
    void showSettings();
#ifndef ANGY_NO_EXTENSIONS
    void showExtensions();
    void installExtensionFromUrl();
    void installCurrentSiteExtension();
    void handleExtensionLoaded(const QWebEngineExtensionInfo &info);
    void handleExtensionInstalled(const QWebEngineExtensionInfo &info);
    void handleExtensionUninstalled(const QWebEngineExtensionInfo &info);
    void handleExtensionEnabledChanged(const QString &id, bool enabled);
#endif
    void sayNya();

private:
    void setupUi();
    void setupActions();
    void setupMenus();
    void applyTheme();
    void applySettings();
    void applyCosmeticFiltering(BrowserTab *tab);
    void updateFunStyles();
    void shakeWindow();
#ifndef ANGY_NO_EXTENSIONS
    void rebuildExtensionButtons();
    void loadLocalExtensions();
    void openExtensionPopup(const QWebEngineExtensionInfo &info, QWidget *anchor);
    void openExtensionSettings(const QString &id);
#endif
    Qt::Edges resizeEdgesAt(const QPoint &position) const;
    void maybeInstallUblockLite();
    void saveSession() const;
    void restoreSession();
    void connectTab(BrowserTab *tab);
    void loadPersistentData();
    void saveBookmarks() const;
    void saveHistory() const;
    void addHistoryEntry(const QString &title, const QUrl &url);
    void loadExtensionState();
    void saveExtensionState() const;
#ifndef ANGY_NO_EXTENSIONS
    void applySavedExtensionState();
    void connectExtensionManager();
#endif
    void rebuildBookmarksMenu();
    void rebuildHistoryMenu();
    void openUrl(const QUrl &url);
    QUrl smartInputToUrl(const QString &text) const;
    QString dataFilePath(const QString &fileName) const;
    QUrl homePage() const;
    BrowserTab *currentTab() const;

    QStackedWidget *m_stack = nullptr;
    QTabBar *m_tabBar = nullptr;
    TitleBar *m_titleBar = nullptr;
    QLineEdit *m_addressBar = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QToolBar *m_titleBarToolBar = nullptr;
    QToolBar *m_navigationToolBar = nullptr;
#ifndef ANGY_NO_EXTENSIONS
    QWidget *m_extensionButtons = nullptr;
    QHBoxLayout *m_extensionButtonsLayout = nullptr;
#endif
    QToolButton *m_newTabButton = nullptr;
    QToolButton *m_menuButton = nullptr;

    QAction *m_backAction = nullptr;
    QAction *m_forwardAction = nullptr;
    QAction *m_reloadAction = nullptr;
    QAction *m_homeAction = nullptr;
    QAction *m_newTabAction = nullptr;
    QAction *m_closeTabAction = nullptr;
    QAction *m_bookmarkAction = nullptr;
    QAction *m_settingsAction = nullptr;
#ifndef ANGY_NO_EXTENSIONS
    QAction *m_extensionsAction = nullptr;
    QAction *m_installExtensionAction = nullptr;
    QAction *m_installSiteExtensionAction = nullptr;
#endif
    QAction *m_devToolsAction = nullptr;
    QAction *m_clearHistoryAction = nullptr;

    QMenu *m_bookmarksMenu = nullptr;
    QMenu *m_historyMenu = nullptr;

    DownloadManager *m_downloadManager = nullptr;
    AdBlocker *m_adBlocker = nullptr;
#ifndef ANGY_NO_EXTENSIONS
    ExtensionPopup *m_extensionPopup = nullptr;
#endif
    qint64 m_lastRunAwayMs = 0;
    bool m_shaking = false;
    QWebEngineProfile *m_profile = nullptr;
#ifndef ANGY_NO_EXTENSIONS
    ExtensionInstaller *m_extensionInstaller = nullptr;
    ExtensionsDialog *m_extensionsDialog = nullptr;
#endif
    SettingsDialog *m_settingsDialog = nullptr;

    QJsonArray m_bookmarks;
    QJsonArray m_history;
    QHash<QString, bool> m_extensionStates;
};

#endif // MAINWINDOW_H
