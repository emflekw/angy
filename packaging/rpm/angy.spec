Name:           angy
Version:        1.0.0
Release:        1%{?dist}
Summary:        Lightweight browser on Qt 6 / Qt WebEngine with real Chrome extensions
License:        MIT
URL:            https://github.com/emflekw/angy
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtwebengine-devel
BuildRequires:  qt6-qtwebchannel-devel
BuildRequires:  qt6-qtpositioning-devel
Requires:       qt6-qtbase
Requires:       qt6-qtwebengine
Requires:       qt6-qtwebchannel
Requires:       qt6-qtpositioning

%description
Angy is a lightweight cross-platform web browser built with C++17 and
Qt 6 (Widgets + WebEngineWidgets): a custom frameless shell with tabs in
the title bar, a smart address bar, bookmarks, history, a download
manager, real Chrome/WebExtensions with their native popups, built-in ad
blocking on uBlock Origin / EasyList lists, themes and a few jokes.

%prep
%setup -q

%build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel "$(nproc)"

%install
install -Dm755 build/Angy %{buildroot}%{_bindir}/angy
install -Dm644 resources/angy.svg \
    %{buildroot}%{_datadir}/icons/hicolor/scalable/apps/angy.svg

install -d %{buildroot}%{_datadir}/applications
cat > %{buildroot}%{_datadir}/applications/angy.desktop <<'EOF'
[Desktop Entry]
Type=Application
Version=1.5
Name=Angy
GenericName=Web Browser
GenericName[ru]=Веб-браузер
Comment=Compact browser on Qt 6 / Qt WebEngine
Comment[ru]=Компактный браузер на Qt 6 / Qt WebEngine
Exec=/usr/bin/angy %U
TryExec=/usr/bin/angy
Icon=angy
Terminal=false
Categories=Network;WebBrowser;
Keywords=browser;web;internet;
Keywords[ru]=браузер;интернет;
StartupNotify=true
StartupWMClass=Angy
MimeType=text/html;x-scheme-handler/http;x-scheme-handler/https;
EOF

install -Dm644 LICENSE %{buildroot}%{_datadir}/licenses/angy/LICENSE
install -Dm644 README.md %{buildroot}%{_datadir}/doc/angy/README.md

%files
%{_bindir}/angy
%{_datadir}/applications/angy.desktop
%{_datadir}/icons/hicolor/scalable/apps/angy.svg
%{_datadir}/licenses/angy/LICENSE
%{_datadir}/doc/angy/README.md

%changelog
* Mon Dec 07 2026 Angy <angy@example.com> - 1.0.0-1
- Initial package
