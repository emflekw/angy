#!/usr/bin/env bash
# Собирает .deb, .rpm, .pkg.tar.zst и переносимый tar.gz в dist/.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${1:-$(sed -n 's/^    VERSION \([0-9.]*\)$/\1/p' "$ROOT/CMakeLists.txt" | head -1)}"
RELEASE="1"
OUT="$ROOT/dist"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/angy-pack.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT

if [ -z "$VERSION" ]; then
    echo "Не удалось определить версию" >&2
    exit 1
fi

mkdir -p "$OUT" "$WORK/src"

# ---------- исходники и сборка ----------
if git -C "$ROOT" rev-parse --git-dir >/dev/null 2>&1; then
    git -C "$ROOT" archive --format=tar.gz \
        --prefix="angy-$VERSION/" -o "$WORK/src/angy-$VERSION.tar.gz" HEAD
else
    tar -C "$ROOT" --exclude=build --exclude=dist --exclude=.git \
        --transform "s,^,angy-$VERSION/," -czf "$WORK/src/angy-$VERSION.tar.gz" .
fi

echo "Сборка Angy $VERSION…"
cmake -S "$ROOT" -B "$WORK/build" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$WORK/build" -j"$(nproc)" >/dev/null

stage() {
    local root="$1"
    install -Dm755 "$WORK/build/Angy" "$root/usr/bin/angy"
    install -Dm644 "$ROOT/resources/angy.svg" \
        "$root/usr/share/icons/hicolor/scalable/apps/angy.svg"

    install -d "$root/usr/share/applications"
    sed "s|@BIN@|/usr/bin/angy|g" \
        "$ROOT/share/angy.desktop.in" \
        > "$root/usr/share/applications/angy.desktop"
    chmod 0644 "$root/usr/share/applications/angy.desktop"

    install -Dm644 "$ROOT/LICENSE" "$root/usr/share/doc/angy/copyright"
    install -Dm644 "$ROOT/README.md" "$root/usr/share/doc/angy/README.md"
}

# ---------- .deb ----------
DEB="$WORK/deb"
stage "$DEB"
mkdir -p "$DEB/DEBIAN"
INSTALLED_SIZE="$(du -sk "$DEB" | cut -f1)"
cat > "$DEB/DEBIAN/control" <<EOF
Package: angy
Version: $VERSION
Section: web
Priority: optional
Architecture: amd64
Maintainer: Angy <angy@example.com>
Installed-Size: $INSTALLED_SIZE
Depends: libqt6core6, libqt6gui6, libqt6widgets6, libqt6network6, libqt6webchannel6, libqt6webenginecore6, libqt6webenginewidgets6, libqt6positioning6, libqt6printsupport6, libqt6qml6, libqt6quick6
Description: Angy — lightweight browser on Qt 6 / Qt WebEngine
 Angy is a lightweight web browser built with C++17 and Qt 6: a custom
 frameless shell with tabs in the title bar, a smart address bar,
 bookmarks, history, downloads, real Chrome/WebExtensions with native
 popups, built-in ad blocking on uBlock Origin / EasyList lists, themes
 and a few jokes.
EOF
chmod 0644 "$DEB/DEBIAN/control"
(cd "$DEB" && find usr -type f -exec md5sum {} + > DEBIAN/md5sums)
chmod 0644 "$DEB/DEBIAN/md5sums"
(cd "$DEB" && tar --owner=0 --group=0 --numeric-owner -czf "$WORK/data.tar.gz" ./usr)
(cd "$DEB/DEBIAN" && tar --owner=0 --group=0 --numeric-owner -czf "$WORK/control.tar.gz" ./control ./md5sums)
printf '2.0\n' > "$WORK/debian-binary"
(cd "$WORK" && ar rc "$OUT/angy_${VERSION}_amd64.deb" \
    debian-binary control.tar.gz data.tar.gz)

# ---------- .rpm ----------
RPMTOP="$WORK/rpm"
mkdir -p "$RPMTOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
cp "$WORK/src/angy-$VERSION.tar.gz" "$RPMTOP/SOURCES/"
sed "s/^Version:.*/Version:        $VERSION/; s/^Release:.*/Release:        $RELEASE%{?dist}/" \
    "$ROOT/packaging/rpm/angy.spec" > "$RPMTOP/SPECS/angy.spec"
rpmbuild -bb --quiet --nodeps \
    --define "_topdir $RPMTOP" \
    "$RPMTOP/SPECS/angy.spec" >/dev/null
cp "$RPMTOP/RPMS/x86_64/angy-$VERSION-$RELEASE"*.x86_64.rpm \
    "$OUT/angy-${VERSION}-${RELEASE}.x86_64.rpm"

# ---------- Arch Linux ----------
ARCH="$WORK/arch"
stage "$ARCH"
SIZE="$(du -sb "$ARCH/usr" | cut -f1)"
cat > "$ARCH/.PKGINFO" <<EOF
pkgname = angy
pkgbase = angy
pkgver = $VERSION-$RELEASE
pkgdesc = Lightweight cross-platform browser on Qt 6 / Qt WebEngine with real Chrome extensions
url = https://github.com/emflekw/angy
builddate = $(date +%s)
packager = Angy <angy@example.com>
size = $SIZE
arch = x86_64
license = MIT
depend = qt6-base
depend = qt6-webengine
depend = qt6-webchannel
depend = qt6-positioning
EOF
chmod 0644 "$ARCH/.PKGINFO"
(cd "$ARCH" && bsdtar -czf .MTREE --format=mtree \
    --options='!all,use-set,type,uid,gid,mode,time,size,md5,sha256,link' \
    .PKGINFO usr)
(cd "$ARCH" && bsdtar --zstd --uid 0 --gid 0 -cf \
    "$OUT/angy-${VERSION}-${RELEASE}-x86_64.pkg.tar.zst" \
    .PKGINFO .MTREE usr)

# ---------- переносимый архив ----------
cp "$WORK/src/angy-$VERSION.tar.gz" "$OUT/Angy-${VERSION}.tar.gz"

# ---------- контрольные суммы ----------
(cd "$OUT" && sha256sum Angy-* angy_* angy-* > SHA256SUMS)

echo "Готово: $OUT"
ls -lh "$OUT"
