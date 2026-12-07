# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · **Español** · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> Hecho por diversión y vibe-codeado con **DeepSeek V4.1 Flash**. No te lo tomes demasiado en serio 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** es un navegador web ligero y multiplataforma creado con **C++17 y Qt 6** (Widgets + WebEngineWidgets). Sin Electron, sin Node.js, sin un runtime empaquetado de 150 MB: la interfaz es Qt Widgets y el motor es Qt WebEngine (Chromium). Incluye:

* **un shell propio** — una ventana sin marco con la tira de pestañas dentro de la barra de título, una barra de direcciones delgada, una barra de herramientas compacta y un menú hamburguesa;
* **extensiones reales** — extensiones de Chrome/WebExtensions instaladas desde la Chrome Web Store, un CRX, un ZIP o una carpeta, con sus propias ventanas emergentes nativas y sus propios botones en la barra de herramientas;
* **bloqueo de anuncios integrado** — filtrado de red y cosmético con reglas de uBlock Origin, EasyList y EasyPrivacy, con una lista blanca y un contador;
* **algunas bromas** — la pestaña «смешнявки» en los ajustes: un «ня» rosa, una ventana que huye del cursor, «ня~» en la barra de estado y temblor de ventana al fallar una carga. Todo ello vive solo hasta el siguiente reinicio y nunca se guarda en los ajustes.

![Screenshot](docs/screenshot.png)

| Tema claro | Tema oscuro |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Características

* Pestañas con un botón «+», botones de cierre por pestaña y reordenación por arrastrar y soltar; la tira de pestañas es la barra de título.
* Ventana sin marco: arrástrala por la barra de título, haz doble clic para maximizar, redimensiónala desde los bordes y la esquina inferior derecha.
* `target="_blank"` y las ventanas emergentes de JavaScript se abren en pestañas nuevas mediante un `QWebEngineView::createWindow()` sobrescrito.
* Navegación: atrás, adelante, recargar/detener, inicio, progreso de carga en la barra de estado.
* Barra de direcciones inteligente: URL, `localhost`, direcciones IP, rutas de archivo y búsqueda (DuckDuckGo, Google, Yandex o Bing) en un solo campo.
* Marcadores e historial con menús, además de «Borrar historial» (Ctrl+Shift+Delete).
* Gestor de descargas con progreso y una acción «mostrar en la carpeta».
* **Bloqueo de anuncios y rastreadores** con las listas uBlock Origin, EasyList y EasyPrivacy: reglas de red, excepciones `@@`, opciones `domain`/`third-party`/tipo de recurso, ocultación cosmética de elementos, lista blanca por sitio, contador de bloqueos y actualización automática de las listas.
* **Extensiones**: instálalas desde el botón de la Chrome Web Store, un enlace (Ctrl+Shift+I), un `.crx`, un `.zip` o una carpeta sin empaquetar; actívalas, desactívalas y elimínalas; abre la página de opciones propia de la extensión. Cada extensión cargada obtiene un botón real en la barra de herramientas con su propio icono y una ventana emergente renderizada por `QWebEngineView`, no una imitación dibujada.
* Las extensiones sin empaquetar en `./extensions` junto al binario (o en el directorio de datos) se detectan automáticamente al iniciar.
* Temas: oscuro, claro o seguir al sistema. El tema se aplica a todo el shell.
* «Смешнявки» (bromas): «ня» rosa, una ventana que huye del cursor, «ня~» en la barra de estado, temblor de ventana al fallar una carga, una barra de direcciones rosa. Se reinician al reiniciar y no se guardan.
* Instancia única: al lanzar Angy de nuevo, la URL se reenvía a la ventana en ejecución en lugar de iniciar un segundo navegador.
* DevTools con F12.

## Requisitos

* **Linux** con Qt 6.7 o superior: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — el archivo portátil listo ya contiene Qt y el runtime de Visual C++;
* para compilar: CMake 3.21+, un compilador de C++17 (GCC, Clang o MSVC) y Qt con WebEngine.

Las extensiones necesitan la API de extensiones de Qt WebEngine, que apareció en **Qt 6.8**. En Qt 6.7 Angy se compila sin el subsistema de extensiones — todo lo demás funciona.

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

## Instalación

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

El script compila Angy, lo copia a `~/.local/share/angy`, crea el
comando `~/.local/bin/angy` y añade una entrada «Angy» al menú de aplicaciones.
Asegúrate de que `~/.local/bin` esté en tu `PATH`.

Compilación manual:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Paquetes listos para usar

Hay paquetes precompilados disponibles en [releases](https://github.com/emflekw/angy/releases):

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: descomprime y ejecuta `Angy.exe`;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — archivo de código fuente portátil con `install.sh`.

Las sumas de verificación están en `SHA256SUMS`.

La compilación para Windows no tiene extensiones: las compilaciones oficiales de Qt
para Windows posteriores a 6.7 no incluyen Qt WebEngine, y Qt 6.7 aún no tiene la API del gestor de extensiones.

## Uso

Abre «Angy» desde el menú de aplicaciones o ejecuta:

```bash
angy
angy https://example.com/
```

### Atajos de teclado

| Atajo | Acción |
| --- | --- |
| `Ctrl+T` | nueva pestaña |
| `Ctrl+W` | cerrar pestaña |
| `Ctrl+R` | recargar / detener |
| `Ctrl+L` | enfocar la barra de direcciones |
| `Ctrl+D` | añadir marcador |
| `Ctrl+,` | ajustes |
| `Ctrl+Shift+E` | extensiones |
| `Ctrl+Shift+I` | instalar extensión desde un enlace |
| `Ctrl+Shift+Delete` | borrar historial |
| `F12` | herramientas de desarrollador |
| `Alt+Left` / `Alt+Right` | atrás / adelante |
| `Alt+Home` | página de inicio |
| `Ctrl+Q` | salir |

Escribe «ня» en la barra de direcciones para una sorpresa.

### Extensiones

* instalar desde la página de la Chrome Web Store: el botón «Instalar extensión desde esta página» aparece en la barra de herramientas;
* instalar por enlace: `Ctrl+Shift+I`, pega el enlace a un `.crx` o a la página de la Web Store;
* instalar un archivo o una carpeta local desde la ventana de extensiones;
* cada extensión obtiene su propio botón en la barra de herramientas; al hacer clic se abre la ventana emergente real de la extensión en un `QWebEngineView`;
* las extensiones sin empaquetar colocadas en `./extensions` se cargan al iniciar.

## Cómo funciona

* **Shell** — `QMainWindow` sin marco del sistema: el `TitleBar` personalizado aloja el `QTabBar` y los botones de la ventana, la segunda fila aloja la navegación, la barra de direcciones, los botones de extensiones y el menú hamburguesa. El movimiento y el redimensionado usan `startSystemMove()` / `startSystemResize()`, así que se comporta correctamente en Wayland.
* **Motor** — un `QWebEngineProfile("Angy")` persistente con caché HTTP en disco y cookies persistentes; cada pestaña es un `QWebEngineView` dentro de un `QStackedWidget`. El perfil vive en el directorio de datos estándar de Qt, los ajustes en `QSettings`.
* **Extensiones** — `QWebEngineExtensionManager` carga las extensiones, y una pequeña capa de compatibilidad registra el esquema `chrome-extension://` y parchea los service workers de las extensiones para que las páginas de opciones terminen de inicializarse. Las ventanas emergentes son ventanas `QWebEngineView` reales vinculadas a la URL de la extensión.
* **Bloqueo de anuncios** — un `QWebEngineUrlRequestInterceptor` analiza la sintaxis de uBlock Origin/EasyList/EasyPrivacy en conjuntos de reglas con indexación por tokens y aplica reglas de red, además un script inyecta filtros cosméticos. Las listas se descargan y se almacenan en caché.
* **Barra de direcciones** — la entrada se clasifica (URL, `localhost`, IP, ruta de archivo existente o consulta de búsqueda) y se convierte en una `QUrl`.
* **Смешнявки** — un singleton `FunMode` que mantiene el estado solo en memoria y emite `changed`; el shell aplica estilos y temporizadores a partir de él. Nada se escribe en `QSettings`.

## Limitaciones

* Las extensiones no están disponibles en la compilación para Windows (Qt 6.7 allí); en Linux con Qt 6.8+ funcionan.
* Sin sincronización, sin cuentas, sin nube: los marcadores, el historial, los ajustes y el perfil son locales.
* Angy es un shell alrededor de Chromium, no un motor nuevo: el renderizado de páginas, JavaScript y los estándares web son de Qt WebEngine.
* Las «смешнявки» son intencionadamente tontas y se reinician al reiniciar.

## Probado en

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, extensiones activadas);
* Windows 10/11 x64 (Qt 6.7.3, sin extensiones) — el archivo portátil de la página de releases.

## Desinstalación

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## Licencia

MIT — consulta [LICENSE](LICENSE).
