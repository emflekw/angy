#include "Settings.h"

#include <QGuiApplication>
#include <QStyleHints>
#include <QUrl>

namespace {

QString normalizedHomePage(const QString &value)
{
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty())
        return QStringLiteral("https://duckduckgo.com/");
    return trimmed;
}

} // namespace

Settings::Settings(QObject *parent)
    : QObject(parent)
{
}

Settings &Settings::instance()
{
    static Settings settings;
    return settings;
}

Settings::SearchEngine Settings::searchEngine() const
{
    const int value = m_settings.value(QStringLiteral("browser/searchEngine"),
                                       int(SearchEngine::DuckDuckGo))
                          .toInt();
    if (value < int(SearchEngine::DuckDuckGo) || value > int(SearchEngine::Bing))
        return SearchEngine::DuckDuckGo;
    return static_cast<SearchEngine>(value);
}

void Settings::setSearchEngine(SearchEngine engine)
{
    if (searchEngine() == engine)
        return;
    m_settings.setValue(QStringLiteral("browser/searchEngine"), int(engine));
    emit changed();
}

QString Settings::searchUrl(const QString &query) const
{
    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(query));
    switch (searchEngine()) {
    case SearchEngine::Google:
        return QStringLiteral("https://www.google.com/search?q=%1").arg(encoded);
    case SearchEngine::Yandex:
        return QStringLiteral("https://yandex.ru/search/?text=%1").arg(encoded);
    case SearchEngine::Bing:
        return QStringLiteral("https://www.bing.com/search?q=%1").arg(encoded);
    case SearchEngine::DuckDuckGo:
    default:
        return QStringLiteral("https://duckduckgo.com/?q=%1").arg(encoded);
    }
}

QString Settings::searchEngineName(SearchEngine engine)
{
    switch (engine) {
    case SearchEngine::Google:
        return QStringLiteral("Google");
    case SearchEngine::Yandex:
        return QStringLiteral("Яндекс");
    case SearchEngine::Bing:
        return QStringLiteral("Bing");
    case SearchEngine::DuckDuckGo:
    default:
        return QStringLiteral("DuckDuckGo");
    }
}

QString Settings::homePage() const
{
    return normalizedHomePage(
        m_settings.value(QStringLiteral("browser/homePage"),
                         QStringLiteral("https://duckduckgo.com/"))
            .toString());
}

void Settings::setHomePage(const QString &url)
{
    const QString normalized = normalizedHomePage(url);
    if (homePage() == normalized)
        return;
    m_settings.setValue(QStringLiteral("browser/homePage"), normalized);
    emit changed();
}

Settings::StartupMode Settings::startupMode() const
{
    const int value = m_settings.value(QStringLiteral("browser/startupMode"),
                                       int(StartupMode::NewTab))
                          .toInt();
    if (value < int(StartupMode::NewTab) || value > int(StartupMode::RestoreSession))
        return StartupMode::NewTab;
    return static_cast<StartupMode>(value);
}

void Settings::setStartupMode(StartupMode mode)
{
    if (startupMode() == mode)
        return;
    m_settings.setValue(QStringLiteral("browser/startupMode"), int(mode));
    emit changed();
}

QString Settings::downloadDirectory() const
{
    return m_settings.value(QStringLiteral("browser/downloadDirectory")).toString();
}

void Settings::setDownloadDirectory(const QString &path)
{
    if (downloadDirectory() == path)
        return;
    m_settings.setValue(QStringLiteral("browser/downloadDirectory"), path);
    emit changed();
}

bool Settings::showStatusBar() const
{
    return m_settings.value(QStringLiteral("browser/showStatusBar"), true).toBool();
}

void Settings::setShowStatusBar(bool show)
{
    if (showStatusBar() == show)
        return;
    m_settings.setValue(QStringLiteral("browser/showStatusBar"), show);
    emit changed();
}

Settings::Theme Settings::theme() const
{
    const int value = m_settings.value(QStringLiteral("browser/theme"),
                                       int(Theme::Dark))
                          .toInt();
    if (value < int(Theme::Dark) || value > int(Theme::System))
        return Theme::Dark;
    return static_cast<Theme>(value);
}

void Settings::setTheme(Theme theme)
{
    if (this->theme() == theme)
        return;
    m_settings.setValue(QStringLiteral("browser/theme"), int(theme));
    emit changed();
}

bool Settings::useDarkTheme() const
{
    switch (theme()) {
    case Theme::Light:
        return false;
    case Theme::Dark:
        return true;
    case Theme::System:
        return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    }
    return true;
}

bool Settings::doNotTrack() const
{
    return m_settings.value(QStringLiteral("browser/doNotTrack"), false).toBool();
}

void Settings::setDoNotTrack(bool enabled)
{
    if (doNotTrack() == enabled)
        return;
    m_settings.setValue(QStringLiteral("browser/doNotTrack"), enabled);
    emit changed();
}

bool Settings::blockThirdPartyCookies() const
{
    return m_settings.value(QStringLiteral("browser/blockThirdPartyCookies"), false)
        .toBool();
}

void Settings::setBlockThirdPartyCookies(bool enabled)
{
    if (blockThirdPartyCookies() == enabled)
        return;
    m_settings.setValue(QStringLiteral("browser/blockThirdPartyCookies"), enabled);
    emit changed();
}

bool Settings::adBlockEnabled() const
{
    return m_settings.value(QStringLiteral("browser/adBlockEnabled"), true).toBool();
}

void Settings::setAdBlockEnabled(bool enabled)
{
    if (adBlockEnabled() == enabled)
        return;
    m_settings.setValue(QStringLiteral("browser/adBlockEnabled"), enabled);
    emit changed();
}

QStringList Settings::adBlockLists() const
{
    const QStringList defaults = {
        QStringLiteral("ublock-filters"),
        QStringLiteral("easylist"),
        QStringLiteral("easyprivacy")
    };

    if (!m_settings.contains(QStringLiteral("browser/adBlockLists")))
        return defaults;
    return m_settings.value(QStringLiteral("browser/adBlockLists")).toStringList();
}

void Settings::setAdBlockLists(const QStringList &lists)
{
    if (adBlockLists() == lists)
        return;
    m_settings.setValue(QStringLiteral("browser/adBlockLists"), lists);
    emit changed();
}

QStringList Settings::adBlockWhitelist() const
{
    return m_settings.value(QStringLiteral("browser/adBlockWhitelist")).toStringList();
}

void Settings::setAdBlockWhitelist(const QStringList &domains)
{
    if (adBlockWhitelist() == domains)
        return;
    m_settings.setValue(QStringLiteral("browser/adBlockWhitelist"), domains);
    emit changed();
}

bool Settings::preinstallUblockLite() const
{
    return m_settings.value(QStringLiteral("browser/preinstallUblockLite"), true).toBool();
}

void Settings::setPreinstallUblockLite(bool enabled)
{
    if (preinstallUblockLite() == enabled)
        return;
    m_settings.setValue(QStringLiteral("browser/preinstallUblockLite"), enabled);
    emit changed();
}

bool Settings::ublockLiteAttempted() const
{
    return m_settings.value(QStringLiteral("browser/ublockLiteAttempted"), false).toBool();
}

void Settings::setUblockLiteAttempted(bool attempted)
{
    m_settings.setValue(QStringLiteral("browser/ublockLiteAttempted"), attempted);
}

QStringList Settings::pinnedExtensions() const
{
    return m_settings.value(QStringLiteral("extensions/pinned")).toStringList();
}

void Settings::setPinnedExtensions(const QStringList &ids)
{
    if (pinnedExtensions() == ids)
        return;
    m_settings.setValue(QStringLiteral("extensions/pinned"), ids);
    emit changed();
}

bool Settings::isExtensionPinned(const QString &id) const
{
    return !id.isEmpty() && pinnedExtensions().contains(id);
}

void Settings::setExtensionPinned(const QString &id, bool pinned)
{
    if (id.isEmpty())
        return;

    QStringList ids = pinnedExtensions();
    const bool contains = ids.contains(id);
    if (pinned == contains)
        return;

    if (pinned)
        ids.append(id);
    else
        ids.removeAll(id);
    setPinnedExtensions(ids);
}

void Settings::sync()
{
    m_settings.sync();
}

void Settings::commit()
{
    m_settings.sync();
    emit changed();
}
