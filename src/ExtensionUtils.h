#ifndef EXTENSIONUTILS_H
#define EXTENSIONUTILS_H

#include <QIcon>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

class QWebEngineExtensionInfo;

namespace ExtensionUtils {

// Directory that contains manifest.json for an installed/loaded extension.
QString directory(const QWebEngineExtensionInfo &info);

// Resolves Chrome i18n placeholders such as __MSG_extName__ using the
// extension's _locales directory.
QString localizedString(const QString &extensionDirectory, const QJsonValue &value);

QJsonObject manifest(const QWebEngineExtensionInfo &info);

QString displayName(const QWebEngineExtensionInfo &info);
QString version(const QWebEngineExtensionInfo &info);

// chrome-extension:// URL of the options page. Empty when the extension has
// no options page (an action popup is not a settings page).
QString settingsUrl(const QWebEngineExtensionInfo &info);

QIcon icon(const QWebEngineExtensionInfo &info);

} // namespace ExtensionUtils

#endif // EXTENSIONUTILS_H
