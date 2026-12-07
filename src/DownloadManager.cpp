#include "DownloadManager.h"

#include "Settings.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QProgressDialog>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QWebEngineDownloadRequest>
#include <QWebEngineProfile>

namespace {

QString formatBytes(qint64 bytes)
{
    if (bytes <= 0)
        return QStringLiteral("0 Б");

    static const char *const units[] = {"Б", "КБ", "МБ", "ГБ", "ТБ"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }

    const int precision = (unit == 0 || value >= 100.0) ? 0 : 1;
    return QStringLiteral("%1 %2")
        .arg(value, 0, 'f', precision)
        .arg(QString::fromUtf8(units[unit]));
}

QString saveDirectory()
{
    QString directory = Settings::instance().downloadDirectory();
    if (directory.isEmpty() || !QDir(directory).exists())
        directory = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (directory.isEmpty() || !QDir(directory).exists())
        directory = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    if (directory.isEmpty())
        directory = QDir::homePath();
    return directory;
}

} // namespace

DownloadManager::DownloadManager(QWebEngineProfile *profile, QWidget *parent)
    : QObject(parent)
    , m_parent(parent)
{
    Q_ASSERT(profile);
    connect(profile, &QWebEngineProfile::downloadRequested,
            this, &DownloadManager::handleDownloadRequested);
}

DownloadManager::~DownloadManager()
{
    for (auto it = m_dialogs.begin(); it != m_dialogs.end(); ++it) {
        if (it.value()) {
            it.value()->disconnect(this);
            it.value()->close();
        }
    }
    m_dialogs.clear();
}

void DownloadManager::handleDownloadRequested(QWebEngineDownloadRequest *download)
{
    if (!download || download->state() != QWebEngineDownloadRequest::DownloadRequested)
        return;

    QString suggestedName = QFileInfo(download->suggestedFileName()).fileName();
    if (suggestedName.isEmpty())
        suggestedName = QStringLiteral("download");

    const QString lowerName = suggestedName.toLower();
    const QString mimeType = download->mimeType().toLower();
    const bool isExtensionArchive = lowerName.endsWith(QLatin1String(".crx"))
                                    || mimeType.contains(QLatin1String("chrome-extension"))
                                    || mimeType.contains(QLatin1String("x-crx"));

    QString selectedPath;
    if (isExtensionArchive) {
        // Chrome Web Store and direct CRX links are installed instead of being
        // saved to the downloads folder.
        QString directory =
            QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        if (directory.isEmpty())
            directory = QDir::tempPath();
        QDir().mkpath(directory);
        selectedPath = QDir(directory).filePath(
            QStringLiteral("angy-ext-download-%1.crx")
                .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    } else {
        const QString initialPath = QDir(saveDirectory()).filePath(suggestedName);
        selectedPath = QFileDialog::getSaveFileName(m_parent,
                                                    tr("Сохранить файл"),
                                                    initialPath,
                                                    tr("Все файлы (*.*)"));
        if (selectedPath.isEmpty()) {
            download->cancel();
            return;
        }
    }

    const QFileInfo targetInfo(selectedPath);
    download->setDownloadDirectory(targetInfo.absolutePath());
    download->setDownloadFileName(targetInfo.fileName());
    download->accept();

    if (isExtensionArchive)
        m_extensionArchives.insert(download, targetInfo.absoluteFilePath());

    auto *dialog = new QProgressDialog(
        isExtensionArchive ? tr("Загрузка расширения: %1").arg(targetInfo.fileName())
                           : tr("Загрузка: %1").arg(targetInfo.fileName()),
        tr("Отмена"),
        0,
        100,
        m_parent);
    dialog->setObjectName(QStringLiteral("downloadProgressDialog"));
    dialog->setWindowTitle(isExtensionArchive ? tr("Загрузка расширения")
                                              : tr("Загрузка файла"));
    dialog->setWindowModality(Qt::NonModal);
    dialog->setMinimumDuration(0);
    dialog->setAutoClose(false);
    dialog->setAutoReset(false);
    dialog->setValue(0);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();

    m_dialogs.insert(download, dialog);

    connect(dialog, &QProgressDialog::canceled,
            download, &QWebEngineDownloadRequest::cancel);
    connect(download, &QWebEngineDownloadRequest::receivedBytesChanged,
            this, [this, download] { updateProgress(download); });
    connect(download, &QWebEngineDownloadRequest::totalBytesChanged,
            this, [this, download] { updateProgress(download); });
    connect(download, &QWebEngineDownloadRequest::stateChanged,
            this, [this, download](QWebEngineDownloadRequest::DownloadState) {
                handleStateChanged(download);
            });
    connect(dialog, &QObject::destroyed, this, [this, download] {
        m_dialogs.remove(download);
    });
}

void DownloadManager::updateProgress(QWebEngineDownloadRequest *download)
{
    const auto it = m_dialogs.constFind(download);
    if (it == m_dialogs.constEnd() || !it.value())
        return;

    QProgressDialog *dialog = it.value();
    const qint64 received = download->receivedBytes();
    const qint64 total = download->totalBytes();
    const QString fileName = QFileInfo(download->downloadFileName()).fileName();

    if (total > 0) {
        const int percent = static_cast<int>((received * 100) / total);
        dialog->setRange(0, 100);
        dialog->setValue(qBound(0, percent, 100));
        dialog->setLabelText(tr("%1\n%2 из %3")
                                 .arg(fileName, formatBytes(received), formatBytes(total)));
    } else {
        dialog->setRange(0, 0);
        dialog->setLabelText(tr("%1\nПолучено: %2").arg(fileName, formatBytes(received)));
    }
}

void DownloadManager::handleStateChanged(QWebEngineDownloadRequest *download)
{
    const auto it = m_dialogs.constFind(download);
    if (it == m_dialogs.constEnd() || !it.value())
        return;

    QProgressDialog *dialog = it.value();
    const QString fileName = QFileInfo(download->downloadFileName()).fileName();
    const auto archiveIt = m_extensionArchives.constFind(download);
    const bool isExtensionArchive = archiveIt != m_extensionArchives.constEnd();

    switch (download->state()) {
    case QWebEngineDownloadRequest::DownloadCompleted:
        dialog->setRange(0, 100);
        dialog->setValue(100);
        dialog->setLabelText(isExtensionArchive
                                 ? tr("Расширение загружено, установка…")
                                 : tr("Загрузка завершена: %1").arg(fileName));
        dialog->setCancelButtonText(tr("Закрыть"));
        QTimer::singleShot(1500, dialog, &QDialog::close);

        if (isExtensionArchive) {
            const QString archivePath = archiveIt.value();
            m_extensionArchives.remove(download);
            emit extensionArchiveDownloaded(archivePath);
        }
        break;
    case QWebEngineDownloadRequest::DownloadCancelled:
        dialog->close();
        if (isExtensionArchive) {
            QFile::remove(archiveIt.value());
            m_extensionArchives.remove(download);
        }
        break;
    case QWebEngineDownloadRequest::DownloadInterrupted: {
        QString reason = download->interruptReasonString();
        if (reason.isEmpty())
            reason = tr("неизвестная ошибка");
        dialog->setLabelText(tr("Загрузка прервана: %1\n%2").arg(fileName, reason));
        dialog->setCancelButtonText(tr("Закрыть"));
        QTimer::singleShot(5000, dialog, &QDialog::close);
        if (isExtensionArchive) {
            QFile::remove(archiveIt.value());
            m_extensionArchives.remove(download);
        }
        break;
    }
    case QWebEngineDownloadRequest::DownloadRequested:
    case QWebEngineDownloadRequest::DownloadInProgress:
        break;
    }
}
