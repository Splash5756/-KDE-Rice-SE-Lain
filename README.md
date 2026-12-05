# Splashy Suite (KDEWApps) — KDE Plasma 6

**English** | [Türkçe](README.tr.md)

**Splashy Suite** is a high-performance **C++20 + QML** desktop suite for **KDE Plasma 6**, featuring a live **XML / HTML** theme engine, 3 independent floating panel islands, a **Ulauncher-inspired C++20 Spotlight Runner (`Meta+Space`)**, a 304-icon recolorable monochrome SVG icon set, live multi-language support (`en` / `tr` + community JSON locales), a theme-aware `wired` CLI fetch tool, Safe Edit Mode, and hardware-accelerated animated GIF wallpaper engines.

Its default aesthetic is inspired by *Serial Experiments Lain / Wired*, while every palette color, font, widget frame, hitbox/border override, floating panel, and glass/Aero gloss effect can be customized live from a single `theme.xml` file or via `splashy-theme-manager`.

---

## Features & Components

### 1. C++20 Core Engine (`core/` → `libsplashycore.so`)
* **`SplashyThemeEngine`**: Watches `~/.config/splashy/theme.xml` with `QFileSystemWatcher` + D-Bus (`org.splashy.ThemeManager`), live-reloading all widgets, panels, the `Splashy-Wired` Plasma style, `Splashy.colors`, and all 304 `Splashy-Icons` SVGs. Also hosts the reactive JSON localization engine (`auto`, `en`, `tr`, plus custom user locales).
* **`SplashyPowerMonitor`**: Automatically pauses background sensors/visualizers and runs `malloc_trim(0)` on screen lock (`org.freedesktop.ScreenSaver`), suspend (`login1`), fullscreen, and maximized windows.
* **`SplashySystemInfo`**: Zero-subprocess native Linux hardware & network monitor (`/proc`, `/sys`, DRM `i915`/`amdgpu`, dynamic `dlopen("libnvidia-ml.so.1")`, `statvfs`).
* **`SplashyAudioVis`**: Real-time PipeWire/PulseAudio (`libpulse-simple`, `@DEFAULT_MONITOR@`) + `fftw3f` audio spectrum analyzer with MPRIS2 media-presence awareness.
* **`SplashyWeatherLoader`**: Runtime-swappable `dlopen()` C ABI (`include/splashy_weather_api.h`) weather plugin loader (default: `plugins/weather-openmeteo` → `WeatherAPI.so`).
* **`SplashySystemControl`**: Full Control Center Pro backend (`pactl`, `nmcli`, `bluetoothctl`, Solid/`brightnessctl`, `powerprofilesctl`, KWin Night Light, `org.freedesktop.Notifications` Do Not Disturb, per-app volume mixer, microphone input switching), `.desktop` app catalog, and KDE user account integration (`~/.face.icon`, `kcm_users`).
* **`SplashyQuickRun` & `SplashyNotesStore`**: Fast `.desktop` launcher + math evaluator, global shortcut & KDE KRunner toggle helpers, D-Bus focus bridge, and atomic JSON notes/todo store.

### 2. Standalone Applications (`apps/`)
* **`App.Splashy.Runner` (`splashy-runner` — Default Shortcut: `Meta+Space`)**:
  A sleek, translucent Wired-styled Spotlight & Ulauncher-inspired C++20 Qt6 launcher that works everywhere (even when the desktop is covered by maximized windows, or smartly routes to `Widget.Splashy.QuickRun` via `--smart` when unobscured).
  * **Web Keyword Shortcuts:** `g <query>` (Google), `ddg`, `yt`, `gh`, `wiki`, `aw` (Arch Wiki), `tr` (Google Translate) — fully editable in Settings.
  * **File & Folder Browser:** Type `~/` or `/` to browse directories with live `Tab` path completion.
  * **Fuzzy Subsequence Search + Frequency History:** Matches abbreviations like `vsc` → *Visual Studio Code* and ranks frequently launched apps automatically.
  * **Live Math Calculator:** Evaluates expressions as you type; pressing `Enter` copies the result to your clipboard.
  * **Direct URLs & Quick System Actions:** Open URLs directly or run `lock`, `sleep`, `reboot`, `shutdown`, `logout`, `edit mode`, `theme`, `runner settings`.
  * **Built-in 3-Tab Settings UI (`Ctrl+,` or `splashy-runner --settings`):** Customize window dimensions, global shortcuts, KDE KRunner toggle, web keyword table, feature toggles, and launch history.
* **`App.Splashy.ThemeManager` (`splashy-theme-manager`)**:
  6-tab GUI editor for palettes, typography, frames/corner accents, panel & Aero glass styling, **Runner / Workspaces / `wired` CLI theme colors** (with direct shortcut to Runner Settings), live Language switching, raw XML/HTML source, and **Custom Terminal Commands** (safely manages `~/.local/bin/*` scripts like `wired`).

### 3. Desktop Widgets (`widgets/`)
All widget and panel configuration pages feature **responsive layouts with scrollbars** and per-widget **Hitbox, Border, Padding, Corner & Overflow (`fit`) fine-tuning**.

| Widget | Description |
| :--- | :--- |
| **`Widget.Splashy.SystemInfo`** | CPU / iGPU / dGPU / RAM / Swap / Battery / Network / Disk monitor with `Bar`, `Text`, `Table`, `LineChart`, and `PieChart` modes, plus per-metric dropdown selectors (`Bar + Text`, `Bar Only`, `Text Only`, `Hidden`). |
| **`Widget.Splashy.ClockWeather`** | Theme-synced clock/date and pluggable `WeatherAPI.so` weather widget. |
| **`Widget.Splashy.MediaPlayer`** | MPRIS2 controller with theme-tinted album art, single-line overflow protection, seekable progress bar, and optional `Hide when paused`. |
| **`Widget.Splashy.SoundVisualizer`** | Real-time FFT audio spectrum visualizer (`bars`, `mirror`, `wave`, `dots`) with MPRIS2-aware `Keep visible while media exists` option. |
| **`Widget.Splashy.Notes`** | Terminal-prompt (`lain@wired:~$`) persistent JSON notes & todo list. |
| **`Widget.Splashy.QuickRun`** | Desktop terminal launcher paired with `App.Splashy.Runner` (`Meta+Space`) and one-click KDE KRunner disable/restore controls. |
| **`Widget.Splashy.Design`** | Desktop composition layer featuring the vectorized *Serial Experiments Lain* SVG logo (`shared/assets/lain-logo.svg`), 6 built-in animations (`cursor_blink`, `pulse`, `flicker`, `glitch`, `scanline`, `float`), blinking terminal prompt preset, dividers, and palette swatches. |

### 4. Split Floating Panel Islands (`panels/`) & Safe Edit Mode
Instead of a single monolithic taskbar, Splashy provides 3 independent top-pinned floating panels in **Dodge Windows (`dodgewindows`)** mode:
* **Left Island — `Panel.Splashy.InfoIsland` + `Panel.Splashy.Workspaces`**: Live notifications center + interactive calendar with date reminders + expandable weather card, paired with an **independent, removable Virtual Desktops switcher** (`pills`, `dots`, `roman`, or `names` styles, scroll-wheel switching, occupied window indicators, and quick desktop management).
* **Center Island — `Panel.Splashy.AppsIsland`**: Categorized Start Menu + KDE Kickoff-style user account profile (`~/.face.icon` avatar & session menu) + icon-only Theme Manager shortcut + grouped taskbar with rich right-click menus.
* **Right Island — `Panel.Splashy.SystemIsland` + System Tray**: Native hidden-apps (`^`) system tray paired with **Control Center Pro**: Wi-Fi (IPv4 + Disconnect/Forget), Bluetooth (active scan), Audio Output & Microphone Input switchers, Per-Application Volume Mixer, Brightness, Power Profiles, Night Light, Do Not Disturb, and direct KDE System Settings (`kcm_*`) shortcuts.
* **Safe Edit Mode (`splashy-edit-mode` / `scripts/toggle-edit-mode.sh`)**: Works around Plasma 6's desktop canvas shrinking bug with top floating panels by temporarily hiding all 3 panels during Edit Mode (saving pinned launchers & weather location) and automatically restoring all 3 panels the moment you exit Edit Mode.

### 5. Theme Presets, Plasma Style, Icon Set & `wired` CLI
* **Built-in Presets (`shared/themes/`)**: `wired-lain.xml`, `monochrome.xml`, `crt-green.xml`, `amber.xml`, `aero-glass.xml`.
* **`themes/plasma-style/Splashy-Wired/`**: Translucent purple-glass rounded Plasma style with KWin blur masks (`mask-*`) + `Splashy.colors`.
* **`icons/Splashy-Icons/`**: **304 monochrome SVG icons** across 4 KDE contexts (`apps`, `status`, `actions`, `places`) generated via `scripts/generate-icons.py` that automatically recolor to match your active theme.
* **`wired` Terminal Fetch (`shared/scripts/wired` → `~/.local/bin/wired`)**: Fast, zero-dependency Python 3 system fetch featuring a 24-bit TrueColor multi-tone gradient Copland/Navi ASCII logo, theme-adaptive palettes, live RAM/Disk progress bars, and color swatches.

### 6. Animated Wallpaper Engines
* **Desktop — `wallpapers/KDEAnimatedGifWP` (`com.kdeanimatedgifwp.wallpaper`)**: Ultra-lightweight `giflib` + Qt6 Scene Graph C++ GIF wallpaper with fullscreen/maximized pause and lockscreen VRAM/RAM purge, bundled with the 4K Wired Lain desktop GIF (`wallpapers/assets/lain_ascii_4k_fixed_loop.gif` → installed to `~/.local/share/splashy/wallpapers/`).
* **Lock Screen — `lockscreen/Wallpaper.Splashy.Animated`**: Animated GIF lockscreen wallpaper plugin with a custom 4K Lain lockscreen animation (`lockscreen/assets/`).

---

## Multi-Language Support (i18n)

Splashy Suite automatically detects your system language (`language="auto"` in `theme.xml`):
* **English (`en`)** — default for all non-Turkish locales
* **Turkish (`tr`)** — full native translation (487 keys)
* **Live Switching**: Open `splashy-theme-manager`, pick a language in the top bar, and click **Apply to All Widgets & Save** — every widget, panel, weather description, runner setting, and dialog updates instantly without restarting Plasma!
* **Adding Your Own Language**: Copy [`shared/locales/en.json`](shared/locales/en.json) to `~/.local/share/splashy/locales/<lang>.json` (e.g., `de.json`, `ja.json`, `fr.json`), translate the values, and set `"_language_name"`. It will automatically appear in `App.Splashy.ThemeManager` (and PRs to `shared/locales/` are welcome!).

---

## Build & Runtime Dependencies

Example for Arch Linux / CachyOS:

```bash
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-tools \
    plasma-workspace curl libpulse fftw giflib python
```

Optional runtime tools for Control Center Pro features:
`networkmanager` (`nmcli`), `bluez-utils` (`bluetoothctl`), `pipewire-pulse` (`pactl`), `brightnessctl`, `power-profiles-daemon` (`powerprofilesctl`).

---

## One-Command Installation (No `sudo` Required)

```bash
# 1. Build and install all C++20 libraries, apps, widgets, panels, themes, locales, icons, and wallpapers:
#    Automatically binds Meta+Space to Splashy Runner and asks whether to disable KDE KRunner.
#    (For non-interactive installs, pass --disable-krunner or --keep-krunner.)
./scripts/install.sh all

# 2. Restart Plasma shell:
systemctl --user restart plasma-plasmashell

# 3. Apply the 3 top-pinned floating panel islands (with Dodge Windows enabled):
./scripts/apply-floating-panels.sh

# 4. Launch Theme Manager, Runner Settings, or Terminal Fetch:
splashy-theme-manager
splashy-runner --settings
wired
```

After installation, open **System Settings → Colors & Themes** and select:
* **Plasma Style:** `Splashy Wired`
* **Colors:** `Splashy (Wired Lain)`
* **Icons:** `Splashy Icons`
* **Desktop Wallpaper Type:** `Animated GIF (Optimized C++)` (pick `~/.local/share/splashy/wallpapers/lain_ascii_4k_fixed_loop.gif`)
* **Screen Locking → Appearance → Wallpaper Type:** `Splashy Animated Wallpaper (GIF)`

### Useful Commands

```bash
# Non-interactive install replacing KDE KRunner (binds Meta+Space & Alt+Space to Splashy Runner):
./scripts/install.sh all --disable-krunner

# Rebuild & update a single widget or panel:
./scripts/install.sh Widget.Splashy.SystemInfo

# Enter full-canvas Safe Edit Mode (hides panels during editing and auto-restores them on exit):
splashy-edit-mode

# Restore the standard KDE Plasma 6 default bottom panel:
./scripts/restore-default-panel.sh

# Cleanly uninstall all Splashy Suite components (keeps ~/.config/splashy):
./scripts/uninstall.sh

# Uninstall everything including user config (~/.config/splashy):
./scripts/uninstall.sh --purge-config

# Validate all QML, XML, and JSON files:
./scripts/check-qml.sh
```

---

## Custom `WeatherAPI.so` Plugin Development

Implement [`include/splashy_weather_api.h`](include/splashy_weather_api.h) and compile as a shared library:

```bash
g++ -std=c++20 -O3 -fPIC -shared my_weather.cpp -o MyWeatherAPI.so
```

Then select your `.so` file directly inside `Widget.Splashy.ClockWeather` settings.

---

## Optional: Intel RAPL CPU/iGPU Wattage Permissions

Linux restricts `/sys/class/powercap/intel-rapl:*/energy_uj` to root by default. To display live CPU/iGPU wattage in `SystemInfo`, you can optionally add a udev rule:

```text
SUBSYSTEM=="powercap", ACTION=="add|change", RUN+="/bin/chmod a+r /sys/class/powercap/intel-rapl:0/energy_uj /sys/class/powercap/intel-rapl:0:1/energy_uj"
```

---

## Credits

* **Project Owner & Design Direction:** Selim — desktop concept, UX feedback, testing, and visual direction.
* **Architecture, C++20/QML Development & Integration:** **Antigravity (Google DeepMind)** — C++20 core engine, `App.Splashy.Runner` (Ulauncher-style launcher), `App.Splashy.ThemeManager`, 7 desktop widgets, 3 floating panel islands, Plasma style, 304-icon SVG set, `wired` CLI fetch, Safe Edit Mode, lockscreen wallpaper, i18n framework, and build/install tooling.
* **Desktop GIF Visual Style:** The visual concept and original ASCII/Wired aesthetic of the desktop GIF were created using **GPT**.
* **Inspiration:** *Serial Experiments Lain* (Wired aesthetic) and the open-source KDE Plasma 6 ecosystem.

---

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0-or-later)**. See [`LICENSE`](LICENSE) for details.
