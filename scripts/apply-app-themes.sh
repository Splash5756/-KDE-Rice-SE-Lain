#!/usr/bin/env bash
set -euo pipefail

# Installs and activates Splashy Wired themes + Aero-Wired KWin window frames for
# Visual Studio Code and Zen Browser.
# Usage:
#   ./scripts/apply-app-themes.sh                       # Apply both VS Code & Zen Browser
#   ./scripts/apply-app-themes.sh --vscode              # Apply VS Code only
#   ./scripts/apply-app-themes.sh --zen                 # Apply Zen Browser only
#   ./scripts/apply-app-themes.sh --zen-profile <dir>   # Apply Zen theme to a specific profile dir
#   ./scripts/apply-app-themes.sh --restore             # Cleanly remove both themes & restore settings

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
THEMES_BASE="$ROOT_DIR/themes"
[[ -d "$THEMES_BASE/vscode" ]] || THEMES_BASE="$HOME/.local/share/splashy/themes-extra"

MODE="${1:---all}"
CUSTOM_ZEN_PROFILE="${2:-}"

apply_vscode() {
    local src="$THEMES_BASE/vscode/splashy-wired-theme"
    [[ -d "$src" ]] || { echo "[vscode] Theme source missing: $src"; return 0; }

    local installed_any=0
    mkdir -p "$HOME/.vscode/extensions"
    for eroot in "$HOME/.vscode/extensions" "$HOME/.vscode-oss/extensions" "$HOME/.vscode-insiders/extensions"; do
        if [[ -d "$eroot" ]]; then
            local dst="$eroot/splashy.splashy-wired-theme"
            rm -rf "$dst"
            cp -a "$src" "$dst"
            echo "[vscode] Installed extension: $dst"
            installed_any=1
        fi
    done

    # Set Splashy Wired color theme + native titleBarStyle (so KWin's Splashy Aero-Wired rounded translucent frame wraps VS Code!)
    python3 - <<'PY'
import json, os, re

def load_jsonc(path):
    with open(path, "r", encoding="utf-8") as f:
        raw = f.read()
    # Strip // comments and trailing commas gently for VS Code JSONC
    no_comments = re.sub(r'(?m)^\s*//.*$', '', raw)
    no_trailing = re.sub(r',(\s*[}\]])', r'\1', no_comments)
    return json.loads(no_trailing) if no_trailing.strip() else {}

candidates = [
    os.path.expanduser("~/.config/Code/User/settings.json"),
    os.path.expanduser("~/.config/Code - OSS/User/settings.json"),
    os.path.expanduser("~/.config/VSCodium/User/settings.json"),
    os.path.expanduser("~/.config/Code - Insiders/User/settings.json"),
]

for path in candidates:
    if not os.path.isdir(os.path.dirname(path)):
        continue
    data = {}
    if os.path.exists(path):
        try:
            data = load_jsonc(path)
        except Exception as e:
            print(f"[vscode] Could not parse {path}: {e}")
            continue
    bak = path + ".splashy-prev.json"
    if not os.path.exists(bak):
        prev_state = {
            "workbench.colorTheme": data.get("workbench.colorTheme"),
            "window.titleBarStyle": data.get("window.titleBarStyle"),
        }
        with open(bak, "w", encoding="utf-8") as bf:
            json.dump(prev_state, bf, indent=2)
    data["workbench.colorTheme"] = "Splashy Wired"
    data["window.titleBarStyle"] = "custom"
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=4, ensure_ascii=False)
        f.write("\n")
    print(f"[vscode] Activated 'Splashy Wired' (own Runner-matched custom titlebar & glowing rim) in {path}")
PY
    [[ "$installed_any" -eq 1 ]] && echo "[vscode] Done! Restart VS Code to see the Aero-Wired frame & Splashy Wired theme."
}

restore_vscode() {
    for eroot in "$HOME/.vscode/extensions" "$HOME/.vscode-oss/extensions" "$HOME/.vscode-insiders/extensions"; do
        rm -rf "$eroot/splashy.splashy-wired-theme"
    done
    python3 - <<'PY'
import json, os

for path in [
    os.path.expanduser("~/.config/Code/User/settings.json"),
    os.path.expanduser("~/.config/Code - OSS/User/settings.json"),
    os.path.expanduser("~/.config/VSCodium/User/settings.json"),
    os.path.expanduser("~/.config/Code - Insiders/User/settings.json"),
]:
    if not os.path.exists(path):
        continue
    try:
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
    except Exception:
        continue
    bak = path + ".splashy-prev.json"
    if os.path.exists(bak):
        with open(bak, "r", encoding="utf-8") as bf:
            prev = json.load(bf)
        for k in ("workbench.colorTheme", "window.titleBarStyle"):
            if prev.get(k) is None:
                data.pop(k, None)
            else:
                data[k] = prev[k]
        os.remove(bak)
    else:
        if data.get("workbench.colorTheme") == "Splashy Wired":
            data.pop("workbench.colorTheme", None)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=4, ensure_ascii=False)
        f.write("\n")
    print(f"[vscode] Restored {path}")
PY
    echo "[vscode] Removed Splashy Wired VS Code theme."
}

find_zen_profiles() {
    if [[ -n "$CUSTOM_ZEN_PROFILE" && -d "$CUSTOM_ZEN_PROFILE" ]]; then
        echo "$CUSTOM_ZEN_PROFILE"
        return 0
    fi
    python3 - <<'PY'
import configparser, os

roots = [
    os.path.expanduser("~/.config/zen"),
    os.path.expanduser("~/.zen"),
    os.path.expanduser("~/.mozilla/zen"),
    os.path.expanduser("~/.var/app/app.zen_browser.zen/.zen"),
    os.path.expanduser("~/.var/app/app.zen_browser.zen/.config/zen"),
    os.path.expanduser("~/.var/app/io.github.zen_browser.zen/.zen"),
    os.path.expanduser("~/.var/app/io.github.zen_browser.zen/.config/zen"),
]

found = []
seen = set()

def add_profile(p):
    rp = os.path.realpath(p)
    if os.path.isdir(rp) and rp not in seen:
        seen.add(rp)
        found.append(rp)

for r in roots:
    if not os.path.isdir(r):
        continue
    ini = os.path.join(r, "profiles.ini")
    if os.path.isfile(ini):
        cp = configparser.RawConfigParser()
        try:
            cp.read(ini, encoding="utf-8")
            for sec in cp.sections():
                if cp.has_option(sec, "Path"):
                    p = cp.get(sec, "Path").strip()
                    is_rel = cp.get(sec, "IsRelative", fallback="1").strip() == "1"
                    full = os.path.join(r, p) if is_rel else p
                    add_profile(full)
        except Exception:
            pass
    # Also scan direct children & Profiles/ children
    for base in (r, os.path.join(r, "Profiles")):
        if not os.path.isdir(base):
            continue
        for entry in os.listdir(base):
            full = os.path.join(base, entry)
            if os.path.isdir(full) and (
                os.path.isfile(os.path.join(full, "prefs.js"))
                or os.path.isfile(os.path.join(full, "times.json"))
                or os.path.isdir(os.path.join(full, "chrome"))
            ):
                add_profile(full)

for p in found:
    print(p)
PY
}

apply_zen() {
    local css_chrome="$THEMES_BASE/zen-browser/splashy-zen.css"
    local css_content="$THEMES_BASE/zen-browser/userContent-splashy.css"
    local found=0

    while IFS= read -r prof; do
        [[ -n "$prof" ]] || continue
        found=1
        local cdir="$prof/chrome"
        mkdir -p "$cdir"
        cp -f "$css_chrome" "$cdir/splashy-zen.css"
        cp -f "$css_content" "$cdir/userContent-splashy.css"

        touch "$cdir/userChrome.css" "$cdir/userContent.css"
        if ! grep -q 'splashy-zen.css' "$cdir/userChrome.css" 2>/dev/null; then
            local tmp="$cdir/userChrome.css.tmp"
            printf '@import "splashy-zen.css";\n' > "$tmp"
            cat "$cdir/userChrome.css" >> "$tmp"
            mv -f "$tmp" "$cdir/userChrome.css"
        fi
        if ! grep -q 'userContent-splashy.css' "$cdir/userContent.css" 2>/dev/null; then
            local tmp="$cdir/userContent.css.tmp"
            printf '@import "userContent-splashy.css";\n' > "$tmp"
            cat "$cdir/userContent.css" >> "$tmp"
            mv -f "$tmp" "$cdir/userContent.css"
        fi

        # Enable userChrome + keep Zen's own CSD frame with solid, crisp opaque popups/menus!
        touch "$prof/user.js"
        sed -i '/\/\/ splashy-zen-pref-start/,/\/\/ splashy-zen-pref-end/d' "$prof/user.js"
        sed -i '/\/\/ splashy-zen-pref/{N;d;}' "$prof/user.js"
        cat >> "$prof/user.js" <<'EOF'

// splashy-zen-pref-start
user_pref("toolkit.legacyUserProfileCustomizations.stylesheets", true);
user_pref("browser.tabs.inTitlebar", 1);
user_pref("zen.theme.acrylic-elements", false);
user_pref("widget.transparent-windows", false);
// splashy-zen-pref-end
EOF
        echo "[zen] Applied Aero-Wired theme (opaque menus & Runner-matched chrome) to profile: $prof"
    done < <(find_zen_profiles)

    if [[ "$found" -eq 0 ]]; then
        echo "[zen] No Zen Browser profile detected in ~/.config/zen, ~/.zen, ~/.mozilla/zen, or Flatpak."
        echo "      Find your profile in Zen via 'about:support' -> Profile Directory, then run:"
        echo "      ./scripts/apply-app-themes.sh --zen-profile \"/path/to/profile\""
    else
        echo "[zen] Done! Restart Zen Browser to see the Aero-Wired window frame & translucent sidebar."
    fi
}

restore_zen() {
    while IFS= read -r prof; do
        [[ -n "$prof" ]] || continue
        local cdir="$prof/chrome"
        [[ -f "$cdir/userChrome.css" ]] && sed -i '/splashy-zen\.css/d' "$cdir/userChrome.css"
        [[ -f "$cdir/userContent.css" ]] && sed -i '/userContent-splashy\.css/d' "$cdir/userContent.css"
        rm -f "$cdir/splashy-zen.css" "$cdir/userContent-splashy.css"
        if [[ -f "$prof/user.js" ]]; then
            sed -i '/\/\/ splashy-zen-pref-start/,/\/\/ splashy-zen-pref-end/d' "$prof/user.js"
            sed -i '/\/\/ splashy-zen-pref/{N;d;}' "$prof/user.js"
        fi
        echo "[zen] Restored profile: $prof"
    done < <(find_zen_profiles)
    echo "[zen] Removed Splashy Zen Browser theme."
}

case "$MODE" in
    --vscode)      apply_vscode ;;
    --zen)         apply_zen ;;
    --zen-profile) apply_zen ;;
    --restore)     restore_vscode; restore_zen ;;
    --all|*)       apply_vscode; apply_zen ;;
esac
