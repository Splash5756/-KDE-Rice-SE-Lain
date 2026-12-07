#!/usr/bin/env bash
set -euo pipefail

# Applies Aero-Wired window frame polish (Breeze titlebar sheen + KWin Blur + Runner Spotlight rule)
# and hooks Splashy's live-synced GTK 3 & GTK 4 color theme (100% opaque app bodies; frame/titlebar only!).
# Pass --restore to cleanly remove Splashy KWin rules and GTK imports.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
THEMES_BASE="$ROOT_DIR/themes"
[[ -d "$THEMES_BASE/window-decoration" ]] || THEMES_BASE="$HOME/.local/share/splashy/themes-extra"
MODE="${1:-apply}"

KW="kwriteconfig6"
command -v kwriteconfig6 >/dev/null 2>&1 || KW="kwriteconfig5"
QDBUS="qdbus6"
command -v qdbus6 >/dev/null 2>&1 || QDBUS="qdbus"

update_kwin_rules() {
    local action="$1"
    python3 - "$action" <<'PY'
import configparser, os, sys

action = sys.argv[1]
path = os.path.expanduser("~/.config/kwinrulesrc")
os.makedirs(os.path.dirname(path), exist_ok=True)

# Preserve case of keys for KConfig
cp = configparser.RawConfigParser(interpolation=None)
cp.optionxform = str
if os.path.exists(path):
    cp.read(path, encoding="utf-8")

if not cp.has_section("General"):
    cp.add_section("General")

raw_rules = [r.strip() for r in cp.get("General", "rules", fallback="").split(",") if r.strip()]
# Remove any previous Splashy-managed rules
kept = []
for rid in raw_rules:
    if cp.has_section(rid) and cp.get(rid, "Description", fallback="").startswith("Splashy:"):
        cp.remove_section(rid)
    else:
        kept.append(rid)

if action == "apply":
    rid = "splashy-runner-spotlight"
    if cp.has_section(rid):
        cp.remove_section(rid)
    cp.add_section(rid)
    cp.set(rid, "Description", "Splashy: Runner Spotlight (Always On Top, Skip Taskbar)")
    cp.set(rid, "wmclass", "App.Splashy.Runner")
    cp.set(rid, "wmclassmatch", "1")
    cp.set(rid, "above", "true")
    cp.set(rid, "aboverule", "2")
    cp.set(rid, "skiptaskbar", "true")
    cp.set(rid, "skiptaskbarrule", "2")
    cp.set(rid, "skippager", "true")
    cp.set(rid, "skippagerrule", "2")
    cp.set(rid, "noborder", "true")
    cp.set(rid, "noborderrule", "2")
    kept.append(rid)

cp.set("General", "rules", ",".join(kept))
cp.set("General", "count", str(len(kept)))

with open(path, "w", encoding="utf-8") as f:
    cp.write(f, space_around_delimiters=False)
PY
}

if [[ "$MODE" == "--restore" ]]; then
    update_kwin_rules remove
    if command -v "$KW" >/dev/null 2>&1; then
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key library org.kde.breeze
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key theme Breeze
    fi
    rm -rf "$HOME/.local/share/kwin/decorations/kwin4_decoration_qml_splashy_aero"
    for gv in gtk-3.0 gtk-4.0; do
        gf="$HOME/.config/$gv/gtk.css"
        if [[ -f "$gf" ]]; then
            sed -i "/splashy\.css/d" "$gf"
        fi
        rm -f "$HOME/.config/$gv/splashy.css"
    done
    "$QDBUS" org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true
    echo "[kwin/gtk] Restored Breeze window decoration, removed Splashy KWin rules and GTK 3/4 theme imports."
    exit 0
fi

# 1. KWin Frosted Aero Blur + Contrast (for panels, menus, Runner, window frames & translucent terminals)
if command -v "$KW" >/dev/null 2>&1; then
    "$KW" --file kwinrc --group Plugins --key blurEnabled true
    "$KW" --file kwinrc --group Plugins --key contrastEnabled true
    "$KW" --file kwinrc --group Effect-blur --key BlurStrength 7
    "$KW" --file kwinrc --group Effect-blur --key NoiseStrength 1

    # 2. Install & activate Splashy Aero-Wired Translucent Rounded Window Decoration
    #    (Translucent 13px rounded glass frame & titlebar matching App.Splashy.Runner; app interiors stay 100% opaque!)
    DECO_SRC="$THEMES_BASE/window-decoration/kwin4_decoration_qml_splashy_aero"
    DECO_DST="$HOME/.local/share/kwin/decorations/kwin4_decoration_qml_splashy_aero"
    if [[ -d "$DECO_SRC" ]]; then
        mkdir -p "$HOME/.local/share/kwin/decorations"
        rm -rf "$DECO_DST"
        cp -a "$DECO_SRC" "$DECO_DST"
        # Briefly bounce through Breeze so KWin flushes any cached Aurorae QML compilation
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key library org.kde.breeze
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key theme Breeze
        "$QDBUS" org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true
        sleep 0.25
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key library org.kde.kwin.aurorae
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key theme kwin4_decoration_qml_splashy_aero
        "$KW" --file kwinrc --group org.kde.kdecoration2 --key BorderSize BorderTiny
    fi

    # Keep Breeze fallback polished as well
    "$KW" --file breezerc --group Common --key OutlineIntensity OutlineMedium
    "$KW" --file breezerc --group Common --key ShadowSize ShadowMedium
    "$KW" --file breezerc --group Windeco --key DrawBackgroundGradient true
    "$KW" --file breezerc --group Windeco --key DrawTitleBarSeparator false
    "$KW" --file breezerc --group Windeco --key BorderSize BorderTiny
fi

# 3. KWin Window Rule for App.Splashy.Runner Spotlight (zero opacity forcing on normal apps!)
update_kwin_rules apply

# 4. GTK 3 & GTK 4 live color theme + Aero headerbar/frame (app interiors stay 100% opaque!)
for gv in gtk-3.0 gtk-4.0; do
    gdir="$HOME/.config/$gv"
    mkdir -p "$gdir"
    if [[ ! -f "$gdir/splashy.css" ]] && [[ -f "$THEMES_BASE/gtk/splashy.css" ]]; then
        cp -f "$THEMES_BASE/gtk/splashy.css" "$gdir/splashy.css"
    fi
    gcss="$gdir/gtk.css"
    touch "$gcss"
    if ! grep -q "splashy.css" "$gcss" 2>/dev/null; then
        printf "\n@import 'splashy.css';\n" >> "$gcss"
    fi
done

# 5. Live-reload KWin
"$QDBUS" org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true

echo "[kwin/gtk] Applied Aero-Wired KWin Blur, Breeze frame polish, Runner Spotlight rule & GTK 3/4 theme!"
echo "           (App interiors stay 100% opaque; revert anytime with: ./scripts/apply-kwin-polish.sh --restore)"
