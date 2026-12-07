#ifndef EXTENSIONSDIALOG_H
#define EXTENSIONSDIALOG_H

#include <QDialog>
#include <QList>
#include <QUrl>
#include <QWebEngineExtensionInfo>

class ExtensionInstaller;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QWebEngineExtensionManager;

class ExtensionsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ExtensionsDialog(QWebEngineExtensionManager *manager,
                              ExtensionInstaller *installer,
                              QWidget *parent = nullptr);

    void promptInstallFromUrl(const QUrl &suggestedUrl = QUrl());

signals:
    void extensionEnabledChanged(const QString &id, bool enabled);
    void extensionOptionsRequested(const QString &id);

private slots:
    void refresh();
    void onItemChanged(QListWidgetItem *item);
    void updateButtons();
    void loadUnpacked();
    void installFolder();
    void installZip();
    void removeSelected();
    void openSelectedSettings();

private:
    void updateItem(QListWidgetItem *item, const QWebEngineExtensionInfo &info, bool enabled);

    QWebEngineExtensionManager *m_manager = nullptr;
    ExtensionInstaller *m_installer = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_hint = nullptr;
    QPushButton *m_optionsButton = nullptr;
    QPushButton *m_removeButton = nullptr;
    QList<QWebEngineExtensionInfo> m_infos;
    QString m_pendingLoadPath;
    bool m_updating = false;
};

#endif // EXTENSIONSDIALOG_H
