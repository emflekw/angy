#include "AdBlocker.h"

#include "Settings.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QReadLocker>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QWebEngineProfile>
#include <QWebEngineUrlRequestInfo>
#include <QWriteLocker>

#include <algorithm>
#include <utility>

namespace {

struct ListDefinition {
    const char *id;
    const char *name;
    const char *url;
};

const ListDefinition kLists[] = {
    {"ublock-filters", "uBlock filters",
     "https://raw.githubusercontent.com/uBlockOrigin/uAssets/master/filters/filters.txt"},
    {"ublock-privacy", "uBlock privacy",
     "https://raw.githubusercontent.com/uBlockOrigin/uAssets/master/filters/privacy.txt"},
    {"ublock-badware", "uBlock badware",
     "https://raw.githubusercontent.com/uBlockOrigin/uAssets/master/filters/badware.txt"},
    {"easylist", "EasyList", "https://easylist.to/easylist/easylist.txt"},
    {"easyprivacy", "EasyPrivacy", "https://easylist.to/easylist/easyprivacy.txt"},
    {"ruadlist", "RU AdList",
     "https://easylist-downloads.adblockplus.org/advblock.txt"},
    {"peter-lowe", "Peter Lowe's list",
     "https://pgl.yoyo.org/adservers/serverlist.php?hostformat=adblockplus"
     "&showintro=0&mimetype=plaintext"},
};

constexpr int kMaxGenericCosmetic = 20000;
constexpr int kMaxDomainCosmetic = 3000;

QString adBlockDirectory()
{
    QString directory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty())
        directory = QDir::homePath() + QStringLiteral("/.angy");
    directory += QStringLiteral("/adblock");
    QDir().mkpath(directory);
    return directory;
}

bool isAsciiTokenChar(QChar ch)
{
    const ushort u = ch.unicode();
    return (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z')
           || (u >= '0' && u <= '9');
}

bool isProceduralSelector(const QString &selector)
{
    static const char *const markers[] = {
        ":has-text(", ":contains(", ":xpath(", ":style(", ":remove(",
        ":upward(", ":watch-attr(", ":matches-attr(", ":matches-css(",
        ":min-text-length(", ":others(", ":if(", ":if-not(", ":matches-path(",
        ":remove-attr(", ":remove-class(", ":matches-media(", ":matches-prop(",
        ":shadow(", ":nth-ancestor(",
    };
    for (const char *marker : markers) {
        if (selector.contains(QLatin1String(marker)))
            return true;
    }
    return false;
}

} // namespace

// Classic wildcard matcher with ABP semantics: '*' matches any run, '^'
// matches a URL separator or the end of the string.
namespace {

bool globMatchImpl(const QChar *pattern, int patternSize, int patternPos,
                   const QChar *text, int textSize, int textPos, bool endAnchor,
                   int &steps)
{
    if (++steps > 50000)
        return false;

    while (patternPos < patternSize) {
        const QChar pc = pattern[patternPos];

        if (pc == QLatin1Char('*')) {
            while (patternPos + 1 < patternSize
                   && pattern[patternPos + 1] == QLatin1Char('*')) {
                ++patternPos;
            }
            if (patternPos + 1 == patternSize)
                return true; // Trailing '*' consumes the rest.

            for (int next = textPos; next <= textSize; ++next) {
                if (globMatchImpl(pattern, patternSize, patternPos + 1,
                                  text, textSize, next, endAnchor, steps)) {
                    return true;
                }
            }
            return false;
        }

        if (pc == QLatin1Char('^')) {
            if (textPos >= textSize) {
                ++patternPos;
                continue;
            }
            const QChar tc = text[textPos];
            const bool separator =
                !(tc.isLetterOrNumber() || tc == QLatin1Char('_')
                  || tc == QLatin1Char('-') || tc == QLatin1Char('.')
                  || tc == QLatin1Char('%'));
            if (separator) {
                ++textPos;
                ++patternPos;
                continue;
            }
            return false;
        }

        if (textPos >= textSize)
            return false;

        if (pc != text[textPos])
            return false;

        ++patternPos;
        ++textPos;
    }

    return !endAnchor || textPos == textSize;
}

} // namespace

AdBlocker::AdBlocker(QWebEngineProfile *profile, QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
    , m_profile(profile)
    , m_network(new QNetworkAccessManager(this))
{
    Settings &settings = Settings::instance();
    m_activeLists = settings.adBlockLists();
    for (const QString &domain : settings.adBlockWhitelist()) {
        const QString value = normalizedDomain(domain);
        if (!value.isEmpty() && !m_whitelist.contains(value))
            m_whitelist.append(value);
    }
    m_enabled.store(settings.adBlockEnabled());
    m_dnt.store(settings.doNotTrack());

    {
        QSettings store;
        m_totalRequests.store(
            store.value(QStringLiteral("browser/adBlockTotalRequests"), 0)
                .toULongLong());
        m_totalBlocked.store(
            store.value(QStringLiteral("browser/adBlockTotalBlocked"), 0)
                .toULongLong());
        m_savedTotalBlocked = m_totalBlocked.load();
        m_userCosmetic = store.value(QStringLiteral("browser/adBlockCosmeticRules"))
                             .toStringList();
    }

    auto *timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, &AdBlocker::reportBlockedCount);
    timer->start();

    reload();

    if (m_enabled.load()) {
        bool missing = false;
        for (const QString &id : std::as_const(m_activeLists)) {
            const QFileInfo info(listFilePath(id));
            if (!info.exists() || info.size() == 0) {
                missing = true;
                break;
            }
        }
        if (missing) {
            QTimer::singleShot(700, this, [this] { updateLists(true); });
        }
    }
}

AdBlocker::~AdBlocker()
{
    saveTotals();
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
    }
}

bool AdBlocker::isEnabled() const
{
    return m_enabled.load();
}

void AdBlocker::setEnabled(bool enabled)
{
    if (isEnabled() == enabled)
        return;
    m_enabled.store(enabled);
    if (enabled) {
        bool missing = false;
        for (const QString &id : std::as_const(m_activeLists)) {
            const QFileInfo info(listFilePath(id));
            if (!info.exists() || info.size() == 0) {
                missing = true;
                break;
            }
        }
        if (missing)
            updateLists(true);
    }
}

void AdBlocker::setDoNotTrack(bool enabled)
{
    m_dnt.store(enabled);
}

void AdBlocker::setWhitelist(const QStringList &domains)
{
    QStringList normalized;
    for (const QString &domain : domains) {
        const QString value = normalizedDomain(domain);
        if (!value.isEmpty() && !normalized.contains(value))
            normalized.append(value);
    }

    {
        QReadLocker locker(&m_lock);
        if (m_whitelist == normalized)
            return;
    }
    {
        QWriteLocker locker(&m_lock);
        m_whitelist = normalized;
    }
}

void AdBlocker::setActiveLists(const QStringList &listIds)
{
    if (m_activeLists == listIds)
        return;
    m_activeLists = listIds;
    reload();
    if (m_enabled.load()) {
        bool missing = false;
        for (const QString &id : std::as_const(m_activeLists)) {
            const QFileInfo info(listFilePath(id));
            if (!info.exists() || info.size() == 0) {
                missing = true;
                break;
            }
        }
        if (missing)
            updateLists(true);
    }
}

QStringList AdBlocker::listIds()
{
    QStringList ids;
    for (const ListDefinition &definition : kLists)
        ids.append(QString::fromLatin1(definition.id));
    return ids;
}

QString AdBlocker::listName(const QString &id)
{
    for (const ListDefinition &definition : kLists) {
        if (id == QLatin1String(definition.id))
            return QString::fromUtf8(definition.name);
    }
    return id;
}

QStringList AdBlocker::defaultListIds()
{
    return {QStringLiteral("ublock-filters"), QStringLiteral("easylist"),
            QStringLiteral("easyprivacy")};
}

QString AdBlocker::listFilePath(const QString &id)
{
    return QDir(adBlockDirectory()).filePath(id + QStringLiteral(".txt"));
}

QString AdBlocker::listUrl(const QString &id)
{
    for (const ListDefinition &definition : kLists) {
        if (id == QLatin1String(definition.id))
            return QString::fromLatin1(definition.url);
    }
    return QString();
}

QString AdBlocker::normalizedDomain(const QString &domain)
{
    QString value = domain.trimmed().toLower();
    if (value.isEmpty())
        return value;

    const int scheme = value.indexOf(QStringLiteral("://"));
    if (scheme >= 0)
        value = value.mid(scheme + 3);

    const int slash = value.indexOf(QLatin1Char('/'));
    if (slash >= 0)
        value.truncate(slash);

    while (value.startsWith(QLatin1Char('*')) || value.startsWith(QLatin1Char('.')))
        value.remove(0, 1);
    while (value.endsWith(QLatin1Char('.')))
        value.chop(1);

    return value;
}

QString AdBlocker::documentKey(const QUrl &url)
{
    QUrl key = url;
    key.setQuery(QString());
    key.setFragment(QString());
    key.setHost(key.host().toLower());
    return key.toString();
}

bool AdBlocker::hostMatchesDomain(const QString &host, const QString &domain)
{
    if (host.isEmpty() || domain.isEmpty())
        return false;
    if (host == domain)
        return true;
    return host.endsWith(QLatin1Char('.') + domain);
}

bool AdBlocker::isSeparator(QChar ch)
{
    return !(ch.isLetterOrNumber() || ch == QLatin1Char('_')
             || ch == QLatin1Char('-') || ch == QLatin1Char('.')
             || ch == QLatin1Char('%'));
}

bool AdBlocker::globMatches(const QString &pattern, const QString &text, int textPos,
                            bool endAnchor)
{
    int steps = 0;
    return globMatchImpl(pattern.constData(), pattern.size(), 0, text.constData(),
                         text.size(), textPos, endAnchor, steps);
}

bool AdBlocker::ruleMatches(const Rule &rule, const QUrl &url,
                            const QString &firstPartyHost, quint32 typeBit)
{
    if (!(rule.typeMask & typeBit))
        return false;

    const QString host = url.host().toLower();
    const bool sameParty = hostMatchesDomain(host, firstPartyHost)
                           || hostMatchesDomain(firstPartyHost, host);
    if (rule.party == 1 && sameParty)
        return false;
    if (rule.party == 2 && !sameParty)
        return false;

    const QString documentHost =
        firstPartyHost.isEmpty() ? host : firstPartyHost;
    if (!rule.includeDomains.isEmpty()) {
        bool matched = false;
        for (const QString &domain : rule.includeDomains) {
            if (hostMatchesDomain(documentHost, domain)
                || hostMatchesDomain(host, domain)) {
                matched = true;
                break;
            }
        }
        if (!matched)
            return false;
    }
    for (const QString &domain : rule.excludeDomains) {
        if (hostMatchesDomain(documentHost, domain)
            || hostMatchesDomain(host, domain)) {
            return false;
        }
    }

    const QString pattern = rule.pattern;
    if (pattern.isEmpty())
        return false;

    const QString urlText = url.toString().toLower();

    if (rule.domainAnchor) {
        QString text = urlText;
        const int schemeEnd = text.indexOf(QStringLiteral("://"));
        if (schemeEnd >= 0)
            text = text.mid(schemeEnd + 3);
        else if (text.startsWith(QStringLiteral("//")))
            text = text.mid(2);

        int hostEnd = text.indexOf(QLatin1Char('/'));
        const int query = text.indexOf(QLatin1Char('?'));
        const int fragment = text.indexOf(QLatin1Char('#'));
        if (hostEnd < 0 || (query >= 0 && query < hostEnd))
            hostEnd = query;
        if (hostEnd < 0 || (fragment >= 0 && fragment < hostEnd))
            hostEnd = fragment;
        if (hostEnd < 0)
            hostEnd = text.size();

        int start = 0;
        while (start <= text.size()) {
            if (globMatches(pattern, text, start, rule.endAnchor))
                return true;
            if (start >= hostEnd)
                break;
            const int dot = text.indexOf(QLatin1Char('.'), start);
            if (dot < 0 || dot >= hostEnd)
                break;
            start = dot + 1;
        }
        return false;
    }

    if (rule.startAnchor)
        return globMatches(pattern, urlText, 0, rule.endAnchor);

    const QString &text = urlText;
    for (int pos = 0; pos <= text.size(); ++pos) {
        if (globMatches(pattern, text, pos, rule.endAnchor))
            return true;
    }
    return false;
}

bool AdBlocker::regexRuleMatches(const RegexRule &rule, const QUrl &url,
                                 const QString &firstPartyHost, quint32 typeBit)
{
    if (!(rule.typeMask & typeBit))
        return false;

    const QString host = url.host().toLower();
    const bool sameParty = hostMatchesDomain(host, firstPartyHost)
                           || hostMatchesDomain(firstPartyHost, host);
    if (rule.party == 1 && sameParty)
        return false;
    if (rule.party == 2 && !sameParty)
        return false;

    const QString documentHost =
        firstPartyHost.isEmpty() ? host : firstPartyHost;
    if (!rule.includeDomains.isEmpty()) {
        bool matched = false;
        for (const QString &domain : rule.includeDomains) {
            if (hostMatchesDomain(documentHost, domain)
                || hostMatchesDomain(host, domain)) {
                matched = true;
                break;
            }
        }
        if (!matched)
            return false;
    }
    for (const QString &domain : rule.excludeDomains) {
        if (hostMatchesDomain(documentHost, domain)
            || hostMatchesDomain(host, domain)) {
            return false;
        }
    }

    return rule.regex.match(url.toString()).hasMatch();
}

void AdBlocker::parseFilterList(const QString &text, QVector<Rule> &rules,
                                QVector<RegexRule> &regexRules,
                                QVector<CosmeticRule> &cosmeticRules)
{
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (QString line : lines) {
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('!'))
            || line.startsWith(QLatin1Char('[')) || line.startsWith(QLatin1String("# "))) {
            continue;
        }

        // Cosmetic filters: domain##selector and domain#@#selector.
        int cosmeticPos = line.indexOf(QLatin1String("##"));
        int cosmeticLength = 2;
        bool cosmeticException = false;
        const int exceptionPos = line.indexOf(QLatin1String("#@#"));
        if (exceptionPos >= 0 && (cosmeticPos < 0 || exceptionPos < cosmeticPos)) {
            cosmeticPos = exceptionPos;
            cosmeticLength = 3;
            cosmeticException = true;
        }

        const bool hasOtherCosmeticMarker =
            line.contains(QLatin1String("#?#")) || line.contains(QLatin1String("#$#"))
            || line.contains(QLatin1String("#%#"));

        if (cosmeticPos >= 0 && !hasOtherCosmeticMarker) {
            const QString domainPart = line.left(cosmeticPos).trimmed();
            const QString selector =
                line.mid(cosmeticPos + cosmeticLength).trimmed();
            if (selector.isEmpty() || selector.size() > 500
                || selector.contains(QLatin1Char('{'))
                || selector.contains(QLatin1Char('}'))
                || selector.contains(QLatin1Char(';'))
                || selector.contains(QLatin1Char('\n'))
                || isProceduralSelector(selector)) {
                continue;
            }

            CosmeticRule rule;
            rule.selector = selector;
            rule.exception = cosmeticException;
            if (!domainPart.isEmpty()) {
                const QStringList domains = domainPart.split(QLatin1Char(','));
                for (const QString &domain : domains) {
                    QString value = domain.trimmed();
                    if (value.isEmpty() || value.startsWith(QLatin1Char('~')))
                        continue;
                    value = normalizedDomain(value);
                    if (!value.isEmpty())
                        rule.domains.append(value);
                }
                if (rule.domains.isEmpty())
                    continue;
            }
            cosmeticRules.append(rule);
            continue;
        }

        bool exception = false;
        if (line.startsWith(QLatin1String("@@"))) {
            exception = true;
            line.remove(0, 2);
        }

        QString pattern = line;
        QString options;
        const int dollar = line.indexOf(QLatin1Char('$'));
        if (dollar > 0) {
            pattern = line.left(dollar);
            options = line.mid(dollar + 1);
        }

        Rule rule;
        RegexRule regexRule;
        regexRule.exception = exception;
        rule.exception = exception;

        quint32 typeMask = 0;
        bool skip = false;

        if (!options.isEmpty()) {
            const QStringList optionList = options.split(QLatin1Char(','));
            for (const QString &optionRaw : optionList) {
                const QString option = optionRaw.trimmed().toLower();
                if (option.isEmpty())
                    continue;

                if (option == QLatin1String("third-party")
                    || option == QLatin1String("3p")) {
                    rule.party = 1;
                    regexRule.party = 1;
                } else if (option == QLatin1String("~third-party")
                           || option == QLatin1String("first-party")
                           || option == QLatin1String("1p")) {
                    rule.party = 2;
                    regexRule.party = 2;
                } else if (option.startsWith(QLatin1String("domain="))
                           || option.startsWith(QLatin1String("from="))) {
                    const QString value = option.mid(option.indexOf(QLatin1Char('=')) + 1);
                    for (const QString &part : value.split(QLatin1Char('|'))) {
                        QString domain = part.trimmed();
                        bool exclude = domain.startsWith(QLatin1Char('~'));
                        if (exclude)
                            domain.remove(0, 1);
                        domain = normalizedDomain(domain);
                        if (domain.isEmpty())
                            continue;
                        if (exclude) {
                            rule.excludeDomains.append(domain);
                            regexRule.excludeDomains.append(domain);
                        } else {
                            rule.includeDomains.append(domain);
                            regexRule.includeDomains.append(domain);
                        }
                    }
                } else if (option.startsWith(QLatin1String("to="))) {
                    const QString value = option.mid(3);
                    for (const QString &part : value.split(QLatin1Char('|'))) {
                        QString domain = normalizedDomain(part);
                        if (!domain.isEmpty()) {
                            rule.includeDomains.append(domain);
                            regexRule.includeDomains.append(domain);
                        }
                    }
                } else if (option == QLatin1String("script")) {
                    typeMask |= TypeScript;
                } else if (option == QLatin1String("image")) {
                    typeMask |= TypeImage;
                } else if (option == QLatin1String("stylesheet")
                           || option == QLatin1String("css")) {
                    typeMask |= TypeStylesheet;
                } else if (option == QLatin1String("font")) {
                    typeMask |= TypeFont;
                } else if (option == QLatin1String("media")) {
                    typeMask |= TypeMedia;
                } else if (option == QLatin1String("xmlhttprequest")
                           || option == QLatin1String("xhr")) {
                    typeMask |= TypeXhr;
                } else if (option == QLatin1String("subdocument")
                           || option == QLatin1String("frame")) {
                    typeMask |= TypeSubdocument;
                } else if (option == QLatin1String("document")
                           || option == QLatin1String("doc")) {
                    typeMask |= TypeDocument;
                } else if (option == QLatin1String("ping")
                           || option == QLatin1String("beacon")) {
                    typeMask |= TypePing;
                } else if (option == QLatin1String("object")) {
                    typeMask |= TypeObject;
                } else if (option == QLatin1String("websocket")) {
                    typeMask |= TypeWebSocket;
                } else if (option == QLatin1String("other")) {
                    typeMask |= TypeOther;
                } else if (option == QLatin1String("all")) {
                    typeMask = TypeAny;
                } else if (option == QLatin1String("important")
                           || option == QLatin1String("match-case")
                           || option == QLatin1String("badfilter")) {
                    // Harmless for a blocking-only engine.
                } else if (option == QLatin1String("generichide")
                           || option == QLatin1String("elemhide")
                           || option == QLatin1String("specifichide")
                           || option == QLatin1String("ghide")
                           || option == QLatin1String("ehide")
                           || option == QLatin1String("shide")) {
                    skip = true;
                    break;
                } else {
                    // redirect/removeparam/csp/denyallow/method/... cannot be
                    // represented as a plain block, so ignore the whole rule.
                    skip = true;
                    break;
                }
            }
        }

        if (skip || pattern.isEmpty())
            continue;

        rule.typeMask = typeMask == 0 ? TypeAny : typeMask;
        regexRule.typeMask = rule.typeMask;

        if (pattern.startsWith(QLatin1String("||"))) {
            rule.domainAnchor = true;
            pattern.remove(0, 2);
        } else if (pattern.startsWith(QLatin1Char('|'))) {
            rule.startAnchor = true;
            pattern.remove(0, 1);
        }
        if (pattern.endsWith(QLatin1Char('|'))) {
            rule.endAnchor = true;
            pattern.chop(1);
        }

        if (pattern.isEmpty())
            continue;

        if (pattern.size() > 2 && pattern.startsWith(QLatin1Char('/'))
            && pattern.endsWith(QLatin1Char('/'))) {
            QRegularExpression regex(
                pattern.mid(1, pattern.size() - 2),
                QRegularExpression::CaseInsensitiveOption);
            if (!regex.isValid())
                continue;
            regexRule.regex = regex;
            regexRules.append(regexRule);
            continue;
        }

        rule.pattern = pattern.toLower();

        QString tokenCandidate;
        QString current;
        for (const QChar ch : rule.pattern) {
            if (isAsciiTokenChar(ch)) {
                current.append(ch);
            } else {
                if (current.size() > tokenCandidate.size())
                    tokenCandidate = current;
                current.clear();
            }
        }
        if (current.size() > tokenCandidate.size())
            tokenCandidate = current;
        if (tokenCandidate.size() >= 3)
            rule.token = tokenCandidate;

        rules.append(rule);
    }
}

void AdBlocker::buildIndex(const QVector<Rule> &rules,
                           const QVector<RegexRule> &regexRules,
                           const QVector<CosmeticRule> &cosmeticRules)
{
    auto set = std::make_shared<RuleSet>();
    set->rules = rules;
    set->regexRules = regexRules;

    for (int i = 0; i < set->rules.size(); ++i) {
        const Rule &rule = set->rules.at(i);
        if (rule.token.size() >= 3)
            set->tokenIndex[rule.token.left(3)].append(i);
        else
            set->genericRules.append(i);
    }

    QSet<QString> genericSelectors;
    QHash<QString, QSet<QString>> domainSelectors;
    QSet<QString> genericExceptions;

    // Add all rules first, then apply #@# exceptions so list order does not
    // matter.
    for (const CosmeticRule &rule : cosmeticRules) {
        if (rule.exception)
            continue;

        if (rule.domains.isEmpty()) {
            if (genericSelectors.size() < kMaxGenericCosmetic)
                genericSelectors.insert(rule.selector);
        } else {
            for (const QString &domain : rule.domains) {
                if (domainSelectors.value(domain).size() < kMaxDomainCosmetic)
                    domainSelectors[domain].insert(rule.selector);
            }
        }
    }

    for (const CosmeticRule &rule : cosmeticRules) {
        if (!rule.exception)
            continue;
        if (rule.domains.isEmpty()) {
            genericExceptions.insert(rule.selector);
        } else {
            for (const QString &domain : rule.domains)
                domainSelectors[domain].remove(rule.selector);
        }
    }

    for (const QString &selector : genericSelectors) {
        if (!genericExceptions.contains(selector))
            set->genericCosmetic.append(selector);
    }

    for (auto it = domainSelectors.constBegin(); it != domainSelectors.constEnd(); ++it) {
        QStringList selectors;
        selectors.reserve(it.value().size());
        for (const QString &selector : it.value()) {
            if (!genericExceptions.contains(selector))
                selectors.append(selector);
        }
        if (!selectors.isEmpty())
            set->domainCosmetic.insert(it.key(), selectors);
    }

    {
        QWriteLocker locker(&m_lock);
        m_ruleSet = set;
    }
}

void AdBlocker::reload()
{
    QVector<Rule> rules;
    QVector<RegexRule> regexRules;
    QVector<CosmeticRule> cosmeticRules;

    for (const QString &id : std::as_const(m_activeLists)) {
        const QString path = listFilePath(id);
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString text = QString::fromUtf8(file.readAll());
        parseFilterList(text, rules, regexRules, cosmeticRules);
    }

    buildIndex(rules, regexRules, cosmeticRules);
    emit listsChanged();
}

void AdBlocker::updateLists(bool onlyMissing)
{
    if (m_updating || !m_network)
        return;

    m_downloadQueue.clear();
    for (const QString &id : std::as_const(m_activeLists)) {
        if (onlyMissing && QFileInfo::exists(listFilePath(id)))
            continue;
        if (!listUrl(id).isEmpty())
            m_downloadQueue.append(id);
    }

    if (m_downloadQueue.isEmpty()) {
        reload();
        return;
    }

    m_updating = true;
    m_updateAll = !onlyMissing;
    startNextDownload();
}

bool AdBlocker::isUpdating() const
{
    return m_updating;
}

void AdBlocker::startNextDownload()
{
    if (m_downloadQueue.isEmpty()) {
        m_updating = false;
        reload();
        emit statusChanged(tr("Списки фильтров обновлены"));
        return;
    }

    const QString id = m_downloadQueue.takeFirst();
    m_currentListId = id;
    QNetworkRequest request(QUrl(listUrl(id)));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) "
                                     "AppleWebKit/537.36 (KHTML, like Gecko) "
                                     "Chrome/140.0.0.0 Safari/537.36"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    emit statusChanged(tr("Загрузка списка фильтров: %1").arg(listName(id)));
    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this,
            &AdBlocker::handleDownloadFinished);
}

void AdBlocker::handleDownloadFinished()
{
    QNetworkReply *reply = m_reply;
    if (!reply)
        return;

    m_reply = nullptr;
    const QByteArray data = reply->readAll();
    const int status =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QString error = reply->errorString();
    const bool ok = reply->error() == QNetworkReply::NoError && status < 400
                    && !data.isEmpty();
    reply->deleteLater();

    if (ok && !m_currentListId.isEmpty()) {
        QSaveFile file(listFilePath(m_currentListId));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write(data);
            file.commit();
        }
    } else {
        emit statusChanged(tr("Не удалось загрузить список: %1").arg(error));
    }
    m_currentListId.clear();

    QTimer::singleShot(0, this, &AdBlocker::startNextDownload);
}

void AdBlocker::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (m_dnt.load())
        info.setHttpHeader("DNT", "1");

    if (!m_enabled.load())
        return;

    const QUrl requestUrl = info.requestUrl();
    const QString scheme = requestUrl.scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https")
        && scheme != QLatin1String("ws") && scheme != QLatin1String("wss")) {
        return;
    }

    const QString host = requestUrl.host().toLower();
    QUrl documentUrl = info.firstPartyUrl();
    if (documentUrl.isEmpty()
        || info.resourceType()
            == QWebEngineUrlRequestInfo::ResourceTypeMainFrame) {
        documentUrl = requestUrl;
    }
    const QString firstPartyHost = documentUrl.host().toLower();
    const QString docKey = documentKey(documentUrl);

    {
        QMutexLocker locker(&m_statsLock);
        PageCounters &counters = m_pageCounters[docKey];
        counters.lastSeen = ++m_statsTick;
        counters.requests++;
        counters.hosts.insert(host, counters.hosts.value(host) + 1);
        if (m_pageCounters.size() > 400)
            prunePageCounters();
    }
    m_totalRequests.fetch_add(1, std::memory_order_relaxed);

    std::shared_ptr<const RuleSet> ruleSet;
    QStringList whitelist;
    {
        QReadLocker locker(&m_lock);
        ruleSet = m_ruleSet;
        whitelist = m_whitelist;
    }
    if (!ruleSet)
        return;

    for (const QString &domain : std::as_const(whitelist)) {
        if (hostMatchesDomain(host, domain)
            || hostMatchesDomain(firstPartyHost, domain)) {
            return;
        }
    }

    quint32 typeBit = TypeOther;
    switch (info.resourceType()) {
    case QWebEngineUrlRequestInfo::ResourceTypeMainFrame:
        typeBit = TypeDocument;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeSubFrame:
        typeBit = TypeSubdocument;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeStylesheet:
        typeBit = TypeStylesheet;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeScript:
        typeBit = TypeScript;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeImage:
        typeBit = TypeImage;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeFontResource:
        typeBit = TypeFont;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeMedia:
        typeBit = TypeMedia;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeXhr:
        typeBit = TypeXhr;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypePing:
        typeBit = TypePing;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeObject:
        typeBit = TypeObject;
        break;
    case QWebEngineUrlRequestInfo::ResourceTypeWebSocket:
        typeBit = TypeWebSocket;
        break;
    default:
        typeBit = TypeOther;
        break;
    }

    const QString url = requestUrl.toString();
    bool blocked = false;
    bool exception = false;

    QSet<int> seen;
    const auto evaluate = [&](int index) {
        if (seen.contains(index))
            return;
        seen.insert(index);
        const Rule &rule = ruleSet->rules.at(index);
        if (!ruleMatches(rule, requestUrl, firstPartyHost, typeBit))
            return;
        if (rule.exception) {
            exception = true;
        } else {
            blocked = true;
        }
    };

    // Candidate network rules are indexed by the first three characters of
    // their longest literal token; scan all 3-char windows of the URL tokens.
    const QString lowerUrl = url.toLower();
    QSet<QString> keys;
    QString token;
    const auto addTokenKey = [&keys](const QString &value) {
        if (value.size() >= 3)
            keys.insert(value.left(3));
    };
    for (const QChar ch : lowerUrl) {
        if (isAsciiTokenChar(ch)) {
            token.append(ch);
        } else {
            addTokenKey(token);
            token.clear();
        }
        if (exception && blocked)
            break;
    }
    addTokenKey(token);

    for (const QString &key : std::as_const(keys)) {
        const auto it = ruleSet->tokenIndex.constFind(key);
        if (it == ruleSet->tokenIndex.constEnd())
            continue;
        for (int index : it.value()) {
            evaluate(index);
            if (exception && blocked)
                break;
        }
        if (exception && blocked)
            break;
    }

    if (!(exception && blocked)) {
        for (int index : ruleSet->genericRules) {
            evaluate(index);
            if (exception && blocked)
                break;
        }
    }

    for (const RegexRule &rule : ruleSet->regexRules) {
        if (regexRuleMatches(rule, requestUrl, firstPartyHost, typeBit)) {
            if (rule.exception)
                exception = true;
            else
                blocked = true;
        }
        if (exception && blocked)
            break;
    }

    if (blocked && !exception) {
        info.block(true);
        m_blockedCount.ref();
        m_totalBlocked.fetch_add(1, std::memory_order_relaxed);
        QMutexLocker locker(&m_statsLock);
        auto it = m_pageCounters.find(docKey);
        if (it != m_pageCounters.end()) {
            it->blocked++;
            it->blockedHosts.insert(host, it->blockedHosts.value(host) + 1);
        }
    }
}

QString AdBlocker::cosmeticCssForUrl(const QUrl &url) const
{
    if (!m_enabled.load())
        return QString();

    const QString host = url.host().toLower();
    if (host.isEmpty())
        return QString();

    std::shared_ptr<const RuleSet> ruleSet;
    QStringList whitelist;
    QStringList userCosmetic;
    {
        QReadLocker locker(&m_lock);
        ruleSet = m_ruleSet;
        whitelist = m_whitelist;
        userCosmetic = m_userCosmetic;
    }
    if (!ruleSet)
        return QString();

    for (const QString &domain : std::as_const(whitelist)) {
        if (hostMatchesDomain(host, domain))
            return QString();
    }

    QStringList selectors = ruleSet->genericCosmetic;

    // Rules created with the element picker ("host##selector").
    for (const QString &entry : std::as_const(userCosmetic)) {
        const int separator = entry.indexOf(QStringLiteral("##"));
        if (separator <= 0)
            continue;
        if (hostMatchesDomain(host, entry.left(separator)))
            selectors.append(entry.mid(separator + 2));
    }

    QString suffix = host;
    while (!suffix.isEmpty()) {
        const auto it = ruleSet->domainCosmetic.constFind(suffix);
        if (it != ruleSet->domainCosmetic.constEnd())
            selectors.append(it.value());

        const int dot = suffix.indexOf(QLatin1Char('.'));
        if (dot < 0)
            break;
        suffix = suffix.mid(dot + 1);
    }

    if (selectors.isEmpty())
        return QString();

    // Deduplicate while preserving order.
    QSet<QString> seen;
    QStringList unique;
    unique.reserve(selectors.size());
    for (const QString &selector : std::as_const(selectors)) {
        if (!seen.contains(selector)) {
            seen.insert(selector);
            unique.append(selector);
        }
    }

    QString css = unique.join(QStringLiteral(",\n"));
    css += QStringLiteral(" { display: none !important; }");
    return css;
}

bool AdBlocker::isSiteEnabled(const QString &host) const
{
    if (host.isEmpty())
        return true;
    QReadLocker locker(&m_lock);
    for (const QString &domain : m_whitelist) {
        if (hostMatchesDomain(host.toLower(), domain))
            return false;
    }
    return true;
}

void AdBlocker::addCosmeticFilter(const QString &host, const QString &selector)
{
    const QString normalizedHost = normalizedDomain(host);
    const QString normalizedSelector = selector.trimmed();
    if (normalizedHost.isEmpty() || normalizedSelector.isEmpty())
        return;

    const QString entry =
        normalizedHost + QStringLiteral("##") + normalizedSelector;
    {
        QWriteLocker locker(&m_lock);
        if (m_userCosmetic.contains(entry))
            return;
        m_userCosmetic.append(entry);
    }

    QSettings store;
    QStringList rules =
        store.value(QStringLiteral("browser/adBlockCosmeticRules")).toStringList();
    if (!rules.contains(entry)) {
        rules.append(entry);
        store.setValue(QStringLiteral("browser/adBlockCosmeticRules"), rules);
    }
}

AdBlocker::PageReport AdBlocker::pageReport(const QUrl &url) const
{
    PageReport report;
    report.host = url.host().toLower();
    report.globalEnabled = m_enabled.load();
    report.siteEnabled = isSiteEnabled(report.host);
    report.totalRequests = m_totalRequests.load(std::memory_order_relaxed);
    report.totalBlocked = m_totalBlocked.load(std::memory_order_relaxed);

    PageCounters counters;
    bool found = false;
    const QString key = documentKey(url);
    {
        QMutexLocker locker(&m_statsLock);
        const auto it = m_pageCounters.constFind(key);
        if (it != m_pageCounters.constEnd()) {
            counters = it.value();
            found = true;
        } else if (!report.host.isEmpty()) {
            // Fall back to every document of the same host (redirects, SPA
            // navigations) so the panel is not empty after a redirect.
            for (auto i = m_pageCounters.constBegin();
                 i != m_pageCounters.constEnd(); ++i) {
                const QUrl document(i.key());
                if (document.host().compare(report.host, Qt::CaseInsensitive) != 0)
                    continue;
                found = true;
                counters.requests += i->requests;
                counters.blocked += i->blocked;
                for (auto h = i->hosts.constBegin(); h != i->hosts.constEnd(); ++h)
                    counters.hosts[h.key()] += h.value();
                for (auto h = i->blockedHosts.constBegin();
                     h != i->blockedHosts.constEnd(); ++h) {
                    counters.blockedHosts[h.key()] += h.value();
                }
            }
        }
    }

    if (found) {
        report.requests = int(counters.requests);
        report.blocked = int(counters.blocked);
        report.domains = counters.hosts.size();
        report.blockedDomains = counters.blockedHosts.size();
        report.blockedHosts.reserve(counters.blockedHosts.size());
        for (auto it = counters.blockedHosts.constBegin();
             it != counters.blockedHosts.constEnd(); ++it) {
            report.blockedHosts.append({it.key(), int(it.value())});
        }
        std::sort(report.blockedHosts.begin(), report.blockedHosts.end(),
                  [](const QPair<QString, int> &left,
                     const QPair<QString, int> &right) {
                      if (left.second != right.second)
                          return left.second > right.second;
                      return left.first < right.first;
                  });
    }
    return report;
}

void AdBlocker::saveTotals()
{
    const quint64 totalBlocked = m_totalBlocked.load(std::memory_order_relaxed);
    if (totalBlocked == m_savedTotalBlocked)
        return;
    m_savedTotalBlocked = totalBlocked;
    QSettings store;
    store.setValue(QStringLiteral("browser/adBlockTotalRequests"),
                   QVariant::fromValue(m_totalRequests.load(
                       std::memory_order_relaxed)));
    store.setValue(QStringLiteral("browser/adBlockTotalBlocked"),
                   QVariant::fromValue(totalBlocked));
}

void AdBlocker::prunePageCounters()
{
    // Called with m_statsLock held.
    if (m_pageCounters.size() <= 400)
        return;
    QList<QPair<quint64, QString>> entries;
    entries.reserve(m_pageCounters.size());
    for (auto it = m_pageCounters.constBegin(); it != m_pageCounters.constEnd();
         ++it) {
        entries.append({it->lastSeen, it.key()});
    }
    std::sort(entries.begin(), entries.end(),
              [](const QPair<quint64, QString> &left,
                 const QPair<quint64, QString> &right) {
                  return left.first < right.first;
              });
    const int remove = entries.size() - 300;
    for (int i = 0; i < remove; ++i)
        m_pageCounters.remove(entries.at(i).second);
}

int AdBlocker::blockedCount() const
{
    return m_blockedCount.loadAcquire();
}

void AdBlocker::resetBlockedCount()
{
    m_blockedCount.storeRelease(0);
    m_reportedCount = 0;
    emit blockedCountChanged(0);
}

void AdBlocker::reportBlockedCount()
{
    const int count = m_blockedCount.loadAcquire();
    if (count != m_reportedCount) {
        m_reportedCount = count;
        emit blockedCountChanged(count);
    }
    saveTotals();
}
