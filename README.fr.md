# Angy

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · **Français** · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [🤡 Рофлянский](README.rofl.md)

> Fait pour le plaisir et vibe-codé avec **DeepSeek V4.1 Flash**. Ne le prenez pas trop au sérieux 🙂

![vibe coded](https://img.shields.io/badge/vibe--coded-DeepSeek%20V4.1%20Flash-blueviolet)

![License](https://img.shields.io/badge/license-MIT-green) ![Qt](https://img.shields.io/badge/Qt-6.7%2B-41CD52?logo=qt&logoColor=white) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-blue)

**Angy** est un navigateur web léger et multiplateforme écrit en **C++17 et Qt 6** (Widgets + WebEngineWidgets). Pas d'Electron, pas de Node.js, pas de runtime de 150 Mo embarqué : l'interface repose sur Qt Widgets et le moteur est Qt WebEngine (Chromium). Il propose :

* **une coque personnalisée** — une fenêtre sans cadre avec la bande d'onglets dans la barre de titre, une barre d'adresse fine, une barre d'outils compacte et un menu hamburger ;
* **de vraies extensions** — des extensions Chrome/WebExtensions installées depuis le Chrome Web Store, un fichier CRX, un ZIP ou un dossier, avec leurs propres fenêtres contextuelles natives et leurs propres boutons dans la barre d'outils ;
* **un bloqueur de publicités intégré** — filtrage réseau et cosmétique selon les règles d'uBlock Origin, EasyList et EasyPrivacy, avec liste blanche et compteur ;
* **quelques blagues** — l'onglet « смешнявки » dans les paramètres : un « ня » rose, une fenêtre qui fuit le curseur, « ня~ » dans la barre d'état et une secousse de la fenêtre en cas d'échec de chargement. Tout cela ne dure que jusqu'au prochain redémarrage et n'est jamais écrit dans les paramètres.

![Screenshot](docs/screenshot.png)

| Thème clair | Thème sombre |
| --- | --- |
| ![Light theme](docs/screenshot-light.png) | ![Dark theme](docs/screenshot-dark.png) |

## Fonctionnalités

* Onglets avec un bouton « + », un bouton de fermeture par onglet et une réorganisation par glisser-déposer ; la bande d'onglets est la barre de titre.
* Fenêtre sans cadre : déplacez-la par la barre de titre, double-cliquez pour maximiser, redimensionnez depuis les bords et le coin inférieur droit.
* `target="_blank"` et les popups JavaScript s'ouvrent dans de nouveaux onglets via un `QWebEngineView::createWindow()` redéfini.
* Navigation : précédent, suivant, recharger/arrêter, accueil, progression du chargement dans la barre d'état.
* Barre d'adresse intelligente : URL, `localhost`, adresses IP, chemins de fichiers et recherche (DuckDuckGo, Google, Yandex ou Bing) dans un seul champ.
* Marque-pages et historique avec menus, plus « Effacer l'historique » (Ctrl+Shift+Delete).
* Gestionnaire de téléchargements avec progression et une action « afficher dans le dossier ».
* **Blocage des publicités et des traqueurs** basé sur les listes uBlock Origin, EasyList et EasyPrivacy : règles réseau, exceptions `@@`, options `domain`/`third-party`/type de ressource, masquage cosmétique d'éléments, liste blanche par site, compteur de blocages et mise à jour automatique des listes.
* **Extensions** : installation depuis le bouton du Chrome Web Store, un lien (Ctrl+Shift+I), un `.crx`, un `.zip` ou un dossier décompressé ; activation, désactivation et suppression ; ouverture de la page d'options propre à l'extension. Chaque extension chargée obtient un vrai bouton dans la barre d'outils avec son propre icône et un popup rendu par `QWebEngineView` — pas une imitation dessinée.
* Les extensions décompressées dans `./extensions` à côté du binaire (ou dans le répertoire de données) sont détectées automatiquement au démarrage.
* Thèmes : sombre, clair ou suivre le système. Le thème s'applique à toute la coque.
* « Смешнявки » (blagues) : « ня » rose, une fenêtre qui fuit le curseur, « ня~ » dans la barre d'état, une secousse de la fenêtre en cas d'échec de chargement, une barre d'adresse rose. Elles se réinitialisent au redémarrage et ne sont pas enregistrées.
* Instance unique : relancer Angy transmet l'URL à la fenêtre en cours au lieu de démarrer un second navigateur.
* DevTools avec F12.

## Prérequis

* **Linux** avec Qt 6.7 ou plus récent : `qt6-base`, `qt6-webengine`, `qt6-webchannel`, `qt6-positioning` ;
* **Windows 10/11 x64** — l'archive portable prête à l'emploi contient déjà Qt et le runtime Visual C++ ;
* pour compiler : CMake 3.21+, un compilateur C++17 (GCC, Clang ou MSVC) et Qt avec WebEngine.

Les extensions nécessitent l'API d'extensions de Qt WebEngine, apparue dans **Qt 6.8**. Sur Qt 6.7, Angy se compile sans le sous-système d'extensions — tout le reste fonctionne.

Arch Linux / CachyOS :

```bash
sudo pacman -S --needed qt6-base qt6-webengine qt6-webchannel qt6-positioning \
    cmake ninja gcc
```

Debian / Ubuntu :

```bash
sudo apt install qt6-base-dev qt6-webengine-dev qt6-webchannel-dev \
    qt6-positioning-dev cmake ninja-build g++ qml6-module-qtquick \
    qml6-module-qtquick-controls qml6-module-qtquick-layouts qt6-declarative-dev
```

Fedora :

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

Le script compile Angy, le copie dans `~/.local/share/angy`, crée la commande
`~/.local/bin/angy` et ajoute une entrée « Angy » au menu des applications.
Assurez-vous que `~/.local/bin` figure dans votre `PATH`.

Compilation manuelle :

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/Angy
```

## Paquets prêts à l'emploi

Des paquets précompilés sont disponibles dans les [releases](https://github.com/emflekw/angy/releases) :

* `Angy-1.0.0-windows-x64.zip` — Windows 10/11 x64 : décompressez et lancez `Angy.exe` ;
* `angy-1.0.0-1-x86_64.pkg.tar.zst` — Arch Linux : `sudo pacman -U ./angy-1.0.0-1-x86_64.pkg.tar.zst` ;
* `angy_1.0.0_amd64.deb` — Debian/Ubuntu : `sudo apt install ./angy_1.0.0_amd64.deb` ;
* `angy-1.0.0-1.x86_64.rpm` — Fedora/openSUSE : `sudo dnf install ./angy-1.0.0-1.x86_64.rpm` ;
* `Angy-1.0.0.tar.gz` — archive source portable avec `install.sh`.

Les sommes de contrôle se trouvent dans `SHA256SUMS`.

La version Windows n'a pas d'extensions : les builds officiels de Qt pour Windows plus récents
que 6.7 ne fournissent pas Qt WebEngine, et Qt 6.7 n'a pas encore d'API de gestionnaire d'extensions.

## Utilisation

Ouvrez « Angy » depuis le menu des applications ou lancez :

```bash
angy
angy https://example.com/
```

### Raccourcis clavier

| Raccourci | Action |
| --- | --- |
| `Ctrl+T` | nouvel onglet |
| `Ctrl+W` | fermer l'onglet |
| `Ctrl+R` | recharger / arrêter |
| `Ctrl+L` | focaliser la barre d'adresse |
| `Ctrl+D` | ajouter un marque-page |
| `Ctrl+,` | paramètres |
| `Ctrl+Shift+E` | extensions |
| `Ctrl+Shift+I` | installer une extension depuis un lien |
| `Ctrl+Shift+Delete` | effacer l'historique |
| `F12` | outils de développement |
| `Alt+Left` / `Alt+Right` | précédent / suivant |
| `Alt+Home` | page d'accueil |
| `Ctrl+Q` | quitter |

Tapez « ня » dans la barre d'adresse pour une surprise.

### Extensions

* installation depuis la page du Chrome Web Store : le bouton « Installer l'extension depuis cette page » apparaît dans la barre d'outils ;
* installation par lien : `Ctrl+Shift+I`, collez le lien vers un `.crx` ou la page du Web Store ;
* installation d'un fichier ou dossier local depuis la fenêtre des extensions ;
* chaque extension obtient son propre bouton dans la barre d'outils ; un clic ouvre le vrai popup de l'extension dans un `QWebEngineView` ;
* les extensions décompressées placées dans `./extensions` sont chargées au démarrage.

## Fonctionnement

* **Coque** — un `QMainWindow` sans cadre système : la `TitleBar` personnalisée héberge la `QTabBar` et les boutons de fenêtre, la deuxième ligne héberge la navigation, la barre d'adresse, les boutons d'extensions et le menu hamburger. Le déplacement et le redimensionnement utilisent `startSystemMove()` / `startSystemResize()`, ce qui garantit un comportement correct sous Wayland.
* **Moteur** — un `QWebEngineProfile("Angy")` persistant avec cache HTTP sur disque et cookies persistants ; chaque onglet est un `QWebEngineView` dans un `QStackedWidget`. Le profil réside dans le répertoire de données Qt standard, les paramètres dans `QSettings`.
* **Extensions** — `QWebEngineExtensionManager` charge les extensions, et une petite couche de compatibilité enregistre le schéma `chrome-extension://` et corrige les service workers d'extension pour que les pages d'options puissent terminer leur initialisation. Les popups sont de vraies fenêtres `QWebEngineView` liées à l'URL de l'extension.
* **Blocage des publicités** — un `QWebEngineUrlRequestInterceptor` analyse la syntaxe uBlock Origin/EasyList/EasyPrivacy en ensembles de règles avec indexation par jetons et applique les règles réseau ; de plus, un script injecte les filtres cosmétiques. Les listes sont téléchargées et mises en cache.
* **Barre d'adresse** — l'entrée est classée (URL, `localhost`, IP, chemin de fichier existant ou requête de recherche) puis convertie en `QUrl`.
* **Смешнявки** — un singleton `FunMode` qui ne garde son état qu'en mémoire et émet `changed` ; la coque en applique les styles et les minuteurs. Rien n'est écrit dans `QSettings`.

## Limites

* Les extensions sont indisponibles dans la version Windows (Qt 6.7) ; sous Linux avec Qt 6.8+, elles fonctionnent.
* Pas de synchronisation, pas de comptes, pas de cloud : les marque-pages, l'historique, les paramètres et le profil sont locaux.
* Angy est une coque autour de Chromium, pas un nouveau moteur : le rendu des pages, JavaScript et les standards du web sont ceux de Qt WebEngine.
* Les « смешнявки » sont volontairement loufoques et se réinitialisent au redémarrage.

## Testé sur

* Arch Linux / CachyOS, GNOME Wayland (Qt 6.10, extensions activées) ;
* Windows 10/11 x64 (Qt 6.7.3, sans extensions) — l'archive portable de la page des releases.

## Désinstallation

```bash
# from the repository folder — or, if it is gone:
./uninstall.sh
~/.local/share/angy/uninstall.sh

# packages:
sudo apt remove angy       # Debian / Ubuntu
sudo dnf remove angy       # Fedora
sudo pacman -R angy        # Arch Linux
```

## Licence

MIT — voir [LICENSE](LICENSE).
