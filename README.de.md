# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Deutsch** · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> Aus Spaß gemacht und mit **DeepSeek V4.1 Flash** vibe-codiert. Nimm es nicht zu ernst 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** ist ein leichter, plattformübergreifender Webbrowser, gebaut mit **C++17 und Qt 6** (Widgets + WebEngineWidgets). Kein Electron, kein Node.js, keine mitgelieferte 150-MB-Runtime: Die Oberfläche besteht aus Qt Widgets, die Engine ist Qt WebEngine (Chromium). Er bietet:

* **eine eigene Shell** — ein rahmenloses Fenster mit der Tab-Leiste in der Titelleiste, eine schmale Adressleiste, eine kompakte Werkzeugleiste und ein Hamburger-Menü;
* **echte Erweiterungen** — Chrome/WebExtensions aus dem Chrome Web Store, aus einer CRX-, einer ZIP-Datei oder einem Ordner, mit eigenen nativen Popup-Fenstern und eigenen Schaltflächen in der Werkzeugleiste;
* **integrierten Werbeblocker** — Netzwerk- und Kosmetikfilterung nach uBlock-Origin-, EasyList- und EasyPrivacy-Regeln, mit Whitelist und Zähler;
* **ein paar Scherze** — der Tab «смешнявки» in den Einstellungen: ein rosa «ня», ein Fenster, das vor dem Cursor davonläuft, «ня~» in der Statusleiste und Fensterzittern bei fehlgeschlagenem Laden. All das bleibt nur bis zum nächsten Neustart bestehen und wird nie in den Einstellungen gespeichert.

![Screenshot](docs/screenshot.png)

| Helles Design | Dunkles Design |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Funktionen

* Tabs mit einer «+»-Schaltfläche, Schließen-Schaltflächen pro Tab und Umsortierung per Drag-and-drop; die Tab-Leiste ist die Titelleiste.
* Rahmenloses Fenster: an der Titelleiste ziehen, per Doppelklick maximieren, an den Rändern und der unteren rechten Ecke in der Größe ändern.
* `target="_blank"` und JavaScript-Popups öffnen sich in neuen Tabs über ein überschriebenes `QWebEngineView::createWindow()`.
* Navigation: zurück, vorwärts, neu laden/anhalten, Startseite, Ladefortschritt in der Statusleiste.
* Intelligente Adressleiste: URLs, `localhost`, IP-Adressen, Dateipfade und Suche (DuckDuckGo, Google, Yandex oder Bing) in einem Feld.
* Lesezeichen und Verlauf mit Menüs sowie «Verlauf löschen» (Ctrl+Shift+Delete).
* Download-Manager mit Fortschritt und der Aktion «Im Ordner anzeigen».
* **Blockierung von Werbung und Trackern** auf Basis der Listen von uBlock Origin, EasyList und EasyPrivacy: Netzwerkregeln, `@@`-Ausnahmen, Optionen für `domain`/`third-party`/Ressourcentyp, kosmetisches Ausblenden von Elementen, eine Whitelist pro Website, ein Blockierzähler und automatische Listenaktualisierung.
* **Erweiterungen**: Installation über die Schaltfläche im Chrome Web Store, einen Link (Ctrl+Shift+I), eine `.crx`-, eine `.zip`-Datei oder einen entpackten Ordner; Aktivieren, Deaktivieren und Entfernen; Öffnen der eigenen Optionsseite einer Erweiterung. Jede geladene Erweiterung erhält eine echte Schaltfläche in der Werkzeugleiste mit eigenem Symbol und ein Popup, das von `QWebEngineView` gerendert wird — keine gezeichnete Nachbildung.
* Entpackte Erweiterungen in `./extensions` neben der Binärdatei (oder im Datenverzeichnis) werden beim Start automatisch erkannt.
* Designs: dunkel, hell oder dem System folgen. Das Design gilt für die gesamte Shell.
* «Смешнявки» (Scherze): rosa «ня», ein Fenster, das vor dem Cursor davonläuft, «ня~» in der Statusleiste, Fensterzittern bei fehlgeschlagenem Laden, eine rosa Adressleiste. Sie werden beim Neustart zurückgesetzt und nicht gespeichert.
* Einzelinstanz: Wird Angy erneut gestartet, wird die URL an das laufende Fenster weitergegeben, statt einen zweiten Browser zu starten.
* DevTools mit F12.

## Voraussetzungen

* **Linux** mit Qt 6.7 oder neuer: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — das fertige portable Archiv enthält bereits Qt und die Visual-C++-Runtime;
* zum Bauen: CMake 3.21+, ein C++17-Compiler (GCC, Clang oder MSVC) und Qt mit WebEngine.

Erweiterungen benötigen die Qt-WebEngine-Erweiterungs-API, die in **Qt 6.8** eingeführt wurde. Auf Qt 6.7 baut Angy ohne das Erweiterungs-Subsystem — alles andere funktioniert.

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

Das Skript baut Angy, kopiert es nach `~/.local/share/angy`, erstellt den
Befehl `~/.local/bin/angy` und fügt einen Eintrag «Angy» zum Anwendungsmenü hinzu.
Stelle sicher, dass `~/.local/bin` in deinem `PATH` enthalten ist.

Manueller Build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Fertige Pakete

Vorgefertigte Pakete sind in den [releases](https://github.com/emflekw/angy/releases) verfügbar:

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: entpacken und `Angy.exe` ausführen;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — portables Quellarchiv mit `install.sh`.

Prüfsummen stehen in `SHA256SUMS`.

Der Windows-Build hat keine Erweiterungen: Offizielle Qt-Builds für Windows neuer als
6.7 enthalten kein Qt WebEngine, und Qt 6.7 hat noch keine Extension-Manager-API.

## Verwendung

Öffne «Angy» aus dem Anwendungsmenü oder führe aus:

```bash
angy
angy https://example.com/
```

### Tastenkürzel

| Tastenkürzel | Aktion |
| --- | --- |
| `Ctrl+T` | neuer Tab |
| `Ctrl+W` | Tab schließen |
| `Ctrl+R` | neu laden / anhalten |
| `Ctrl+L` | Adressleiste fokussieren |
| `Ctrl+D` | Lesezeichen hinzufügen |
| `Ctrl+,` | Einstellungen |
| `Ctrl+Shift+E` | Erweiterungen |
| `Ctrl+Shift+I` | Erweiterung über einen Link installieren |
| `Ctrl+Shift+Delete` | Verlauf löschen |
| `F12` | Entwicklerwerkzeuge |
| `Alt+Left` / `Alt+Right` | zurück / vorwärts |
| `Alt+Home` | Startseite |
| `Ctrl+Q` | beenden |

Gib «ня» in die Adressleiste ein — für eine Überraschung.

### Erweiterungen

* Installation über die Seite des Chrome Web Store: In der Werkzeugleiste erscheint die Schaltfläche «Erweiterung von dieser Seite installieren»;
* Installation über einen Link: `Ctrl+Shift+I`, dann den Link zu einer `.crx`-Datei oder zur Web-Store-Seite einfügen;
* eine lokale Datei oder einen Ordner über das Erweiterungsfenster installieren;
* jede Erweiterung erhält ihre eigene Schaltfläche in der Werkzeugleiste; ein Klick öffnet das echte Popup der Erweiterung in einem `QWebEngineView`;
* entpackte Erweiterungen, die in `./extensions` abgelegt werden, werden beim Start geladen.

## Funktionsweise

* **Shell** — ein `QMainWindow` ohne Systemrahmen: Die eigene `TitleBar` enthält die `QTabBar` und die Fensterschaltflächen, die zweite Zeile enthält Navigation, Adressleiste, Erweiterungsschaltflächen und das Hamburger-Menü. Verschieben und Größenänderung nutzen `startSystemMove()` / `startSystemResize()`, daher verhält es sich unter Wayland korrekt.
* **Engine** — ein persistentes `QWebEngineProfile("Angy")` mit HTTP-Disk-Cache und persistenten Cookies; jeder Tab ist ein `QWebEngineView` in einem `QStackedWidget`. Das Profil liegt im standardmäßigen Qt-Datenverzeichnis, die Einstellungen in `QSettings`.
* **Erweiterungen** — `QWebEngineExtensionManager` lädt Erweiterungen, und eine kleine Kompatibilitätsschicht registriert das Schema `chrome-extension://` und patcht Extension-Service-Worker, damit Optionsseiten die Initialisierung abschließen können. Popups sind echte `QWebEngineView`-Fenster, die an die Erweiterungs-URL gebunden sind.
* **Werbeblocker** — ein `QWebEngineUrlRequestInterceptor` parst die Syntax von uBlock Origin/EasyList/EasyPrivacy in Regelsätze mit Token-Indexierung und wendet Netzwerkregeln an; zusätzlich injiziert ein Skript kosmetische Filter. Listen werden heruntergeladen und zwischengespeichert.
* **Adressleiste** — die Eingabe wird klassifiziert (URL, `localhost`, IP, vorhandener Dateipfad oder Suchanfrage) und in eine `QUrl` umgewandelt.
* **Смешнявки** — ein `FunMode`-Singleton, das seinen Zustand nur im Speicher hält und `changed` auslöst; die Shell wendet daraus Stile und Timer an. In `QSettings` wird nichts geschrieben.

## Einschränkungen

* Im Windows-Build sind Erweiterungen nicht verfügbar (dort Qt 6.7); unter Linux mit Qt 6.8+ funktionieren sie.
* Keine Synchronisierung, keine Konten, keine Cloud: Lesezeichen, Verlauf, Einstellungen und Profil sind lokal.
* Angy ist eine Shell um Chromium, keine neue Engine: Seitenrendering, JavaScript und Webstandards stammen von Qt WebEngine.
* Die «смешнявки» sind absichtlich albern und werden beim Neustart zurückgesetzt.

## Getestet auf

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, Erweiterungen aktiviert);
* Windows 10/11 x64 (Qt 6.7.3, keine Erweiterungen) — das portable Archiv von der Releases-Seite.

## Deinstallation

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## Lizenz

MIT — siehe [LICENSE](LICENSE).
