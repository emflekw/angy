#!/usr/bin/env bash
# Удаление Angy, установленной через install.sh.
set -euo pipefail

DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
PREFIX="$DATA/angy"
BIN="$HOME/.local/bin"
APPS="$DATA/applications"
ICONS="$DATA/icons/hicolor/scalable/apps"

echo "Удаление Angy…"

if [ -e "$BIN/angy" ] && [ ! -L "$BIN/angy" ]; then
    rm -f "$BIN/angy"
fi
rm -f "$APPS/angy.desktop"
rm -f "$ICONS/angy.svg"
rm -rf "$PREFIX"

if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f "$DATA/icons/hicolor" 2>/dev/null || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
    kbuildsycoca6 >/dev/null 2>&1 || true
fi

echo "Готово."
echo
echo "Профиль и настройки не тронуты:"
echo "  ~/.config/Angy"
echo "  ~/.local/share/Angy"
echo "Удалите их вручную, если они больше не нужны."
