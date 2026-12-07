#!/usr/bin/env bash
set -euo pipefail

# Applies Splashy live-synced terminal themes to Alacritty, Konsole, and Kitty.
# Backs up existing Alacritty config to ~/.config/alacritty/alacritty.toml.bak once.

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
THEMES_BASE="$ROOT_DIR/themes"
[[ -d "$THEMES_BASE/terminal" ]] || THEMES_BASE="$HOME/.local/share/splashy/themes-extra"

# 1. Alacritty (live hot-reload via general.import!)
AL_DIR="$HOME/.config/alacritty"
AL_THEMES="$AL_DIR/themes"
mkdir -p "$AL_THEMES"
if [[ ! -f "$AL_THEMES/splashy.toml" ]]; then
    cp -f "$THEMES_BASE/terminal/alacritty/splashy.toml" "$AL_THEMES/splashy.toml"
fi

if [[ -f "$AL_DIR/alacritty.toml" ]] && [[ ! -f "$AL_DIR/alacritty.toml.bak" ]] && ! grep -q "splashy.toml" "$AL_DIR/alacritty.toml" 2>/dev/null; then
    cp -f "$AL_DIR/alacritty.toml" "$AL_DIR/alacritty.toml.bak"
    echo "[terminal] Backed up existing Alacritty config to $AL_DIR/alacritty.toml.bak"
fi

cat > "$AL_DIR/alacritty.toml" <<'EOF'
# Splashy Suite — Alacritty config (colors & font synced live by splashy-theme-manager)
[general]
import = ["~/.config/alacritty/themes/splashy.toml"]
live_config_reload = true

[env]
TERM = "xterm-256color"

[window]
dynamic_padding = true
decorations = "full"
title = "Alacritty :: Wired"
decorations_theme_variant = "Dark"

[window.dimensions]
columns = 104
lines = 30

[window.class]
instance = "Alacritty"
general = "Alacritty"

[scrolling]
history = 10000
multiplier = 3

[font]
size = 11.5
EOF
echo "[terminal] Applied Splashy live theme to Alacritty ($AL_DIR/alacritty.toml)"

# 2. KDE Konsole
K_DIR="$HOME/.local/share/konsole"
mkdir -p "$K_DIR"
[[ -f "$K_DIR/Splashy.colorscheme" ]] || cp -f "$THEMES_BASE/terminal/konsole/Splashy.colorscheme" "$K_DIR/"
cp -f "$THEMES_BASE/terminal/konsole/Splashy.profile" "$K_DIR/"
if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file konsolerc --group "Desktop Entry" --key DefaultProfile "Splashy.profile"
fi
echo "[terminal] Applied Splashy Wired profile & colorscheme to Konsole"

# 3. Kitty (optional, only if kitty config exists)
KT_DIR="$HOME/.config/kitty"
mkdir -p "$KT_DIR"
[[ -f "$KT_DIR/splashy-theme.conf" ]] || cp -f "$THEMES_BASE/terminal/kitty/splashy-theme.conf" "$KT_DIR/"
if [[ -f "$KT_DIR/kitty.conf" ]] && ! grep -q "splashy-theme.conf" "$KT_DIR/kitty.conf" 2>/dev/null; then
    printf "\n# Splashy Suite live-synced theme\ninclude splashy-theme.conf\n" >> "$KT_DIR/kitty.conf"
    echo "[terminal] Added splashy-theme.conf include to Kitty ($KT_DIR/kitty.conf)"
fi

# 4. Semantic Wired Shell Prompts (Fish & Bash)
SHELL_SHARE="$HOME/.local/share/splashy/shell"
mkdir -p "$SHELL_SHARE"
cp -f "$THEMES_BASE/terminal/shell/splashy-prompt.fish" "$SHELL_SHARE/splashy-prompt.fish"
cp -f "$THEMES_BASE/terminal/shell/splashy-prompt.bash" "$SHELL_SHARE/splashy-prompt.bash"

FISH_CFG="$HOME/.config/fish/config.fish"
if [[ -d "$HOME/.config/fish" ]] || command -v fish >/dev/null 2>&1; then
    mkdir -p "$HOME/.config/fish"
    touch "$FISH_CFG"
    if ! grep -q "splashy-prompt.fish" "$FISH_CFG" 2>/dev/null; then
        printf "\n# Splashy Suite Wired prompt & syntax theme\ntest -f ~/.local/share/splashy/shell/splashy-prompt.fish; and source ~/.local/share/splashy/shell/splashy-prompt.fish\n" >> "$FISH_CFG"
        echo "[terminal] Enabled Splashy Wired prompt & syntax colors in Fish ($FISH_CFG)"
    fi
fi

BASH_CFG="$HOME/.bashrc"
if [[ -f "$BASH_CFG" ]] && ! grep -q "splashy-prompt.bash" "$BASH_CFG" 2>/dev/null; then
    printf "\n# Splashy Suite Wired prompt\n[ -f \"\$HOME/.local/share/splashy/shell/splashy-prompt.bash\" ] && source \"\$HOME/.local/share/splashy/shell/splashy-prompt.bash\"\n" >> "$BASH_CFG"
    echo "[terminal] Enabled Splashy Wired prompt in Bash ($BASH_CFG)"
fi

echo "[terminal] Done! Alacritty, Konsole, Kitty & Fish/Bash prompts now sync live with splashy-theme-manager."
