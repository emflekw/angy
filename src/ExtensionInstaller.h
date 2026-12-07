#ifndef EXTENSIONINSTALLER_H
#define EXTENSIONINSTALLER_H

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;
class QWebEngineExtensionManager;

// Downloads and installs Chrome extensions from a local path or a URL.
// Chrome Web Store detail URLs are resolved to the official CRX endpoint, and
// CRX2/CRX3 containers are converted to plain ZIP payloads for Qt WebEngine.
class ExtensionInstaller : public QObject
{
    Q_OBJECT

public:
    explicit ExtensionInstaller(QWebEngineExtensionManager *manager,
                                QObject *parent = nullptr);
    ~ExtensionInstaller() override;

    void installFromInput(const QString &input);
    bool isBusy() const;

    static QString chromeWebStoreId(const QUrl &url);
    static QUrl chromeWebStoreDownloadUrl(const QString &extensionId);

    // Extracts CRX, XPI or ZIP into targetDirectory so the unpacked extension
    // can be passed to QWebEngineExtensionManager::loadExtension().
    static bool extractArchive(const QString &archivePath,
                               const QString &targetDirectory,
                               QString *error = nullptr);
    static bool convertCrxToZip(const QByteArray &crx, QByteArray *zip,
                                QString *error);

signals:
    void statusChanged(const QString &message);
    void finished(const QString &name, const QString &error);

private:
    void download(const QUrl &url);
    void handleDownloadFinished();
    void installLocalPath(const QString &path);
    void installZipData(const QByteArray &data, const QString &sourceName);
    QString writeTempFile(const QByteArray &data, const QString &suffix);
    void cleanupTempFiles();

    QWebEngineExtensionManager *m_manager = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QPointer<QNetworkReply> m_reply;
    QStringList m_tempFiles;
    bool m_installPending = false;
    int m_lastProgressPercent = -1;
};

#endif // EXTENSIONINSTALLER_H
