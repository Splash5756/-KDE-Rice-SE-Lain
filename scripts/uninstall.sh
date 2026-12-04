#!/usr/bin/env bash
set -euo pipefail

# Cleanly removes all Splashy Suite widgets, panels, wallpaper plugins, theme,
# icons, ThemeManager app, and shared C++ libraries.
# Pass --purge-config to also delete ~/.config/splashy/ (theme.xml & notes.json).

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PURGE_CFG=0
TARGET="all"

for arg in "$@"; do
    if [[ "$arg" == "--purge-config" ]]; then
        PURGE_CFG=1
    else
        TARGET="$arg"
    fi
done

get_plugin_id() {
    python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["KPlugin"]["Id"])' "$1/metadata.json"
}

remove_applet() {
    local src="$1"
    local plugin_id
    plugin_id="$(get_plugin_id "$src")"
    if kpackagetool6 --type Plasma/Applet --show "$plugin_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Applet --remove "$plugin_id"
        echo "[uninstall] Applet kaldırıldı: $plugin_id"
    else
        echo "[uninstall] Zaten kurulu değil: $plugin_id"
    fi
}

remove_wallpaper() {
    local wp_id="$1"
    if kpackagetool6 --type Plasma/Wallpaper --show "$wp_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Wallpaper --remove "$wp_id"
        echo "[uninstall] Wallpaper kaldırıldı: $wp_id"
    fi
}

if [[ "$TARGET" != "all" ]]; then
    if [[ -f "$ROOT_DIR/widgets/$TARGET/metadata.json" ]]; then
        remove_applet "$ROOT_DIR/widgets/$TARGET"
    elif [[ -f "$ROOT_DIR/panels/$TARGET/metadata.json" ]]; then
        remove_applet "$ROOT_DIR/panels/$TARGET"
    else
        echo "[uninstall] Hata: '$TARGET' bulunamadı." >&2
        exit 1
    fi
    exit 0
fi

# 1. Remove all Widgets and Panel Islands
for base in "$ROOT_DIR/widgets" "$ROOT_DIR/panels"; do
    [[ -d "$base" ]] || continue
    for dir in "$base"/*; do
        [[ -f "$dir/metadata.json" ]] && remove_applet "$dir"
    done
done

# 2. Remove Wallpaper plugins
remove_wallpaper "Wallpaper.Splashy.Animated"
remove_wallpaper "com.kdeanimatedgifwp.wallpaper"

# 3. Remove Plasma Style, Color Scheme, Icons, App, and Shared Libraries
rm -rf "$HOME/.local/share/plasma/desktoptheme/Splashy-Wired"
rm -f  "$HOME/.local/share/color-schemes/Splashy.colors"
rm -rf "$HOME/.local/share/icons/Splashy-Icons"
rm -rf "$HOME/.local/share/splashy"
rm -rf "$HOME/.local/lib/splashy"
rm -f  "$HOME/.local/bin/splashy-theme-manager"
rm -f  "$HOME/.local/share/applications/App.Splashy.ThemeManager.desktop"

if [[ "$PURGE_CFG" -eq 1 ]]; then
    rm -rf "$HOME/.config/splashy"
    echo "[uninstall] Kullanıcı ayarları temizlendi: ~/.config/splashy"
else
    echo "[uninstall] Kullanıcı ayarları korundu (~/.config/splashy). Silmek için --purge-config ekle."
fi

echo ""
echo "[uninstall] Splashy Suite tamamen kaldırıldı."
echo "İpucu: Orijinal KDE paneline dönmek için './scripts/restore-default-panel.sh' ve ardından"
echo "'systemctl --user restart plasma-plasmashell' çalıştırabilirsin."
