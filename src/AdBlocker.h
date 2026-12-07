#ifndef ADBLOCKER_H
#define ADBLOCKER_H

#include <QAtomicInt>
#include <QHash>
#include <QMutex>
#include <QObject>
#include <QPair>
#include <QReadWriteLock>
#include <QRegularExpression>
#include <QStringList>
#include <QWebEngineUrlRequestInterceptor>

#include <atomic>
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;
class QUrl;
class QWebEngineProfile;
class QWebEngineUrlRequestInfo;

// Content blocker modelled after uBlock Origin: it consumes the same ABP/uBO
// filter lists, supports network rules, exceptions, domain/type options,
// cosmetic element hiding and a per-site whitelist.
class AdBlocker : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT

public:
    explicit AdBlocker(QWebEngineProfile *profile, QObject *parent = nullptr);
    ~AdBlocker() override;

    bool isEnabled() const;
    void setEnabled(bool enabled);
    void setDoNotTrack(bool enabled);

    void setWhitelist(const QStringList &domains);
    void setActiveLists(const QStringList &listIds);

    void reload();
    void updateLists(bool onlyMissing = false);
    bool isUpdating() const;

    int blockedCount() const;
    void resetBlockedCount();

    // Per-page statistics for the toolbar panel.  Counters are collected in
    // interceptRequest() on the IO thread and read here on the GUI thread.
    struct PageReport {
        QString host;
        int requests = 0;
        int blocked = 0;
        int domains = 0;
        int blockedDomains = 0;
        QList<QPair<QString, int>> blockedHosts;
        bool siteEnabled = true;
        bool globalEnabled = true;
        quint64 totalRequests = 0;
        quint64 totalBlocked = 0;

        int percent() const
        {
            return requests > 0 ? qRound(100.0 * blocked / requests) : 0;
        }
        int totalPercent() const
        {
            return totalRequests > 0
                ? qRound(100.0 * double(totalBlocked) / double(totalRequests))
                : 0;
        }
    };
    PageReport pageReport(const QUrl &url) const;
    bool isSiteEnabled(const QString &host) const;

    // Cosmetic rules created from the element picker ("Block element").
    void addCosmeticFilter(const QString &host, const QString &selector);

    QString cosmeticCssForUrl(const QUrl &url) const;

    static QStringList listIds();
    static QString listName(const QString &id);
    static QStringList defaultListIds();

signals:
    void statusChanged(const QString &message);
    void listsChanged();
    void blockedCountChanged(int count);

protected:
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

private:
    enum ResourceBit : quint32 {
        TypeDocument = 1u << 0,
        TypeSubdocument = 1u << 1,
        TypeStylesheet = 1u << 2,
        TypeScript = 1u << 3,
        TypeImage = 1u << 4,
        TypeFont = 1u << 5,
        TypeMedia = 1u << 6,
        TypeXhr = 1u << 7,
        TypePing = 1u << 8,
        TypeObject = 1u << 9,
        TypeWebSocket = 1u << 10,
        TypeOther = 1u << 11,
        TypeAny = 0xffffffffu
    };

    struct Rule {
        QString pattern;
        QString token;
        bool domainAnchor = false;
        bool startAnchor = false;
        bool endAnchor = false;
        bool exception = false;
        quint32 typeMask = TypeAny;
        int party = 0; // 0 = any, 1 = third-party, 2 = first-party
        QStringList includeDomains;
        QStringList excludeDomains;
    };

    struct RegexRule {
        QRegularExpression regex;
        bool exception = false;
        quint32 typeMask = TypeAny;
        int party = 0;
        QStringList includeDomains;
        QStringList excludeDomains;
    };

    struct RuleSet {
        QVector<Rule> rules;
        QVector<RegexRule> regexRules;
        QHash<QString, QVector<int>> tokenIndex;
        QVector<int> genericRules;
        QStringList genericCosmetic;
        QHash<QString, QStringList> domainCosmetic;
    };

    struct CosmeticRule {
        QStringList domains;
        QString selector;
        bool exception = false;
    };

    static QString listFilePath(const QString &id);
    static QString listUrl(const QString &id);
    static QString documentKey(const QUrl &url);
    static QString normalizedDomain(const QString &domain);
    static bool hostMatchesDomain(const QString &host, const QString &domain);
    static bool isSeparator(QChar ch);
    static bool globMatches(const QString &pattern, const QString &text, int textPos,
                            bool endAnchor);
    static bool ruleMatches(const Rule &rule, const QUrl &url,
                            const QString &firstPartyHost, quint32 typeBit);
    static bool regexRuleMatches(const RegexRule &rule, const QUrl &url,
                                 const QString &firstPartyHost, quint32 typeBit);

    void parseFilterList(const QString &text, QVector<Rule> &rules,
                         QVector<RegexRule> &regexRules,
                         QVector<CosmeticRule> &cosmeticRules);
    void buildIndex(const QVector<Rule> &rules, const QVector<RegexRule> &regexRules,
                    const QVector<CosmeticRule> &cosmeticRules);
    void startNextDownload();
    void handleDownloadFinished();
    void reportBlockedCount();
    void saveTotals();
    void prunePageCounters();

    struct PageCounters {
        quint32 requests = 0;
        quint32 blocked = 0;
        QHash<QString, quint32> hosts;
        QHash<QString, quint32> blockedHosts;
        quint64 lastSeen = 0;
    };

    QWebEngineProfile *m_profile = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;

    mutable QReadWriteLock m_lock;
    std::shared_ptr<const RuleSet> m_ruleSet;
    QStringList m_whitelist;
    QStringList m_activeLists;
    std::atomic_bool m_enabled{true};
    std::atomic_bool m_dnt{false};

    QAtomicInt m_blockedCount{0};
    int m_reportedCount = 0;

    mutable QMutex m_statsLock;
    QHash<QString, PageCounters> m_pageCounters;
    quint64 m_statsTick = 0;
    std::atomic<quint64> m_totalRequests{0};
    std::atomic<quint64> m_totalBlocked{0};
    quint64 m_savedTotalBlocked = 0;
    QStringList m_userCosmetic;

    QStringList m_downloadQueue;
    QString m_currentListId;
    bool m_updateAll = false;
    bool m_updating = false;
};

#endif // ADBLOCKER_H
