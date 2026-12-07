# Angy (рофлянский свиток)

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · **🤡 Рофлянский**

> Сие творение навайбкожено с **DeepSeek V4.1 Flash** ради потехи и веселия. Не внемли ему с серьёзностью чрезмерною 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** — браузер лёгкий и кроссплатформенный, собранный на **C++17 и Qt 6** (Widgets + WebEngineWidgets). Ни Electron тебе, ни Node.js, ни рантайма на 150 мегабайт в придачу: лик — Qt Widgets, а движитель — Qt WebEngine (Chromium). Имеет же он:

* **оболочку свою** — окно без рамы, полоса вкладок в заголовке восседает, строка адресная тонка, панель инструментов компактна, а меню-гамбургер в углу таится;
* **расширения взаправдашние** — Chrome/WebExtensions, что из Chrome Web Store, из CRX, из ZIP али из папки ставятся, с окошками всплывающими нативными и кнопками своими на панели;
* **заслон рекламе встроенный** — фильтрация сетевая и косметическая по уставам uBlock Origin, EasyList и EasyPrivacy, со списком белым и счётчиком суровым;
* **потехи малые** — вкладка «смешнявки» в настройках: «ня» розовое, окно, от курсора убегающее, «ня~» в строке состояния и трясение окна, когда загрузка не задалась. Живёт сие токмо до перезапуска и в настройки не пишется вовек.

![Screenshot](docs/screenshot.png)

| Светлая тема | Тёмная тема |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Умения его (список пространный)

* Вкладки с кнопкой «+», кнопками закрытия на каждой и перетаскиванием для порядка; полоса вкладок — она же и заголовок.
* Окно без рамы: тащи за заголовок, дважды кликни — развернётся, а края и правый нижний угол размер менять дозволяют.
* `target="_blank"` и окошки JavaScript в новых вкладках открываются через `QWebEngineView::createWindow()`, переопределённый с умом.
* Странствие: назад, вперёд, обновить/остановить, домой, а прогресс загрузки в строке состояния зрится.
* Строка адресная разумная: URL, `localhost`, адреса IP, пути к файлам и поиск (DuckDuckGo, Google, Yandex али Bing) — всё в одном поле.
* Закладки и история с меню, а ещё «Очистить историю» (Ctrl+Shift+Delete).
* Управление загрузками с прогрессом и действием «показать в папке».
* **Заслон рекламе и следопытам** по спискам uBlock Origin, EasyList и EasyPrivacy: правила сетевые, исключения `@@`, опции `domain`/`third-party`/типа ресурса, сокрытие элементов косметическое, белый список для сайтов, счётчик заблокированного и самообновление списков.
* **Расширения**: ставь кнопкой со страницы Chrome Web Store, по ссылке (Ctrl+Shift+I), из `.crx`, `.zip` али из папки распакованной; включай, выключай и изгоняй; страницу настроек расширения отверзай. Каждому расширению — кнопка настоящая на панели, с иконкой своей и окошком всплывающим, что `QWebEngineView` рисует, а не подделка нарисованная.
* Расширения распакованные в `./extensions` близ исполняемого файла (али в папке данных) при запуске сами подхватываются.
* Темы: тёмная, светлая али вслед за системой. Тема на всю оболочку налагается.
* «Смешнявки» (потехи): «ня» розовое, окно, от курсора убегающее, «ня~» в строке состояния, трясение окна при неудачной загрузке, строка адресная розовая. При перезапуске сбрасываются и не сохраняются.
* Единственный экземпляр: запустишь Angy вновь — URL окну уже живому передастся, а не второй браузер народится.
* Инструменты разработчика на F12.

## Требования (без них не заведётся)

* **Linux** с Qt 6.7 али новее: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — архив портативный готовый уже несёт Qt и среду выполнения Visual C++;
* для сборки: CMake 3.21+, компилятор C++17 (GCC, Clang али MSVC) и Qt с WebEngine.

Расширениям нужен API расширений Qt WebEngine, что явился в **Qt 6.8**. На Qt 6.7 Angy собирается без подсистемы расширений — прочее всё работает.

Arch Linux / CachyOS:

```bash
sudo pacman -S --needed qt6-base qt6-webengine qt6-webchannel qt6-positioning \
    cmake ninja gcc
```

Debian / Ubuntu:

```bash
sudo apt install qt6-base-dev qt6-webengine-dev qt6-webchannel-dev \
    qt6-positioning-dev cmake ninja-build g++ qml6-module-qtquick \
    qml6-module-qtquick-controls qml6-module-qtquick-layouts qt6-declarative-dev
```

Fedora:

```bash
sudo dnf install qt6-qtbase-devel qt6-qtwebengine-devel qt6-qtwebchannel-devel \
    qt6-qtpositioning-devel qt6-qtdeclarative-devel cmake ninja-build gcc-c++
```

## Установка (обряд призыва)

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

Скрипт Angy собирает, в `~/.local/share/angy` кладёт, команду
`~/.local/bin/angy` творит и пункт «Angy» в меню приложений добавляет.
Блюди, чтобы `~/.local/bin` в `PATH` твоём был.

Сборка ручная:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Пакеты готовые (кому бубен не по нраву)

Пакеты готовые в [releases](https://github.com/emflekw/angy/releases) лежат:

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: распакуй и запусти `Angy.exe`;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — архив исходников переносимый с `install.sh`.

Контрольные суммы — в `SHA256SUMS`.

В сборке для Windows расширений нет: официальные сборки Qt для Windows новее
6.7 с Qt WebEngine не поставляются, а в Qt 6.7 API менеджера расширений ещё не явился.

## Пользование (дело нехитрое)

Открой «Angy» в меню приложений али запусти:

```bash
angy
angy https://example.com/
```

### Горячие клавиши (заклинания скорые)

| Сочетание | Действие |
| --- | --- |
| `Ctrl+T` | новая вкладка |
| `Ctrl+W` | закрыть вкладку |
| `Ctrl+R` | перезагрузить / остановить |
| `Ctrl+L` | фокус в адресную строку |
| `Ctrl+D` | добавить закладку |
| `Ctrl+,` | настройки |
| `Ctrl+Shift+E` | расширения |
| `Ctrl+Shift+I` | установить расширение по ссылке |
| `Ctrl+Shift+Delete` | очистить историю |
| `F12` | инструменты разработчика |
| `Alt+Left` / `Alt+Right` | назад / вперёд |
| `Alt+Home` | домашняя страница |
| `Ctrl+Q` | выход |

Набери «ня» в строке адресной — и узришь диво.

### Расширения (заморские гости)

* ставь со страницы Chrome Web Store: кнопка «Установить расширение с этой страницы» на панели инструментов явится;
* ставь по ссылке: `Ctrl+Shift+I`, вставь ссылку на `.crx` али на страницу Web Store;
* ставь файл али папку местную из окна расширений;
* каждому расширению — кнопка своя на панели; кликнешь — окошко всплывающее настоящее в `QWebEngineView` отверзется;
* расширения распакованные, в `./extensions` брошенные, при запуске загружаются.

## Как сие устроено (мудрость внутренняя)

* **Оболочка** — `QMainWindow` без рамы системной: `TitleBar` свой `QTabBar` и кнопки окна вмещает, ряд второй — навигацию, строку адресную, кнопки расширений и меню-гамбургер. Движение и размер — через `startSystemMove()` / `startSystemResize()`, оттого на Wayland всё чинно.
* **Движитель** — `QWebEngineProfile("Angy")` постоянный с кешем HTTP дисковым и cookie постоянными; всякая вкладка — `QWebEngineView` внутри `QStackedWidget`. Профиль в папке данных Qt стандартной живёт, настройки — в `QSettings`.
* **Расширения** — `QWebEngineExtensionManager` расширения грузит, а слой совместимости малый схему `chrome-extension://` регистрирует и service worker'ы расширений латает, дабы страницы настроек инициализацию завершить могли. Окошки всплывающие — окна `QWebEngineView` настоящие, к URL расширения привязанные.
* **Заслон рекламе** — `QWebEngineUrlRequestInterceptor` синтаксис uBlock Origin/EasyList/EasyPrivacy в наборы правил с индексацией токенной разбирает и правила сетевые применяет, а скрипт фильтры косметические вливает. Списки скачиваются и в кеш кладутся.
* **Строка адресная** — ввод различается (URL, `localhost`, IP, путь к файлу сущему али запрос поисковый) и в `QUrl` обращается.
* **Смешнявки** — `FunMode`-синглтон, что состояние токмо в памяти держит и `changed` испускает; оболочка из него стили и таймеры берёт. В `QSettings` не пишется ничего.

## Ограничения (ложка дёгтя)

* Расширения в сборке для Windows недоступны (там Qt 6.7); на Linux с Qt 6.8+ они трудятся.
* Синхронизации нет, аккаунтов нет, облака нет: закладки, история, настройки и профиль — всё местное.
* Angy — оболочка вокруг Chromium, а не движок новый: отрисовка страниц, JavaScript и стандарты веб — то Qt WebEngine.
* «Смешнявки» нарочно дурашливы и при перезапуске сбрасываются.

## Где испытано

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, расширения включены);
* Windows 10/11 x64 (Qt 6.7.3, без расширений) — архив портативный со страницы релизов.

## Изгнание (удаление)

```bash
# из папки репозитория — али, коли сгинула она:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# пакеты:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## Лицензия

MIT — см. [LICENSE](LICENSE). Делай что хочешь, но свиток сей не хули.
