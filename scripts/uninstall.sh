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
        echo "[uninstall] Removed applet: $plugin_id"
    else
        echo "[uninstall] Not installed: $plugin_id"
    fi
}

remove_wallpaper() {
    local wp_id="$1"
    if kpackagetool6 --type Plasma/Wallpaper --show "$wp_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Wallpaper --remove "$wp_id"
        echo "[uninstall] Removed wallpaper: $wp_id"
    fi
}

if [[ "$TARGET" != "all" ]]; then
    if [[ -f "$ROOT_DIR/widgets/$TARGET/metadata.json" ]]; then
        remove_applet "$ROOT_DIR/widgets/$TARGET"
    elif [[ -f "$ROOT_DIR/panels/$TARGET/metadata.json" ]]; then
        remove_applet "$ROOT_DIR/panels/$TARGET"
    else
        echo "[uninstall] Error: '$TARGET' not found." >&2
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
rm -f  "$HOME/.config/alacritty/themes/splashy.toml"
rm -f  "$HOME/.local/share/konsole/Splashy.colorscheme"
rm -f  "$HOME/.local/share/konsole/Splashy.profile"
rm -f  "$HOME/.config/kitty/splashy-theme.conf"
[[ -f "$HOME/.config/fish/config.fish" ]] && sed -i "/splashy-prompt\.fish/d; /# Splashy Suite Wired prompt/d" "$HOME/.config/fish/config.fish"
[[ -f "$HOME/.bashrc" ]] && sed -i "/splashy-prompt\.bash/d; /# Splashy Suite Wired prompt/d" "$HOME/.bashrc"
[[ -x "$ROOT_DIR/scripts/apply-kwin-polish.sh" ]] && "$ROOT_DIR/scripts/apply-kwin-polish.sh" --restore >/dev/null 2>&1 || true
[[ -x "$ROOT_DIR/scripts/apply-app-themes.sh" ]] && "$ROOT_DIR/scripts/apply-app-themes.sh" --restore >/dev/null 2>&1 || true
rm -rf "$HOME/.local/share/splashy"
rm -rf "$HOME/.local/lib/splashy"
rm -f  "$HOME/.local/bin/splashy-theme-manager"
rm -f  "$HOME/.local/bin/splashy-runner"
rm -f  "$HOME/.local/bin/splashy-edit-mode"
if [[ -f "$HOME/.local/bin/wired" ]] && grep -q "splashy-managed-cmd" "$HOME/.local/bin/wired" 2>/dev/null; then
    rm -f "$HOME/.local/bin/wired"
fi
rm -f  "$HOME/.local/share/applications/App.Splashy.ThemeManager.desktop"
rm -f  "$HOME/.local/share/applications/App.Splashy.Runner.desktop"

if [[ "$PURGE_CFG" -eq 1 ]]; then
    rm -rf "$HOME/.config/splashy"
    echo "[uninstall] Removed user config: ~/.config/splashy"
else
    echo "[uninstall] Preserved user config (~/.config/splashy). Pass --purge-config to remove it."
fi

echo ""
echo "[uninstall] Splashy Suite has been uninstalled."
echo "Tip: Run './scripts/restore-default-panel.sh' and 'systemctl --user restart plasma-plasmashell'"
echo "to restore the standard KDE Plasma 6 bottom panel."
