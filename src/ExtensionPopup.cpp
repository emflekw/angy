#include "ExtensionPopup.h"

#include "ExtensionUtils.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeySequence>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QShortcut>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>
#include <QWebEngineExtensionInfo>
#include <QWebEngineNavigationRequest>
#include <QWebEngineNewWindowRequest>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineScript>
#include <QWebEngineScriptCollection>
#include <QWebEngineView>

namespace {

QString toJsString(const QString &value)
{
    const QByteArray json =
        QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
    return QString::fromUtf8(json.mid(1, json.size() - 2));
}

// Qt WebEngine does not implement chrome.tabs / chrome.windows. Extension
// popups use them to read the page they were opened for, so expose the real
// current tab. This is a compatibility bridge for missing extension APIs, not
// a replacement for the extension's own interface.
QString popupCompatScript(const QUrl &pageUrl, const QString &pageTitle,
                          const QString &optionsUrl)
{
    return QStringLiteral(
               "(function(){'use strict';try{"
               "if(!window.chrome){return;}"
               "var tab={id:1,index:0,windowId:1,active:true,highlighted:true,"
               "selected:true,pinned:false,incognito:false,audible:false,"
               "mutedInfo:{muted:false},url:%1,title:%2,status:'complete'};"
               "var win={id:1,focused:true,state:'normal',type:'normal',"
               "incognito:false,alwaysOnTop:false};"
               "function define(obj,name,value){"
               "try{Object.defineProperty(obj,name,{value:value,"
               "configurable:true,writable:true});}"
               "catch(e){try{obj[name]=value;}catch(e2){}}}"
               "function answer(value,cb){"
               "if(typeof cb==='function'){setTimeout(function(){cb(value);},0);"
               "return;}return Promise.resolve(value);}"
               "var tabs=window.chrome.tabs;"
               "if(!tabs){try{tabs={};window.chrome.tabs=tabs;}catch(e){return;}}"
               "define(tabs,'query',function(info,cb){return answer([tab],cb);});"
               "define(tabs,'get',function(id,cb){return answer(tab,cb);});"
               "define(tabs,'getCurrent',function(cb){return answer(tab,cb);});"
               "define(tabs,'create',function(props,cb){"
               "var url=props&&props.url;if(url){window.open(url,'_blank');}"
               "return answer(tab,cb);});"
               "var windows=window.chrome.windows;"
               "if(!windows){try{windows={};window.chrome.windows=windows;}"
               "catch(e){windows=null;}}"
               "if(windows){"
               "define(windows,'getCurrent',function(info,cb){"
               "return answer(win,cb);});"
               "define(windows,'getLastFocused',function(info,cb){"
               "return answer(win,cb);});}"
               "if(window.chrome.runtime){"
               "define(window.chrome.runtime,'openOptionsPage',function(cb){"
               "var url=%3;if(url){window.open(url,'_blank');}"
               "return answer(undefined,cb);});}"
               "}catch(e){}})();")
        .arg(toJsString(pageUrl.toString()), toJsString(pageTitle),
             toJsString(optionsUrl));
}

class PopupPage : public QWebEnginePage
{
public:
    PopupPage(QWebEngineProfile *profile, QObject *parent,
              std::function<QWebEnginePage *()> newTabPageFactory)
        : QWebEnginePage(profile, parent)
        , m_newTabPageFactory(std::move(newTabPageFactory))
    {
    }

protected:
    QWebEnginePage *createWindow(WebWindowType) override
    {
        return m_newTabPageFactory ? m_newTabPageFactory() : nullptr;
    }

private:
    std::function<QWebEnginePage *()> m_newTabPageFactory;
};

} // namespace

ExtensionPopup::ExtensionPopup(QWebEngineProfile *profile, QWidget *parent)
    : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint)
    , m_profile(profile)
{
    setObjectName(QStringLiteral("extensionPopup"));
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);

    m_view = new QWebEngineView(this);
    m_view->setObjectName(QStringLiteral("extensionPopupView"));
    m_view->setContextMenuPolicy(Qt::NoContextMenu);
    layout->addWidget(m_view);

    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escape->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escape, &QShortcut::activated, this, &QWidget::hide);
}

void ExtensionPopup::setNewTabPageFactory(
    std::function<QWebEnginePage *()> factory)
{
    m_newTabPageFactory = std::move(factory);
}

bool ExtensionPopup::openFor(const QWebEngineExtensionInfo &info,
                             QWidget *anchor, const QUrl &currentPageUrl,
                             const QString &currentTitle)
{
    const QUrl popupUrl = info.actionPopupUrl();
    if (!popupUrl.isValid() || popupUrl.isEmpty() || !m_profile)
        return false;

    m_popupUrl = popupUrl;
    m_anchor = anchor;
    m_resizePending = false;

    resetPage();

    m_page = new PopupPage(m_profile, m_view, m_newTabPageFactory);
    m_page->setBackgroundColor(palette().base().color());
    m_view->setPage(m_page);

    QWebEngineScript tabsShim;
    tabsShim.setName(QStringLiteral("AngyExtensionPopupCompat"));
    tabsShim.setInjectionPoint(QWebEngineScript::DocumentCreation);
    tabsShim.setWorldId(QWebEngineScript::MainWorld);
    tabsShim.setRunsOnSubFrames(false);
    tabsShim.setSourceCode(popupCompatScript(currentPageUrl, currentTitle,
                                             ExtensionUtils::settingsUrl(info)));
    m_page->scripts().insert(tabsShim);

    connect(m_page, &QWebEnginePage::windowCloseRequested, this,
            &QWidget::hide);
    connect(m_page, &QWebEnginePage::contentsSizeChanged, this,
            [this](const QSizeF &size) {
                if (size.width() > 0 && size.height() > 0)
                    measureContents();
            });
    connect(m_page, &QWebEnginePage::loadFinished, this, [this](bool ok) {
        if (!ok) {
            hide();
            return;
        }
        measureContents();
        QTimer::singleShot(280, this, [this] { measureContents(); });
    });
    connect(m_page, &QWebEnginePage::navigationRequested, this,
            [this](QWebEngineNavigationRequest &request) {
                if (!request.isMainFrame()) {
                    request.accept();
                    return;
                }

                const QUrl target = request.url();
                const QString scheme = target.scheme().toLower();
                if (target.adjusted(QUrl::RemoveFragment)
                    == m_popupUrl.adjusted(QUrl::RemoveFragment)) {
                    request.accept();
                    return;
                }
                if (scheme == QLatin1String("chrome-extension")
                    || scheme == QLatin1String("http")
                    || scheme == QLatin1String("https")
                    || scheme == QLatin1String("file")
                    || scheme == QLatin1String("ftp")) {
                    request.reject();
                    hide();
                    emit openUrlRequested(target);
                    return;
                }
                request.accept();
            });
    connect(m_page, &QWebEnginePage::newWindowRequested, this,
            [this](QWebEngineNewWindowRequest &request) {
                const QUrl target = request.requestedUrl();
                hide();
                if (target.isValid() && !target.isEmpty())
                    emit openUrlRequested(target);
            });

    resize(360, 240);
    positionNextToAnchor();
    show();
    raise();
    activateWindow();
    m_view->setFocus(Qt::PopupFocusReason);
    m_page->setUrl(popupUrl);
    return true;
}

void ExtensionPopup::resetPage()
{
    if (m_page) {
        m_page->triggerAction(QWebEnginePage::Stop);
        m_page->deleteLater();
        m_page = nullptr;
    }
}

void ExtensionPopup::positionNextToAnchor()
{
    if (!m_anchor)
        return;

    const QPoint bottomRight = m_anchor->mapToGlobal(
        QPoint(m_anchor->width(), m_anchor->height() + 6));
    int x = bottomRight.x() - width();
    int y = bottomRight.y();

    QScreen *anchorScreen = m_anchor->screen();
    if (!anchorScreen)
        anchorScreen = screen();
    const QRect available = anchorScreen
        ? anchorScreen->availableGeometry()
        : QRect(0, 0, 1920, 1080);

    x = qBound(available.left() + 6, x,
               available.right() - width() - 6);
    if (y + height() > available.bottom() - 6) {
        const int above =
            m_anchor->mapToGlobal(QPoint(0, -6)).y() - height();
        if (above >= available.top() + 6)
            y = above;
        else
            y = qMax(available.top() + 6,
                     available.bottom() - height() - 6);
    }
    move(x, y);
}

void ExtensionPopup::measureContents()
{
    if (!m_page || !isVisible() || m_resizePending)
        return;
    m_resizePending = true;

    m_page->runJavaScript(
        QStringLiteral(
            "(function(){var d=document.documentElement;"
            "var b=document.body;"
            "var w=Math.max(d?d.scrollWidth:0,b?b.scrollWidth:0,"
            "d?d.clientWidth:0);"
            "var h=Math.max(d?d.scrollHeight:0,b?b.scrollHeight:0,"
            "d?d.clientHeight:0);"
            "return [w,h];})()"),
        [this](const QVariant &value) {
            m_resizePending = false;
            const QVariantList size = value.toList();
            if (size.size() != 2)
                return;

            const int contentWidth = size.at(0).toInt();
            const int contentHeight = size.at(1).toInt();
            if (contentWidth <= 0 || contentHeight <= 0)
                return;

            const int width = qBound(220, contentWidth + 2, 900);
            const int height = qBound(90, contentHeight + 2, 720);
            if (this->width() == width && this->height() == height)
                return;

            resize(width, height);
            positionNextToAnchor();
        });
}

void ExtensionPopup::hideEvent(QHideEvent *event)
{
    if (m_page)
        m_page->triggerAction(QWebEnginePage::Stop);
    QFrame::hideEvent(event);
}

void ExtensionPopup::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath path;
    path.addRoundedRect(frame, 9.0, 9.0);

    painter.fillPath(path, palette().color(QPalette::Window));

    QPen pen(palette().color(QPalette::Mid));
    pen.setWidthF(1.0);
    painter.setPen(pen);
    painter.drawPath(path);
}
