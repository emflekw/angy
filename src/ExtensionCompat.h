#ifndef EXTENSIONCOMPAT_H
#define EXTENSIONCOMPAT_H

#include <QWebEngineScript>

class QString;

namespace ExtensionCompat {

// Registers chrome-extension:// with Qt WebEngine. Must be called before
// QApplication (and therefore before any QWebEngineProfile) is created.
void registerScheme();

// DocumentCreation script for extension pages. It supplies chrome.i18n
// messages (Qt returns empty strings) and a few missing page-level APIs.
QWebEngineScript pageCompatScript();

// Rewrites an unpacked MV3 extension so that its service worker first loads
// Angy's compatibility shim. Returns true when files were changed.
bool prepareExtensionDirectory(const QString &directory);

// Applies prepareExtensionDirectory() to every extension below installPath.
// Returns the number of changed extensions.
int prepareInstalledExtensions(const QString &installPath);

} // namespace ExtensionCompat

#endif // EXTENSIONCOMPAT_H
