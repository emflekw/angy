#include "Theme.h"

#include <QApplication>
#include <QColor>

namespace Theme {

QPalette palette(bool dark)
{
    QPalette palette;

    if (dark) {
        palette.setColor(QPalette::Window, QColor(30, 31, 34));
        palette.setColor(QPalette::WindowText, QColor(230, 230, 230));
        palette.setColor(QPalette::Base, QColor(17, 18, 20));
        palette.setColor(QPalette::AlternateBase, QColor(43, 45, 48));
        palette.setColor(QPalette::ToolTipBase, QColor(43, 45, 48));
        palette.setColor(QPalette::ToolTipText, QColor(230, 230, 230));
        palette.setColor(QPalette::Text, QColor(230, 230, 230));
        palette.setColor(QPalette::Button, QColor(43, 45, 48));
        palette.setColor(QPalette::ButtonText, QColor(230, 230, 230));
        palette.setColor(QPalette::BrightText, QColor(255, 90, 90));
        palette.setColor(QPalette::Link, QColor(76, 141, 255));
        palette.setColor(QPalette::Highlight, QColor(47, 101, 202));
        palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
        palette.setColor(QPalette::PlaceholderText, QColor(139, 143, 150));

        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(110, 114, 120));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(110, 114, 120));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(110, 114, 120));
        palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(60, 63, 68));
        palette.setColor(QPalette::Disabled, QPalette::HighlightedText,
                         QColor(160, 163, 168));
    } else {
        palette.setColor(QPalette::Window, QColor(245, 246, 248));
        palette.setColor(QPalette::WindowText, QColor(32, 34, 38));
        palette.setColor(QPalette::Base, QColor(255, 255, 255));
        palette.setColor(QPalette::AlternateBase, QColor(238, 240, 244));
        palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
        palette.setColor(QPalette::ToolTipText, QColor(32, 34, 38));
        palette.setColor(QPalette::Text, QColor(32, 34, 38));
        palette.setColor(QPalette::Button, QColor(232, 235, 240));
        palette.setColor(QPalette::ButtonText, QColor(32, 34, 38));
        palette.setColor(QPalette::BrightText, QColor(200, 30, 30));
        palette.setColor(QPalette::Link, QColor(30, 96, 200));
        palette.setColor(QPalette::Highlight, QColor(47, 101, 202));
        palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
        palette.setColor(QPalette::PlaceholderText, QColor(120, 124, 132));

        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(150, 154, 160));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(150, 154, 160));
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(150, 154, 160));
        palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(205, 208, 214));
        palette.setColor(QPalette::Disabled, QPalette::HighlightedText,
                         QColor(120, 124, 132));
    }

    return palette;
}

QString styleSheet(bool dark)
{
    if (dark) {
        return QStringLiteral(R"(
QMainWindow { background-color: #1e1f22; }
QWidget { color: #e6e6e6; }
QToolBar {
    background-color: #2b2d30;
    border: none;
    border-bottom: 1px solid #3a3d41;
    padding: 1px 3px;
    spacing: 1px;
}
QToolBar::separator { background-color: #3a3d41; width: 1px; margin: 2px 3px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 1px; }
QToolButton:hover { background-color: #3a3d41; border-color: #4a4d52; }
QToolButton:pressed { background-color: #24262a; }
QToolButton:disabled { color: #6e7278; }
QToolButton#newTabButton { font-size: 14px; font-weight: 600; }
QToolButton#menuButton { font-size: 14px; }
QToolBar#titleBarToolBar { background-color: #2b2d30; border: none; padding: 0; spacing: 0; }
QWidget#titleBar { background-color: #2b2d30; border-bottom: 1px solid #3a3d41; }
QToolButton#titleBarButton, QToolButton#closeButton {
    color: #b9bdc4;
    font-size: 12px;
    padding: 0;
}
QToolButton#titleBarButton:hover { background-color: #3a3d41; }
QToolButton#closeButton:hover { background-color: #e81123; color: #ffffff; }
QToolButton#pinnedExtensionButton { padding: 0; }
QToolButton#accountButton { padding: 0; border-radius: 11px; }
QLabel#accountAvatar {
    background-color: #2b2d30;
    border: 1px solid #4a4d52;
    border-radius: 28px;
    color: #b9bdc4;
    font-size: 22px;
    font-weight: 600;
}
QLabel#accountName { font-size: 18px; font-weight: 600; }
QLabel#accountEmail { color: #b9bdc4; font-size: 12px; }
QLabel#accountUid { color: #8b8f96; font-size: 10px; }
QLabel#accountHint { color: #b9bdc4; font-size: 11px; }
QLabel#accountStatus { color: #b9bdc4; font-size: 11px; }
QPushButton#secondaryButton {
    background-color: transparent;
    border: 1px solid #4a4d52;
    color: #e6e6e6;
}
QPushButton#secondaryButton:hover { background-color: #3a3d41; }

QLineEdit#addressBar {
    background-color: #111214;
    border: 1px solid #3c3f41;
    border-radius: 5px;
    padding: 2px 6px;
    font-size: 11px;
    color: #e6e6e6;
    selection-background-color: #2f65ca;
}
QLineEdit#addressBar:focus { border: 1px solid #4c8dff; }
QTabBar#browserTabs { background: transparent; }
QStackedWidget#pageStack { border: none; background-color: #1e1f22; }
QTabBar::tab {
    background-color: #2b2d30;
    color: #b9bdc4;
    border: 1px solid #3a3d41;
    border-bottom: none;
    border-top-left-radius: 5px;
    border-top-right-radius: 5px;
    padding: 3px 8px;
    margin-right: 2px;
    font-size: 11px;
    min-width: 64px;
    max-width: 180px;
}
QTabBar::tab:selected { background-color: #1e1f22; color: #ffffff; }
QTabBar::tab:hover:!selected { background-color: #35383d; }
QProgressBar#loadProgressBar {
    background-color: #2b2d30;
    border: 1px solid #3c3f41;
    border-radius: 5px;
    text-align: center;
    color: #e6e6e6;
}
QProgressBar#loadProgressBar::chunk { background-color: #4c8dff; border-radius: 4px; }
QMenuBar { background-color: #2b2d30; color: #e6e6e6; }
QMenuBar::item { background: transparent; padding: 5px 10px; }
QMenuBar::item:selected { background-color: #3a3d41; }
QMenu { background-color: #2b2d30; border: 1px solid #3a3d41; padding: 4px; }
QMenu::item { padding: 6px 24px 6px 12px; border-radius: 4px; }
QMenu::item:selected { background-color: #2f65ca; color: #ffffff; }
QMenu::separator { height: 1px; background-color: #3a3d41; margin: 4px 8px; }
QStatusBar { background-color: #2b2d30; color: #b9bdc4; border-top: 1px solid #3a3d41; }
QStatusBar::item { border: none; }
QLabel { background: transparent; }
QScrollBar:vertical { background-color: #1e1f22; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background-color: #4a4d52; min-height: 30px; border-radius: 6px; }
QScrollBar::handle:vertical:hover { background-color: #5c6066; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QPushButton { background-color: #2f65ca; border: none; border-radius: 5px; padding: 6px 14px; color: #ffffff; }
QPushButton:hover { background-color: #3d76e0; }
QPushButton:pressed { background-color: #2556ad; }
QProgressDialog { background-color: #2b2d30; }
QToolTip { background-color: #2b2d30; color: #e6e6e6; border: 1px solid #4a4d52; padding: 4px; }
QDialog { background-color: #1e1f22; }
QTabWidget::pane { border: 1px solid #3a3d41; border-radius: 4px; }
QTabWidget::tab-bar { left: 4px; }
QGroupBox { border: 1px solid #3a3d41; border-radius: 5px; margin-top: 8px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 3px; }
QComboBox, QSpinBox, QLineEdit { background-color: #111214; border: 1px solid #3c3f41; border-radius: 4px; padding: 4px 6px; }
QListWidget, QPlainTextEdit, QTextEdit { background-color: #111214; border: 1px solid #3c3f41; border-radius: 4px; }
QCheckBox { spacing: 6px; }
)");
    }

    return QStringLiteral(R"(
QMainWindow { background-color: #f5f6f8; }
QWidget { color: #202226; }
QToolBar {
    background-color: #e9ecf1;
    border: none;
    border-bottom: 1px solid #cfd4dc;
    padding: 1px 3px;
    spacing: 1px;
}
QToolBar::separator { background-color: #cfd4dc; width: 1px; margin: 2px 3px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 3px; padding: 1px; }
QToolButton:hover { background-color: #dde2ea; border-color: #c3c9d3; }
QToolButton:pressed { background-color: #ced4de; }
QToolButton:disabled { color: #9aa0a8; }
QToolButton#newTabButton { font-size: 14px; font-weight: 600; }
QToolButton#menuButton { font-size: 14px; }
QToolBar#titleBarToolBar { background-color: #e9ecf1; border: none; padding: 0; spacing: 0; }
QWidget#titleBar { background-color: #e9ecf1; border-bottom: 1px solid #cfd4dc; }
QToolButton#titleBarButton, QToolButton#closeButton {
    color: #4a4f57;
    font-size: 12px;
    padding: 0;
}
QToolButton#titleBarButton:hover { background-color: #dde2ea; }
QToolButton#closeButton:hover { background-color: #e81123; color: #ffffff; }
QToolButton#pinnedExtensionButton { padding: 0; }
QToolButton#accountButton { padding: 0; border-radius: 11px; }
QLabel#accountAvatar {
    background-color: #ffffff;
    border: 1px solid #c3c9d3;
    border-radius: 28px;
    color: #4a4f57;
    font-size: 22px;
    font-weight: 600;
}
QLabel#accountName { font-size: 18px; font-weight: 600; }
QLabel#accountEmail { color: #4a4f57; font-size: 12px; }
QLabel#accountUid { color: #7a818b; font-size: 10px; }
QLabel#accountHint { color: #4a4f57; font-size: 11px; }
QLabel#accountStatus { color: #4a4f57; font-size: 11px; }
QPushButton#secondaryButton {
    background-color: transparent;
    border: 1px solid #c3c9d3;
    color: #202226;
}
QPushButton#secondaryButton:hover { background-color: #dde2ea; }

QLineEdit#addressBar {
    background-color: #ffffff;
    border: 1px solid #c3c9d3;
    border-radius: 5px;
    padding: 2px 6px;
    font-size: 11px;
    color: #202226;
    selection-background-color: #2f65ca;
}
QLineEdit#addressBar:focus { border: 1px solid #2f65ca; }
QTabBar#browserTabs { background: transparent; }
QStackedWidget#pageStack { border: none; background-color: #f5f6f8; }
QTabBar::tab {
    background-color: #e9ecf1;
    color: #4a4f57;
    border: 1px solid #cfd4dc;
    border-bottom: none;
    border-top-left-radius: 5px;
    border-top-right-radius: 5px;
    padding: 3px 8px;
    margin-right: 2px;
    font-size: 11px;
    min-width: 64px;
    max-width: 180px;
}
QTabBar::tab:selected { background-color: #f5f6f8; color: #111214; }
QTabBar::tab:hover:!selected { background-color: #dde2ea; }
QProgressBar#loadProgressBar {
    background-color: #e9ecf1;
    border: 1px solid #cfd4dc;
    border-radius: 5px;
    text-align: center;
    color: #202226;
}
QProgressBar#loadProgressBar::chunk { background-color: #2f65ca; border-radius: 4px; }
QMenuBar { background-color: #e9ecf1; color: #202226; }
QMenuBar::item { background: transparent; padding: 5px 10px; }
QMenuBar::item:selected { background-color: #dde2ea; }
QMenu { background-color: #ffffff; border: 1px solid #cfd4dc; padding: 4px; }
QMenu::item { padding: 6px 24px 6px 12px; border-radius: 4px; }
QMenu::item:selected { background-color: #2f65ca; color: #ffffff; }
QMenu::separator { height: 1px; background-color: #dde2ea; margin: 4px 8px; }
QStatusBar { background-color: #e9ecf1; color: #4a4f57; border-top: 1px solid #cfd4dc; }
QStatusBar::item { border: none; }
QLabel { background: transparent; }
QScrollBar:vertical { background-color: #f5f6f8; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background-color: #b7bec9; min-height: 30px; border-radius: 6px; }
QScrollBar::handle:vertical:hover { background-color: #9aa3b0; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QPushButton { background-color: #2f65ca; border: none; border-radius: 5px; padding: 6px 14px; color: #ffffff; }
QPushButton:hover { background-color: #3d76e0; }
QPushButton:pressed { background-color: #2556ad; }
QProgressDialog { background-color: #f5f6f8; }
QToolTip { background-color: #ffffff; color: #202226; border: 1px solid #c3c9d3; padding: 4px; }
QDialog { background-color: #f5f6f8; }
QTabWidget::pane { border: 1px solid #cfd4dc; border-radius: 4px; }
QTabWidget::tab-bar { left: 4px; }
QGroupBox { border: 1px solid #cfd4dc; border-radius: 5px; margin-top: 8px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 3px; }
QComboBox, QSpinBox, QLineEdit { background-color: #ffffff; border: 1px solid #c3c9d3; border-radius: 4px; padding: 4px 6px; }
QListWidget, QPlainTextEdit, QTextEdit { background-color: #ffffff; border: 1px solid #c3c9d3; border-radius: 4px; }
QCheckBox { spacing: 6px; }
)");
}

void apply(bool dark)
{
    QApplication::setPalette(palette(dark));
    qApp->setStyleSheet(styleSheet(dark));
}

} // namespace Theme
