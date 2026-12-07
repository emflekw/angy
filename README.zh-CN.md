# Angy

[English](README.md) · **简体中文** · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> 为了好玩而制作，由 **DeepSeek V4.1 Flash** vibe-coded 而成。别太当真 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** 是一个轻量级跨平台网页浏览器，使用 **C++17 和 Qt 6**（Widgets + WebEngineWidgets）构建。没有 Electron，没有 Node.js，也没有捆绑 150 MB 的运行时：界面是 Qt Widgets，引擎是 Qt WebEngine（Chromium）。它具备：

* **自定义外壳** —— 无边框窗口，标签栏位于标题栏内，配有纤薄的地址栏、紧凑的工具栏和汉堡菜单；
* **真正的扩展** —— 从 Chrome 应用商店、CRX、ZIP 或文件夹安装的 Chrome/WebExtensions 扩展，拥有自己的原生弹窗和工具栏按钮；
* **内置广告拦截** —— 基于 uBlock Origin、EasyList 和 EasyPrivacy 规则的网络与外观过滤，支持白名单和计数器；
* **一些玩笑** —— 设置中的「смешнявки」标签页：粉色的「ня」、会躲开光标的窗口、状态栏里的「ня~」，以及加载失败时的窗口抖动。这些都只存在到下次重启，绝不会写入设置。

![Screenshot](docs/screenshot.png)

| 浅色主题 | 深色主题 |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## 功能

* 标签页带「+」按钮、每个标签的关闭按钮，并支持拖放重新排序；标签栏就是标题栏。
* 无边框窗口：通过标题栏拖动窗口，双击最大化，可从边缘和右下角调整大小。
* `target="_blank"` 和 JavaScript 弹窗通过重写的 `QWebEngineView::createWindow()` 在新标签页中打开。
* 导航：后退、前进、重新加载/停止、主页，状态栏显示加载进度。
* 智能地址栏：URL、`localhost`、IP 地址、文件路径和搜索（DuckDuckGo、Google、Yandex 或 Bing）共用一个输入框。
* 书签和历史记录，带菜单，以及「清除历史记录」（Ctrl+Shift+Delete）。
* 下载管理器，带进度和「在文件夹中显示」操作。
* 基于 uBlock Origin、EasyList 和 EasyPrivacy 列表的**广告与跟踪器拦截**：网络规则、`@@` 例外、`domain`/`third-party`/资源类型选项、外观元素隐藏、按站点白名单、拦截计数器和列表自动更新。
* **扩展**：从 Chrome 应用商店按钮、链接（Ctrl+Shift+I）、`.crx`、`.zip` 或未打包的文件夹安装；启用、禁用和移除；打开扩展自己的选项页面。每个已加载的扩展都会得到一个真正的工具栏按钮，带有自己的图标和由 `QWebEngineView` 渲染的弹窗——而不是画出来的仿制品。
* 放在可执行文件旁的 `./extensions`（或数据目录中）的未打包扩展会在启动时被自动加载。
* 主题：深色、浅色或跟随系统。主题会应用到整个外壳。
* 「Смешнявки」（玩笑）：粉色「ня」、会躲开光标的窗口、状态栏中的「ня~」、加载失败时的窗口抖动、粉色地址栏。它们会在重启时重置，不会被保存。
* 单实例：再次启动 Angy 会把 URL 转发给正在运行的窗口，而不是启动第二个浏览器。
* F12 打开开发者工具。

## 环境要求

* **Linux**，需要 Qt 6.7 或更新版本：`qt6-base`、`qt6-webengine`、`qt6-webchannel`、`qt6-positioning`；
* **Windows 10/11 x64** —— 现成的便携压缩包已包含 Qt 和 Visual C++ 运行时；
* 构建需要：CMake 3.21+、C++17 编译器（GCC、Clang 或 MSVC）以及带 WebEngine 的 Qt。

扩展需要 Qt WebEngine 扩展 API，它在 **Qt 6.8** 中出现。在 Qt 6.7 上，Angy 会在没有扩展子系统的情况下构建——其他一切都能正常工作。

Arch Linux / CachyOS：

```bash
sudo pacman -S --needed qt6-base qt6-webengine qt6-webchannel qt6-positioning \
    cmake ninja gcc
```

Debian / Ubuntu：

```bash
sudo apt install qt6-base-dev qt6-webengine-dev qt6-webchannel-dev \
    qt6-positioning-dev cmake ninja-build g++ qml6-module-qtquick \
    qml6-module-qtquick-controls qml6-module-qtquick-layouts qt6-declarative-dev
```

Fedora：

```bash
sudo dnf install qt6-qtbase-devel qt6-qtwebengine-devel qt6-qtwebchannel-devel \
    qt6-qtpositioning-devel qt6-qtdeclarative-devel cmake ninja-build gcc-c++
```

## 安装

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

脚本会构建 Angy，将其复制到 `~/.local/share/angy`，创建 `~/.local/bin/angy` 命令，并向应用程序菜单添加「Angy」条目。请确保 `~/.local/bin` 在你的 `PATH` 中。

手动构建：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## 现成软件包

预构建的软件包可在 [releases](https://github.com/emflekw/angy/releases) 中获取：

* `Angy-1.0.0-windows-x64.zip` —— Windows 10/11 x64：解压并运行 `Angy.exe`；
* `angy-1.0.0-1-x86_64.pkg.tar.zst` —— Arch Linux：`sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`；
* `angy_1.0.0_amd64.deb` —— Debian/Ubuntu：`sudo apt install ./angy_1.0.0_amd64.deb`；
* `angy-1.0.0-1.x86_64.rpm` —— Fedora/openSUSE：`sudo dnf install ./angy-1.0.0-1.x86_64.rpm`；
* `Angy-1.0.0.tar.gz` —— 带 `install.sh` 的便携源码压缩包。

校验和位于 `SHA256SUMS`。

Windows 版本没有扩展：6.7 之后的 Windows 官方 Qt 构建不再附带 Qt WebEngine，而 Qt 6.7 还没有扩展管理器 API。

## 使用

从应用程序菜单打开「Angy」，或运行：

```bash
angy
angy https://example.com/
```

### 键盘快捷键

| 快捷键 | 操作 |
| --- | --- |
| `Ctrl+T` | 新建标签页 |
| `Ctrl+W` | 关闭标签页 |
| `Ctrl+R` | 重新加载 / 停止 |
| `Ctrl+L` | 聚焦地址栏 |
| `Ctrl+D` | 添加书签 |
| `Ctrl+,` | 设置 |
| `Ctrl+Shift+E` | 扩展 |
| `Ctrl+Shift+I` | 从链接安装扩展 |
| `Ctrl+Shift+Delete` | 清除历史记录 |
| `F12` | 开发者工具 |
| `Alt+Left` / `Alt+Right` | 后退 / 前进 |
| `Alt+Home` | 主页 |
| `Ctrl+Q` | 退出 |

在地址栏中输入「ня」会有惊喜。

### 扩展

* 从 Chrome 应用商店页面安装：工具栏中会出现「从此页面安装扩展」按钮；
* 通过链接安装：`Ctrl+Shift+I`，粘贴 `.crx` 或应用商店页面的链接；
* 从扩展窗口安装本地文件或文件夹；
* 每个扩展都会在工具栏上获得自己的按钮；点击它会在 `QWebEngineView` 中打开扩展的真正弹窗；
* 放入 `./extensions` 的未打包扩展会在启动时加载。

## 工作原理

* **外壳** —— 没有系统边框的 `QMainWindow`：自定义的 `TitleBar` 承载 `QTabBar` 和窗口按钮，第二行承载导航、地址栏、扩展按钮和汉堡菜单。移动和调整大小使用 `startSystemMove()` / `startSystemResize()`，因此在 Wayland 上表现正确。
* **引擎** —— 持久的 `QWebEngineProfile("Angy")`，带磁盘 HTTP 缓存和持久 Cookie；每个标签页都是 `QStackedWidget` 中的一个 `QWebEngineView`。配置文件位于标准 Qt 数据目录中，设置保存在 `QSettings`。
* **扩展** —— `QWebEngineExtensionManager` 负责加载扩展，一个小型兼容层注册 `chrome-extension://` 方案并修补扩展的 service worker，使选项页面能够完成初始化。弹窗是绑定到扩展 URL 的真正 `QWebEngineView` 窗口。
* **广告拦截** —— `QWebEngineUrlRequestInterceptor` 将 uBlock Origin/EasyList/EasyPrivacy 语法解析为带词元索引的规则集并应用网络规则，另有脚本注入外观过滤规则。列表会被下载并缓存。
* **地址栏** —— 对输入进行分类（URL、`localhost`、IP、已存在的文件路径或搜索查询），并将其转换为 `QUrl`。
* **Смешнявки** —— 一个 `FunMode` 单例，只把状态保存在内存中并发出 `changed`；外壳据此应用样式和定时器。不会向 `QSettings` 写入任何内容。

## 限制

* Windows 版本没有扩展（那里的 Qt 6.7）；在 Linux 上使用 Qt 6.8+ 则可用。
* 没有同步、没有账户、没有云：书签、历史记录、设置和配置文件都是本地的。
* Angy 是 Chromium 的外壳，而不是新引擎：页面渲染、JavaScript 和 Web 标准都来自 Qt WebEngine。
* 「смешнявки」故意很傻，并且会在重启时重置。

## 已测试平台

* Arch Linux / CachyOS，GNOME Wayland（Qt 6.10，已启用扩展）；
* Windows 10/11 x64（Qt 6.7.3，无扩展）—— 来自 releases 页面的便携压缩包。

## 卸载

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## 许可证

MIT —— 见 [LICENSE](LICENSE)。
