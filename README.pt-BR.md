# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português (Brasil)** · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> Feito por diversão e vibe-coded com **DeepSeek V4.1 Flash**. Não leve muito a sério 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** é um navegador web leve e multiplataforma criado com **C++17 e Qt 6** (Widgets + WebEngineWidgets). Sem Electron, sem Node.js, sem um runtime empacotado de 150 MB: a interface é Qt Widgets e o motor é Qt WebEngine (Chromium). Ele tem:

* **um shell próprio** — uma janela sem moldura com a faixa de abas dentro da barra de título, uma barra de endereço fina, uma barra de ferramentas compacta e um menu hambúrguer;
* **extensões de verdade** — extensões Chrome/WebExtensions instaladas da Chrome Web Store, de um CRX, de um ZIP ou de uma pasta, com suas próprias janelas popup nativas e seus próprios botões na barra de ferramentas;
* **bloqueio de anúncios integrado** — filtragem de rede e cosmética com regras do uBlock Origin, EasyList e EasyPrivacy, com uma lista de permissões e um contador;
* **algumas piadas** — a aba «смешнявки» nas configurações: um «ня» rosa, uma janela que foge do cursor, «ня~» na barra de status e tremor da janela em um carregamento falho. Tudo isso existe só até a próxima reinicialização e nunca é gravado nas configurações.

![Screenshot](docs/screenshot.png)

| Tema claro | Tema escuro |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Recursos

* Abas com um botão «+», botões de fechar por aba e reordenação por arrastar e soltar; a faixa de abas é a barra de título.
* Janela sem moldura: arraste-a pela barra de título, dê um clique duplo para maximizar, redimensione pelas bordas e pelo canto inferior direito.
* `target="_blank"` e popups de JavaScript abrem em novas abas por meio de um `QWebEngineView::createWindow()` sobrescrito.
* Navegação: voltar, avançar, recarregar/parar, início, progresso de carregamento na barra de status.
* Barra de endereço inteligente: URLs, `localhost`, endereços IP, caminhos de arquivo e busca (DuckDuckGo, Google, Yandex ou Bing) em um único campo.
* Favoritos e histórico com menus, além de «Limpar histórico» (Ctrl+Shift+Delete).
* Gerenciador de downloads com progresso e uma ação «mostrar na pasta».
* **Bloqueio de anúncios e rastreadores** com as listas uBlock Origin, EasyList e EasyPrivacy: regras de rede, exceções `@@`, opções `domain`/`third-party`/tipo de recurso, ocultação cosmética de elementos, lista de permissões por site, contador de bloqueios e atualização automática das listas.
* **Extensões**: instale pelo botão da Chrome Web Store, por um link (Ctrl+Shift+I), por um `.crx`, um `.zip` ou uma pasta descompactada; ative, desative e remova; abra a página de opções própria da extensão. Cada extensão carregada ganha um botão real na barra de ferramentas com seu próprio ícone e um popup renderizado pelo `QWebEngineView` — não uma imitação desenhada.
* Extensões descompactadas em `./extensions` ao lado do binário (ou no diretório de dados) são detectadas automaticamente na inicialização.
* Temas: escuro, claro ou seguir o sistema. O tema é aplicado a todo o shell.
* «Смешнявки» (piadas): «ня» rosa, uma janela que foge do cursor, «ня~» na barra de status, tremor da janela em um carregamento falho, uma barra de endereço rosa. Elas são redefinidas ao reiniciar e não são salvas.
* Instância única: abrir o Angy novamente encaminha a URL para a janela em execução em vez de iniciar um segundo navegador.
* DevTools com F12.

## Requisitos

* **Linux** com Qt 6.7 ou mais recente: `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning`;
* **Windows 10/11 x64** — o arquivo portátil pronto já contém Qt e o runtime do Visual C++;
* para compilar: CMake 3.21+, um compilador C++17 (GCC, Clang ou MSVC) e Qt com WebEngine.

As extensões precisam da API de extensões do Qt WebEngine, que surgiu no **Qt 6.8**. No Qt 6.7 o Angy compila sem o subsistema de extensões — todo o resto funciona.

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

## Instalação

```bash
git clone https://github.com/emflekw/angy.git
cd angy
./install.sh
```

O script compila o Angy, copia-o para `~/.local/share/angy`, cria o
comando `~/.local/bin/angy` e adiciona uma entrada «Angy» ao menu de aplicativos.
Certifique-se de que `~/.local/bin` esteja no seu `PATH`.

Compilação manual:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Pacotes prontos

Pacotes pré-compilados estão disponíveis em [releases](https://github.com/emflekw/angy/releases):

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64: descompacte e execute `Angy.exe`;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux: `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst`;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu: `sudo apt install ./angy_1.0.0_amd64.deb`;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE: `sudo dnf install ./angy-1.0.0-1.x86_64.rpm`;
* `Angy-1.0.0.tar.gz` — arquivo portátil de código-fonte com `install.sh`.

Os checksums estão em `SHA256SUMS`.

A compilação para Windows não tem extensões: compilações oficiais do Qt para Windows
mais recentes que a 6.7 não incluem o Qt WebEngine, e o Qt 6.7 ainda não tem a API do gerenciador de extensões.

## Uso

Abra o «Angy» no menu de aplicativos ou execute:

```bash
angy
angy https://example.com/
```

### Atalhos de teclado

| Atalho | Ação |
| --- | --- |
| `Ctrl+T` | nova aba |
| `Ctrl+W` | fechar aba |
| `Ctrl+R` | recarregar / parar |
| `Ctrl+L` | focar a barra de endereço |
| `Ctrl+D` | adicionar favorito |
| `Ctrl+,` | configurações |
| `Ctrl+Shift+E` | extensões |
| `Ctrl+Shift+I` | instalar extensão a partir de um link |
| `Ctrl+Shift+Delete` | limpar histórico |
| `F12` | ferramentas de desenvolvedor |
| `Alt+Left` / `Alt+Right` | voltar / avançar |
| `Alt+Home` | página inicial |
| `Ctrl+Q` | sair |

Digite «ня» na barra de endereço para uma surpresa.

### Extensões

* instalar na página da Chrome Web Store: o botão «Instalar extensão desta página» aparece na barra de ferramentas;
* instalar por link: `Ctrl+Shift+I`, cole o link para um `.crx` ou para a página da Web Store;
* instalar um arquivo ou uma pasta local pela janela de extensões;
* cada extensão ganha seu próprio botão na barra de ferramentas; clicar nele abre o popup real da extensão em um `QWebEngineView`;
* extensões descompactadas colocadas em `./extensions` são carregadas na inicialização.

## Como funciona

* **Shell** — `QMainWindow` sem moldura do sistema: o `TitleBar` personalizado hospeda o `QTabBar` e os botões da janela, a segunda linha hospeda a navegação, a barra de endereço, os botões de extensões e o menu hambúrguer. Mover e redimensionar usam `startSystemMove()` / `startSystemResize()`, então ele se comporta corretamente no Wayland.
* **Motor** — um `QWebEngineProfile("Angy")` persistente com cache HTTP em disco e cookies persistentes; cada aba é um `QWebEngineView` dentro de um `QStackedWidget`. O perfil fica no diretório de dados padrão do Qt, as configurações em `QSettings`.
* **Extensões** — `QWebEngineExtensionManager` carrega as extensões, e uma pequena camada de compatibilidade registra o esquema `chrome-extension://` e aplica patches nos service workers das extensões para que as páginas de opções terminem de inicializar. Os popups são janelas `QWebEngineView` reais vinculadas à URL da extensão.
* **Bloqueio de anúncios** — um `QWebEngineUrlRequestInterceptor` analisa a sintaxe do uBlock Origin/EasyList/EasyPrivacy em conjuntos de regras com indexação por tokens e aplica regras de rede, além de um script injetar filtros cosméticos. As listas são baixadas e armazenadas em cache.
* **Barra de endereço** — a entrada é classificada (URL, `localhost`, IP, caminho de arquivo existente ou consulta de busca) e transformada em uma `QUrl`.
* **Смешнявки** — um singleton `FunMode` que mantém o estado apenas na memória e emite `changed`; o shell aplica estilos e timers a partir dele. Nada é gravado em `QSettings`.

## Limitações

* As extensões não estão disponíveis na compilação para Windows (Qt 6.7 lá); no Linux com Qt 6.8+ elas funcionam.
* Sem sincronização, sem contas, sem nuvem: favoritos, histórico, configurações e o perfil são locais.
* Angy é um shell em volta do Chromium, não um motor novo: a renderização de páginas, o JavaScript e os padrões web são do Qt WebEngine.
* As «смешнявки» são intencionalmente bobas e são redefinidas ao reiniciar.

## Testado em

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, extensões ativadas);
* Windows 10/11 x64 (Qt 6.7.3, sem extensões) — o arquivo portátil da página de releases.

## Desinstalação

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## Licença

MIT — consulte [LICENSE](LICENSE).
