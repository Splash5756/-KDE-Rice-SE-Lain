#!/usr/bin/env bash
set -euo pipefail

# Safely enters/exits KDE Plasma 6 Edit Mode by completely hiding (removing) all 3 floating
# Splashy panels during Edit Mode so Plasma NEVER shrinks the desktop wallpaper canvas.
# Saves pinned launchers & widget settings before hiding, and AUTOMATICALLY restores all 3
# top floating panels (dodgewindows) the moment you exit Edit Mode (or re-run this script)!

QDBUS="qdbus6"
command -v qdbus6 >/dev/null 2>&1 || QDBUS="qdbus"
CACHE_DIR="${XDG_CACHE_HOME:-$HOME/.cache}"
STATE_FILE="$CACHE_DIR/splashy-editmode-state.json"
WATCHER_PID_FILE="$CACHE_DIR/splashy-editmode-watcher.pid"
mkdir -p "$CACHE_DIR"

restore_panels() {
    local saved_launchers=""
    local saved_loc=""
    local saved_ws="true"
    local saved_ws_style='""'
    if [[ -f "$STATE_FILE" ]]; then
        saved_launchers="$(python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); print(json.dumps(d.get("pinnedLaunchers", [])))' "$STATE_FILE" 2>/dev/null || echo '[]')"
        saved_loc="$(python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); print(json.dumps(d.get("weatherLocation", "")))' "$STATE_FILE" 2>/dev/null || echo '""')"
        saved_ws="$(python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); print("true" if d.get("hasWorkspaces", True) else "false")' "$STATE_FILE" 2>/dev/null || echo 'true')"
        saved_ws_style="$(python3 -c 'import json,sys; d=json.load(open(sys.argv[1])); print(json.dumps(d.get("workspacesStyle", "")))' "$STATE_FILE" 2>/dev/null || echo '""')"
        rm -f "$STATE_FILE"
    else
        saved_launchers="[]"
        saved_loc='""'
        saved_ws="true"
        saved_ws_style='""'
    fi

    if [[ -f "$WATCHER_PID_FILE" ]]; then
        local wpid
        wpid="$(cat "$WATCHER_PID_FILE" 2>/dev/null || true)"
        rm -f "$WATCHER_PID_FILE"
        [[ -n "$wpid" && "$wpid" != "$$" ]] && kill "$wpid" >/dev/null 2>&1 || true
    fi

    "$QDBUS" org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Properties.Set org.kde.PlasmaShell editMode false >/dev/null 2>&1 || true

    read -r -d '' RESTORE_JS <<EOF || true
var existing = panels();
for (var i = existing.length - 1; i >= 0; --i) {
    if (existing[i].location === "top" || existing[i].location === "bottom") {
        existing[i].remove();
    }
}

function makeIsland(align) {
    var p = new Panel();
    p.location = "top";
    p.alignment = align;
    p.height = 46;
    p.floating = true;
    p.lengthMode = "fit";
    p.hiding = "dodgewindows";
    return p;
}

var leftPanel = makeIsland("left");
var infoW = leftPanel.addWidget("Panel.Splashy.InfoIsland");
var savedLoc = $saved_loc;
if (savedLoc && savedLoc.length > 0) {
    infoW.currentConfigGroup = ["General"];
    infoW.writeConfig("weatherLocation", savedLoc);
}
if ($saved_ws) {
    var wsW = leftPanel.addWidget("Panel.Splashy.Workspaces");
    var savedWsStyle = $saved_ws_style;
    if (savedWsStyle && savedWsStyle.length > 0) {
        wsW.currentConfigGroup = ["General"];
        wsW.writeConfig("displayStyle", savedWsStyle);
    }
}

var centerPanel = makeIsland("center");
var appsW = centerPanel.addWidget("Panel.Splashy.AppsIsland");
var savedPins = $saved_launchers;
if (savedPins && savedPins.length > 0) {
    appsW.currentConfigGroup = ["General"];
    appsW.writeConfig("pinnedLaunchers", savedPins);
}

var rightPanel = makeIsland("right");
var tray = rightPanel.addWidget("org.kde.plasma.systemtray");
tray.currentConfigGroup = ["General"];
tray.writeConfig("hiddenItems", [
    "org.kde.plasma.volume",
    "org.kde.plasma.networkmanagement",
    "org.kde.plasma.bluetooth",
    "org.kde.plasma.battery",
    "org.kde.plasma.brightness",
    "org.kde.plasma.notifications"
]);
tray.writeConfig("showAllItems", false);
rightPanel.addWidget("Panel.Splashy.SystemIsland");
EOF
    "$QDBUS" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$RESTORE_JS" >/dev/null 2>&1 || true
    echo "[edit-mode] Edit Mode closed; restored all 3 floating top panels (dodgewindows)."
}

if [[ "${1:-}" == "--watch-restore" ]]; then
    # Background watcher: waits for Plasma Edit Mode to turn false, then auto-restores panels!
    sleep 2
    for _ in $(seq 1 1800); do
        [[ -f "$STATE_FILE" ]] || exit 0
        state="$("$QDBUS" org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Properties.Get org.kde.PlasmaShell editMode 2>/dev/null || echo "false")"
        if [[ "$state" == "false" ]]; then
            restore_panels
            exit 0
        fi
        sleep 1
    done
    exit 0
fi

if [[ -f "$STATE_FILE" ]]; then
    restore_panels
    exit 0
fi

# ENTER SAFE EDIT MODE: snapshot pinned launchers & weather location, remove panels, open Edit Mode!
read -r -d '' SAVE_AND_HIDE_JS <<'EOF' || true
var out = { pinnedLaunchers: [], weatherLocation: "", hasWorkspaces: false, workspacesStyle: "" };
var ps = panels();
for (var i = 0; i < ps.length; ++i) {
    var ws = ps[i].widgets();
    for (var j = 0; j < ws.length; ++j) {
        var w = ws[j];
        if (w.type === "Panel.Splashy.AppsIsland") {
            w.currentConfigGroup = ["General"];
            var pins = w.readConfig("pinnedLaunchers");
            if (pins && pins.length > 0) {
                out.pinnedLaunchers = (typeof pins === "string") ? pins.split(",") : pins;
            }
        } else if (w.type === "Panel.Splashy.InfoIsland") {
            w.currentConfigGroup = ["General"];
            var loc = w.readConfig("weatherLocation");
            if (loc && loc.length > 0) out.weatherLocation = loc;
        } else if (w.type === "Panel.Splashy.Workspaces") {
            out.hasWorkspaces = true;
            w.currentConfigGroup = ["General"];
            var st = w.readConfig("displayStyle");
            if (st && st.length > 0) out.workspacesStyle = st;
        }
    }
}
for (var k = ps.length - 1; k >= 0; --k) {
    ps[k].remove();
}
// Keep one tiny 46px floating top strut placeholder during Edit Mode so Plasma preserves the EXACT
// same top work-area offset (availableScreenRect.y) and widgets NEVER shift downward when exiting Edit Mode!
var strutGuard = new Panel();
strutGuard.location = "top";
strutGuard.alignment = "left";
strutGuard.height = 46;
strutGuard.floating = true;
strutGuard.lengthMode = "fit";
strutGuard.hiding = "dodgewindows";
print(JSON.stringify(out));
EOF

SNAP="$("$QDBUS" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$SAVE_AND_HIDE_JS" 2>/dev/null | tail -n 1 || echo '{}')"
echo "${SNAP:-"{}"}" > "$STATE_FILE"

"$QDBUS" org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Properties.Set org.kde.PlasmaShell editMode true >/dev/null 2>&1 || true

# Launch detached background watcher so exiting Plasma Edit Mode auto-restores all 3 panels!
nohup bash "$0" --watch-restore >/dev/null 2>&1 &
echo $! > "$WATCHER_PID_FILE"
echo "[edit-mode] Panels hidden and full-canvas Edit Mode opened. All 3 panels will auto-restore on exit!"
