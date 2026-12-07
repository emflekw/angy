# Angy

**Angy** — лёгкий кроссплатформенный веб-браузер на **C++17** и **Qt 6**
(Widgets + WebEngineWidgets). Версия **1.0**.

Собственная безрамочная оболочка, вкладки в заголовке окна, умная адресная
строка, закладки и история, менеджер загрузок, настоящие Chrome-расширения
с их родными popup-окнами, встроенная блокировка рекламы на списках
uBlock Origin/EasyList, темы оформления и немного смешнявок. Всё это — один
небольшой бинарник без Electron и Node.js: интерфейс на Qt Widgets, движок —
Qt WebEngine (Chromium).

> **Сделано по приколу с DeepSeek V4.1 Flash.** Серьёзно: проект писался
> как эксперимент «а получится ли собрать нормальный браузер с помощью ИИ»,
> и, кажется, получилось.

![Главное окно Angy](docs/screenshot.png)

## Возможности

- Вкладки с кнопкой «+», закрытием и перетаскиванием (`QTabBar` + `QStackedWidget`).
- Безрамочное окно с собственной строкой заголовка: **вкладки вынесены в
  заголовок**, рядом кнопка «+» и кнопки свернуть/развернуть/закрыть.
  Навигация и slim-адресная строка занимают вторую строку высотой 32 px;
  меню-гамбургер «☰», иконки 14 px. Заголовок можно перетаскивать, двойной
  клик разворачивает окно, края и правый нижний угол служат для изменения
  размера.
- Открытие `target="_blank"` и JavaScript-попапов в новых вкладках через
  переопределённый `QWebEngineView::createWindow()`.
- Навигация: назад, вперёд, обновить/остановить, домой, прогресс загрузки.
- Умная адресная строка: URL, `localhost`, IP, файловые пути и поиск
  (DuckDuckGo, Google, Яндекс или Bing) в одном поле.
- Встроенная блокировка рекламы и трекеров на списках **uBlock Origin,
  EasyList и EasyPrivacy**: сетевые правила, исключения `@@`, опции
  `domain`/`third-party`/типов ресурсов, косметическое скрытие элементов,
  белый список сайтов, счётчик заблокированного и автообновление списков.
- **Смешнявки** (вкладка в настройках): розовое «ня», режим «окно убегает от
  курсора», «ня~» в строке состояния, тряска окна при ошибке загрузки и
  розовая адресная строка. Всё это действует **только до перезапуска Angy**
  и не сохраняется в настройках. В адресной строке можно ввести «ня».
- Предустановка **uBlock Origin Lite** (официальная MV3-версия) при первом
  запуске. Классический uBlock Origin (MV2) технически не загружается
  Qt WebEngine, поэтому его правила встроены в Angy напрямую.
- Диалог настроек: поисковик, домашняя страница, поведение при запуске,
  папка загрузок, тема, Do Not Track, блокировка сторонних куки, очистка
  кэша/куки/истории и расширения.
- Восстановление открытых вкладок после перезапуска (по настройке) и
  сохранение сессии в `session.json`.
- **Настоящие Chrome-расширения (Manifest V3)** через нативный
  `QWebEngineExtensionManager`. Для каждого загруженного расширения на панели
  появляется кнопка с его собственной иконкой и названием из манифеста.
  Клик открывает **настоящий popup расширения** (`actionPopupUrl()`,
  `chrome-extension://<id>/popup.html`) в отдельном окне `Qt::Popup` с
  `QWebEngineView` на том же `QWebEngineProfile`. Popup сам подстраивает
  размер под HTML расширения и закрывается при клике вне окна. Ссылки и
  шестерёнка внутри popup открывают `dashboard.html`/`options.html` в
  полноценной вкладке через переопределённый `createWindow()`.
  Интерфейс расширений не имитируется на виджетах Qt — он целиком
  рендерится самим расширением.
- Загрузка локальных расширений: распакованные папки из `./extensions`,
  рядом с бинарником или в `~/.local/share/Angy/.../extensions`
  подхватываются при старте через `loadExtension()`. Файлы `.crx`, `.xpi`
  и `.zip` предварительно распаковываются во временную папку. Также
  поддерживается установка с Chrome Web Store, из CRX/ZIP и папки,
  включение/выключение и удаление. Состояние сохраняется в
  `extensions.json`.
- Постоянный профиль `Angy` (`QWebEngineProfile`) с дисковым кэшем и
  постоянными куками: входы в аккаунты сохраняются между запусками.
- Закладки и история посещений в JSON:
  `QStandardPaths::AppDataLocation/{bookmarks,history,extensions}.json`.
- Менеджер загрузок: выбор пути через `QFileDialog`, прогресс и отмена
  (`QWebEngineDownloadRequest`). Скачанные `.crx` устанавливаются как
  расширения, а не сохраняются в папку загрузок.
- Открытие URL из командной строки: `./build/Angy https://example.com`.
  Повторный запуск (в том числе из меню приложений) не создаёт второй
  процесс с тем же профилем: URL открывается в уже работающем окне, а при
  несовпадении версий Angy попросит закрыть старые окна и запустить его снова.
- DevTools по `F12` в отдельном окне.
- Тёмная, светлая или системная тема на QSS + `QPalette` (Fusion).

## Горячие клавиши

| Действие | Клавиши |
|---|---|
| Новая вкладка | `Ctrl+T` |
| Закрыть вкладку | `Ctrl+W` |
| Обновить / остановить | `Ctrl+R` |
| Адресная строка | `Ctrl+L` |
| Добавить закладку | `Ctrl+D` |
| Настройки | `Ctrl+,` |
| Расширения | `Ctrl+Shift+E` |
| Установить расширение с сайта | `Ctrl+Shift+I` |
| Назад / вперёд | `Alt+Left` / `Alt+Right` |
| Домой | `Alt+Home` |
| DevTools | `F12` |
| Выход | `Ctrl+Q` |

## Зависимости

Qt 6.7+ с модулями Core, Gui, Widgets, Network, WebEngineCore и
WebEngineWidgets, OpenSSL 3+ (libcrypto), а также CMake 3.21+ и компилятор с
поддержкой C++17. Рекомендуется Qt 6.10 или новее; на Windows проверенная
сборка — Qt 6.7.3 MSVC 2019/2022 (в более новых онлайн-пакетах Qt для Windows
модуль WebEngine не поставляется).
Расширения доступны, если Qt WebEngine собран с `webengine_extensions`.

Arch Linux / CachyOS:

```bash
sudo pacman -S --needed cmake qt6-base qt6-webengine
```

Debian / Ubuntu:

```bash
sudo apt install build-essential cmake qt6-base-dev qt6-webengine-dev
```

Windows: установите Qt 6 (MSVC 2019/2022, модуль Qt WebEngine) и CMake,
затем собирайте из «x64 Native Tools Command Prompt».

## Сборка и запуск

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

Windows (PowerShell):

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j $env:NUMBER_OF_PROCESSORS
.\build\Release\Angy.exe
```

## Ярлык в меню приложений (KDE/GNOME)

Иконка лежит в `resources/angy.svg`. Чтобы Angy появился в меню KDE,
достаточно положить `.desktop`-файл в `~/.local/share/applications` и
указать в `Exec` путь к собранному бинарнику (или симлинк на него):

```bash
mkdir -p ~/.local/bin ~/.local/share/applications \
         ~/.local/share/icons/hicolor/scalable/apps
ln -sfn "$PWD/build/Angy" ~/.local/bin/angy
install -m644 resources/angy.svg \
        ~/.local/share/icons/hicolor/scalable/apps/angy.svg
printf '%s\n' '[Desktop Entry]' 'Type=Application' 'Name=Angy' \
  'GenericName=Web Browser' 'Exec='"$HOME"'/.local/bin/angy %U' \
  'Icon=angy' 'Terminal=false' 'Categories=Network;WebBrowser;' \
  'StartupNotify=true' 'StartupWMClass=Angy' \
  > ~/.local/share/applications/angy.desktop
update-desktop-database ~/.local/share/applications
kbuildsycoca6 2>/dev/null || true
```

## Структура

```
CMakeLists.txt
src/
  main.cpp              — точка входа, Fusion, начальная тема
  MainWindow.h/.cpp     — вкладки, навигация, закладки/история, сессия, DevTools
  TitleBar.h/.cpp       — строка заголовка с вкладками и кнопками окна
  BrowserTab.h/.cpp     — обёртка QWebEngineView и createWindow()
  DownloadManager.h/.cpp— перехват и прогресс загрузок
  ExtensionsDialog.h/.cpp — установка, включение и удаление расширений
  ExtensionInstaller.h/.cpp — загрузка CRX/ZIP и установка с Chrome Web Store
  ExtensionUtils.h/.cpp — имя, иконка и страница настроек расширения
  ExtensionCompat.h/.cpp — схема chrome-extension://, шимы service worker и страниц
  Settings.h/.cpp       — настройки в QSettings
  SettingsDialog.h/.cpp — вкладки настроек
  Theme.h/.cpp          — тёмная/светлая палитра и QSS
  AdBlocker.h/.cpp      — сетевой блокировщик на списках uBO/EasyList
  ExtensionPopup.h/.cpp — настоящее popup расширения в QWebEngineView
  FunMode.h/.cpp        — сеансовые «смешнявки»
```

## Блокировка рекламы

Angy сохраняет собственный сетевой фильтр как страховку: списки
скачиваются в `QStandardPaths::AppDataLocation/adblock/` и применяются к
запросам. У него нет отдельной нарисованной панели в стиле uBlock Origin —
интерфейсом блокировщика служит popup самого расширения (например,
uBlock Origin Lite).

Классический uBlock Origin использует Manifest V2, а Qt WebEngine
загружает только Manifest V3. Поэтому Angy не может запустить сам MV2-
пакет и предлагает официальный uBlock Origin Lite.

## Совместимость расширений

Qt WebEngine реализует лишь часть WebExtensions API. Чтобы страницы
настроек расширений не оставались пустыми, Angy:

- регистрирует схему `chrome-extension://` до создания `QApplication`;
- оборачивает service worker расширения в `angy-sw.js` и подключает
  `angy-sw-compat.js` (недостающие `chrome.permissions`, `commands`,
  `action`, `scripting`, `storage.session`, события `tabs`,
  `webNavigation`, `webRequest`, таймауты и callback-форма
  `declarativeNetRequest`);
- добавляет на страницы расширений `extension-page-compat.js`: рабочий
  `chrome.i18n.getMessage()` с подстановкой плейсхолдеров и
  `chrome.permissions`;
- нормализует `sender.origin` сообщений, чтобы расширения принимали
  сообщения от собственных страниц.

Ограничения: правила `declarativeNetRequest` в Qt не применяются (Angy
блокирует сам), а `chrome.i18n` внутри service worker может возвращать
пустые строки. Расширения, которым нужен полный Chromium API, могут
работать частично.

## Приватность

Angy не отправляет телеметрию и не имеет собственного сервера. Вся история,
закладки, настройки, куки и сессия хранятся локально:

- настройки — в `QSettings` (`~/.config/Angy/` на Linux);
- профиль Chromium, кэш, куки и `session.json` — в
  `QStandardPaths::AppDataLocation` (`~/.local/share/Angy/` на Linux).

Единственные сетевые запросы, кроме самих сайтов, — загрузка списков
блокировки рекламы и иконок расширений.

## Лицензия

MIT. См. [LICENSE](LICENSE).
