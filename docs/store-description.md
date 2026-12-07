# Angy — store description

## English

**Angy** is a lightweight cross-platform web browser built with **C++17 and
Qt 6** (Widgets + WebEngineWidgets). No Electron, no Node.js and no bundled
runtime: the interface is Qt Widgets and the engine is Qt WebEngine (Chromium).

### Features

- **Custom shell** — a frameless window with the tab strip inside the title bar, a slim address bar, a compact toolbar and a hamburger menu.
- **Real Chrome extensions** — install from the Chrome Web Store, a CRX, a ZIP or an unpacked folder; each extension gets its own toolbar button and its own native popup, rendered by Qt WebEngine.
- **Built-in ad and tracker blocking** — network and cosmetic rules in uBlock Origin, EasyList and EasyPrivacy syntax, with a whitelist, a blocked counter and list auto-update.
- **Smart address bar** — URLs, `localhost`, IP addresses, file paths and search (DuckDuckGo, Google, Yandex, Bing) in one field.
- **Bookmarks, history, downloads** and developer tools (F12).
- **Themes** — dark, light or follow the system.
- **Смешнявки** — a joke mode: pink «ня», a window that runs away from the cursor, «ня~» in the status bar, window shake on a failed load. Resets on restart and is never written to the settings.

### Platforms

- Linux with Qt 6.7+ (Qt 6.8+ for extensions);
- Windows 10/11 x64 (portable archive, extensions unavailable on Qt 6.7).

### Notes

Angy is a shell around Qt WebEngine: page rendering, JavaScript and web
standards are Chromium's. There is no sync, no accounts and no telemetry —
bookmarks, history, settings and the profile are local.

Made for fun and vibe-coded with **DeepSeek V4.1 Flash**.
