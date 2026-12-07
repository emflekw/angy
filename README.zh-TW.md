# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> 為了好玩而製作，由 **DeepSeek V4.1 Flash** vibe-coded 而成。別太當真 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** 是一個輕量的跨平台網頁瀏覽器，以 **C++17 與 Qt 6**（Widgets + WebEngineWidgets）打造。沒有 Electron，沒有 Node.js，也沒有隨附 150 MB 的執行階段：介面是 Qt Widgets，引擎是 Qt WebEngine（Chromium）。它具備：

* **自訂外殼** —— 無邊框視窗，分頁列位於標題列內，配有纖薄的網址列、精簡的工具列和漢堡選單；
* **真正的擴充功能** —— 從 Chrome 線上應用程式商店、CRX、ZIP 或資料夾安裝的 Chrome/WebExtensions 擴充功能，擁有自己的原生彈出視窗和工具列按鈕；
* **內建廣告封鎖** —— 依 uBlock Origin、EasyList 和 EasyPrivacy 規則進行網路與外觀過濾，支援白名單和計數器；
* **一些玩笑** —— 設定中的「смешнявки」分頁：粉紅色的「ня」、會躲開游標的視窗、狀態列裡的「ня~」，以及載入失敗時的視窗搖晃。這些都只存在到下次重新啟動，絕不會寫入設定。

![Screenshot](docs/screenshot.png)

| 淺色主題 | 深色主題 |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## 功能

* 分頁列有「+」按鈕、每個分頁的關閉按鈕，並支援拖放重新排序；分頁列就是標題列。
* 無邊框視窗：透過標題列拖曳視窗，雙擊最大化，可從邊緣和右下角調整大小。
* `target="_blank"` 和 JavaScript 彈出視窗透過改寫的 `QWebEngineView::createWindow()` 在新的分頁中開啟。
* 導覽：上一頁、下一頁、重新載入/停止、首頁，狀態列顯示載入進度。
* 智慧網址列：URL、`localhost`、IP 位址、檔案路徑和搜尋（DuckDuckGo、Google、Yandex 或 Bing）共用同一個輸入欄位。
* 書籤與瀏覽紀錄，附有選單，以及「清除瀏覽紀錄」（Ctrl+Shift+Delete）。
* 下載管理員，附有進度和「在資料夾中顯示」動作。
* 依 uBlock Origin、EasyList 和 EasyPrivacy 清單的**廣告與追蹤器封鎖**：網路規則、`@@` 例外、`domain`/`third-party`/資源類型選項、外觀元素隱藏、依網站設定白名單、封鎖計數器和清單自動更新。
* **擴充功能**：從 Chrome 線上應用程式商店按鈕、連結（Ctrl+Shift+I）、`.crx`、`.zip` 或未封裝的資料夾安裝；啟用、停用和移除；開啟擴充功能自己的選項頁面。每個已載入的擴充功能都會得到真正的工具列按鈕，帶有自己的圖示和由 `QWebEngineView` 呈現的彈出視窗——而不是畫出來的仿製品。
* 放在執行檔旁的 `./extensions`（或資料目錄中）的未封裝擴充功能，會在啟動時自動載入。
* 主題：深色、淺色或跟隨系統。主題會套用到整個外殼。
* 「Смешнявки」（玩笑）：粉紅色「ня」、會躲開游標的視窗、狀態列中的「ня~」、載入失敗時的視窗搖晃、粉紅色網址列。它們會在重新啟動時重設，不會被儲存。
* 單一執行個體：再次啟動 Angy 會把 URL 轉交給正在執行的視窗，而不是啟動第二個瀏覽器。
* F12 開啟開發者工具。

## 系統需求

* **Linux**，需要 Qt 6.7 或更新版本：`qt6-base`、`qt6-webengine`、`qt6-webchannel`、`qt6-positioning`；
* **Windows 10/11 x64** —— 現成的可攜式壓縮檔已包含 Qt 和 Visual C++ 執行階段；
* 建置需要：CMake 3.21+、C++17 編譯器（GCC、Clang 或 MSVC）以及帶有 WebEngine 的 Qt。

擴充功能需要 Qt WebEngine 擴充功能 API，它出現在 **Qt 6.8**。在 Qt 6.7 上，Angy 會在沒有擴充功能子系統的情況下建置——其他一切都能正常運作。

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

## 安裝

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

指令碼會建置 Angy，將其複製到 `~/.local/share/angy`，建立 `~/.local/bin/angy` 指令，並在應用程式選單中加入「Angy」項目。請確認 `~/.local/bin` 在你的 `PATH` 中。

手動建置：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## 現成套件

預先建置的套件可在 [releases](https://github.com/emflekw/angy/releases) 中取得：

* `Angy-1.0.0-windows-x64.zip` —— Windows 10/11 x64：解壓縮並執行 `Angy.exe`；
* `angy-1.0.0-1-x86_64.pkg.tar.zst` —— Arch Linux：`sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`；
* `angy_1.0.0_amd64.deb` —— Debian/Ubuntu：`sudo apt install ./angy_1.0.0_amd64.deb`；
* `angy-1.0.0-1.x86_64.rpm` —— Fedora/openSUSE：`sudo dnf install ./angy-1.0.0-1.x86_64.rpm`；
* `Angy-1.0.0.tar.gz` —— 附有 `install.sh` 的可攜式原始碼壓縮檔。

校驗碼位於 `SHA256SUMS`。

Windows 版本沒有擴充功能：6.7 之後的 Windows 官方 Qt 建置不再隨附 Qt WebEngine，而 Qt 6.7 還沒有擴充功能管理員 API。

## 使用方式

從應用程式選單開啟「Angy」，或執行：

```bash
angy
angy https://example.com/
```

### 鍵盤快速鍵

| 快速鍵 | 動作 |
| --- | --- |
| `Ctrl+T` | 新增分頁 |
| `Ctrl+W` | 關閉分頁 |
| `Ctrl+R` | 重新載入 / 停止 |
| `Ctrl+L` | 聚焦網址列 |
| `Ctrl+D` | 加入書籤 |
| `Ctrl+,` | 設定 |
| `Ctrl+Shift+E` | 擴充功能 |
| `Ctrl+Shift+I` | 從連結安裝擴充功能 |
| `Ctrl+Shift+Delete` | 清除瀏覽紀錄 |
| `F12` | 開發者工具 |
| `Alt+Left` / `Alt+Right` | 上一頁 / 下一頁 |
| `Alt+Home` | 首頁 |
| `Ctrl+Q` | 結束 |

在網址列輸入「ня」會有驚喜。

### 擴充功能

* 從 Chrome 線上應用程式商店頁面安裝：工具列中會出現「從此頁面安裝擴充功能」按鈕；
* 透過連結安裝：`Ctrl+Shift+I`，貼上 `.crx` 或商店頁面的連結；
* 從擴充功能視窗安裝本機檔案或資料夾；
* 每個擴充功能都會在工具列上獲得自己的按鈕；點擊它會在 `QWebEngineView` 中開啟擴充功能的真正彈出視窗；
* 放入 `./extensions` 的未封裝擴充功能會在啟動時載入。

## 運作原理

* **外殼** —— 沒有系統邊框的 `QMainWindow`：自訂的 `TitleBar` 承載 `QTabBar` 和視窗按鈕，第二列承載導覽、網址列、擴充功能按鈕和漢堡選單。移動和調整大小使用 `startSystemMove()` / `startSystemResize()`，因此在 Wayland 上運作正確。
* **引擎** —— 持久的 `QWebEngineProfile("Angy")`，帶有磁碟 HTTP 快取和持久 Cookie；每個分頁都是 `QStackedWidget` 中的一個 `QWebEngineView`。設定檔位於標準 Qt 資料目錄中，設定儲存在 `QSettings`。
* **擴充功能** —— `QWebEngineExtensionManager` 負責載入擴充功能，一個小型相容層註冊 `chrome-extension://` 配置並修補擴充功能的 service worker，讓選項頁面能夠完成初始化。彈出視窗是繫結到擴充功能 URL 的真正 `QWebEngineView` 視窗。
* **廣告封鎖** —— `QWebEngineUrlRequestInterceptor` 將 uBlock Origin/EasyList/EasyPrivacy 語法解析為帶有權杖索引的規則集並套用網路規則，另有指令碼注入外觀過濾規則。清單會被下載並快取。
* **網址列** —— 對輸入進行分類（URL、`localhost`、IP、既有的檔案路徑或搜尋查詢），並將其轉換為 `QUrl`。
* **Смешнявки** —— 一個 `FunMode` 單例，只把狀態保存在記憶體中並發出 `changed`；外殼據此套用樣式和計時器。不會向 `QSettings` 寫入任何內容。

## 限制

* Windows 版本沒有擴充功能（那裡的 Qt 6.7）；在 Linux 上使用 Qt 6.8+ 則可用。
* 沒有同步、沒有帳號、沒有雲端：書籤、瀏覽紀錄、設定和設定檔都是本機的。
* Angy 是 Chromium 的外殼，而不是新引擎：頁面呈現、JavaScript 和 Web 標準都來自 Qt WebEngine。
* 「смешнявки」故意很傻，並且會在重新啟動時重設。

## 已測試平台

* Arch Linux / CachyOS，GNOME Wayland（Qt 6.10，已啟用擴充功能）；
* Windows 10/11 x64（Qt 6.7.3，無擴充功能）—— 來自 releases 頁面的可攜式壓縮檔。

## 解除安裝

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## 授權條款

MIT —— 請見 [LICENSE](LICENSE)。
