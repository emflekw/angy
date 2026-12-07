#ifndef TITLEBAR_H
#define TITLEBAR_H

#include <QWidget>

class QHBoxLayout;
class QLabel;
class QMainWindow;
class QTabBar;
class QToolButton;

// Custom window title bar used by the frameless Angy window. It holds the
// browser tab strip together with the minimize / maximize / close buttons, so
// tabs use the otherwise empty title area instead of the navigation row.
class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QMainWindow *window, QWidget *parent = nullptr);

    void addTabBar(QTabBar *tabs);
    void addToolButton(QWidget *button);
    void updateMaximizeButton();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void startWindowMove();
    void toggleMaximize();
    void minimizeWindow();
    void closeWindow();

    QMainWindow *m_window = nullptr;
    QHBoxLayout *m_layout = nullptr;
    QLabel *m_iconLabel = nullptr;
    QTabBar *m_tabs = nullptr;
    QToolButton *m_minimizeButton = nullptr;
    QToolButton *m_maximizeButton = nullptr;
    QToolButton *m_closeButton = nullptr;
};

#endif // TITLEBAR_H
