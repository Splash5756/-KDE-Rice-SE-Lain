#!/usr/bin/env bash
set -euo pipefail

# Splashy Suite — One-Command Installer for KDE Plasma 6
# Can be run directly inside a cloned repo OR piped via curl:
#   curl -fsSL https://raw.githubusercontent.com/Splash5756/-KDE-Rice-SE-Lain/main/scripts/quick-install.sh | bash

REPO_URL="${SPLASHY_REPO_URL:-https://github.com/Splash5756/-KDE-Rice-SE-Lain.git}"
INSTALL_SRC="${SPLASHY_SRC_DIR:-$HOME/.local/src/splashy-suite}"

if [[ -f "./scripts/install.sh" && -f "./Makefile" ]]; then
    WORK_DIR="$(pwd)"
else
    command -v git >/dev/null 2>&1 || { echo "[quick-install] Error: git is required." >&2; exit 1; }
    mkdir -p "$(dirname "$INSTALL_SRC")"
    if [[ -d "$INSTALL_SRC/.git" ]]; then
        echo "[quick-install] Updating existing clone in $INSTALL_SRC..."
        git -C "$INSTALL_SRC" pull --ff-only
    else
        echo "[quick-install] Cloning Splashy Suite into $INSTALL_SRC..."
        git clone --depth 1 "$REPO_URL" "$INSTALL_SRC"
    fi
    WORK_DIR="$INSTALL_SRC"
fi

cd "$WORK_DIR"

echo "[quick-install] 1/4 Building & installing Splashy Suite..."
./scripts/install.sh all --keep-krunner

echo "[quick-install] 2/4 Applying floating top panel islands..."
./scripts/apply-floating-panels.sh

echo "[quick-install] 3/4 Applying Runner-matched terminal themes & Fish/Bash prompts..."
./scripts/apply-terminal-theme.sh

echo "[quick-install] 4/4 Applying Splashy Aero-Wired window frame & GTK 3/4 theme..."
./scripts/apply-kwin-polish.sh

echo ""
echo "[quick-install] Restarting plasmashell to load all islands & widgets..."
systemctl --user restart plasma-plasmashell 2>/dev/null || true

echo ""
echo "================================================================"
echo "  Splashy Suite installed!"
echo "  - Theme Studio:   splashy-theme-manager"
echo "  - Runner:         Meta+Space (or splashy-runner --settings)"
echo "  - Terminal fetch: wired"
echo "  - Safe Edit Mode: splashy-edit-mode"
echo "================================================================"
