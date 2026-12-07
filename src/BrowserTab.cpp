#include "BrowserTab.h"

#include "MainWindow.h"

#include <QWebEngineSettings>

BrowserTab::BrowserTab(MainWindow *window, QWebEngineProfile *profile, QWidget *parent)
    : QWebEngineView(profile, parent)
    , m_window(window)
{
    setObjectName(QStringLiteral("browserTab"));
    setContextMenuPolicy(Qt::DefaultContextMenu);

    QWebEngineSettings *webSettings = settings();
    webSettings->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::JavascriptCanOpenWindows, true);
    webSettings->setAttribute(QWebEngineSettings::LocalStorageEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::PluginsEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::FullScreenSupportEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::ScrollAnimatorEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::FocusOnNavigationEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::WebGLEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::Accelerated2dCanvasEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::ScreenCaptureEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::PlaybackRequiresUserGesture, false);
    webSettings->setAttribute(QWebEngineSettings::DnsPrefetchEnabled, true);
    webSettings->setAttribute(QWebEngineSettings::PdfViewerEnabled, true);

    connect(this, &QWebEngineView::titleChanged, this, &BrowserTab::titleUpdated);
    connect(this, &QWebEngineView::iconChanged, this, &BrowserTab::iconUpdated);
    connect(this, &QWebEngineView::urlChanged, this, &BrowserTab::urlUpdated);
    connect(this, &QWebEngineView::loadProgress, this, &BrowserTab::loadProgressUpdated);
}

QWebEngineView *BrowserTab::createWindow(QWebEnginePage::WebWindowType type)
{
    if (!m_window)
        return nullptr;

    // Background tabs (Ctrl+click / middle click) must not steal focus.
    const bool switchToTab = (type != QWebEnginePage::WebBrowserBackgroundTab);
    return m_window->createTab(QUrl(), switchToTab);
}
