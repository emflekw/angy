cmake_minimum_required(VERSION 3.21)

project(Angy
    VERSION 1.0.0
    DESCRIPTION "Angy - cross-platform web browser built with Qt 6"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.7 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    WebChannel
    WebEngineCore
    WebEngineWidgets
)

# Qt 6.7 exports Qt6::CorePrivate together with Qt6::Core, while newer
# releases also ship a separate Qt6CorePrivate CMake package.
if(NOT TARGET Qt6::CorePrivate)
    find_package(Qt6 REQUIRED COMPONENTS CorePrivate)
endif()

# Qt WebEngine gained the extension API (QWebEngineExtensionManager) in 6.8.
option(ANGY_ENABLE_EXTENSIONS
    "Build Chrome/WebExtensions support (requires Qt 6.8 or newer)" ON)
if(ANGY_ENABLE_EXTENSIONS AND Qt6_VERSION VERSION_LESS 6.8)
    message(STATUS
        "Qt ${Qt6_VERSION} has no WebEngine extension API; building without extensions")
    set(ANGY_ENABLE_EXTENSIONS OFF)
endif()

qt_add_executable(Angy
    WIN32
    MACOSX_BUNDLE
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/BrowserTab.h
    src/BrowserTab.cpp
    src/DownloadManager.h
    src/DownloadManager.cpp
    src/Settings.h
    src/Settings.cpp
    src/Theme.h
    src/Theme.cpp
    src/AdBlocker.h
    src/AdBlocker.cpp
    src/FunMode.h
    src/FunMode.cpp
    src/SettingsDialog.h
    src/SettingsDialog.cpp
    src/TitleBar.h
    src/TitleBar.cpp
)

if(ANGY_ENABLE_EXTENSIONS)
    target_sources(Angy PRIVATE
        src/ExtensionsDialog.h
        src/ExtensionsDialog.cpp
        src/ExtensionInstaller.h
        src/ExtensionInstaller.cpp
        src/ExtensionPopup.h
        src/ExtensionPopup.cpp
        src/ExtensionUtils.h
        src/ExtensionUtils.cpp
        src/ExtensionCompat.h
        src/ExtensionCompat.cpp
    )
else()
    target_compile_definitions(Angy PRIVATE ANGY_NO_EXTENSIONS)
endif()

qt_add_resources(Angy "angy_resources"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/extension-page-compat.js
        resources/extension-sw-compat.js
)

target_link_libraries(Angy PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::WebChannel
    Qt6::WebEngineCore
    Qt6::CorePrivate
    Qt6::WebEngineWidgets
)

set_target_properties(Angy PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Angy"
    MACOSX_BUNDLE_GUI_IDENTIFIER "local.angy.browser"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
    # Angy has no QML sources; skip qmlimportscanner (it cannot run when
    # cross-compiling for Windows).
    QT_QML_MODULE_NO_IMPORT_SCAN TRUE
)

if(MSVC)
    target_compile_options(Angy PRIVATE /utf-8 /W4 /permissive-)
else()
    target_compile_options(Angy PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GNUInstallDirs)
install(TARGETS Angy
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
