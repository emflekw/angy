#ifndef BROWSERTAB_H
#define BROWSERTAB_H

#include <QWebEnginePage>
#include <QWebEngineView>

class MainWindow;
class QWebEngineProfile;

// BrowserTab is a thin wrapper around QWebEngineView. It forwards the most
// important page signals to the main window and handles JavaScript window
// requests (for example, links with target="_blank").
class BrowserTab : public QWebEngineView
{
    Q_OBJECT

public:
    explicit BrowserTab(MainWindow *window, QWebEngineProfile *profile,
                        QWidget *parent = nullptr);

signals:
    void titleUpdated(const QString &title);
    void iconUpdated(const QIcon &icon);
    void urlUpdated(const QUrl &url);
    void loadProgressUpdated(int progress);

protected:
    QWebEngineView *createWindow(QWebEnginePage::WebWindowType type) override;

private:
    MainWindow *m_window = nullptr;
};

#endif // BROWSERTAB_H
