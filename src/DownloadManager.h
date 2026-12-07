#ifndef DOWNLOADMANAGER_H
#define DOWNLOADMANAGER_H

#include <QHash>
#include <QObject>
#include <QPointer>

class QProgressDialog;
class QWebEngineDownloadRequest;
class QWebEngineProfile;
class QWidget;

// Listens to QWebEngineProfile::downloadRequested, asks the user where to save
// the file and keeps a progress dialog per active download.
class DownloadManager : public QObject
{
    Q_OBJECT

public:
    explicit DownloadManager(QWebEngineProfile *profile, QWidget *parent = nullptr);
    ~DownloadManager() override;

signals:
    void extensionArchiveDownloaded(const QString &filePath);

private slots:
    void handleDownloadRequested(QWebEngineDownloadRequest *download);
    void updateProgress(QWebEngineDownloadRequest *download);
    void handleStateChanged(QWebEngineDownloadRequest *download);

private:
    QWidget *m_parent = nullptr;
    QHash<QWebEngineDownloadRequest *, QPointer<QProgressDialog>> m_dialogs;
    QHash<QWebEngineDownloadRequest *, QString> m_extensionArchives;
};

#endif // DOWNLOADMANAGER_H
