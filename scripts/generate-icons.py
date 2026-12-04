#!/usr/bin/env python3
"""Generates the Splashy-Icons monochrome/lavender SVG icon theme + recolorable templates."""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICON_ROOT = ROOT / "icons" / "Splashy-Icons"
TPL_APPS = ICON_ROOT / "templates" / "apps"
TPL_STATUS = ICON_ROOT / "templates" / "status"
OUT_APPS = ICON_ROOT / "scalable" / "apps"
OUT_STATUS = ICON_ROOT / "scalable" / "status"

DEFAULT_COLORS = {
    "{{iconPrimary}}": "#bcb4c9",
    "{{iconAccent}}": "#dad2e7",
    "{{iconMuted}}": "#857b96",
}

def wrap_svg(body: str) -> str:
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" '
        'fill="none" stroke-linecap="round" stroke-linejoin="round">\n'
        + body.strip()
        + "\n</svg>\n"
    )

# Clean minimalist geometric stroke SVGs (24x24)
APP_ICONS = {
    # Launcher / Clean 2x2 minimal rounded bento grid (Apps Island)
    "start-here-kde": (
        ['start-here-kde-plasma', 'start-here', 'cachyos', 'distributor-logo', 'distributor-logo-archlinux'],
        """
        <rect x="3.5" y="3.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="13.5" y="3.5" width="7" height="7" rx="1.8" stroke="{{iconAccent}}" stroke-width="1.7" fill="{{iconAccent}}" fill-opacity="0.22"/>
        <rect x="3.5" y="13.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="13.5" y="13.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    # Dolphin / File Manager
    "org.kde.dolphin": (
        ['dolphin', 'system-file-manager', 'folder'],
        """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="3" y1="10" x2="21" y2="10" stroke="{{iconMuted}}" stroke-width="1.3"/>
        """
    ),
    # Zen Browser / Firefox / Browsers
    "zen-browser": (
        ['zen', 'firefox', 'firefox-developer-edition', 'chromium', 'brave-browser', 'internet-web-browser'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="12" r="4.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <circle cx="12" cy="12" r="1.4" fill="{{iconAccent}}"/>
        """
    ),
    # Steam
    "steam": (
        ['steam-launcher', 'com.valvesoftware.Steam'],
        """
        <circle cx="12" cy="12" r="9" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="15" cy="9.5" r="2.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="9" cy="15" r="2" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <line x1="13" y1="11.2" x2="10.6" y2="13.6" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <line x1="3.6" y1="13.2" x2="7.2" y2="14.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        """
    ),
    # Discord / Vesktop
    "discord": (
        ['vesktop', 'com.discordapp.Discord'],
        """
        <path d="M6.5 7.5c1.8-1 3.5-1.3 5.5-1.3s3.7.3 5.5 1.3c1.3 2.3 2 5 2 8-1.5 1.2-3.2 1.8-4.8 2l-.9-1.5M17.5 7.5M6.5 7.5c-1.3 2.3-2 5-2 8 1.5 1.2 3.2 1.8 4.8 2l.9-1.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M9.3 16c1.6.4 3.8.4 5.4 0" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <circle cx="9.2" cy="12.4" r="1.2" fill="{{iconAccent}}"/>
        <circle cx="14.8" cy="12.4" r="1.2" fill="{{iconAccent}}"/>
        """
    ),
    # Visual Studio Code / Visual Studio
    "vscode": (
        ['visual-studio-code', 'visual-studio', 'code', 'code-oss', 'vscodium'],
        """
        <path d="M16.8 3.5L20 5.1v13.8l-3.2 1.6L8.2 12l8.6-8.5z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M16.8 3.5L6.5 15.2 4 13.8V10.2l2.5-1.4L16.8 20.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    # Alacritty
    "Alacritty": (
        ['alacritty'],
        """
        <path d="M12 3L4.5 20h3.3l4.2-9.8L16.2 20h3.3L12 3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polygon points="12,13.5 10.2,17.8 12,21 13.8,17.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    # Konsole / Kitty / Generic Terminal
    "utilities-terminal": (
        ['konsole', 'kitty', 'org.kde.konsole'],
        """
        <rect x="3" y="4.5" width="18" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="7,9.5 10.2,12 7,14.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="12" y1="14.5" x2="16.5" y2="14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    # REAPER DAW
    "cockos-reaper": (
        ['reaper', 'REAPER'],
        """
        <path d="M7 19V5h6.5a3.8 3.8 0 0 1 0 7.6H7" stroke="{{iconPrimary}}" stroke-width="1.7"/>
        <line x1="12.5" y1="12.6" x2="17.5" y2="19" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <path d="M4 15.5c2-1.8 4-1.8 6 0s4 1.8 6 0 3.2-1.4 4.5-0.4" stroke="{{iconMuted}}" stroke-width="1.3"/>
        """
    ),
    # Modrinth App
    "ModrinthApp": (
        ['modrinth', 'modrinth-app', 'com.modrinth.ModrinthApp'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M7.5 15.5V9.2l4.5 3.6 4.5-3.6v6.3" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="6.6" r="1.1" fill="{{iconAccent}}"/>
        """
    ),
    # Horizon Launcher
    "horizon-launcher": (
        ['horizon', 'HorizonLauncher'],
        """
        <line x1="3" y1="15.5" x2="21" y2="15.5" stroke="{{iconPrimary}}" stroke-width="1.7"/>
        <path d="M6.5 15.5a5.5 5.5 0 0 1 11 0" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="12" y1="4.5" x2="12" y2="7.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="5.5" y1="8.5" x2="7.5" y2="10.2" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="18.5" y1="8.5" x2="16.5" y2="10.2" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="6" y1="19" x2="18" y2="19" stroke="{{iconMuted}}" stroke-width="1.3"/>
        """
    ),
    # Minecraft Launcher
    "minecraft-launcher": (
        ['minecraft', 'org.prismlauncher.PrismLauncher'],
        """
        <polygon points="12,3 20,7.5 20,16.5 12,21 4,16.5 4,7.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="4,7.5 12,12 20,7.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="12" y1="12" x2="12" y2="21" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <polyline points="4,10.5 7,12 7,13.5 10,15 12,14 14,15 17,13.5 17,12 20,10.5" stroke="{{iconMuted}}" stroke-width="1.2"/>
        """
    ),
    # PDF Craft
    "pdf-craft": (
        ['pdfcraft', 'PDFCraft', 'application-pdf'],
        """
        <path d="M6 3h8l4 4v14H6z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="14,3 14,7 18,7" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <path d="M8.5 15.5v-4.2h2a1.4 1.4 0 0 1 0 2.8h-2" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="13" y1="15.5" x2="15.5" y2="11.3" stroke="{{iconAccent}}" stroke-width="1.4"/>
        """
    ),
    # Art Craft Launcher
    "art-craft-launcher": (
        ['artcraft-launcher', 'art-craft', 'ArtCraftLauncher'],
        """
        <polygon points="12,3.2 19.8,7.6 19.8,16.4 12,20.8 4.2,16.4 4.2,7.6" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <path d="M8 16l4-8.5L16 16" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="9.6" y1="13.2" x2="14.4" y2="13.2" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    # Spotify
    "spotify": (
        ['spotify-client', 'com.spotify.Client'],
        """
        <circle cx="12" cy="12" r="9" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M7.5 9.5c3-.9 6.5-.7 9.2.6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M8.3 12.6c2.4-.7 5.2-.5 7.4.5" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <path d="M9.2 15.6c1.8-.5 3.9-.3 5.5.4" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    # OBS Studio
    "obs": (
        ['com.obsproject.Studio'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="8.5" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <circle cx="9" cy="14" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <circle cx="15" cy="14" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        """
    ),
    # GIMP
    "gimp": (
        ['org.gimp.GIMP'],
        """
        <path d="M4 17l5-2 9-9-2-2-9 9-3 4z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M14.5 5.5l2 2" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="6" cy="18" r="1.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    # System Settings — proper mechanical gear cogwheel (never looks like a sun!)
    "systemsettings": (
        ['preferences-system', 'preferences-desktop-theme'],
        """
        <path d="M10.3 3.2h3.4l.6 2.1c.6.2 1.2.4 1.7.8l2-1 2.4 2.4-1 2c.3.5.6 1.1.8 1.7l2.1.6v3.4l-2.1.6c-.2.6-.4 1.2-.8 1.7l1 2-2.4 2.4-2-1c-.5.3-1.1.6-1.7.8l-.6 2.1h-3.4l-.6-2.1c-.6-.2-1.2-.4-1.7-.8l-2 1-2.4-2.4 1-2c-.3-.5-.6-1.1-.8-1.7l-2.1-.6v-3.4l2.1-.6c.2-.6.4-1.2.8-1.7l-1-2 2.4-2.4 2 1c.5-.3 1.1-.6 1.7-.8z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="12" cy="12" r="3.1" stroke="{{iconAccent}}" stroke-width="1.7"/>
        """
    ),
    "utilities-system-monitor": (
        ['org.kde.plasma-systemmonitor'],
        """
        <rect x="3" y="4.5" width="18" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="5.5,13 8.5,13 10.5,8.5 13.5,15.5 15.5,11.5 18.5,11.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "kate": (
        ['kwrite', 'org.kde.kate', 'org.kde.kwrite'],
        """
        <path d="M5 4h10l4 4v12H5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8" y1="10" x2="15" y2="10" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="8" y1="13.5" x2="16" y2="13.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="8" y1="17" x2="13" y2="17" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    "vlc": (
        ['mpv', 'media-playback-start'],
        """
        <polygon points="7,5 19,12 7,19" stroke="{{iconAccent}}" stroke-width="1.7"/>
        """
    ),
}

STATUS_ICONS = {
    "audio-volume-high": """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M16 9a4.5 4.5 0 0 1 0 6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M18.5 6.8a7.8 7.8 0 0 1 0 10.4" stroke="{{iconMuted}}" stroke-width="1.4"/>
    """,
    "audio-volume-muted": """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconMuted}}" stroke-width="1.6"/>
        <line x1="16" y1="9.5" x2="20.5" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="20.5" y1="9.5" x2="16" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """,
    "network-wireless": """
        <path d="M3.5 9.5a12.5 12.5 0 0 1 17 0" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M6.8 13a8 8 0 0 1 10.4 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="17.2" r="1.4" fill="{{iconAccent}}"/>
    """,
    "bluetooth": """
        <polyline points="7.5,7.5 16.5,16 12,20 12,4 16.5,8 7.5,16.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """,
    "battery": """
        <rect x="3" y="7" width="16" height="10" rx="1.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21" y1="10" x2="21" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5.5" y="9.5" width="9" height="5" fill="{{iconAccent}}"/>
    """,
    "system-shutdown": """
        <path d="M7.5 6.5a7.5 7.5 0 1 0 9 0" stroke="{{iconPrimary}}" stroke-width="1.7"/>
        <line x1="12" y1="3.5" x2="12" y2="11.5" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """,
    "notifications": """
        <path d="M6 16.5h12l-1.5-2.5V10a4.5 4.5 0 0 0-9 0v4z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M10 18.5a2 2 0 0 0 4 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """,
    "brightness-high": """
        <circle cx="12" cy="12" r="4" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M12 3.5v2M12 18.5v2M3.5 12h2M18.5 12h2M6 6l1.4 1.4M16.6 16.6L18 18M18 6l-1.4 1.4M7.4 16.6L6 18" stroke="{{iconPrimary}}" stroke-width="1.5"/>
    """,
    "power-profile": """
        <path d="M13 3L5.5 13.5H12L11 21L18.5 10.5H12L13 3z" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """,
    "system-lock-screen": """
        <rect x="5" y="10.5" width="14" height="9.5" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M8.5 10.5V7.5a3.5 3.5 0 0 1 7 0v3" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="15.2" r="1.2" fill="{{iconAccent}}"/>
    """,
    "system-suspend": """
        <path d="M17.5 14.5A6.5 6.5 0 0 1 9.5 6.5a6.5 6.5 0 1 0 8 8z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """,
    "system-reboot": """
        <path d="M19 12a7 7 0 1 1-2.1-5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="17,3.8 19.2,7.2 15.3,7.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """,
    "edit-find": """
        <circle cx="10.5" cy="10.5" r="6" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="15" y1="15" x2="20" y2="20" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """,
    "view-calendar": """
        <rect x="3.5" y="5" width="17" height="15.5" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="3.5" y1="9.5" x2="20.5" y2="9.5" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <line x1="8" y1="3" x2="8" y2="6.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="16" y1="3" x2="16" y2="6.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """,
    "weather-clouds": """
        <path d="M7.5 17.5h9.5a3.5 3.5 0 0 0 .5-6.95A5 5 0 0 0 8 9.2 3.8 3.8 0 0 0 7.5 17.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """,
}

def render(svg: str) -> str:
    out = svg
    for k, v in DEFAULT_COLORS.items():
        out = out.replace(k, v)
    return out

def main():
    for d in (TPL_APPS, TPL_STATUS, OUT_APPS, OUT_STATUS):
        d.mkdir(parents=True, exist_ok=True)

    count = 0
    for main_name, (aliases, body) in APP_ICONS.items():
        tpl = wrap_svg(body)
        (TPL_APPS / f"{main_name}.svg").write_text(tpl, encoding="utf-8")
        (OUT_APPS / f"{main_name}.svg").write_text(render(tpl), encoding="utf-8")
        count += 1
        for al in aliases:
            (TPL_APPS / f"{al}.svg").write_text(tpl, encoding="utf-8")
            (OUT_APPS / f"{al}.svg").write_text(render(tpl), encoding="utf-8")
            count += 1

    for name, body in STATUS_ICONS.items():
        tpl = wrap_svg(body)
        (TPL_STATUS / f"{name}.svg").write_text(tpl, encoding="utf-8")
        (OUT_STATUS / f"{name}.svg").write_text(render(tpl), encoding="utf-8")
        count += 1

    index_theme = """[Icon Theme]
Name=Splashy Icons
Name[tr]=Splashy İkon Seti
Comment=Minimal monochrome/lavender wireframe SVG icons synced with App.Splashy.ThemeManager
Inherits=breeze-dark,breeze,hicolor
Directories=scalable/apps,scalable/status

[scalable/apps]
Size=48
MinSize=16
MaxSize=256
Context=Applications
Type=Scalable

[scalable/status]
Size=24
MinSize=16
MaxSize=64
Context=Status
Type=Scalable
"""
    (ICON_ROOT / "index.theme").write_text(index_theme, encoding="utf-8")
    print(f"[icons] Generated {count} SVG icon files + templates in {ICON_ROOT}")

if __name__ == "__main__":
    main()
