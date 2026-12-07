<div align="center">

# Splashy Suite — KDE Plasma 6

**English** | [Türkçe](README.tr.md)

*A C++20 & QML Aero-Wired desktop suite for KDE Plasma 6, inspired by Serial Experiments Lain.*

<br/>

<img src="docs/screenshots/desktop-hero.png" alt="Splashy Suite KDE Plasma 6 Desktop" width="860"/>

</div>

> [!WARNING]
> **Disclaimer:** This project was **entirely vibecoded**. Please keep in mind that it has **not been exhaustively tested** across all hardware or KDE Plasma configurations — install and use **at your own risk**.

---

## Highlights

- **C++20 Core Engine (`libsplashycore.so`)** — Live XML/HTML theme engine (`QFileSystemWatcher` + D-Bus), power-aware sensor throttling (`malloc_trim` on lock/fullscreen), native `/proc` & DRM/NVML hardware monitor, real-time PipeWire/FFTW audio spectrum, `dlopen` C ABI weather plugin loader, and Control Center Pro backend (`org.kde.ScreenBrightness`, `pactl`, `nmcli`, `bluetoothctl`).
- **4 Independent Floating Top Panel Islands (`panels/`)** — Dodge-Windows layout with custom Aero-Wired hover cards across every island:
  - **Info Island:** Notifications (hover shows last 5 apps + counts), interactive calendar & date notes (hover shows long date + today's notes), and dynamic weather.
  - **Workspaces:** Borderless indicator with middle-click close and **16:9 live PipeWire virtual desktop preview** + open app icons row.
  - **Apps Island:** Categorized Start Menu, KDE user profile, drag-to-reorder pinned & running apps, and **Stepped / Cascading Window Preview Deck** (single front preview + stacked steps underneath, cycled with the mouse wheel).
  - **System Island:** Control Center Pro + hover cards for Audio (volume + input/output devices), Wi-Fi (SSID, signal, IP), Bluetooth (connected devices, A2DP/HFP/HID modes & battery %), and Battery (remaining time, wattage, power profile).
- **Standalone C++20 Apps (`apps/`):**
  - **`App.Splashy.Runner` (`Meta+Space`):** Spotlight / Ulauncher-style launcher with fuzzy search, frequency ranking, web keywords (`g`, `yt`, `gh`, `aw`, ...), file browser (`~/`), live calculator, and 3-tab Settings UI.
  - **`App.Splashy.ThemeManager` (Theme Studio):** Clean sidebar studio with live contextual previews controlling every color, font, widget override, panel, hover/preview deck, KWin window frame, Runner, terminal palette, `wired` CLI, and custom `~/.local/bin` commands.
- **Unified Aero-Wired Aesthetics (100% Opaque App Interiors):**
  - **KWin Window Decoration (`Splashy Aero-Wired`)** — Translucent rounded purple-glass titlebar & glowing rim matching `App.Splashy.Runner`, while keeping normal app interiors 100% opaque.
  - **Live-Synced Themes:** Plasma Style (`Splashy-Wired`), `Splashy.colors`, 368 recolorable `Splashy-Icons` SVGs, GTK 3/4, **Alacritty / Konsole / Kitty**, **Fish & Bash prompts**, and the **`wired` Fastfetch CLI** (`--portrait`, `--navi`, `--image`, `--classic`).
- **Hardware-Accelerated GIF Wallpapers & Lock Screen Plugin** — `giflib` + Qt6 Scene Graph desktop wallpaper (`KDEAnimatedGifWP`), KDE Plasma 6 animated lock screen GIF plugin (`Wallpaper.Splashy.Animated`), bundled 4K lock screen GIF (`lain_lockscreen_4k.gif`), and matching static 4K wallpaper image (`lain_lockscreen_4k.png`).
- **Live i18n (`en` / `tr`)** — 574 localized keys with instant hot-switching and community JSON locale support.

---

## Gallery

### Floating Panel Islands (Info · Apps · Control Center Pro)
<p align="center">
  <img src="docs/screenshots/panels-showcase.png" alt="Splashy Floating Panel Islands" width="860"/>
</p>

### Live Hover Cards & 16:9 Virtual Desktop Preview
<p align="center">
  <img src="docs/screenshots/hover-cards.png" alt="Splashy Live Hover Cards & Workspaces Preview" width="820"/>
</p>

### Desktop Widgets Suite
<p align="center">
  <img src="docs/screenshots/widgets-gallery.png" alt="Splashy Desktop Widgets" width="820"/>
</p>

### Splashy Theme Studio & Aero-Wired Window Frame
<p align="center">
  <img src="docs/screenshots/theme-studio.png" alt="Splashy Theme Studio" width="820"/>
</p>

### Animated 4K Wallpaper & `wired` CLI
<p align="center">
  <img src="wallpapers/assets/lain_ascii_4k_fixed_loop.gif" alt="4K Lain Animated GIF Wallpaper" width="480"/>
</p>

---

## One-Command Installation

> No `sudo` required for installation. Install build dependencies first on Arch / CachyOS:
> ```bash
> sudo pacman -S --needed git base-devel qt6-base qt6-declarative qt6-tools \
>     plasma-workspace curl libpulse fftw giflib python fastfetch
> ```

### Full Automated Setup (One Line)

```bash
curl -fsSL https://raw.githubusercontent.com/Splash5756/-KDE-Rice-SE-Lain/main/scripts/quick-install.sh | bash
```

### Manual / Local Installation

```bash
git clone https://github.com/Splash5756/-KDE-Rice-SE-Lain.git
cd -KDE-Rice-SE-Lain

./scripts/install.sh all                 # Build & install core, apps, widgets, panels, themes & icons
./scripts/apply-floating-panels.sh       # Apply the 3 top floating islands (Dodge Windows)
./scripts/apply-terminal-theme.sh        # Hook Alacritty, Konsole, Kitty & Fish/Bash prompts
./scripts/apply-kwin-polish.sh           # Activate Splashy Aero-Wired window frame + KWin Blur + GTK 3/4
systemctl --user restart plasma-plasmashell
```

After setup, select **Splashy Wired** (Plasma Style), **Splashy** (Colors), and **Splashy Icons** (Icons) in **System Settings → Colors & Themes**.

### Lock Screen & Animated Wallpapers

`install.sh` automatically installs both wallpaper plugins (`KDEAnimatedGifWP` and `Wallpaper.Splashy.Animated`) and copies the bundled 4K media assets to `~/.local/share/splashy/` (without modifying KDE lock screen settings automatically; note that this suite does **not** include an SDDM/display manager theme):

- **Animated Lock Screen (KDE Screen Locker):** Open **System Settings → Screen Locking → Configure Appearance** and set Wallpaper Type to **Splashy Animated Wallpaper (GIF)** — `~/.local/share/splashy/lockscreen/lain_lockscreen_4k.gif` is loaded automatically.
- **Static 4K Image:** A matching static 4K PNG (`~/.local/share/splashy/lockscreen/lain_lockscreen_4k.png`) is also included if you want to use it for your lock screen, desktop, or any display manager of your choice.
- **Animated Desktop Wallpaper:** Right-click the desktop → **Desktop and Wallpaper** → choose **Animated GIF Wallpaper** and pick `~/.local/share/splashy/wallpapers/lain_ascii_4k_fixed_loop.gif`.

---

## Components Overview

| Layer | Modules |
| :--- | :--- |
| **Core (`core/`)** | `SplashyThemeEngine`, `SplashyPowerMonitor`, `SplashySystemInfo`, `SplashyAudioVis`, `SplashyWeatherLoader`, `SplashySystemControl`, `SplashyQuickRun`, `SplashyNotesStore` |
| **Apps (`apps/`)** | `App.Splashy.Runner` (`splashy-runner`), `App.Splashy.ThemeManager` (`splashy-theme-manager`) |
| **Panels (`panels/`)** | `Panel.Splashy.InfoIsland`, `Panel.Splashy.Workspaces`, `Panel.Splashy.AppsIsland`, `Panel.Splashy.SystemIsland` |
| **Widgets (`widgets/`)** | `SystemInfo`, `ClockWeather`, `MediaPlayer`, `SoundVisualizer`, `Notes`, `QuickRun`, `Design` |
| **Themes (`themes/`)** | Plasma Style, Color Scheme, KWin QML Decoration (`Splashy Aero-Wired`), GTK 3/4, Alacritty/Konsole/Kitty, Fish/Bash |
| **Wallpapers & Lockscreen** | `KDEAnimatedGifWP` (`lain_ascii_4k_fixed_loop.gif`), `Wallpaper.Splashy.Animated` (`lain_lockscreen_4k.gif` + static `lain_lockscreen_4k.png`) |
| **CLI & Tools (`scripts/`)** | `wired`, `splashy-edit-mode` (Safe Edit Mode), `quick-install.sh`, `apply-*.sh`, `check-qml.sh`, `uninstall.sh` |

---

## Useful Commands

```bash
splashy-theme-manager                     # Open Splashy Theme Studio
splashy-runner --settings                 # Configure shortcuts & web keywords
wired                                     # Lain Braille Fastfetch (--navi | --image | --classic)
splashy-edit-mode                         # Safe Edit Mode (hides top panels while editing, restores on exit)

./scripts/apply-kwin-polish.sh --restore  # Revert to default Breeze window frame & GTK
./scripts/restore-default-panel.sh        # Restore default KDE bottom panel
./scripts/uninstall.sh                    # Uninstall Splashy Suite (add --purge-config to delete ~/.config/splashy)
```

---

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0-or-later)**. See [`LICENSE`](LICENSE).

---

<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/antigravity-logo-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/assets/antigravity-logo-light.png">
    <img src="docs/assets/antigravity-logo-dark.png" alt="Google Antigravity" width="240"/>
  </picture>
  <br/>
  <sub>Built by <b>Gemini 4 Neon</b>.</sub>
</div>
