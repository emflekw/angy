#include "ExtensionInstaller.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QUuid>
#include <QWebEngineExtensionInfo>
#include <QWebEngineExtensionManager>
#include <QtCore/private/qzipreader_p.h>
#include <QtEndian>

#include <utility>

namespace {

QString userAgent()
{
    return QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                          "(KHTML, like Gecko) Chrome/140.0.0.0 Safari/537.36");
}

QString formatMegabytes(qint64 bytes)
{
    return QStringLiteral("%1 МБ").arg(double(bytes) / (1024.0 * 1024.0), 0, 'f', 1);
}

} // namespace

ExtensionInstaller::ExtensionInstaller(QWebEngineExtensionManager *manager, QObject *parent)
    : QObject(parent)
    , m_manager(manager)
    , m_network(new QNetworkAccessManager(this))
{
    if (m_manager) {
        connect(m_manager, &QWebEngineExtensionManager::installFinished, this,
                [this](const QWebEngineExtensionInfo &info) {
                    if (!m_installPending)
                        return;

                    m_installPending = false;
                    cleanupTempFiles();

                    if (!info.error().isEmpty()) {
                        emit finished(QString(),
                                      tr("Не удалось установить расширение: %1").arg(info.error()));
                    } else {
                        emit finished(info.name(), QString());
                    }
                });
    }
}

ExtensionInstaller::~ExtensionInstaller()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
    }
    cleanupTempFiles();
}

bool ExtensionInstaller::isBusy() const
{
    return m_installPending || !m_reply.isNull();
}

void ExtensionInstaller::installFromInput(const QString &input)
{
    const QString value = input.trimmed();
    if (value.isEmpty()) {
        emit finished(QString(), tr("Укажите ссылку или путь к расширению."));
        return;
    }

    if (isBusy()) {
        emit finished(QString(), tr("Дождитесь завершения текущей установки."));
        return;
    }

    if (!m_manager) {
        emit finished(QString(), tr("Менеджер расширений недоступен."));
        return;
    }

    const QFileInfo localInfo(value);
    if (localInfo.exists()) {
        installLocalPath(localInfo.absoluteFilePath());
        return;
    }

    const QUrl url = QUrl::fromUserInput(value);
    if (url.isValid() && (url.scheme() == QLatin1String("http")
                          || url.scheme() == QLatin1String("https"))) {
        const QString extensionId = chromeWebStoreId(url);
        if (!extensionId.isEmpty()) {
            download(chromeWebStoreDownloadUrl(extensionId));
        } else {
            download(url);
        }
        return;
    }

    emit finished(QString(), tr("Файл или ссылка не найдены: %1").arg(value));
}

QString ExtensionInstaller::chromeWebStoreId(const QUrl &url)
{
    const QString host = url.host().toLower();
    if (host != QLatin1String("chromewebstore.google.com")
        && host != QLatin1String("chrome.google.com")
        && host != QLatin1String("www.chrome.google.com")) {
        return QString();
    }

    static const QRegularExpression idPattern(QStringLiteral("([a-p]{32})"));
    const QRegularExpressionMatch match = idPattern.match(url.path());
    return match.hasMatch() ? match.captured(1) : QString();
}

QUrl ExtensionInstaller::chromeWebStoreDownloadUrl(const QString &extensionId)
{
    QUrl url(QStringLiteral("https://clients2.google.com/service/update2/crx"));

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("response"), QStringLiteral("redirect"));
    query.addQueryItem(QStringLiteral("prodversion"), QStringLiteral("140.0"));
    query.addQueryItem(QStringLiteral("acceptformat"), QStringLiteral("crx2,crx3"));
    query.addQueryItem(QStringLiteral("x"),
                       QStringLiteral("id=%1&uc").arg(extensionId));
    url.setQuery(query);

    return url;
}

void ExtensionInstaller::download(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, userAgent());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    emit statusChanged(tr("Загрузка расширения…"));

    m_lastProgressPercent = -1;
    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::downloadProgress, this,
            [this](qint64 received, qint64 total) {
                if (total > 0) {
                    const int percent =
                        qBound(0, int((received * 100) / total), 100);
                    if (percent == m_lastProgressPercent
                        || (percent < 100 && percent - m_lastProgressPercent < 5)) {
                        return;
                    }
                    m_lastProgressPercent = percent;
                    emit statusChanged(tr("Загрузка расширения: %1% (%2 из %3)")
                                           .arg(percent)
                                           .arg(formatMegabytes(received),
                                                formatMegabytes(total)));
                } else {
                    emit statusChanged(tr("Загрузка расширения: %1")
                                           .arg(formatMegabytes(received)));
                }
            });
    connect(m_reply, &QNetworkReply::finished,
            this, &ExtensionInstaller::handleDownloadFinished);
}

void ExtensionInstaller::handleDownloadFinished()
{
    QNetworkReply *reply = m_reply;
    if (!reply)
        return;

    m_reply = nullptr;
    const QByteArray data = reply->readAll();
    const QNetworkReply::NetworkError networkError = reply->error();
    const QString networkErrorText = reply->errorString();
    const int httpStatus =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    reply->deleteLater();

    if (networkError != QNetworkReply::NoError) {
        emit finished(QString(), tr("Не удалось скачать расширение: %1")
                                     .arg(networkErrorText));
        return;
    }

    if (httpStatus >= 400 || data.isEmpty()) {
        emit finished(QString(),
                      tr("Сервер вернул пустой ответ (HTTP %1).").arg(httpStatus));
        return;
    }

    if (data.startsWith("Cr24")) {
        QByteArray zip;
        QString error;
        if (!convertCrxToZip(data, &zip, &error)) {
            emit finished(QString(), error);
            return;
        }
        installZipData(zip, QStringLiteral("chrome-web-store"));
        return;
    }

    if (data.startsWith("PK")) {
        installZipData(data, QStringLiteral("extension.zip"));
        return;
    }

    if (data.startsWith("<!DOCTYPE") || data.startsWith("<html")
        || data.contains("<html")) {
        emit finished(QString(),
                      tr("Сервер вернул веб-страницу вместо файла расширения. "
                         "Скопируйте ссылку на страницу Chrome Web Store — "
                         "Angy сама найдёт ID расширения."));
        return;
    }

    emit finished(QString(), tr("Скачанный файл не является CRX или ZIP-архивом."));
}

void ExtensionInstaller::installLocalPath(const QString &path)
{
    const QFileInfo info(path);

    if (info.isDir()) {
        m_installPending = true;
        emit statusChanged(tr("Установка расширения из папки…"));
        m_manager->installExtension(path);
        return;
    }

    const QString suffix = info.suffix().toLower();
    if (suffix == QLatin1String("zip")) {
        m_installPending = true;
        emit statusChanged(tr("Установка расширения из ZIP…"));
        m_manager->installExtension(path);
        return;
    }

    if (suffix == QLatin1String("crx")) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            emit finished(QString(), tr("Не удалось открыть CRX-файл: %1").arg(path));
            return;
        }

        const QByteArray crx = file.readAll();
        QByteArray zip;
        QString error;
        if (!convertCrxToZip(crx, &zip, &error)) {
            emit finished(QString(), error);
            return;
        }

        installZipData(zip, info.fileName());
        return;
    }

    emit finished(QString(),
                  tr("Неподдерживаемый файл. Нужен CRX, ZIP или папка с manifest.json."));
}

void ExtensionInstaller::installZipData(const QByteArray &data, const QString &sourceName)
{
    Q_UNUSED(sourceName)

    const QString zipPath = writeTempFile(data, QStringLiteral("zip"));
    if (zipPath.isEmpty()) {
        emit finished(QString(), tr("Не удалось создать временный ZIP-файл."));
        return;
    }

    m_installPending = true;
    emit statusChanged(tr("Установка расширения…"));
    m_manager->installExtension(zipPath);
}

bool ExtensionInstaller::extractArchive(const QString &archivePath,
                                        const QString &targetDirectory,
                                        QString *error)
{
    QFile file(archivePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = tr("Не удалось открыть файл расширения.");
        return false;
    }

    QByteArray data = file.readAll();
    if (data.startsWith("Cr24")) {
        QByteArray zip;
        if (!convertCrxToZip(data, &zip, error))
            return false;
        data = zip;
    }

    if (!data.startsWith("PK")) {
        if (error)
            *error = tr("Файл не является CRX, XPI или ZIP-архивом.");
        return false;
    }

    if (!QDir().mkpath(targetDirectory)) {
        if (error)
            *error = tr("Не удалось создать временную папку.");
        return false;
    }

    QBuffer buffer(&data);
    if (!buffer.open(QIODevice::ReadOnly)) {
        if (error)
            *error = tr("Не удалось прочитать архив.");
        return false;
    }

    QZipReader reader(&buffer);
    if (!reader.isReadable()) {
        if (error)
            *error = tr("Архив повреждён или использует неподдерживаемое сжатие.");
        return false;
    }

    const bool ok = reader.extractAll(targetDirectory);
    reader.close();
    if (!ok && error)
        *error = tr("Не удалось распаковать архив.");
    return ok;
}

bool ExtensionInstaller::convertCrxToZip(const QByteArray &crx, QByteArray *zip,
                                         QString *error)
{
    if (!crx.startsWith("Cr24") || crx.size() < 12) {
        *error = tr("Файл не является CRX-архивом.");
        return false;
    }

    const auto *bytes = reinterpret_cast<const uchar *>(crx.constData());
    const quint32 version = qFromLittleEndian<quint32>(bytes + 4);
    qsizetype payloadOffset = -1;

    if (version == 3) {
        const quint32 headerSize = qFromLittleEndian<quint32>(bytes + 8);
        payloadOffset = 12 + qsizetype(headerSize);
    } else if (version == 2) {
        if (crx.size() < 16) {
            *error = tr("Повреждённый CRX2-заголовок.");
            return false;
        }
        const quint32 publicKeySize = qFromLittleEndian<quint32>(bytes + 8);
        const quint32 signatureSize = qFromLittleEndian<quint32>(bytes + 12);
        payloadOffset = 16 + qsizetype(publicKeySize) + qsizetype(signatureSize);
    } else {
        *error = tr("Неподдерживаемая версия CRX: %1.").arg(version);
        return false;
    }

    if (payloadOffset < 0 || payloadOffset >= crx.size()) {
        *error = tr("Повреждённый CRX-заголовок.");
        return false;
    }

    const QByteArray payload = crx.mid(payloadOffset);
    if (!(payload.startsWith(QByteArray("PK\x03\x04", 4))
          || payload.startsWith(QByteArray("PK\x05\x06", 4)))) {
        *error = tr("В CRX-файле не найден ZIP-архив расширения.");
        return false;
    }

    *zip = payload;
    return true;
}

QString ExtensionInstaller::writeTempFile(const QByteArray &data, const QString &suffix)
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    if (directory.isEmpty())
        directory = QDir::tempPath();
    QDir().mkpath(directory);

    const QString path =
        QDir(directory).filePath(QStringLiteral("angy-extension-%1.%2")
                                     .arg(QUuid::createUuid().toString(QUuid::WithoutBraces),
                                          suffix));

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size()) {
        file.remove();
        return QString();
    }
    file.close();

    m_tempFiles.append(path);
    return path;
}

void ExtensionInstaller::cleanupTempFiles()
{
    for (const QString &path : std::as_const(m_tempFiles))
        QFile::remove(path);
    m_tempFiles.clear();
}
