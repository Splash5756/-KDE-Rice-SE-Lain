#!/usr/bin/env bash
set -euo pipefail

# Creates 3 independent, floating, fit-content KDE Plasma 6 panels pinned to the TOP
# with Dodge Windows mode enabled:
#   Left   -> Panel.Splashy.InfoIsland (Notifications + Clock/Date + Weather) + Panel.Splashy.Workspaces (Removable Virtual Desktops)
#   Center -> Panel.Splashy.AppsIsland   (Start Menu + Applications Dock)
#   Right  -> System Tray (hidden-apps arrow ^ + app icons) + Panel.Splashy.SystemIsland (Control Center)

QDBUS="qdbus6"
command -v qdbus6 >/dev/null 2>&1 || QDBUS="qdbus"

read -r -d '' PLASMA_JS <<'EOF' || true
// Remove existing top/bottom panels before applying the 3-island top layout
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

// 1. TOP-LEFT FLOATING PANEL: Notifications + Clock/Date + Weather + Removable Virtual Desktops
var leftPanel = makeIsland("left");
leftPanel.addWidget("Panel.Splashy.InfoIsland");
leftPanel.addWidget("Panel.Splashy.Workspaces");

// 2. TOP-CENTER FLOATING PANEL: Start Menu + Applications Dock
var centerPanel = makeIsland("center");
centerPanel.addWidget("Panel.Splashy.AppsIsland");

// 3. TOP-RIGHT FLOATING PANEL: System Tray (hidden-apps ^ arrow) + Pro Control Center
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

"$QDBUS" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$PLASMA_JS"
echo "[layout] Created 3 floating top panel islands (Dodge Windows mode enabled)!"
