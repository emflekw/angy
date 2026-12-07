#include "TitleBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QStyle>
#include <QTabBar>
#include <QToolButton>
#include <QWindow>

namespace {

QToolButton *createWindowButton(const QString &text, const QString &objectName,
                                const QString &toolTip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setText(text);
    button->setToolTip(toolTip);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setFixedSize(30, 22);
    return button;
}

} // namespace

TitleBar::TitleBar(QMainWindow *window, QWidget *parent)
    : QWidget(parent)
    , m_window(window)
{
    setObjectName(QStringLiteral("titleBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(32);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMouseTracking(true);

    // The 5 px top/right insets leave room for the frameless resize border,
    // which MainWindow handles through its window event filter.
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(6, 5, 6, 0);
    m_layout->setSpacing(3);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setObjectName(QStringLiteral("titleBarIcon"));
    m_iconLabel->setFixedSize(16, 16);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    const QIcon windowIcon = window ? window->windowIcon() : QIcon();
    if (!windowIcon.isNull())
        m_iconLabel->setPixmap(windowIcon.pixmap(16, 16));
    m_layout->addWidget(m_iconLabel, 0);

    m_minimizeButton = createWindowButton(QStringLiteral("−"),
                                          QStringLiteral("titleBarButton"),
                                          tr("Свернуть"), this);
    m_maximizeButton = createWindowButton(QStringLiteral("□"),
                                          QStringLiteral("titleBarButton"),
                                          tr("Развернуть"), this);
    m_closeButton = createWindowButton(QStringLiteral("✕"),
                                       QStringLiteral("titleBarButton closeButton"),
                                       tr("Закрыть"), this);
    m_closeButton->setObjectName(QStringLiteral("closeButton"));

    m_layout->addWidget(m_minimizeButton, 0);
    m_layout->addWidget(m_maximizeButton, 0);
    m_layout->addWidget(m_closeButton, 0);

    connect(m_minimizeButton, &QToolButton::clicked,
            this, &TitleBar::minimizeWindow);
    connect(m_maximizeButton, &QToolButton::clicked,
            this, &TitleBar::toggleMaximize);
    connect(m_closeButton, &QToolButton::clicked,
            this, &TitleBar::closeWindow);

    installEventFilter(this);
    m_iconLabel->installEventFilter(this);
}

void TitleBar::addTabBar(QTabBar *tabs)
{
    if (!tabs || m_tabs)
        return;

    m_tabs = tabs;
    // Tabs keep their natural width; the free space to the right stays
    // draggable and the buttons sit right after the tabs.
    m_layout->insertWidget(1, m_tabs, 0);
    m_layout->insertStretch(2, 1);
    m_tabs->installEventFilter(this);
    m_tabs->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void TitleBar::addToolButton(QWidget *button)
{
    if (!button)
        return;

    int index = m_layout->count() - 3;
    for (int i = 0; i < m_layout->count(); ++i) {
        if (m_layout->itemAt(i)->spacerItem()) {
            index = i;
            break;
        }
    }
    m_layout->insertWidget(index, button, 0);
}

void TitleBar::updateMaximizeButton()
{
    if (!m_window || !m_maximizeButton)
        return;

    if (m_window->isMaximized()) {
        m_maximizeButton->setText(QStringLiteral("❐"));
        m_maximizeButton->setToolTip(tr("Восстановить"));
    } else {
        m_maximizeButton->setText(QStringLiteral("□"));
        m_maximizeButton->setToolTip(tr("Развернуть"));
    }
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_window)
        return QWidget::eventFilter(watched, event);

    if (watched == m_tabs && event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            const QPoint local = m_tabs->mapFromGlobal(mouse->globalPosition().toPoint());
            // Pressing a tab selects/moves it; only empty strip area drags
            // the whole window.
            if (m_tabs->tabAt(local) < 0) {
                startWindowMove();
                return true;
            }
        }
        return false;
    }

    if ((watched == this || watched == m_iconLabel)
        && event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            startWindowMove();
            return true;
        }
    }

    if ((watched == this || watched == m_iconLabel)
        && event->type() == QEvent::MouseButtonDblClick) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            toggleMaximize();
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

void TitleBar::startWindowMove()
{
    if (!m_window)
        return;

    // Let the window manager move the window: this works on X11 and Wayland,
    // unlike manual move() calls on Wayland.
    if (m_window->isMaximized())
        return;

    if (QWindow *handle = m_window->windowHandle())
        handle->startSystemMove();
}

void TitleBar::toggleMaximize()
{
    if (!m_window)
        return;

    if (m_window->isMaximized())
        m_window->showNormal();
    else
        m_window->showMaximized();
    updateMaximizeButton();
}

void TitleBar::minimizeWindow()
{
    if (m_window)
        m_window->showMinimized();
}

void TitleBar::closeWindow()
{
    if (m_window)
        m_window->close();
}
