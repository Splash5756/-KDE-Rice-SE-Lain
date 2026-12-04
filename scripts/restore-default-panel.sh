#!/usr/bin/env bash
set -euo pipefail

# Removes Splashy floating panels and restores the standard KDE Plasma 6 bottom panel.

QDBUS="qdbus6"
command -v qdbus6 >/dev/null 2>&1 || QDBUS="qdbus"

read -r -d '' PLASMA_JS <<'EOF' || true
var existing = panels();
for (var i = existing.length - 1; i >= 0; --i) {
    existing[i].remove();
}

var panel = new Panel();
panel.location = "bottom";
panel.height = 44;
panel.floating = false;
panel.lengthMode = "fill";
panel.hiding = "none";

panel.addWidget("org.kde.plasma.kickoff");
panel.addWidget("org.kde.plasma.pager");
panel.addWidget("org.kde.plasma.icontasks");
panel.addWidget("org.kde.plasma.marginsseparator");
panel.addWidget("org.kde.plasma.systemtray");
panel.addWidget("org.kde.plasma.digitalclock");
panel.addWidget("org.kde.plasma.showdesktop");
EOF

"$QDBUS" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "$PLASMA_JS"
echo "[layout] Varsayılan KDE Plasma 6 alt paneli geri yüklendi!"
