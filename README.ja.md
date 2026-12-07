# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · **日本語** · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> お遊びで作ったもので、**DeepSeek V4.1 Flash** による vibe-coded。あまり真剣に受け取らないでください 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** は **C++17 と Qt 6**（Widgets + WebEngineWidgets）で作られた軽量なクロスプラットフォーム Web ブラウザです。Electron も Node.js も、150 MB のランタイム同梱もありません。インターフェースは Qt Widgets、エンジンは Qt WebEngine（Chromium）です。主な特徴は次のとおりです：

* **独自のシェル** —— タイトルバーの中にタブストリップを備えたフレームレスウィンドウ、スリムなアドレスバー、コンパクトなツールバー、ハンバーガーメニュー；
* **本物の拡張機能** —— Chrome ウェブストア、CRX、ZIP、フォルダからインストールする Chrome/WebExtensions 拡張。独自のネイティブポップアップウィンドウとツールバーボタンを持ちます；
* **内蔵の広告ブロック** —— uBlock Origin、EasyList、EasyPrivacy のルールによるネットワークフィルタとコスメティックフィルタ。ホワイトリストとカウンター付き；
* **いくつかのジョーク** —— 設定の「смешнявки」タブ：ピンクの「ня」、カーソルから逃げるウィンドウ、ステータスバーの「ня~」、読み込み失敗時のウィンドウシェイク。これらは次回の再起動までしか存在せず、設定には一切書き込まれません。

![Screenshot](docs/screenshot.png)

| ライトテーマ | ダークテーマ |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## 機能

* 「+」ボタン付きのタブ、タブごとの閉じるボタン、ドラッグ＆ドロップによる並べ替え。タブストリップがそのままタイトルバーです。
* フレームレスウィンドウ：タイトルバーでドラッグ、ダブルクリックで最大化、端と右下隅からサイズ変更できます。
* `target="_blank"` と JavaScript のポップアップは、上書きした `QWebEngineView::createWindow()` を通じて新しいタブで開きます。
* ナビゲーション：戻る、進む、再読み込み/停止、ホーム、ステータスバーの読み込み進捗。
* スマートアドレスバー：URL、`localhost`、IP アドレス、ファイルパス、検索（DuckDuckGo、Google、Yandex、Bing）を 1 つのフィールドで扱えます。
* ブックマークと履歴（メニュー付き）、さらに「履歴を消去」（Ctrl+Shift+Delete）。
* 進捗表示と「フォルダーで表示」操作を備えたダウンロードマネージャー。
* uBlock Origin、EasyList、EasyPrivacy リストによる**広告・トラッカーのブロック**：ネットワークルール、`@@` 例外、`domain`/`third-party`/リソースタイプのオプション、コスメティック要素の非表示、サイトごとのホワイトリスト、ブロックカウンター、リストの自動更新。
* **拡張機能**：Chrome ウェブストアのボタン、リンク（Ctrl+Shift+I）、`.crx`、`.zip`、展開済みフォルダからインストール。有効化・無効化・削除ができ、拡張機能自身のオプションページを開けます。読み込まれた各拡張は、独自のアイコンを持つ本物のツールバーボタンと、`QWebEngineView` で描画されるポップアップを得ます——描かれた模造品ではありません。
* 実行ファイルの隣の `./extensions`（またはデータディレクトリ）にある展開済み拡張は、起動時に自動的に読み込まれます。
* テーマ：ダーク、ライト、システムに従う。テーマはシェル全体に適用されます。
* 「Смешнявки」（ジョーク）：ピンクの「ня」、カーソルから逃げるウィンドウ、ステータスバーの「ня~」、読み込み失敗時のウィンドウシェイク、ピンクのアドレスバー。再起動時にリセットされ、保存されません。
* 単一インスタンス：Angy をもう一度起動すると、2 つ目のブラウザを起動せず、URL を実行中のウィンドウに転送します。
* F12 で開発者ツール。

## 必要環境

* **Linux**（Qt 6.7 以降）：`qt6-base`、`qt6-webengine`、`qt6-webchannel`、`qt6-positioning`；
* **Windows 10/11 x64** —— 用意されたポータブルアーカイブには Qt と Visual C++ ランタイムが含まれています；
* ビルドする場合：CMake 3.21 以上、C++17 コンパイラ（GCC、Clang、MSVC）、WebEngine 付きの Qt。

拡張機能には Qt WebEngine の拡張 API が必要で、これは **Qt 6.8** で登場しました。Qt 6.7 では Angy は拡張サブシステムなしでビルドされます——それ以外はすべて動作します。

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

## インストール

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

スクリプトは Angy をビルドし、`~/.local/share/angy` にコピーし、`~/.local/bin/angy` コマンドを作成し、アプリケーションメニューに「Angy」エントリを追加します。`~/.local/bin` が `PATH` に含まれていることを確認してください。

手動ビルド：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## 配布パッケージ

ビルド済みパッケージは [releases](https://github.com/emflekw/angy/releases) で入手できます：

* `Angy-1.0.0-windows-x64.zip` —— Windows 10/11 x64：展開して `Angy.exe` を実行；
* `angy-1.0.0-1-x86_64.pkg.tar.zst` —— Arch Linux：`sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`；
* `angy_1.0.0_amd64.deb` —— Debian/Ubuntu：`sudo apt install ./angy_1.0.0_amd64.deb`；
* `angy-1.0.0-1.x86_64.rpm` —— Fedora/openSUSE：`sudo dnf install ./angy-1.0.0-1.x86_64.rpm`；
* `Angy-1.0.0.tar.gz` —— `install.sh` 付きのポータブルなソースアーカイブ。

チェックサムは `SHA256SUMS` にあります。

Windows ビルドには拡張機能がありません：6.7 より新しい Windows 向けの公式 Qt ビルドには Qt WebEngine が含まれておらず、Qt 6.7 にはまだ拡張マネージャー API がありません。

## 使い方

アプリケーションメニューから「Angy」を開くか、次を実行します：

```bash
angy
angy https://example.com/
```

### キーボードショートカット

| ショートカット | 動作 |
| --- | --- |
| `Ctrl+T` | 新しいタブ |
| `Ctrl+W` | タブを閉じる |
| `Ctrl+R` | 再読み込み / 停止 |
| `Ctrl+L` | アドレスバーにフォーカス |
| `Ctrl+D` | ブックマークを追加 |
| `Ctrl+,` | 設定 |
| `Ctrl+Shift+E` | 拡張機能 |
| `Ctrl+Shift+I` | リンクから拡張機能をインストール |
| `Ctrl+Shift+Delete` | 履歴を消去 |
| `F12` | 開発者ツール |
| `Alt+Left` / `Alt+Right` | 戻る / 進む |
| `Alt+Home` | ホームページ |
| `Ctrl+Q` | 終了 |

アドレスバーに「ня」と入力するとサプライズがあります。

### 拡張機能

* Chrome ウェブストアのページからインストール：ツールバーに「このページから拡張機能をインストール」ボタンが表示されます；
* リンクからインストール：`Ctrl+Shift+I` を押し、`.crx` またはウェブストアのページへのリンクを貼り付けます；
* 拡張機能ウィンドウからローカルのファイルまたはフォルダをインストール；
* 各拡張はツールバーに独自のボタンを得ます。クリックすると `QWebEngineView` で拡張機能の本物のポップアップが開きます；
* `./extensions` に置いた展開済み拡張は起動時に読み込まれます。

## 仕組み

* **シェル** —— システムフレームのない `QMainWindow`：独自の `TitleBar` が `QTabBar` とウィンドウボタンを載せ、2 行目がナビゲーション、アドレスバー、拡張ボタン、ハンバーガーメニューを載せます。移動とサイズ変更には `startSystemMove()` / `startSystemResize()` を使うため、Wayland でも正しく動作します。
* **エンジン** —— ディスク HTTP キャッシュと永続 Cookie を持つ永続的な `QWebEngineProfile("Angy")`。各タブは `QStackedWidget` 内の `QWebEngineView` です。プロファイルは標準の Qt データディレクトリに、設定は `QSettings` に保存されます。
* **拡張機能** —— `QWebEngineExtensionManager` が拡張を読み込み、小さな互換レイヤーが `chrome-extension://` スキームを登録し、拡張のサービスワーカーにパッチを当ててオプションページの初期化を完了できるようにします。ポップアップは拡張の URL に結び付けられた本物の `QWebEngineView` ウィンドウです。
* **広告ブロック** —— `QWebEngineUrlRequestInterceptor` が uBlock Origin/EasyList/EasyPrivacy の構文をトークン索引付きのルールセットに解析してネットワークルールを適用し、さらにスクリプトがコスメティックフィルタを注入します。リストはダウンロードされ、キャッシュされます。
* **アドレスバー** —— 入力を分類し（URL、`localhost`、IP、既存のファイルパス、検索クエリ）、`QUrl` に変換します。
* **Смешнявки** —— 状態をメモリ内にのみ保持して `changed` を発行する `FunMode` シングルトン。シェルはそれに基づいてスタイルとタイマーを適用します。`QSettings` には何も書き込まれません。

## 制限事項

* Windows ビルドでは拡張機能を利用できません（そちらの Qt 6.7）。Linux の Qt 6.8 以降では動作します。
* 同期もアカウントもクラウドもありません：ブックマーク、履歴、設定、プロファイルはすべてローカルです。
* Angy は Chromium のシェルであり、新しいエンジンではありません：ページのレンダリング、JavaScript、Web 標準は Qt WebEngine によるものです。
* 「смешнявки」は意図的にくだらないもので、再起動時にリセットされます。

## 動作確認済み環境

* Arch Linux / CachyOS、GNOME Wayland（Qt 6.10、拡張機能有効）；
* Windows 10/11 x64（Qt 6.7.3、拡張機能なし）—— releases ページのポータブルアーカイブ。

## アンインストール

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## ライセンス

MIT —— [LICENSE](LICENSE) を参照してください。
