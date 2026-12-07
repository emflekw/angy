#include "ExtensionsDialog.h"

#include "ExtensionInstaller.h"
#include "ExtensionUtils.h"

#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebEngineExtensionManager>

namespace {

// Components shipped with Chromium. They are loaded but cannot be removed.
bool isBuiltInExtension(const QString &id)
{
    return id == QLatin1String("mhjfbmdgcfjbbpaeojofohoefgiehjai")   // PDF viewer
           || id == QLatin1String("nkeimhogjdpnpccoofpliimaahmaaome"); // Hangouts
}

} // namespace

ExtensionsDialog::ExtensionsDialog(QWebEngineExtensionManager *manager,
                                   ExtensionInstaller *installer,
                                   QWidget *parent)
    : QDialog(parent)
    , m_manager(manager)
    , m_installer(installer)
{
    setWindowTitle(tr("Расширения Angy"));
    setModal(false);
    resize(820, 560);
    setMinimumSize(620, 420);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto *title = new QLabel(tr("<b>Расширения</b>"), this);
    layout->addWidget(title);

    m_hint = new QLabel(
        tr("Поддерживаются Chrome-расширения Manifest V3: папка с manifest.json "
           "или ZIP-архив. После установки расширение включается автоматически."),
        this);
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);

    m_list = new QListWidget(this);
    m_list->setObjectName(QStringLiteral("extensionsList"));
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setWordWrap(true);
    m_list->setUniformItemSizes(false);
    m_list->setSpacing(1);
    layout->addWidget(m_list, 1);

    connect(m_list, &QListWidget::itemChanged, this, &ExtensionsDialog::onItemChanged);
    connect(m_list, &QListWidget::itemSelectionChanged, this, &ExtensionsDialog::updateButtons);

    auto *sourceRow = new QHBoxLayout;
    auto *loadButton = new QPushButton(tr("Загрузить распакованное…"), this);
    auto *installSiteButton = new QPushButton(tr("Установить с сайта…"), this);
    sourceRow->addWidget(loadButton);
    sourceRow->addWidget(installSiteButton);
    sourceRow->addStretch(1);
    layout->addLayout(sourceRow);

    auto *sourceRow2 = new QHBoxLayout;
    auto *installFolderButton = new QPushButton(tr("Установить из папки…"), this);
    auto *installZipButton = new QPushButton(tr("Установить из ZIP…"), this);
    auto *openFolderButton = new QPushButton(tr("Открыть папку"), this);
    sourceRow2->addWidget(installFolderButton);
    sourceRow2->addWidget(installZipButton);
    sourceRow2->addWidget(openFolderButton);
    sourceRow2->addStretch(1);
    layout->addLayout(sourceRow2);

    auto *actionRow = new QHBoxLayout;
    m_optionsButton = new QPushButton(tr("Настройки расширения"), this);
    m_removeButton = new QPushButton(tr("Удалить"), this);
    auto *refreshButton = new QPushButton(tr("Обновить"), this);
    auto *closeButton = new QPushButton(tr("Закрыть"), this);
    actionRow->addWidget(m_optionsButton);
    actionRow->addWidget(m_removeButton);
    actionRow->addStretch(1);
    actionRow->addWidget(refreshButton);
    actionRow->addWidget(closeButton);
    layout->addLayout(actionRow);

    connect(loadButton, &QPushButton::clicked, this, &ExtensionsDialog::loadUnpacked);
    connect(installSiteButton, &QPushButton::clicked, this,
            [this] { promptInstallFromUrl(); });
    connect(installFolderButton, &QPushButton::clicked, this, &ExtensionsDialog::installFolder);
    connect(installZipButton, &QPushButton::clicked, this, &ExtensionsDialog::installZip);
    connect(openFolderButton, &QPushButton::clicked, this, [this] {
        if (!m_manager || m_manager->installPath().isEmpty())
            return;
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_manager->installPath()));
    });
    connect(m_optionsButton, &QPushButton::clicked, this,
            &ExtensionsDialog::openSelectedSettings);
    connect(m_removeButton, &QPushButton::clicked, this, &ExtensionsDialog::removeSelected);
    connect(refreshButton, &QPushButton::clicked, this, &ExtensionsDialog::refresh);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);

    if (m_manager) {
        connect(m_manager, &QWebEngineExtensionManager::loadFinished, this,
                [this](const QWebEngineExtensionInfo &info) {
                    const bool pending = !m_pendingLoadPath.isEmpty();
                    m_pendingLoadPath.clear();

                    if (!info.error().isEmpty()) {
                        m_hint->setText(tr("Не удалось загрузить расширение: %1").arg(info.error()));
                    } else if (pending) {
                        m_manager->setExtensionEnabled(info, true);
                        emit extensionEnabledChanged(info.id(), true);
                        m_hint->setText(tr("Загружено и включено: %1").arg(info.name()));
                    }
                    refresh();
                });

        connect(m_manager, &QWebEngineExtensionManager::installFinished, this,
                [this](const QWebEngineExtensionInfo &info) {
                    if (!info.error().isEmpty()) {
                        m_hint->setText(tr("Не удалось установить расширение: %1").arg(info.error()));
                    } else {
                        m_manager->setExtensionEnabled(info, true);
                        emit extensionEnabledChanged(info.id(), true);
                        m_hint->setText(tr("Установлено и включено: %1").arg(info.name()));
                    }
                    refresh();
                });

        connect(m_manager, &QWebEngineExtensionManager::uninstallFinished, this,
                [this](const QWebEngineExtensionInfo &info) {
                    if (!info.error().isEmpty())
                        m_hint->setText(tr("Не удалось удалить расширение: %1").arg(info.error()));
                    else
                        m_hint->setText(tr("Расширение удалено: %1").arg(info.name()));
                    refresh();
                });

        connect(m_manager, &QWebEngineExtensionManager::unloadFinished, this,
                [this](const QWebEngineExtensionInfo &info) {
                    if (!info.error().isEmpty())
                        m_hint->setText(tr("Не удалось выгрузить расширение: %1").arg(info.error()));
                    else
                        m_hint->setText(tr("Расширение выгружено: %1").arg(info.name()));
                    refresh();
                });
    }

    if (m_installer) {
        connect(m_installer, &ExtensionInstaller::statusChanged, this,
                [this](const QString &message) { m_hint->setText(message); });
        connect(m_installer, &ExtensionInstaller::finished, this,
                [this](const QString &name, const QString &error) {
                    if (!error.isEmpty())
                        m_hint->setText(error);
                    else if (!name.isEmpty())
                        m_hint->setText(tr("Установлено и включено: %1").arg(name));
                    refresh();
                });
    } else {
        installSiteButton->setEnabled(false);
    }

    refresh();
}

void ExtensionsDialog::promptInstallFromUrl(const QUrl &suggestedUrl)
{
    if (!m_installer) {
        m_hint->setText(tr("Установка с сайта недоступна в этой сборке."));
        return;
    }

    QString initial = suggestedUrl.toString();
    if (initial.startsWith(QLatin1String("about:"))
        || initial.startsWith(QLatin1String("data:"))) {
        initial.clear();
    }

    bool accepted = false;
    const QString input = QInputDialog::getText(
        this,
        tr("Установить расширение с сайта"),
        tr("Ссылка на страницу Chrome Web Store, прямой CRX или ZIP:"),
        QLineEdit::Normal,
        initial,
        &accepted);

    if (!accepted || input.trimmed().isEmpty())
        return;

    m_hint->setText(tr("Подготовка загрузки…"));
    m_installer->installFromInput(input);
}

void ExtensionsDialog::refresh()
{
    if (!m_manager)
        return;

    QString selectedId;
    if (QListWidgetItem *current = m_list->currentItem())
        selectedId = current->data(Qt::UserRole).toString();

    m_updating = true;
    m_list->clear();
    m_infos = m_manager->extensions();

    int selectedRow = -1;
    for (qsizetype i = 0; i < m_infos.size(); ++i) {
        const QWebEngineExtensionInfo &info = m_infos.at(i);
        auto *item = new QListWidgetItem;
        item->setData(Qt::UserRole, info.id());
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        item->setCheckState(info.isEnabled() ? Qt::Checked : Qt::Unchecked);
        item->setSizeHint(QSize(0, 68));
        item->setToolTip(tr("ID: %1\nПуть: %2").arg(info.id(), info.path()));
        const QIcon icon = ExtensionUtils::icon(info);
        if (!icon.isNull())
            item->setIcon(icon);
        updateItem(item, info, info.isEnabled());
        m_list->addItem(item);

        if (!selectedId.isEmpty() && info.id() == selectedId)
            selectedRow = static_cast<int>(i);
    }

    m_updating = false;

    if (selectedRow >= 0)
        m_list->setCurrentRow(selectedRow);
    else if (!m_infos.isEmpty())
        m_list->setCurrentRow(0);

    if (m_infos.isEmpty())
        m_hint->setText(tr("Расширения не найдены. Загрузите или установите Manifest V3 расширение."));

    updateButtons();
}

void ExtensionsDialog::updateItem(QListWidgetItem *item, const QWebEngineExtensionInfo &info,
                                  bool enabled)
{
    const QString name = ExtensionUtils::displayName(info);

    QString description = info.description().trimmed();
    if (description.isEmpty())
        description = tr("Без описания");

    QString status = enabled ? tr("Включено") : tr("Выключено");
    if (isBuiltInExtension(info.id())) {
        status += tr(" · встроенное");
    } else {
        if (!info.isLoaded())
            status += tr(" · не загружено");
        if (!info.isInstalled())
            status += tr(" · временное");
    }
    if (!info.error().isEmpty())
        status = tr("Ошибка: %1").arg(info.error());

    const QString version = ExtensionUtils::version(info).trimmed();
    const QString title = version.isEmpty()
                              ? name
                              : tr("%1 · v%2").arg(name, version);
    item->setText(QStringLiteral("%1\n%2\n%3").arg(title, description, status));
}

void ExtensionsDialog::onItemChanged(QListWidgetItem *item)
{
    if (m_updating || !item || !m_manager)
        return;

    const int row = m_list->row(item);
    if (row < 0 || row >= m_infos.size())
        return;

    const QWebEngineExtensionInfo info = m_infos.at(row);
    const bool enabled = (item->checkState() == Qt::Checked);
    m_manager->setExtensionEnabled(info, enabled);

    m_hint->setText(tr("%1: %2").arg(info.name(),
                                     enabled ? tr("включено") : tr("выключено")));
    emit extensionEnabledChanged(info.id(), enabled);

    // Let Qt WebEngine apply the state before rebuilding the rows.
    QTimer::singleShot(250, this, &ExtensionsDialog::refresh);
}

void ExtensionsDialog::updateButtons()
{
    if (!m_removeButton)
        return;

    QListWidgetItem *item = m_list->currentItem();
    const int row = item ? m_list->row(item) : -1;

    if (row < 0 || row >= m_infos.size()) {
        if (m_optionsButton)
            m_optionsButton->setEnabled(false);
        m_removeButton->setEnabled(false);
        m_removeButton->setText(tr("Удалить"));
        return;
    }

    const QWebEngineExtensionInfo &info = m_infos.at(row);
    const bool builtIn = isBuiltInExtension(info.id()) || info.path().isEmpty();

    if (m_optionsButton)
        m_optionsButton->setEnabled(!ExtensionUtils::settingsUrl(info).isEmpty());

    m_removeButton->setEnabled(!builtIn && (info.isInstalled() || info.isLoaded()));
    m_removeButton->setText(info.isInstalled() ? tr("Удалить") : tr("Выгрузить"));
}

void ExtensionsDialog::openSelectedSettings()
{
    QListWidgetItem *item = m_list->currentItem();
    const int row = item ? m_list->row(item) : -1;
    if (row < 0 || row >= m_infos.size())
        return;

    const QWebEngineExtensionInfo &info = m_infos.at(row);
    if (ExtensionUtils::settingsUrl(info).isEmpty()) {
        m_hint->setText(tr("У этого расширения нет страницы настроек."));
        return;
    }

    emit extensionOptionsRequested(info.id());
}

void ExtensionsDialog::loadUnpacked()
{
    if (!m_manager)
        return;

    const QString path = QFileDialog::getExistingDirectory(
        this, tr("Выберите распакованное расширение (папка с manifest.json)"));
    if (path.isEmpty())
        return;

    m_pendingLoadPath = path;
    m_hint->setText(tr("Загрузка расширения…"));
    m_manager->loadExtension(path);
}

void ExtensionsDialog::installFolder()
{
    if (!m_manager)
        return;

    const QString path = QFileDialog::getExistingDirectory(
        this, tr("Выберите папку расширения (manifest.json внутри)"));
    if (path.isEmpty())
        return;

    m_hint->setText(tr("Установка расширения…"));
    m_manager->installExtension(path);
}

void ExtensionsDialog::installZip()
{
    if (!m_manager)
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, tr("Выберите ZIP-архив расширения"), QString(),
        tr("ZIP-архивы (*.zip);;Все файлы (*)"));
    if (path.isEmpty())
        return;

    m_hint->setText(tr("Установка расширения…"));
    m_manager->installExtension(path);
}

void ExtensionsDialog::removeSelected()
{
    if (!m_manager)
        return;

    QListWidgetItem *item = m_list->currentItem();
    const int row = item ? m_list->row(item) : -1;
    if (row < 0 || row >= m_infos.size())
        return;

    const QWebEngineExtensionInfo info = m_infos.at(row);
    const QString title = info.name().isEmpty() ? info.id() : info.name();
    const QString question = info.isInstalled()
        ? tr("Удалить расширение «%1» вместе с файлами?").arg(title)
        : tr("Выгрузить расширение «%1» из текущей сессии?").arg(title);

    if (QMessageBox::question(this, tr("Расширения"), question,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    m_hint->setText(tr("Удаление расширения…"));
    if (info.isInstalled())
        m_manager->uninstallExtension(info);
    else
        m_manager->unloadExtension(info);
}
