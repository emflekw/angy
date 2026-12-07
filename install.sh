#!/usr/bin/env bash
# Установка Angy в домашний каталог пользователя.
set -euo pipefail

SRC="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
PREFIX="$DATA/angy"
BIN="$HOME/.local/bin"
APPS="$DATA/applications"
ICONS="$DATA/icons/hicolor/scalable/apps"

if ! command -v cmake >/dev/null 2>&1; then
    echo "Не найден cmake. Установите его и повторите." >&2
    exit 1
fi

BUILD="$(mktemp -d "${TMPDIR:-/tmp}/angy-build.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

echo "Сборка Angy…"
cmake -S "$SRC" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$BUILD" -j"$(nproc)" >/dev/null

mkdir -p "$PREFIX" "$BIN" "$APPS" "$ICONS"

install -m 0755 "$BUILD/Angy" "$PREFIX/Angy"
install -m 0644 "$SRC/resources/angy.svg" "$PREFIX/angy.svg"
install -m 0755 "$SRC/uninstall.sh" "$PREFIX/uninstall.sh"
install -m 0644 "$SRC/resources/angy.svg" "$ICONS/angy.svg"

cat > "$BIN/angy" <<EOF
#!/bin/sh
exec "$PREFIX/Angy" "\$@"
EOF
chmod 0755 "$BIN/angy"

sed "s|@BIN@|$BIN/angy|g" \
    "$SRC/share/angy.desktop.in" > "$APPS/angy.desktop"

if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$APPS/angy.desktop" || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f "$DATA/icons/hicolor" 2>/dev/null || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
    kbuildsycoca6 >/dev/null 2>&1 || true
fi

echo "Готово."
echo "  файлы:  $PREFIX"
echo "  запуск: $BIN/angy"
echo "  меню:   «Angy»"
echo
echo "Если приложение уже было запущено — закройте его, чтобы"
echo "следующий запуск подхватил новую версию:"
echo "  $BIN/angy"
