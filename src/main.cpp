#include "MainWindow.h"
#include "Settings.h"
#include "Theme.h"
#ifndef ANGY_NO_EXTENSIONS
#include "ExtensionCompat.h"
#endif

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QUrl>
#include <QWindow>

#include <memory>

namespace {

QString instanceServerName()
{
    const QString runtime =
        QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    const QString base = runtime.isEmpty() ? QDir::tempPath() : runtime;
    const QString profilePath =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QByteArray hash = QCryptographicHash::hash(
        profilePath.toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
    return QDir(base).filePath(
        QStringLiteral("angy-%1.sock").arg(QString::fromLatin1(hash)));
}

QJsonObject instanceRequest(const QStringList &arguments)
{
    QJsonObject request;
    QJsonArray urls;
    for (int i = 1; i < arguments.size(); ++i) {
        const QString argument = arguments.at(i);
        if (!argument.startsWith(QLatin1Char('-')))
            urls.append(argument);
    }
    request.insert(QStringLiteral("version"),
                   QCoreApplication::applicationVersion());
    request.insert(QStringLiteral("urls"), urls);
    return request;
}

// A second Angy process must not open the same Qt WebEngine profile: Chromium
// then fails to register the extensions' service workers.  Forward the request
// to the running instance instead.
bool forwardToRunningInstance(const QString &serverName,
                              const QJsonObject &request)
{
    QLocalSocket socket;
    socket.connectToServer(serverName, QIODevice::ReadWrite);
    if (!socket.waitForConnected(400))
        return false;

    socket.write(QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n');
    socket.flush();
    if (!socket.waitForBytesWritten(400))
        return true;

    if (!socket.waitForReadyRead(2000))
        return true;

    const QJsonDocument response =
        QJsonDocument::fromJson(socket.readAll().trimmed());
    socket.disconnectFromServer();
    if (!response.isObject())
        return true;

    const QString remoteVersion = response.object()
        .value(QStringLiteral("version")).toString();
    if (remoteVersion != QCoreApplication::applicationVersion()) {
        const QString shown = remoteVersion.isEmpty()
            ? QCoreApplication::translate("Angy", "неизвестна")
            : remoteVersion;
        QMessageBox::warning(
            nullptr,
            QCoreApplication::applicationName(),
            QCoreApplication::translate(
                "Angy",
                "Уже запущена другая версия Angy (%1).\n"
                "Закройте все окна Angy и запустите браузер снова, "
                "чтобы обновиться.")
                .arg(shown));
    }
    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    // Scheme registration has to happen before QApplication (and therefore
    // before any QWebEngineProfile) is created.
#ifndef ANGY_NO_EXTENSIONS
    ExtensionCompat::registerScheme();
#endif

    QCoreApplication::setOrganizationName(QStringLiteral("Angy"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("angy.local"));
    QCoreApplication::setApplicationName(QStringLiteral("Angy"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    QApplication application(argc, argv);
    QApplication::setApplicationDisplayName(QStringLiteral("Angy"));
    QGuiApplication::setDesktopFileName(QStringLiteral("angy"));
    if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion")))
        QApplication::setStyle(fusion);

    const QString serverName = instanceServerName();
    const QStringList arguments = application.arguments();
    if (forwardToRunningInstance(serverName, instanceRequest(arguments)))
        return 0;

    Theme::apply(Settings::instance().useDarkTheme());

    MainWindow window;
    window.show();

    // Keep a local server alive for subsequent launches from the desktop
    // entry.  It raises the existing window and opens the requested URLs.
    QLocalServer instanceServer;
    instanceServer.setSocketOptions(QLocalServer::UserAccessOption);
    if (!instanceServer.listen(serverName)) {
        // Remove a socket left behind by a crashed instance and retry once.
        QLocalServer::removeServer(serverName);
        instanceServer.listen(serverName);
    }
    QObject::connect(
        &instanceServer, &QLocalServer::newConnection, &instanceServer,
        [&instanceServer, &window] {
            while (QLocalSocket *socket = instanceServer.nextPendingConnection()) {
                auto buffer = std::make_shared<QByteArray>();
                QObject::connect(
                    socket, &QLocalSocket::readyRead, socket,
                    [socket, buffer, &window] {
                        buffer->append(socket->readAll());
                        const int newline = buffer->indexOf('\n');
                        if (newline < 0)
                            return;
                        const QJsonDocument document =
                            QJsonDocument::fromJson(buffer->left(newline));
                        buffer->clear();
                        if (!document.isObject()) {
                            socket->disconnectFromServer();
                            return;
                        }

                        const QJsonObject request = document.object();
                        const QString version =
                            QCoreApplication::applicationVersion();
                        const bool sameVersion =
                            request.value(QStringLiteral("version")).toString()
                            == version;

                        QJsonObject response;
                        response.insert(QStringLiteral("ok"), sameVersion);
                        response.insert(QStringLiteral("version"), version);
                        socket->write(
                            QJsonDocument(response).toJson(QJsonDocument::Compact)
                            + '\n');
                        socket->flush();

                        if (sameVersion) {
                            if (window.isMinimized())
                                window.showNormal();
                            window.raise();
                            window.activateWindow();
                            if (QWindow *handle = window.windowHandle())
                                handle->requestActivate();

                            const QJsonArray urls =
                                request.value(QStringLiteral("urls")).toArray();
                            for (const QJsonValue &url : urls)
                                window.openExternalUrl(url.toString());
                        }
                        socket->disconnectFromServer();
                    });
                QObject::connect(socket, &QLocalSocket::disconnected, socket,
                                 &QLocalSocket::deleteLater);
            }
        });

    for (int i = 1; i < arguments.size(); ++i) {
        const QString argument = arguments.at(i);
        if (!argument.startsWith(QLatin1Char('-'))) {
            window.openExternalUrl(argument);
            break;
        }
    }

    return application.exec();
}
