#include "ExtensionUtils.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonValue>
#include <QWebEngineExtensionInfo>

namespace {

QString readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromUtf8(file.readAll());
}

QString messageForLocale(const QString &extensionDirectory, const QString &locale,
                         const QString &key)
{
    if (locale.isEmpty())
        return QString();

    QFile file(extensionDirectory + QStringLiteral("/_locales/") + locale
               + QStringLiteral("/messages.json"));
    if (!file.open(QIODevice::ReadOnly))
        return QString();

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject())
        return QString();

    const QJsonObject messages = document.object();
    for (auto it = messages.constBegin(); it != messages.constEnd(); ++it) {
        if (it.key().compare(key, Qt::CaseInsensitive) != 0)
            continue;
        return it.value().toObject().value(QStringLiteral("message")).toString();
    }
    return QString();
}

} // namespace

namespace ExtensionUtils {

QString directory(const QWebEngineExtensionInfo &info)
{
    QString path = info.path();
    if (path.isEmpty())
        return QString();

    const QFileInfo fileInfo(path);
    if (fileInfo.isFile() && fileInfo.fileName() == QLatin1String("manifest.json"))
        return fileInfo.absolutePath();
    return path;
}

QString localizedString(const QString &extensionDirectory, const QJsonValue &value)
{
    const QString text = value.toString();
    if (!text.startsWith(QLatin1String("__MSG_"))
        || !text.endsWith(QLatin1String("__"))) {
        return text;
    }

    const QString key = text.mid(6, text.size() - 8);
    const QJsonObject root = QJsonDocument::fromJson(
                                 readFile(extensionDirectory
                                          + QStringLiteral("/manifest.json")).toUtf8())
                                 .object();
    QString locale = root.value(QStringLiteral("default_locale")).toString();
    if (locale.isEmpty())
        locale = QStringLiteral("en");

    QString message = messageForLocale(extensionDirectory, locale, key);
    if (message.isEmpty())
        message = messageForLocale(extensionDirectory, QStringLiteral("en"), key);
    return message.isEmpty() ? text : message;
}

QJsonObject manifest(const QWebEngineExtensionInfo &info)
{
    const QString extensionDirectory = directory(info);
    if (extensionDirectory.isEmpty())
        return QJsonObject();
    return QJsonDocument::fromJson(
               readFile(extensionDirectory + QStringLiteral("/manifest.json")).toUtf8())
        .object();
}

QString displayName(const QWebEngineExtensionInfo &info)
{
    const QString extensionDirectory = directory(info);
    const QJsonObject root = manifest(info);
    const QString name = localizedString(extensionDirectory,
                                         root.value(QStringLiteral("name"))).trimmed();
    if (!name.isEmpty() && !name.startsWith(QLatin1String("__MSG_")))
        return name;
    const QString fallback = info.name().trimmed();
    return fallback.isEmpty() ? info.id() : fallback;
}

QString version(const QWebEngineExtensionInfo &info)
{
    return manifest(info).value(QStringLiteral("version")).toString();
}

QString settingsUrl(const QWebEngineExtensionInfo &info)
{
    const QJsonObject root = manifest(info);
    if (root.isEmpty())
        return QString();

    QString page;
    const QJsonObject optionsUi = root.value(QStringLiteral("options_ui")).toObject();
    if (!optionsUi.isEmpty())
        page = optionsUi.value(QStringLiteral("page")).toString();
    if (page.isEmpty())
        page = root.value(QStringLiteral("options_page")).toString();
    if (page.isEmpty())
        return QString();

    while (page.startsWith(QLatin1Char('/')))
        page.remove(0, 1);

    return QStringLiteral("chrome-extension://%1/%2").arg(info.id(), page);
}



QIcon icon(const QWebEngineExtensionInfo &info)
{
    const QString extensionDirectory = directory(info);
    if (extensionDirectory.isEmpty())
        return QIcon();

    const QJsonObject root = manifest(info);
    if (root.isEmpty())
        return QIcon();

    auto bestIcon = [](const QJsonObject &icons) {
        QString best;
        int bestSize = -1;
        for (auto it = icons.constBegin(); it != icons.constEnd(); ++it) {
            bool ok = false;
            const int size = it.key().toInt(&ok);
            if (!ok)
                continue;
            // Prefer 32 px so the icon stays crisp in the 22 px buttons
            // without loading the huge 128 px artwork.
            if (best.isEmpty() || qAbs(size - 32) < qAbs(bestSize - 32)) {
                best = it.value().toString();
                bestSize = size;
            }
        }
        return best;
    };

    QString relative = bestIcon(root.value(QStringLiteral("icons")).toObject());
    if (relative.isEmpty()) {
        const QJsonObject action = root.value(QStringLiteral("action")).toObject();
        relative = bestIcon(action.value(QStringLiteral("default_icon")).toObject());
    }
    if (relative.isEmpty())
        return QIcon();

    while (relative.startsWith(QLatin1Char('/')))
        relative.remove(0, 1);

    return QIcon(QDir(extensionDirectory).filePath(relative));
}

} // namespace ExtensionUtils
