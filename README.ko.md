# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · **한국어** · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> 재미로 만들었고 **DeepSeek V4.1 Flash**로 바이브 코딩했습니다. 너무 진지하게 받아들이지 마세요 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy**는 **C++17과 Qt 6**(Widgets + WebEngineWidgets)로 만든 가벼운 크로스 플랫폼 웹 브라우저입니다. Electron도, Node.js도, 150MB짜리 번들 런타임도 없습니다. 인터페이스는 Qt Widgets이고 엔진은 Qt WebEngine(Chromium)입니다. 주요 특징은 다음과 같습니다.

* **자체 셸** — 제목 표시줄 안에 탭 스트립이 들어간 프레임리스 창, 슬림한 주소 표시줄, 컴팩트한 툴바, 햄버거 메뉴;
* **진짜 확장 프로그램** — Chrome 웹 스토어, CRX, ZIP 또는 폴더에서 설치하는 Chrome/WebExtensions 확장 프로그램으로, 자체 네이티브 팝업 창과 자체 툴바 버튼을 가집니다;
* **내장 광고 차단** — uBlock Origin, EasyList, EasyPrivacy 규칙에 따른 네트워크 및 코스메틱 필터링, 화이트리스트와 차단 카운터 포함;
* **몇 가지 장난** — 설정의 «смешнявки» 탭: 분홍색 «ня», 커서를 피해 도망가는 창, 상태 표시줄의 «ня~», 로드 실패 시 창 흔들림. 이 모든 것은 다음 재시작까지만 유지되며 설정에 기록되지 않습니다.

![Screenshot](docs/screenshot.png)

| 밝은 테마 | 어두운 테마 |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## 기능

* «+» 버튼이 있는 탭, 탭별 닫기 버튼, 드래그 앤 드롭으로 순서 변경; 탭 스트립이 곧 제목 표시줄입니다.
* 프레임리스 창: 제목 표시줄을 잡아 끌고, 더블클릭으로 최대화하고, 가장자리와 오른쪽 아래 모서리에서 크기를 조절합니다.
* `target="_blank"`와 JavaScript 팝업은 재정의된 `QWebEngineView::createWindow()`를 통해 새 탭에서 열립니다.
* 탐색: 뒤로, 앞으로, 새로고침/중지, 홈, 상태 표시줄의 로드 진행률.
* 스마트 주소 표시줄: URL, `localhost`, IP 주소, 파일 경로, 검색(DuckDuckGo, Google, Yandex 또는 Bing)을 한 필드에서.
* 메뉴가 있는 북마크와 방문 기록, 그리고 «방문 기록 지우기»(Ctrl+Shift+Delete).
* 진행률과 «폴더에서 보기» 동작이 있는 다운로드 관리자.
* uBlock Origin, EasyList, EasyPrivacy 목록에 기반한 **광고 및 추적기 차단**: 네트워크 규칙, `@@` 예외, `domain`/`third-party`/리소스 유형 옵션, 코스메틱 요소 숨김, 사이트별 화이트리스트, 차단 카운터, 목록 자동 업데이트.
* **확장 프로그램**: Chrome 웹 스토어 버튼, 링크(Ctrl+Shift+I), `.crx`, `.zip` 또는 압축을 푼 폴더에서 설치; 활성화, 비활성화, 제거; 확장 프로그램 자체 옵션 페이지 열기. 로드된 각 확장 프로그램은 자체 아이콘이 있는 실제 툴바 버튼과 `QWebEngineView`로 렌더링되는 팝업을 가집니다 — 그려진 모방이 아닙니다.
* 바이너리 옆(또는 데이터 디렉터리)의 `./extensions`에 있는 압축을 푼 확장 프로그램은 시작 시 자동으로 인식됩니다.
* 테마: 어둡게, 밝게 또는 시스템 따르기. 테마는 셸 전체에 적용됩니다.
* «Смешнявки»(장난): 분홍색 «ня», 커서를 피해 도망가는 창, 상태 표시줄의 «ня~», 로드 실패 시 창 흔들림, 분홍색 주소 표시줄. 재시작 시 초기화되며 저장되지 않습니다.
* 단일 인스턴스: Angy를 다시 실행하면 두 번째 브라우저를 시작하는 대신 URL을 실행 중인 창으로 전달합니다.
* F12로 DevTools.

## 요구 사항

* Qt 6.7 이상이 있는 **Linux**: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — 미리 만들어진 포터블 아카이브에 이미 Qt와 Visual C++ 런타임이 포함되어 있습니다;
* 빌드하려면: CMake 3.21+, C++17 컴파일러(GCC, Clang 또는 MSVC), WebEngine이 포함된 Qt.

확장 프로그램에는 **Qt 6.8**에서 등장한 Qt WebEngine 확장 API가 필요합니다. Qt 6.7에서 Angy는 확장 하위 시스템 없이 빌드되며, 나머지는 모두 작동합니다.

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

## 설치

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

스크립트는 Angy를 빌드하고 `~/.local/share/angy`에 복사하며,
`~/.local/bin/angy` 명령을 만들고 애플리케이션 메뉴에 «Angy» 항목을 추가합니다.
`~/.local/bin`이 `PATH`에 있는지 확인하세요.

수동 빌드:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## 바로 사용할 수 있는 패키지

미리 빌드된 패키지는 [releases](https://github.com/emflekw/angy/releases)에서 사용할 수 있습니다.

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: 압축을 풀고 `Angy.exe`를 실행하세요;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — `install.sh`가 포함된 포터블 소스 아카이브.

체크섬은 `SHA256SUMS`에 있습니다.

Windows 빌드에는 확장 프로그램이 없습니다. 6.7보다 새로운 Windows용 공식 Qt 빌드에는
Qt WebEngine이 포함되지 않으며, Qt 6.7에는 아직 확장 관리자 API가 없습니다.

## 사용법

애플리케이션 메뉴에서 «Angy»를 열거나 다음을 실행하세요.

```bash
angy
angy https://example.com/
```

### 키보드 단축키

| 단축키 | 동작 |
| --- | --- |
| `Ctrl+T` | 새 탭 |
| `Ctrl+W` | 탭 닫기 |
| `Ctrl+R` | 새로고침 / 중지 |
| `Ctrl+L` | 주소 표시줄로 포커스 |
| `Ctrl+D` | 북마크 추가 |
| `Ctrl+,` | 설정 |
| `Ctrl+Shift+E` | 확장 프로그램 |
| `Ctrl+Shift+I` | 링크에서 확장 프로그램 설치 |
| `Ctrl+Shift+Delete` | 방문 기록 지우기 |
| `F12` | 개발자 도구 |
| `Alt+Left` / `Alt+Right` | 뒤로 / 앞으로 |
| `Alt+Home` | 홈 페이지 |
| `Ctrl+Q` | 종료 |

주소 표시줄에 «ня»를 입력하면 깜짝 선물이 있습니다.

### 확장 프로그램

* Chrome 웹 스토어 페이지에서 설치: 툴바에 «이 페이지에서 확장 프로그램 설치» 버튼이 나타납니다;
* 링크로 설치: `Ctrl+Shift+I`, `.crx` 링크 또는 웹 스토어 페이지 링크를 붙여넣으세요;
* 확장 프로그램 창에서 로컬 파일이나 폴더 설치;
* 각 확장 프로그램은 툴바에 자체 버튼을 가지며, 클릭하면 `QWebEngineView`에서 확장 프로그램의 실제 팝업이 열립니다;
* `./extensions`에 넣은 압축을 푼 확장 프로그램은 시작 시 로드됩니다.

## 작동 방식

* **셸** — 시스템 프레임이 없는 `QMainWindow`: 사용자 정의 `TitleBar`가 `QTabBar`와 창 버튼을 담고, 두 번째 줄이 탐색, 주소 표시줄, 확장 프로그램 버튼, 햄버거 메뉴를 담습니다. 이동과 크기 조절은 `startSystemMove()` / `startSystemResize()`를 사용하므로 Wayland에서도 올바르게 동작합니다.
* **엔진** — 디스크 HTTP 캐시와 영구 쿠키가 있는 영구 `QWebEngineProfile("Angy")`; 각 탭은 `QStackedWidget` 안의 `QWebEngineView`입니다. 프로필은 표준 Qt 데이터 디렉터리에, 설정은 `QSettings`에 있습니다.
* **확장 프로그램** — `QWebEngineExtensionManager`가 확장 프로그램을 로드하고, 작은 호환 계층이 `chrome-extension://` 스킴을 등록하고 확장 서비스 워커를 패치하여 옵션 페이지가 초기화를 마칠 수 있게 합니다. 팝업은 확장 URL에 바인딩된 실제 `QWebEngineView` 창입니다.
* **광고 차단** — `QWebEngineUrlRequestInterceptor`가 uBlock Origin/EasyList/EasyPrivacy 문법을 토큰 인덱싱이 있는 규칙 집합으로 파싱하고 네트워크 규칙을 적용하며, 스크립트가 코스메틱 필터를 주입합니다. 목록은 다운로드되어 캐시됩니다.
* **주소 표시줄** — 입력이 분류되어(URL, `localhost`, IP, 기존 파일 경로 또는 검색어) `QUrl`로 변환됩니다.
* **Смешнявки** — 상태를 메모리에만 보관하고 `changed`를 내보내는 `FunMode` 싱글턴; 셸이 여기서 스타일과 타이머를 적용합니다. `QSettings`에는 아무것도 기록되지 않습니다.

## 제한 사항

* Windows 빌드에서는 확장 프로그램을 사용할 수 없습니다(해당 빌드는 Qt 6.7). Qt 6.8+가 있는 Linux에서는 작동합니다.
* 동기화, 계정, 클라우드 없음: 북마크, 방문 기록, 설정, 프로필은 로컬입니다.
* Angy는 새 엔진이 아니라 Chromium을 감싼 셸입니다: 페이지 렌더링, JavaScript, 웹 표준은 Qt WebEngine의 것입니다.
* «смешнявки»는 의도적으로 우스꽝스럽고 재시작 시 초기화됩니다.

## 테스트 환경

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, 확장 프로그램 활성화);
* Windows 10/11 x64 (Qt 6.7.3, 확장 프로그램 없음) — 릴리스 페이지의 포터블 아카이브.

## 제거

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## 라이선스

MIT — [LICENSE](LICENSE) 참조.
