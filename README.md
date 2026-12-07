# Angy

**English** · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> Made for fun and vibe-coded with **DeepSeek V4.1 Flash**. Don't take it too seriously 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** is a lightweight cross-platform web browser built with **C++17 and Qt 6** (Widgets + WebEngineWidgets). No Electron, no Node.js, no bundled 150 MB runtime: the interface is Qt Widgets and the engine is Qt WebEngine (Chromium). It has:

* **a custom shell** — a frameless window with the tab strip inside the title bar, a slim address bar, a compact toolbar and a hamburger menu;
* **real extensions** — Chrome/WebExtensions installed from the Chrome Web Store, a CRX, a ZIP or a folder, with their own native popup windows and their own toolbar buttons;
* **built-in ad blocking** — network and cosmetic filtering on uBlock Origin, EasyList and EasyPrivacy rules, with a whitelist and a counter;
* **a few jokes** — the «смешнявки» tab in the settings: a pink «ня», a window that runs away from the cursor, «ня~» in the status bar and window shake on a failed load. All of it lives only until the next restart and is never written to the settings.

![Screenshot](docs/screenshot.png)

| Light theme | Dark theme |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Features

* Tabs with a «+» button, per-tab close buttons and drag-and-drop reordering; the tab strip is the title bar.
* Frameless window: drag it by the title bar, double-click to maximize, resize from the edges and the bottom-right corner.
* `target="_blank"` and JavaScript popups open in new tabs through an overridden `QWebEngineView::createWindow()`.
* Navigation: back, forward, reload/stop, home, load progress in the status bar.
* Smart address bar: URLs, `localhost`, IP addresses, file paths and search (DuckDuckGo, Google, Yandex or Bing) in one field.
* Bookmarks and history with menus, plus «Clear history» (Ctrl+Shift+Delete).
* Download manager with progress and a «show in folder» action.
* **Ad and tracker blocking** on uBlock Origin, EasyList and EasyPrivacy lists: network rules, `@@` exceptions, `domain`/`third-party`/resource-type options, cosmetic element hiding, a per-site whitelist, a blocked counter and list auto-update.
* **Extensions**: install from the Chrome Web Store button, a link (Ctrl+Shift+I), a `.crx`, a `.zip` or an unpacked folder; enable, disable and remove them; open the extension's own options page. Each loaded extension gets a real toolbar button with its own icon and a popup rendered by `QWebEngineView` — not a drawn imitation.
* Unpacked extensions in `./extensions` next to the binary (or in the data directory) are picked up automatically at startup.
* Themes: dark, light or follow the system. The theme is applied to the whole shell.
* «Смешнявки» (jokes): pink «ня», a window that runs away from the cursor, «ня~» in the status bar, window shake on a failed load, a pink address bar. They reset on restart and are not saved.
* Single instance: launching Angy again forwards the URL to the running window instead of starting a second browser.
* DevTools on F12.

## Requirements

* **Linux** with Qt 6.7 or newer: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — the ready-made portable archive already contains Qt and the Visual C++ runtime;
* for building: CMake 3.21+, a C++17 compiler (GCC, Clang or MSVC) and Qt with WebEngine.

Extensions need the Qt WebEngine extension API, which appeared in **Qt 6.8**. On Qt 6.7 Angy builds without the extensions subsystem — everything else works.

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

## Installation

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

The script builds Angy, copies it to `~/.local/share/angy`, creates the
`~/.local/bin/angy` command and adds an «Angy» entry to the application menu.
Make sure `~/.local/bin` is in your `PATH`.

Manual build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Ready-made packages

Prebuilt packages are available in [releases](https://github.com/emflekw/angy/releases):

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: unpack and run `Angy.exe`;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — portable source archive with `install.sh`.

Checksums are in `SHA256SUMS`.

The Windows build has no extensions: official Qt builds for Windows newer than
6.7 do not ship Qt WebEngine, and Qt 6.7 has no extension manager API yet.

## Usage

Open «Angy» from the application menu or run:

```bash
angy
angy https://example.com/
```

### Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+T` | new tab |
| `Ctrl+W` | close tab |
| `Ctrl+R` | reload / stop |
| `Ctrl+L` | focus the address bar |
| `Ctrl+D` | add bookmark |
| `Ctrl+,` | settings |
| `Ctrl+Shift+E` | extensions |
| `Ctrl+Shift+I` | install extension from a link |
| `Ctrl+Shift+Delete` | clear history |
| `F12` | developer tools |
| `Alt+Left` / `Alt+Right` | back / forward |
| `Alt+Home` | home page |
| `Ctrl+Q` | quit |

Type «ня» in the address bar for a surprise.

### Extensions

* install from the Chrome Web Store page: the «Install extension from this page» button appears in the toolbar;
* install by link: `Ctrl+Shift+I`, paste the link to a `.crx` or the Web Store page;
* install a local file or folder from the extensions window;
* each extension gets its own button on the toolbar; clicking it opens the extension's real popup in a `QWebEngineView`;
* unpacked extensions dropped into `./extensions` are loaded at startup.

## How it works

* **Shell** — `QMainWindow` without a system frame: the custom `TitleBar` hosts the `QTabBar` and the window buttons, the second row hosts navigation, the address bar, extension buttons and the hamburger menu. Moving and resizing use `startSystemMove()` / `startSystemResize()`, so it behaves correctly on Wayland.
* **Engine** — a persistent `QWebEngineProfile("Angy")` with a disk HTTP cache and persistent cookies; every tab is a `QWebEngineView` inside a `QStackedWidget`. The profile lives in the standard Qt data directory, settings in `QSettings`.
* **Extensions** — `QWebEngineExtensionManager` loads extensions, and a small compatibility layer registers the `chrome-extension://` scheme and patches extension service workers so options pages can finish initialising. Popups are real `QWebEngineView` windows bound to the extension URL.
* **Ad blocking** — a `QWebEngineUrlRequestInterceptor` parses uBlock Origin/EasyList/EasyPrivacy syntax into rule sets with token indexing and applies network rules, plus a script injects cosmetic filters. Lists are downloaded and cached.
* **Address bar** — input is classified (URL, `localhost`, IP, existing file path or search query) and turned into a `QUrl`.
* **Смешнявки** — a `FunMode` singleton that keeps state only in memory and emits `changed`; the shell applies styles and timers from it. Nothing is written to `QSettings`.

## Limitations

* Extensions are unavailable in the Windows build (Qt 6.7 there); on Linux with Qt 6.8+ they work.
* No sync, no accounts, no cloud: bookmarks, history, settings and the profile are local.
* Angy is a shell around Chromium, not a new engine: page rendering, JavaScript and web standards are Qt WebEngine's.
* The «смешнявки» are intentionally silly and reset on restart.

## Tested on

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, extensions enabled);
* Windows 10/11 x64 (Qt 6.7.3, no extensions) — the portable archive from the releases page.

## Uninstallation

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## License

MIT — see [LICENSE](LICENSE).
