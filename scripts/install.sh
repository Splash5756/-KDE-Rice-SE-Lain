#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
PKG_DIR="$BUILD_DIR/packages"

target="all"
krunner_choice="ask"
for arg in "$@"; do
    case "$arg" in
        --disable-krunner) krunner_choice="disable" ;;
        --keep-krunner)    krunner_choice="keep" ;;
        -h|--help)
            echo "Usage: $0 [target|all] [--disable-krunner | --keep-krunner]"
            exit 0
            ;;
        *) target="$arg" ;;
    esac
done
"$ROOT_DIR/scripts/build.sh" "$target"

# 1. Install shared C++ libraries (~/.local/lib/splashy/)
LIB_DIR="$HOME/.local/lib/splashy"
mkdir -p "$LIB_DIR"
cp -f "$BUILD_DIR/lib/libsplashycore.so" "$LIB_DIR/libsplashycore.so"
cp -f "$BUILD_DIR/lib/WeatherAPI.so" "$LIB_DIR/WeatherAPI.so"
echo "[install] Libraries installed: $LIB_DIR"

# 2. Install App.Splashy.ThemeManager & App.Splashy.Runner
BIN_DIR="$HOME/.local/bin"
APP_DIR="$HOME/.local/share/applications"
mkdir -p "$BIN_DIR" "$APP_DIR"
cp -f "$BUILD_DIR/bin/splashy-theme-manager" "$BIN_DIR/splashy-theme-manager"
cp -f "$BUILD_DIR/bin/splashy-runner" "$BIN_DIR/splashy-runner"
chmod +x "$BIN_DIR/splashy-theme-manager" "$BIN_DIR/splashy-runner"
cp -f "$ROOT_DIR/apps/App.Splashy.ThemeManager/App.Splashy.ThemeManager.desktop" "$APP_DIR/"
cp -f "$ROOT_DIR/apps/App.Splashy.Runner/App.Splashy.Runner.desktop" "$APP_DIR/"
echo "[install] Apps installed: $BIN_DIR/splashy-theme-manager & $BIN_DIR/splashy-runner"

# 3. Install preset XML themes (including aero-glass.xml), locales, shared SVG assets, scripts & default 'wired' command
THEME_SHARE="$HOME/.local/share/splashy/themes"
LOCALE_SHARE="$HOME/.local/share/splashy/locales"
ASSET_SHARE="$HOME/.local/share/splashy/assets"
SCRIPT_SHARE="$HOME/.local/share/splashy/scripts"
THEME_CFG_DIR="$HOME/.config/splashy"
mkdir -p "$THEME_SHARE" "$LOCALE_SHARE" "$ASSET_SHARE" "$SCRIPT_SHARE" "$THEME_CFG_DIR"
cp -f "$ROOT_DIR/shared/themes/"*.xml "$THEME_SHARE/"
if [[ -d "$ROOT_DIR/shared/locales" ]]; then
    cp -f "$ROOT_DIR/shared/locales/"*.json "$LOCALE_SHARE/"
fi
if [[ -d "$ROOT_DIR/shared/assets" ]]; then
    cp -a "$ROOT_DIR/shared/assets"/. "$ASSET_SHARE"/
fi
if [[ -f "$ROOT_DIR/shared/scripts/wired" ]]; then
    cp -f "$ROOT_DIR/shared/scripts/wired" "$SCRIPT_SHARE/wired"
    chmod +x "$SCRIPT_SHARE/wired"
    if [[ ! -f "$BIN_DIR/wired" ]] || grep -q "splashy-managed-cmd" "$BIN_DIR/wired" 2>/dev/null; then
        cp -f "$ROOT_DIR/shared/scripts/wired" "$BIN_DIR/wired"
        chmod +x "$BIN_DIR/wired"
    fi
fi
if [[ -f "$ROOT_DIR/scripts/toggle-edit-mode.sh" ]]; then
    cp -f "$ROOT_DIR/scripts/toggle-edit-mode.sh" "$SCRIPT_SHARE/toggle-edit-mode.sh"
    cp -f "$ROOT_DIR/scripts/toggle-edit-mode.sh" "$BIN_DIR/splashy-edit-mode"
    chmod +x "$SCRIPT_SHARE/toggle-edit-mode.sh" "$BIN_DIR/splashy-edit-mode"
fi
for helper in apply-kwin-polish.sh apply-terminal-theme.sh apply-app-themes.sh apply-floating-panels.sh restore-default-panel.sh; do
    if [[ -f "$ROOT_DIR/scripts/$helper" ]]; then
        cp -f "$ROOT_DIR/scripts/$helper" "$SCRIPT_SHARE/$helper"
        chmod +x "$SCRIPT_SHARE/$helper"
    fi
done
EXTRA_THEMES_DST="$HOME/.local/share/splashy/themes-extra"
mkdir -p "$EXTRA_THEMES_DST"
for tsub in gtk terminal vscode zen-browser window-decoration; do
    if [[ -d "$ROOT_DIR/themes/$tsub" ]]; then
        rm -rf "$EXTRA_THEMES_DST/$tsub"
        cp -a "$ROOT_DIR/themes/$tsub" "$EXTRA_THEMES_DST/$tsub"
    fi
done
if [[ ! -f "$THEME_CFG_DIR/theme.xml" ]]; then
    cp -f "$ROOT_DIR/shared/themes/wired-lain.xml" "$THEME_CFG_DIR/theme.xml"
    echo "[install] Default theme created: $THEME_CFG_DIR/theme.xml"
fi

# 4. Install Splashy-Wired Plasma Desktop Style & Splashy.colors Color Scheme
DT_DST="$HOME/.local/share/plasma/desktoptheme/Splashy-Wired"
CS_DST="$HOME/.local/share/color-schemes"
mkdir -p "$DT_DST" "$CS_DST"
cp -a "$ROOT_DIR/themes/plasma-style/Splashy-Wired"/. "$DT_DST"/
cp -f "$ROOT_DIR/themes/color-scheme/Splashy.colors" "$CS_DST/Splashy.colors"
echo "[install] Plasma style (Splashy-Wired) and color scheme (Splashy.colors) installed."

# 4b. Install Terminal, Shell Prompt & GTK 3/4 Themes (synced live by ThemeManager!)
mkdir -p "$HOME/.config/alacritty/themes" "$HOME/.local/share/konsole" "$HOME/.config/kitty" "$HOME/.local/share/splashy/shell" "$HOME/.config/gtk-3.0" "$HOME/.config/gtk-4.0"
[[ -f "$ROOT_DIR/themes/terminal/alacritty/splashy.toml" ]] && cp -f "$ROOT_DIR/themes/terminal/alacritty/splashy.toml" "$HOME/.config/alacritty/themes/splashy.toml"
[[ -f "$ROOT_DIR/themes/terminal/konsole/Splashy.colorscheme" ]] && cp -f "$ROOT_DIR/themes/terminal/konsole/Splashy.colorscheme" "$HOME/.local/share/konsole/Splashy.colorscheme"
[[ -f "$ROOT_DIR/themes/terminal/konsole/Splashy.profile" ]] && cp -f "$ROOT_DIR/themes/terminal/konsole/Splashy.profile" "$HOME/.local/share/konsole/Splashy.profile"
[[ -f "$ROOT_DIR/themes/terminal/kitty/splashy-theme.conf" ]] && cp -f "$ROOT_DIR/themes/terminal/kitty/splashy-theme.conf" "$HOME/.config/kitty/splashy-theme.conf"
[[ -d "$ROOT_DIR/themes/terminal/shell" ]] && cp -f "$ROOT_DIR/themes/terminal/shell/"* "$HOME/.local/share/splashy/shell/"
if [[ -f "$ROOT_DIR/themes/gtk/splashy.css" ]]; then
    cp -f "$ROOT_DIR/themes/gtk/splashy.css" "$HOME/.config/gtk-3.0/splashy.css"
    cp -f "$ROOT_DIR/themes/gtk/splashy.css" "$HOME/.config/gtk-4.0/splashy.css"
fi
if [[ -d "$ROOT_DIR/themes/window-decoration/kwin4_decoration_qml_splashy_aero" ]]; then
    mkdir -p "$HOME/.local/share/kwin/decorations"
    rm -rf "$HOME/.local/share/kwin/decorations/kwin4_decoration_qml_splashy_aero"
    cp -a "$ROOT_DIR/themes/window-decoration/kwin4_decoration_qml_splashy_aero" "$HOME/.local/share/kwin/decorations/kwin4_decoration_qml_splashy_aero"
fi
echo "[install] Terminal, Fish/Bash prompt, GTK 3/4 & KWin Aero-Wired decoration installed."
echo "          Activate Terminal + Prompts: ./scripts/apply-terminal-theme.sh"
echo "          Activate KWin Aero-Frame + GTK: ./scripts/apply-kwin-polish.sh"

# 5. Install Splashy-Icons monochrome SVG icon theme + recolorable templates
ICON_DST="$HOME/.local/share/icons/Splashy-Icons"
ICON_TPL_DST="$HOME/.local/share/splashy/icon-templates"
mkdir -p "$ICON_DST" "$ICON_TPL_DST"
cp -f "$ROOT_DIR/icons/Splashy-Icons/index.theme" "$ICON_DST/"
rm -rf "$ICON_DST/scalable" "$ICON_TPL_DST/apps" "$ICON_TPL_DST/status" "$ICON_TPL_DST/actions" "$ICON_TPL_DST/places"
cp -a "$ROOT_DIR/icons/Splashy-Icons/scalable" "$ICON_DST/"
cp -a "$ROOT_DIR/icons/Splashy-Icons/templates"/. "$ICON_TPL_DST"/
rm -f "$HOME/.cache/icon-cache.kcache"
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -f -t "$ICON_DST" >/dev/null 2>&1 || true
echo "[install] Icon theme installed: $ICON_DST"

# 6. Install Animated Wallpaper Plugins (Lockscreen GIF + Optimized C++ Desktop GIF Engine)
install_wallpaper() {
    local wp_src="$1"
    [[ -f "$wp_src/metadata.json" ]] || return 0
    local wp_id
    wp_id="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["KPlugin"]["Id"])' "$wp_src/metadata.json")"
    if kpackagetool6 --type Plasma/Wallpaper --show "$wp_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Wallpaper --upgrade "$wp_src"
        echo "[install] Upgraded (Wallpaper): $wp_id"
    else
        kpackagetool6 --type Plasma/Wallpaper --install "$wp_src"
        echo "[install] Installed (Wallpaper): $wp_id"
    fi
}

LOCK_ASSETS="$HOME/.local/share/splashy/lockscreen"
WP_ASSETS="$HOME/.local/share/splashy/wallpapers"
mkdir -p "$LOCK_ASSETS" "$WP_ASSETS"
[[ -f "$ROOT_DIR/lockscreen/assets/lain_lockscreen_4k.gif" ]] && cp -f "$ROOT_DIR/lockscreen/assets/lain_lockscreen_4k.gif" "$LOCK_ASSETS/"
[[ -f "$ROOT_DIR/lockscreen/assets/lain_lockscreen_4k.png" ]] && cp -f "$ROOT_DIR/lockscreen/assets/lain_lockscreen_4k.png" "$LOCK_ASSETS/"
[[ -f "$ROOT_DIR/wallpapers/assets/lain_ascii_4k_fixed_loop.gif" ]] && cp -f "$ROOT_DIR/wallpapers/assets/lain_ascii_4k_fixed_loop.gif" "$WP_ASSETS/"

install_wallpaper "$ROOT_DIR/lockscreen/Wallpaper.Splashy.Animated"
install_wallpaper "$ROOT_DIR/wallpapers/KDEAnimatedGifWP/package"

# 7. Install or upgrade Plasma 6 Applets (Desktop Widgets + Split Panel Islands)
get_plugin_id() {
    python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["KPlugin"]["Id"])' "$1/metadata.json"
}

install_one() {
    local pkg="$1"
    local plugin_id
    plugin_id="$(get_plugin_id "$pkg")"

    if kpackagetool6 --type Plasma/Applet --show "$plugin_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Applet --upgrade "$pkg"
        echo "[install] Upgraded: $plugin_id"
    else
        kpackagetool6 --type Plasma/Applet --install "$pkg"
        echo "[install] Installed: $plugin_id"
    fi

    local installed_so="$HOME/.local/share/plasma/plasmoids/$plugin_id/contents/ui/splashy/libsplashycore.so"
    if [[ -e "$installed_so" ]]; then
        ln -sf "$LIB_DIR/libsplashycore.so" "$installed_so"
    fi
}

if [[ "$target" == "all" ]]; then
    for dir in "$PKG_DIR"/*; do
        [[ -f "$dir/metadata.json" ]] && install_one "$dir"
    done
else
    install_one "$PKG_DIR/$target"
fi

# 8. Configure default Meta+Space shortcut for App.Splashy.Runner & optionally disable KDE KRunner
if [[ "$target" == "all" ]]; then
    if command -v kbuildsycoca6 >/dev/null 2>&1; then
        kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
    fi

    KW_CMD=""
    if command -v kwriteconfig6 >/dev/null 2>&1; then
        KW_CMD="kwriteconfig6"
    elif command -v kwriteconfig5 >/dev/null 2>&1; then
        KW_CMD="kwriteconfig5"
    fi

    if [[ -n "$KW_CMD" ]]; then
        disable_krunner="no"
        if [[ "$krunner_choice" == "disable" ]]; then
            disable_krunner="yes"
        elif [[ "$krunner_choice" == "keep" ]]; then
            disable_krunner="no"
        elif [[ -t 0 ]]; then
            echo ""
            echo "----------------------------------------------------------------------"
            echo "Splashy Runner (Meta+Space) & KDE KRunner"
            echo "  Splashy Runner includes Ulauncher-style features (web shortcuts,"
            echo "  file browser, fuzzy search, calculator) and is bound to Meta+Space"
            echo "  (Super+Space) by default."
            echo "----------------------------------------------------------------------"
            read -r -p "Disable KDE KRunner and also bind Alt+Space to Splashy Runner? [y/N]: " _ans || _ans=""
            case "${_ans,,}" in
                y|yes|e|evet) disable_krunner="yes" ;;
                *)            disable_krunner="no" ;;
            esac
        fi

        if [[ "$disable_krunner" == "yes" ]]; then
            "$KW_CMD" --file kglobalshortcutsrc --group services --group org.kde.krunner.desktop \
                --key _launch $'none,Alt+Space\tAlt+F2\tSearch,KRunner'
            "$KW_CMD" --file krunnerrc --group General --key Enabled false
            "$KW_CMD" --file kglobalshortcutsrc --group services --group App.Splashy.Runner.desktop \
                --key _launch $'Meta+Space\tAlt+Space,Meta+Space,Splashy Runner'
            echo "[install] KDE KRunner disabled. Splashy Runner shortcuts: Meta+Space & Alt+Space"
        else
            "$KW_CMD" --file kglobalshortcutsrc --group services --group App.Splashy.Runner.desktop \
                --key _launch "Meta+Space,Meta+Space,Splashy Runner"
            echo "[install] Splashy Runner default shortcut bound: Meta+Space (KRunner preserved)"
        fi

        systemctl --user restart plasma-kglobalaccel >/dev/null 2>&1 || true
    fi
fi

echo ""
echo "======================================================================"
echo "Splashy Suite installed successfully!"
echo "  1. Restart Plasma:   systemctl --user restart plasma-plasmashell"
echo "  2. Apply 3 floating top panels (dodgewindows):"
echo "                       ./scripts/apply-floating-panels.sh"
echo "     (Restore default KDE panel: ./scripts/restore-default-panel.sh)"
echo "  3. Splashy Runner:   Meta+Space  (Settings: splashy-runner --settings)"
echo "  4. Theme Manager:    splashy-theme-manager"
echo "  5. Terminal Fetch:   wired (--portrait | --navi | --image | --classic)"
echo "     Terminal/Prompts: ./scripts/apply-terminal-theme.sh"
echo "     KWin/GTK Polish:  ./scripts/apply-kwin-polish.sh"
echo "     Safe Edit Mode:   splashy-edit-mode"
echo "  6. System Settings -> Colors & Themes:"
echo "       - Plasma Style: Splashy Wired"
echo "       - Colors:       Splashy (Wired Lain)"
echo "       - Icons:        Splashy Icons"
echo "  7. Wallpapers:"
echo "       - Desktop:      Animated GIF (Optimized C++)"
echo "       - Lock Screen:  Splashy Animated Wallpaper (GIF)"
echo "======================================================================"
