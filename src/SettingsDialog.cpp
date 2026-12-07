#include "SettingsDialog.h"

#include "FunMode.h"
#include "Settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

#include <utility>

namespace {

void addComboItem(QComboBox *combo, const QString &text, int value)
{
    combo->addItem(text, value);
}

void selectComboValue(QComboBox *combo, int value)
{
    const int index = combo->findData(value);
    if (index >= 0)
        combo->setCurrentIndex(index);
}

QLabel *hintLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral("color: palette(mid);"));
    return label;
}

} // namespace

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Настройки Angy"));
    resize(660, 560);

    auto *layout = new QVBoxLayout(this);

    auto *tabs = new QTabWidget(this);
    m_tabs = tabs;
    tabs->addTab(buildGeneralPage(), tr("Общие"));
    tabs->addTab(buildAppearancePage(), tr("Внешний вид"));
    tabs->addTab(buildPrivacyPage(), tr("Приватность"));
#ifndef ANGY_NO_EXTENSIONS
    tabs->addTab(buildExtensionsPage(), tr("Расширения"));
#endif
    tabs->addTab(buildFunPage(), tr("Смешнявки"));
    layout->addWidget(tabs, 1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save
                                             | QDialogButtonBox::Cancel,
                                         this);
    if (QPushButton *save = buttons->button(QDialogButtonBox::Save))
        save->setText(tr("Сохранить"));
    if (QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(tr("Отмена"));
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    loadFromSettings();
}

QWidget *SettingsDialog::buildGeneralPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;

    m_searchEngine = new QComboBox(page);
    addComboItem(m_searchEngine, tr("DuckDuckGo"),
                 int(Settings::SearchEngine::DuckDuckGo));
    addComboItem(m_searchEngine, tr("Google"), int(Settings::SearchEngine::Google));
    addComboItem(m_searchEngine, tr("Яндекс"), int(Settings::SearchEngine::Yandex));
    addComboItem(m_searchEngine, tr("Bing"), int(Settings::SearchEngine::Bing));
    form->addRow(tr("Поисковая система:"), m_searchEngine);

    m_homePage = new QLineEdit(page);
    m_homePage->setPlaceholderText(QStringLiteral("https://duckduckgo.com/"));
    form->addRow(tr("Домашняя страница:"), m_homePage);

    m_startupMode = new QComboBox(page);
    addComboItem(m_startupMode, tr("Новая вкладка"),
                 int(Settings::StartupMode::NewTab));
    addComboItem(m_startupMode, tr("Домашняя страница"),
                 int(Settings::StartupMode::HomePage));
    addComboItem(m_startupMode, tr("Восстановить вкладки"),
                 int(Settings::StartupMode::RestoreSession));
    form->addRow(tr("При запуске:"), m_startupMode);

    auto *downloadRow = new QWidget(page);
    auto *downloadLayout = new QHBoxLayout(downloadRow);
    downloadLayout->setContentsMargins(0, 0, 0, 0);
    m_downloadDirectory = new QLineEdit(downloadRow);
    m_downloadDirectory->setPlaceholderText(tr("Стандартная папка загрузок"));
    auto *browse = new QPushButton(tr("Обзор…"), downloadRow);
    downloadLayout->addWidget(m_downloadDirectory, 1);
    downloadLayout->addWidget(browse);
    connect(browse, &QPushButton::clicked, this,
            &SettingsDialog::browseDownloadDirectory);
    form->addRow(tr("Папка загрузок:"), downloadRow);

    layout->addLayout(form);

    m_showStatusBar = new QCheckBox(tr("Показывать строку состояния"), page);
    layout->addWidget(m_showStatusBar);

    layout->addWidget(hintLabel(
        tr("Поисковая система используется, когда в адресной строке введён "
           "не адрес, а поисковый запрос. «Восстановить вкладки» вернёт "
           "страницы, открытые при прошлом закрытии Angy.")));
    layout->addStretch(1);
    return page;
}

QWidget *SettingsDialog::buildAppearancePage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;

    m_theme = new QComboBox(page);
    addComboItem(m_theme, tr("Тёмная"), int(Settings::Theme::Dark));
    addComboItem(m_theme, tr("Светлая"), int(Settings::Theme::Light));
    addComboItem(m_theme, tr("Как в системе"), int(Settings::Theme::System));
    form->addRow(tr("Тема оформления:"), m_theme);

    layout->addLayout(form);
    layout->addWidget(hintLabel(
        tr("Компактная панель вкладок и адресной строки сохраняется во всех "
           "темах. Тема применяется сразу после нажатия «Сохранить».")));
    layout->addStretch(1);
    return page;
}

QWidget *SettingsDialog::buildPrivacyPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);

    m_doNotTrack = new QCheckBox(
        tr("Отправлять заголовок Do Not Track (DNT)"), page);
    m_thirdPartyCookies = new QCheckBox(
        tr("Блокировать сторонние куки"), page);
    layout->addWidget(m_doNotTrack);
    layout->addWidget(m_thirdPartyCookies);
    layout->addWidget(hintLabel(
        tr("Блокировка сторонних куки может нарушить вход через некоторые "
           "сервисы. Куки посещаемых сайтов при этом сохраняются.")));

    auto *clearGroup = new QGroupBox(tr("Очистка данных"), page);
    auto *clearLayout = new QVBoxLayout(clearGroup);
    auto *cacheButton = new QPushButton(tr("Очистить кэш"), clearGroup);
    auto *cookiesButton = new QPushButton(tr("Удалить все куки"), clearGroup);
    auto *historyButton = new QPushButton(tr("Очистить историю"), clearGroup);
    clearLayout->addWidget(cacheButton);
    clearLayout->addWidget(cookiesButton);
    clearLayout->addWidget(historyButton);
    connect(cacheButton, &QPushButton::clicked, this,
            &SettingsDialog::clearCacheRequested);
    connect(cookiesButton, &QPushButton::clicked, this,
            &SettingsDialog::clearCookiesRequested);
    connect(historyButton, &QPushButton::clicked, this,
            &SettingsDialog::clearHistoryRequested);
    layout->addWidget(clearGroup);
    layout->addWidget(hintLabel(
        tr("Удаление куки завершит активные сессии на сайтах. История Angy "
           "хранится отдельно от истории Chromium.")));
    layout->addStretch(1);
    return page;
}

#ifndef ANGY_NO_EXTENSIONS
QWidget *SettingsDialog::buildExtensionsPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);

    m_preinstallUblockLite = new QCheckBox(
        tr("Установить uBlock Origin Lite при первом запуске"), page);
    layout->addWidget(m_preinstallUblockLite);
    layout->addWidget(hintLabel(
        tr("uBlock Origin Lite — официальная версия uBlock Origin для "
           "Manifest V3. Она работает в Qt WebEngine, в отличие от "
           "классического uBlock Origin (Manifest V2).")));

    auto *openButton = new QPushButton(tr("Управление расширениями…"), page);
    connect(openButton, &QPushButton::clicked, this,
            &SettingsDialog::openExtensionsRequested);
    layout->addWidget(openButton);
    layout->addWidget(hintLabel(
        tr("В менеджере можно установить расширения из Chrome Web Store, "
           "CRX, ZIP или папки, включить и удалить их и открыть страницу "
           "настроек расширения. Кнопка каждого расширения появляется на "
           "панели Angy автоматически.")));
    layout->addStretch(1);
    return page;
}
#endif // !ANGY_NO_EXTENSIONS

void SettingsDialog::loadFromSettings()
{
    Settings &settings = Settings::instance();

    selectComboValue(m_searchEngine, int(settings.searchEngine()));
    selectComboValue(m_startupMode, int(settings.startupMode()));
    selectComboValue(m_theme, int(settings.theme()));

    m_homePage->setText(settings.homePage());
    m_downloadDirectory->setText(settings.downloadDirectory());
    m_showStatusBar->setChecked(settings.showStatusBar());
    m_doNotTrack->setChecked(settings.doNotTrack());
    m_thirdPartyCookies->setChecked(settings.blockThirdPartyCookies());
#ifndef ANGY_NO_EXTENSIONS
    m_preinstallUblockLite->setChecked(settings.preinstallUblockLite());
#endif
}

void SettingsDialog::browseDownloadDirectory()
{
    chooseDownloadDirectory();
}

void SettingsDialog::chooseDownloadDirectory()
{
    const QString directory = QFileDialog::getExistingDirectory(
        this, tr("Папка загрузок"), m_downloadDirectory->text());
    if (!directory.isEmpty())
        m_downloadDirectory->setText(directory);
}

void SettingsDialog::accept()
{
    Settings &settings = Settings::instance();

    {
        const QSignalBlocker blocker(&settings);
        settings.setSearchEngine(
            static_cast<Settings::SearchEngine>(m_searchEngine->currentData().toInt()));
        settings.setHomePage(m_homePage->text());
        settings.setStartupMode(
            static_cast<Settings::StartupMode>(m_startupMode->currentData().toInt()));
        settings.setDownloadDirectory(m_downloadDirectory->text().trimmed());
        settings.setShowStatusBar(m_showStatusBar->isChecked());
        settings.setTheme(static_cast<Settings::Theme>(m_theme->currentData().toInt()));
        settings.setDoNotTrack(m_doNotTrack->isChecked());
        settings.setBlockThirdPartyCookies(m_thirdPartyCookies->isChecked());
#ifndef ANGY_NO_EXTENSIONS
        settings.setPreinstallUblockLite(m_preinstallUblockLite->isChecked());
#endif
        settings.sync();
    }
    settings.commit();

    QDialog::accept();
}

QWidget *SettingsDialog::buildFunPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);

    auto *nya = new QLabel(QStringLiteral("ня"), page);
    QFont nyaFont = nya->font();
    nyaFont.setPixelSize(40);
    nyaFont.setBold(true);
    nya->setFont(nyaFont);
    nya->setAlignment(Qt::AlignCenter);
    nya->setStyleSheet(QStringLiteral("color: #ff69b4;"));
    nya->setToolTip(tr("ня!"));
    layout->addWidget(nya);

    auto *subtitle = new QLabel(
        tr("Смешнявки живут только до перезапуска Angy"), page);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet(QStringLiteral("color: palette(mid);"));
    layout->addWidget(subtitle);

    layout->addSpacing(10);

    FunMode &fun = FunMode::instance();

    auto *runAway = new QCheckBox(
        tr("Окно убегает от курсора, когда тянешься к заголовку"), page);
    runAway->setChecked(fun.windowRunsAway());
    connect(runAway, &QCheckBox::toggled, this, [](bool enabled) {
        FunMode::instance().setWindowRunsAway(enabled);
    });
    layout->addWidget(runAway);

    auto *nyaLoad = new QCheckBox(
        tr("Писать «ня~» в строке состояния после загрузки страницы"), page);
    nyaLoad->setChecked(fun.nyaOnLoad());
    connect(nyaLoad, &QCheckBox::toggled, this, [](bool enabled) {
        FunMode::instance().setNyaOnLoad(enabled);
    });
    layout->addWidget(nyaLoad);

    auto *shake = new QCheckBox(
        tr("Трясти окно, если страница не загрузилась"), page);
    shake->setChecked(fun.shakeOnError());
    connect(shake, &QCheckBox::toggled, this, [](bool enabled) {
        FunMode::instance().setShakeOnError(enabled);
    });
    layout->addWidget(shake);

    auto *pinkBar = new QCheckBox(tr("Розовая адресная строка"), page);
    pinkBar->setChecked(fun.pinkAddressBar());
    connect(pinkBar, &QCheckBox::toggled, this, [](bool enabled) {
        FunMode::instance().setPinkAddressBar(enabled);
    });
    layout->addWidget(pinkBar);

    layout->addSpacing(8);

    auto *nyaButton = new QPushButton(tr("Сказать «ня»"), page);
    nyaButton->setStyleSheet(
        QStringLiteral("QPushButton { color: #ff69b4; }"));
    connect(nyaButton, &QPushButton::clicked, this,
            &SettingsDialog::funNyaRequested);
    layout->addWidget(nyaButton, 0, Qt::AlignLeft);

    layout->addWidget(hintLabel(
        tr("Всё это включается только на текущий сеанс: после перезапуска "
           "Angy смешнявки снова выключены. А ещё попробуй ввести «ня» в "
           "адресную строку.")));
    layout->addStretch(1);
    return page;
}
