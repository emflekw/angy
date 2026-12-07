#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QList>
#include <QStringList>

class QWidget;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    void openExtensionsRequested();
    void clearCacheRequested();
    void clearCookiesRequested();
    void clearHistoryRequested();
    void funNyaRequested();

private slots:
    void accept() override;
    void browseDownloadDirectory();
    void chooseDownloadDirectory();

private:
    QWidget *buildGeneralPage();
    QWidget *buildAppearancePage();
    QWidget *buildPrivacyPage();
    QWidget *buildExtensionsPage();
    QWidget *buildFunPage();
    void loadFromSettings();

    QTabWidget *m_tabs = nullptr;

    QComboBox *m_searchEngine = nullptr;
    QLineEdit *m_homePage = nullptr;
    QComboBox *m_startupMode = nullptr;
    QLineEdit *m_downloadDirectory = nullptr;
    QCheckBox *m_showStatusBar = nullptr;

    QComboBox *m_theme = nullptr;

    QCheckBox *m_doNotTrack = nullptr;
    QCheckBox *m_thirdPartyCookies = nullptr;

    QCheckBox *m_preinstallUblockLite = nullptr;
};

#endif // SETTINGSDIALOG_H
