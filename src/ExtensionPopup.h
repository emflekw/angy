#ifndef EXTENSIONPOPUP_H
#define EXTENSIONPOPUP_H

#include <QFrame>
#include <QPointer>
#include <QUrl>

#include <functional>

class QWebEngineExtensionInfo;
class QWebEnginePage;
class QWebEngineProfile;
class QWebEngineView;

// A toolbar popup that hosts an extension's real action popup
// (QWebEngineExtensionInfo::actionPopupUrl()) in a QWebEngineView bound to the
// browser profile. The popup sizes itself to the extension's HTML and closes
// when clicking outside, exactly like a browser action bubble.
class ExtensionPopup : public QFrame
{
    Q_OBJECT

public:
    explicit ExtensionPopup(QWebEngineProfile *profile,
                            QWidget *parent = nullptr);

    // Factory used by createWindow() inside the popup. It must return the
    // page of a real browser tab, so links and the options gear in popup.html
    // open in a normal tab instead of inside the bubble.
    void setNewTabPageFactory(std::function<QWebEnginePage *()> factory);

    // Returns false when the extension has no action popup.
    bool openFor(const QWebEngineExtensionInfo &info, QWidget *anchor,
                 const QUrl &currentPageUrl, const QString &currentTitle);

signals:
    void openUrlRequested(const QUrl &url);

protected:
    void paintEvent(QPaintEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void positionNextToAnchor();
    void measureContents();
    void resetPage();

    QWebEngineProfile *m_profile = nullptr;
    QWebEngineView *m_view = nullptr;
    QWebEnginePage *m_page = nullptr;
    QPointer<QWidget> m_anchor;
    QUrl m_popupUrl;
    std::function<QWebEnginePage *()> m_newTabPageFactory;
    bool m_resizePending = false;
};

#endif // EXTENSIONPOPUP_H
