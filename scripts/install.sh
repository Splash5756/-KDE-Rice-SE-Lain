#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
PKG_DIR="$BUILD_DIR/packages"

target="${1:-all}"
"$ROOT_DIR/scripts/build.sh" "$target"

# 1. Install shared C++ libraries (~/.local/lib/splashy/)
LIB_DIR="$HOME/.local/lib/splashy"
mkdir -p "$LIB_DIR"
cp -f "$BUILD_DIR/lib/libsplashycore.so" "$LIB_DIR/libsplashycore.so"
cp -f "$BUILD_DIR/lib/WeatherAPI.so" "$LIB_DIR/WeatherAPI.so"
echo "[install] Kütüphaneler kuruldu: $LIB_DIR"

# 2. Install App.Splashy.ThemeManager
BIN_DIR="$HOME/.local/bin"
APP_DIR="$HOME/.local/share/applications"
mkdir -p "$BIN_DIR" "$APP_DIR"
cp -f "$BUILD_DIR/bin/splashy-theme-manager" "$BIN_DIR/splashy-theme-manager"
chmod +x "$BIN_DIR/splashy-theme-manager"
cp -f "$ROOT_DIR/apps/App.Splashy.ThemeManager/App.Splashy.ThemeManager.desktop" "$APP_DIR/"
echo "[install] Uygulama kuruldu: $BIN_DIR/splashy-theme-manager"

# 3. Install preset XML themes (including aero-glass.xml), shared SVG assets, and init theme.xml if absent
THEME_SHARE="$HOME/.local/share/splashy/themes"
ASSET_SHARE="$HOME/.local/share/splashy/assets"
THEME_CFG_DIR="$HOME/.config/splashy"
mkdir -p "$THEME_SHARE" "$ASSET_SHARE" "$THEME_CFG_DIR"
cp -f "$ROOT_DIR/shared/themes/"*.xml "$THEME_SHARE/"
if [[ -d "$ROOT_DIR/shared/assets" ]]; then
    cp -a "$ROOT_DIR/shared/assets"/. "$ASSET_SHARE"/
fi
if [[ ! -f "$THEME_CFG_DIR/theme.xml" ]]; then
    cp -f "$ROOT_DIR/shared/themes/wired-lain.xml" "$THEME_CFG_DIR/theme.xml"
    echo "[install] Varsayılan tema oluşturuldu: $THEME_CFG_DIR/theme.xml"
fi

# 4. Install Splashy-Wired Plasma Desktop Style & Splashy.colors Color Scheme
DT_DST="$HOME/.local/share/plasma/desktoptheme/Splashy-Wired"
CS_DST="$HOME/.local/share/color-schemes"
mkdir -p "$DT_DST" "$CS_DST"
cp -a "$ROOT_DIR/themes/plasma-style/Splashy-Wired"/. "$DT_DST"/
cp -f "$ROOT_DIR/themes/color-scheme/Splashy.colors" "$CS_DST/Splashy.colors"
echo "[install] Plasma stili (Splashy-Wired) ve renk şeması (Splashy.colors) kuruldu."

# 5. Install Splashy-Icons monochrome SVG icon theme + recolorable templates
ICON_DST="$HOME/.local/share/icons/Splashy-Icons"
ICON_TPL_DST="$HOME/.local/share/splashy/icon-templates"
mkdir -p "$ICON_DST" "$ICON_TPL_DST"
cp -f "$ROOT_DIR/icons/Splashy-Icons/index.theme" "$ICON_DST/"
rm -rf "$ICON_DST/scalable" "$ICON_TPL_DST/apps" "$ICON_TPL_DST/status"
cp -a "$ROOT_DIR/icons/Splashy-Icons/scalable" "$ICON_DST/"
cp -a "$ROOT_DIR/icons/Splashy-Icons/templates"/. "$ICON_TPL_DST"/
echo "[install] İkon teması kuruldu: $ICON_DST"

# 6. Install Animated Wallpaper Plugins (Lockscreen GIF + Optimized C++ Desktop GIF Engine)
install_wallpaper() {
    local wp_src="$1"
    [[ -f "$wp_src/metadata.json" ]] || return 0
    local wp_id
    wp_id="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["KPlugin"]["Id"])' "$wp_src/metadata.json")"
    if kpackagetool6 --type Plasma/Wallpaper --show "$wp_id" >/dev/null 2>&1; then
        kpackagetool6 --type Plasma/Wallpaper --upgrade "$wp_src"
        echo "[install] Güncellendi (Wallpaper): $wp_id"
    else
        kpackagetool6 --type Plasma/Wallpaper --install "$wp_src"
        echo "[install] Kuruldu (Wallpaper): $wp_id"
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
        echo "[install] Güncellendi: $plugin_id"
    else
        kpackagetool6 --type Plasma/Applet --install "$pkg"
        echo "[install] Kuruldu: $plugin_id"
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

echo ""
echo "======================================================================"
echo "Splashy Suite tek komutla kuruldu!"
echo "  1. Plasma'yı yenile: systemctl --user restart plasma-plasmashell"
echo "  2. Üstte 3 yüzen panel (dodgewindows): ./scripts/apply-floating-panels.sh"
echo "     (Orijinal KDE paneline dönmek için: ./scripts/restore-default-panel.sh)"
echo "  3. Tema Yöneticisi:  splashy-theme-manager"
echo "  4. Sistem Ayarları -> Renkler & Temalar:"
echo "       - Plasma Stili: Splashy Wired"
echo "       - Renkler:      Splashy (Wired Lain)"
echo "       - Simgeler:     Splashy Icons"
echo "  5. Duvar Kağıtları:"
echo "       - Masaüstü:     Hareketli GIF (Optimize C++)"
echo "       - Kilit Ekranı: Splashy Hareketli Duvar Kağıdı (GIF)"
echo "======================================================================"
