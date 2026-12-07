#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>

// Single source of truth for user preferences. Values are stored with
// QSettings (organization/application name are set in main.cpp).
class Settings : public QObject
{
    Q_OBJECT

public:
    enum class SearchEngine {
        DuckDuckGo = 0,
        Google,
        Yandex,
        Bing
    };
    Q_ENUM(SearchEngine)

    enum class StartupMode {
        NewTab = 0,
        HomePage,
        RestoreSession
    };
    Q_ENUM(StartupMode)

    enum class Theme {
        Dark = 0,
        Light,
        System
    };
    Q_ENUM(Theme)

    static Settings &instance();

    SearchEngine searchEngine() const;
    void setSearchEngine(SearchEngine engine);
    QString searchUrl(const QString &query) const;
    static QString searchEngineName(SearchEngine engine);

    QString homePage() const;
    void setHomePage(const QString &url);

    StartupMode startupMode() const;
    void setStartupMode(StartupMode mode);

    QString downloadDirectory() const;
    void setDownloadDirectory(const QString &path);

    bool showStatusBar() const;
    void setShowStatusBar(bool show);

    Theme theme() const;
    void setTheme(Theme theme);
    bool useDarkTheme() const;

    bool doNotTrack() const;
    void setDoNotTrack(bool enabled);

    bool blockThirdPartyCookies() const;
    void setBlockThirdPartyCookies(bool enabled);

    bool adBlockEnabled() const;
    void setAdBlockEnabled(bool enabled);

    QStringList adBlockLists() const;
    void setAdBlockLists(const QStringList &lists);

    QStringList adBlockWhitelist() const;
    void setAdBlockWhitelist(const QStringList &domains);

    bool preinstallUblockLite() const;
    void setPreinstallUblockLite(bool enabled);

    bool ublockLiteAttempted() const;
    void setUblockLiteAttempted(bool attempted);

    QStringList pinnedExtensions() const;
    void setPinnedExtensions(const QStringList &ids);
    bool isExtensionPinned(const QString &id) const;
    void setExtensionPinned(const QString &id, bool pinned);

    void sync();
    void commit();

signals:
    void changed();

private:
    explicit Settings(QObject *parent = nullptr);

    QSettings m_settings;
};

#endif // SETTINGS_H
