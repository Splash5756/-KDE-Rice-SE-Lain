#!/usr/bin/env python3
"""Generates the Splashy-Icons monochrome/lavender SVG icon theme + recolorable templates (200+ KDE & app icons)."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICON_ROOT = ROOT / "icons" / "Splashy-Icons"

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

# ==================== 1. APPLICATIONS (scalable/apps) ====================
APP_ICONS = {
    "start-here-kde": (
        ['start-here-kde-plasma', 'start-here', 'cachyos', 'distributor-logo', 'distributor-logo-archlinux', 'kde'],
        """
        <rect x="3.5" y="3.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="13.5" y="3.5" width="7" height="7" rx="1.8" stroke="{{iconAccent}}" stroke-width="1.7" fill="{{iconAccent}}" fill-opacity="0.22"/>
        <rect x="3.5" y="13.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="13.5" y="13.5" width="7" height="7" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    "org.kde.dolphin": (
        ['dolphin', 'system-file-manager'],
        """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="3" y1="10" x2="21" y2="10" stroke="{{iconMuted}}" stroke-width="1.3"/>
        """
    ),
    "zen-browser": (
        ['zen', 'firefox', 'firefox-developer-edition', 'chromium', 'brave-browser', 'internet-web-browser', 'google-chrome', 'vivaldi'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="12" r="4.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <circle cx="12" cy="12" r="1.4" fill="{{iconAccent}}"/>
        """
    ),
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
    "discord": (
        ['vesktop', 'com.discordapp.Discord'],
        """
        <path d="M6.5 7.5c1.8-1 3.5-1.3 5.5-1.3s3.7.3 5.5 1.3c1.3 2.3 2 5 2 8-1.5 1.2-3.2 1.8-4.8 2l-.9-1.5M6.5 7.5c-1.3 2.3-2 5-2 8 1.5 1.2 3.2 1.8 4.8 2l.9-1.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M9.3 16c1.6.4 3.8.4 5.4 0" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <circle cx="9.2" cy="12.4" r="1.2" fill="{{iconAccent}}"/>
        <circle cx="14.8" cy="12.4" r="1.2" fill="{{iconAccent}}"/>
        """
    ),
    "vscode": (
        ['visual-studio-code', 'visual-studio', 'code', 'code-oss', 'vscodium'],
        """
        <path d="M16.8 3.5L20 5.1v13.8l-3.2 1.6L8.2 12l8.6-8.5z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M16.8 3.5L6.5 15.2 4 13.8V10.2l2.5-1.4L16.8 20.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    "Alacritty": (
        ['alacritty'],
        """
        <path d="M12 3L4.5 20h3.3l4.2-9.8L16.2 20h3.3L12 3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polygon points="12,13.5 10.2,17.8 12,21 13.8,17.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    "utilities-terminal": (
        ['konsole', 'kitty', 'org.kde.konsole', 'ghostty', 'wezterm', 'foot', 'xterm', 'yakuake'],
        """
        <rect x="3" y="4.5" width="18" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="7,9.5 10.2,12 7,14.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="12" y1="14.5" x2="16.5" y2="14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        """
    ),
    "cockos-reaper": (
        ['reaper', 'REAPER'],
        """
        <path d="M7 19V5h6.5a3.8 3.8 0 0 1 0 7.6H7" stroke="{{iconPrimary}}" stroke-width="1.7"/>
        <line x1="12.5" y1="12.6" x2="17.5" y2="19" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <path d="M4 15.5c2-1.8 4-1.8 6 0s4 1.8 6 0 3.2-1.4 4.5-0.4" stroke="{{iconMuted}}" stroke-width="1.3"/>
        """
    ),
    "ModrinthApp": (
        ['modrinth', 'modrinth-app', 'com.modrinth.ModrinthApp'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M7.5 15.5V9.2l4.5 3.6 4.5-3.6v6.3" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="6.6" r="1.1" fill="{{iconAccent}}"/>
        """
    ),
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
    "minecraft-launcher": (
        ['minecraft', 'org.prismlauncher.PrismLauncher'],
        """
        <polygon points="12,3 20,7.5 20,16.5 12,21 4,16.5 4,7.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="4,7.5 12,12 20,7.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="12" y1="12" x2="12" y2="21" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <polyline points="4,10.5 7,12 7,13.5 10,15 12,14 14,15 17,13.5 17,12 20,10.5" stroke="{{iconMuted}}" stroke-width="1.2"/>
        """
    ),
    "pdf-craft": (
        ['pdfcraft', 'PDFCraft', 'application-pdf', 'okular', 'org.kde.okular'],
        """
        <path d="M6 3h8l4 4v14H6z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="14,3 14,7 18,7" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <path d="M8.5 15.5v-4.2h2a1.4 1.4 0 0 1 0 2.8h-2" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="13" y1="15.5" x2="15.5" y2="11.3" stroke="{{iconAccent}}" stroke-width="1.4"/>
        """
    ),
    "art-craft-launcher": (
        ['artcraft-launcher', 'art-craft', 'ArtCraftLauncher'],
        """
        <polygon points="12,3.2 19.8,7.6 19.8,16.4 12,20.8 4.2,16.4 4.2,7.6" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <path d="M8 16l4-8.5L16 16" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="9.6" y1="13.2" x2="14.4" y2="13.2" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    "spotify": (
        ['spotify-client', 'com.spotify.Client', 'elisa', 'org.kde.elisa'],
        """
        <circle cx="12" cy="12" r="9" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M7.5 9.5c3-.9 6.5-.7 9.2.6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M8.3 12.6c2.4-.7 5.2-.5 7.4.5" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <path d="M9.2 15.6c1.8-.5 3.9-.3 5.5.4" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    "obs": (
        ['com.obsproject.Studio'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="8.5" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <circle cx="9" cy="14" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <circle cx="15" cy="14" r="2.6" stroke="{{iconAccent}}" stroke-width="1.4"/>
        """
    ),
    "gimp": (
        ['org.gimp.GIMP', 'krita', 'org.kde.krita', 'draw-freehand'],
        """
        <path d="M4 17l5-2 9-9-2-2-9 9-3 4z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M14.5 5.5l2 2" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="6" cy="18" r="1.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    "systemsettings": (
        ['preferences-system', 'preferences-other', 'configure'],
        """
        <path d="M10.3 3.2h3.4l.6 2.1c.6.2 1.2.4 1.7.8l2-1 2.4 2.4-1 2c.3.5.6 1.1.8 1.7l2.1.6v3.4l-2.1.6c-.2.6-.4 1.2-.8 1.7l1 2-2.4 2.4-2-1c-.5.3-1.1.6-1.7.8l-.6 2.1h-3.4l-.6-2.1c-.6-.2-1.2-.4-1.7-.8l-2 1-2.4-2.4 1-2c-.3-.5-.6-1.1-.8-1.7l-2.1-.6v-3.4l2.1-.6c.2-.6.4-1.2.8-1.7l-1-2 2.4-2.4 2 1c.5-.3 1.1-.6 1.7-.8z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="12" cy="12" r="3.1" stroke="{{iconAccent}}" stroke-width="1.7"/>
        """
    ),
    "preferences-desktop-theme": (
        ['preferences-desktop-color', 'preferences-desktop-wallpaper', 'preferences-desktop-icons', 'preferences-desktop-plasma', 'preferences-desktop-theme-global'],
        """
        <path d="M12 3.5a8.5 8.5 0 1 0 0 17h1.4a2.2 2.2 0 0 0 1.6-3.7 1.9 1.9 0 0 1 1.4-3.2h1.6A4.5 4.5 0 0 0 12 3.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="8" cy="10" r="1.2" fill="{{iconAccent}}"/>
        <circle cx="11.5" cy="7.5" r="1.2" fill="{{iconAccent}}"/>
        <circle cx="15.5" cy="9.5" r="1.2" fill="{{iconMuted}}"/>
        <circle cx="7.5" cy="14" r="1.2" fill="{{iconMuted}}"/>
        """
    ),
    "utilities-system-monitor": (
        ['org.kde.plasma-systemmonitor', 'ksysguard', 'btop', 'htop'],
        """
        <rect x="3" y="4.5" width="18" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="5.5,13 8.5,13 10.5,8.5 13.5,15.5 15.5,11.5 18.5,11.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "kate": (
        ['kwrite', 'org.kde.kate', 'org.kde.kwrite', 'accessories-text-editor', 'nvim', 'neovim'],
        """
        <path d="M5 4h10l4 4v12H5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8" y1="10" x2="15" y2="10" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="8" y1="13.5" x2="16" y2="13.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="8" y1="17" x2="13" y2="17" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    "vlc": (
        ['mpv', 'haruna', 'org.kde.haruna', 'dragonplayer', 'applications-multimedia'],
        """
        <rect x="3" y="5" width="18" height="14" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polygon points="10,8.5 16,12 10,15.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "spectacle": (
        ['org.kde.spectacle', 'applets-screenshooter', 'camera-photo'],
        """
        <path d="M4 8.5a2 2 0 0 1 2-2h2.2l1.3-2h5l1.3 2H18a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="13" r="3.2" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "gwenview": (
        ['org.kde.gwenview', 'image-x-generic', 'preferences-desktop-display'],
        """
        <rect x="3.5" y="4.5" width="17" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="8.5" cy="9.2" r="1.4" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <polyline points="4.5,17.5 9.5,12.5 13,15.8 16,12.8 19.5,17.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    "ark": (
        ['org.kde.ark', 'utilities-file-archiver', 'application-zip', 'package-x-generic'],
        """
        <rect x="4" y="4" width="16" height="16" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="12" y1="4" x2="12" y2="20" stroke="{{iconMuted}}" stroke-width="1.4" stroke-dasharray="2 2"/>
        <rect x="9.5" y="10" width="5" height="4.5" rx="1" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "kcalc": (
        ['org.kde.kcalc', 'accessories-calculator'],
        """
        <rect x="4.5" y="3" width="15" height="18" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="7.5" y="5.8" width="9" height="3.2" rx="0.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <circle cx="8.5" cy="12.5" r="0.9" fill="{{iconPrimary}}"/>
        <circle cx="12" cy="12.5" r="0.9" fill="{{iconPrimary}}"/>
        <circle cx="15.5" cy="12.5" r="0.9" fill="{{iconAccent}}"/>
        <circle cx="8.5" cy="16.5" r="0.9" fill="{{iconPrimary}}"/>
        <circle cx="12" cy="16.5" r="0.9" fill="{{iconPrimary}}"/>
        <circle cx="15.5" cy="16.5" r="0.9" fill="{{iconAccent}}"/>
        """
    ),
    "plasmadiscover": (
        ['org.kde.discover', 'system-software-install', 'system-software-update'],
        """
        <path d="M5.5 8h13l-1.2 12H6.7z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M9 8V6.2a3 3 0 0 1 6 0V8" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="12" y1="11.5" x2="12" y2="16.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <polyline points="9.8,14.3 12,16.5 14.2,14.3" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    "knotes": (
        ['org.kde.knotes', 'accessories-notes', 'view-pim-notes'],
        """
        <path d="M5 4h14v11l-4 5H5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="15,20 15,15 19,15" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="8" y1="9" x2="16" y2="9" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="8" y1="13" x2="13" y2="13" stroke="{{iconMuted}}" stroke-width="1.4"/>
        """
    ),
    "kdenlive": (
        ['org.kde.kdenlive', 'video-x-generic'],
        """
        <rect x="3" y="5" width="18" height="14" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="7" y1="5" x2="7" y2="19" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <line x1="17" y1="5" x2="17" y2="19" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <line x1="12" y1="3" x2="12" y2="21" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "blender": (
        ['org.blender.Blender'],
        """
        <circle cx="13.5" cy="13.5" r="5.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="13.5" cy="13.5" r="2.1" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="4" y1="10" x2="11" y2="10" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="5.5" y1="16.5" x2="9.2" y2="13.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="8.5" y1="6.5" x2="12.5" y2="9.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        """
    ),
    "telegram": (
        ['org.telegram.desktop', 'signal-desktop', 'internet-chat'],
        """
        <polygon points="20.5,4.5 3.5,11.2 9.5,13.5 17.5,7.5 11.8,14.8 17.2,19.2" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <line x1="9.5" y1="13.5" x2="11.2" y2="18.8" stroke="{{iconAccent}}" stroke-width="1.5"/>
        """
    ),
    "qbittorrent": (
        ['org.qbittorrent.qBittorrent', 'transmission'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="8,11 12,15.5 16,11" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="12" y1="7" x2="12" y2="15.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        """
    ),
    "preferences-system-time": (
        ['clock', 'chronometer'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="12,7 12,12 16,14" stroke="{{iconAccent}}" stroke-width="1.7"/>
        """
    ),
    "preferences-desktop-keyboard": (
        ['input-keyboard', 'configure-shortcuts', 'preferences-desktop-keyboard-shortcuts'],
        """
        <rect x="3" y="6" width="18" height="12" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="6.5" y1="10" x2="8.5" y2="10" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="11" y1="10" x2="13" y2="10" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="15.5" y1="10" x2="17.5" y2="10" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8" y1="14" x2="16" y2="14" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "preferences-system-network": (
        ['network-workgroup', 'preferences-system-network-connection'],
        """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <ellipse cx="12" cy="12" rx="4" ry="8.8" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <line x1="3.5" y1="12" x2="20.5" y2="12" stroke="{{iconAccent}}" stroke-width="1.4"/>
        """
    ),
    "preferences-system-power-management": (
        ['preferences-system-bluetooth', 'preferences-desktop-sound', 'preferences-desktop-notification'],
        """
        <rect x="4" y="4" width="16" height="16" rx="3" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="12" cy="12" r="3.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
    "application-x-executable": (
        ['system-run', 'krunner'],
        """
        <rect x="3.5" y="4.5" width="17" height="15" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polygon points="10,9 15.5,12 10,15" stroke="{{iconAccent}}" stroke-width="1.6"/>
        """
    ),
}

# ==================== 2. STATUS & SYSTEM TRAY (scalable/status) ====================
STATUS_ICONS = {
    "audio-volume-high": ([
        'audio-volume-high-symbolic', 'audio-volume-high-warning', 'audio-volume-high-warning-symbolic',
        'audio-volume-high-danger', 'audio-volume-high-danger-symbolic',
        'audio-speakers', 'audio-speakers-symbolic',
        'audio-on', 'audio-on-symbolic', 'audio-ready', 'audio-ready-symbolic',
        'audio-card', 'audio-card-symbolic'
    ], """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M16 9a4.5 4.5 0 0 1 0 6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M18.5 6.8a7.8 7.8 0 0 1 0 10.4" stroke="{{iconMuted}}" stroke-width="1.4"/>
    """),
    "audio-volume-medium": (['audio-volume-medium-symbolic'], """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M16 9a4.5 4.5 0 0 1 0 6" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "audio-volume-low": (['audio-volume-low-symbolic'], """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M15.8 10.5a2.5 2.5 0 0 1 0 3" stroke="{{iconMuted}}" stroke-width="1.5"/>
    """),
    "audio-volume-muted": (['audio-volume-muted-symbolic', 'audio-volume-muted-blocking', 'audio-off', 'audio-off-symbolic'], """
        <polygon points="4,9.5 8.5,9.5 13,5.5 13,18.5 8.5,14.5 4,14.5" stroke="{{iconMuted}}" stroke-width="1.6"/>
        <line x1="16" y1="9.5" x2="20.5" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="20.5" y1="9.5" x2="16" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "audio-headphones": (['audio-headphones-symbolic'], """
        <path d="M4.5 13v-1a7.5 7.5 0 0 1 15 0v1" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="3.5" y="13" width="3.5" height="6.5" rx="1.6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <rect x="17" y="13" width="3.5" height="6.5" rx="1.6" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "audio-headset": (['audio-headset-symbolic'], """
        <path d="M4.5 12.5v-1a7.5 7.5 0 0 1 15 0v1" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="3.5" y="12.5" width="3.5" height="6" rx="1.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <rect x="17" y="12.5" width="3.5" height="6" rx="1.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M18.8 18.5v1a2 2 0 0 1-2 2h-3.8" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <circle cx="12" cy="21.5" r="1.0" fill="{{iconAccent}}"/>
    """),
    "video-television": (['video-television-symbolic'], """
        <rect x="3" y="4.5" width="18" height="12.5" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8.5" y1="20" x2="15.5" y2="20" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polygon points="8.5,9.5 10.8,9.5 13,7.6 13,13.9 10.8,12 8.5,12" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <path d="M15.2 9.2a2.5 2.5 0 0 1 0 3.1" stroke="{{iconAccent}}" stroke-width="1.4"/>
    """),
    "audio-input-microphone": (['microphone-sensitivity-high', 'microphone-sensitivity-medium', 'audio-input-microphone-symbolic'], """
        <rect x="9" y="3.5" width="6" height="10" rx="3" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M6 11.5a6 6 0 0 0 12 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="12" y1="17.5" x2="12" y2="21" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8.5" y1="21" x2="15.5" y2="21" stroke="{{iconMuted}}" stroke-width="1.5"/>
    """),
    "microphone-sensitivity-muted": (['audio-input-microphone-muted'], """
        <rect x="9" y="3.5" width="6" height="10" rx="3" stroke="{{iconMuted}}" stroke-width="1.6"/>
        <path d="M6 11.5a6 6 0 0 0 12 0" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="4.5" y1="4.5" x2="19.5" y2="19.5" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "network-wireless": (['network-wireless-connected-100', 'network-wireless-signal-excellent'], """
        <path d="M2.8 8.8a13.5 13.5 0 0 1 18.4 0" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M6.2 12.2a8.8 8.8 0 0 1 11.6 0" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M9.5 15.4a4.2 4.2 0 0 1 5 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="18.6" r="1.35" fill="{{iconAccent}}"/>
    """),
    "network-wireless-connected-75": (['network-wireless-connected-50', 'network-wireless-signal-good', 'network-wireless-signal-ok'], """
        <path d="M2.8 8.8a13.5 13.5 0 0 1 18.4 0" stroke="{{iconMuted}}" stroke-width="1.3" stroke-opacity="0.45"/>
        <path d="M6.2 12.2a8.8 8.8 0 0 1 11.6 0" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M9.5 15.4a4.2 4.2 0 0 1 5 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="18.6" r="1.35" fill="{{iconAccent}}"/>
    """),
    "network-wireless-connected-25": (['network-wireless-signal-low', 'network-wireless-signal-weak'], """
        <path d="M2.8 8.8a13.5 13.5 0 0 1 18.4 0" stroke="{{iconMuted}}" stroke-width="1.3" stroke-opacity="0.35"/>
        <path d="M6.2 12.2a8.8 8.8 0 0 1 11.6 0" stroke="{{iconMuted}}" stroke-width="1.3" stroke-opacity="0.45"/>
        <path d="M9.5 15.4a4.2 4.2 0 0 1 5 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="18.6" r="1.35" fill="{{iconAccent}}"/>
    """),
    "network-wireless-disconnected": (['network-wireless-offline', 'network-wireless-acquiring', 'network-wireless-signal-none'], """
        <path d="M2.8 8.8a13.5 13.5 0 0 1 18.4 0" stroke="{{iconMuted}}" stroke-width="1.4" stroke-dasharray="2 2"/>
        <path d="M6.2 12.2a8.8 8.8 0 0 1 11.6 0" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="12" y1="14" x2="12" y2="17" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="19.5" r="1.0" fill="{{iconAccent}}"/>
    """),
    "network-wireless-disabled": (['network-wireless-off'], """
        <path d="M2.8 8.8a13.5 13.5 0 0 1 18.4 0" stroke="{{iconMuted}}" stroke-width="1.4" stroke-opacity="0.65"/>
        <path d="M6.2 12.2a8.8 8.8 0 0 1 11.6 0" stroke="{{iconMuted}}" stroke-width="1.4" stroke-opacity="0.65"/>
        <line x1="4" y1="4" x2="20" y2="20" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "network-wired": (['network-wired-activated'], """
        <rect x="8.5" y="3.5" width="7" height="5.5" rx="1" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <rect x="3" y="15" width="6.5" height="5.5" rx="1" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="14.5" y="15" width="6.5" height="5.5" rx="1" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M12 9v3M6.2 15v-3h11.6v3" stroke="{{iconMuted}}" stroke-width="1.5"/>
    """),
    "bluetooth": (['bluetooth-active', 'network-bluetooth'], """
        <polyline points="7.5,7.5 16.5,16 12,20 12,4 16.5,8 7.5,16.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "bluetooth-connected": (['network-bluetooth-activated'], """
        <polyline points="7.5,7.5 16.5,16 12,20 12,4 16.5,8 7.5,16.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="4.5" cy="12" r="1.3" fill="{{iconAccent}}"/>
        <circle cx="19.5" cy="12" r="1.3" fill="{{iconAccent}}"/>
    """),
    "bluetooth-disabled": (['network-bluetooth-inactive'], """
        <polyline points="7.5,7.5 16.5,16 12,20 12,4 16.5,8 7.5,16.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <line x1="4.5" y1="4.5" x2="19.5" y2="19.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "battery": (['battery-full', 'battery-100'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="11.8" height="5.6" rx="0.8" fill="{{iconAccent}}"/>
    """),
    "battery-good": (['battery-080', 'battery-060'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="8.5" height="5.6" rx="0.8" fill="{{iconAccent}}"/>
    """),
    "battery-low": (['battery-040'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="5" height="5.6" rx="0.8" fill="{{iconAccent}}"/>
    """),
    "battery-caution": (['battery-020'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="2.4" height="5.6" rx="0.6" fill="{{iconAccent}}"/>
        <line x1="14.5" y1="9.2" x2="14.5" y2="12.6" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <circle cx="14.5" cy="14.7" r="0.8" fill="{{iconAccent}}"/>
    """),
    "battery-empty": (['battery-000'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconMuted}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconMuted}}" stroke-width="1.8"/>
        <line x1="11" y1="9" x2="11" y2="12.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="11" cy="14.8" r="0.85" fill="{{iconAccent}}"/>
    """),
    "battery-charging": (['battery-full-charging', 'battery-100-charging'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="11.8" height="5.6" rx="0.8" fill="{{iconPrimary}}" fill-opacity="0.35"/>
        <polyline points="11.8,8.3 8.8,12.2 11.6,12.2 10.2,15.7 13.6,11.6 10.8,11.6" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "battery-good-charging": (['battery-080-charging', 'battery-060-charging'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="8" height="5.6" rx="0.8" fill="{{iconPrimary}}" fill-opacity="0.35"/>
        <polyline points="11.8,8.3 8.8,12.2 11.6,12.2 10.2,15.7 13.6,11.6 10.8,11.6" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "battery-low-charging": (['battery-040-charging', 'battery-020-charging', 'battery-caution-charging'], """
        <rect x="2.5" y="6.8" width="16.8" height="10.4" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="21.3" y1="10" x2="21.3" y2="14" stroke="{{iconPrimary}}" stroke-width="1.8"/>
        <rect x="5" y="9.2" width="3.8" height="5.6" rx="0.8" fill="{{iconPrimary}}" fill-opacity="0.35"/>
        <polyline points="12.2,8.3 9.2,12.2 12,12.2 10.6,15.7 14,11.6 11.2,11.6" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "notifications": (['preferences-desktop-notification-bell', 'notification-active'], """
        <path d="M6 16.5h12l-1.5-2.5V10a4.5 4.5 0 0 0-9 0v4z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M10 18.5a2 2 0 0 0 4 0" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "notifications-disabled": (['notification-disabled'], """
        <path d="M6 16.5h12l-1.5-2.5V10a4.5 4.5 0 0 0-9 0v4z" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="4.5" y1="4.5" x2="19.5" y2="19.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "redshift-status-on": (['night-light', 'redshift-status-off'], """
        <path d="M16.5 14.5A6.2 6.2 0 0 1 9.5 7.5a6.5 6.5 0 1 0 7 7z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="16.5" cy="7.5" r="1.1" fill="{{iconPrimary}}"/>
    """),
    "brightness-low": (['display-brightness-low-symbolic', 'video-display-brightness-low', 'video-display-brightness-low-symbolic'], """
        <circle cx="12" cy="12" r="3.2" stroke="{{iconMuted}}" stroke-width="1.6"/>
        <path d="M12 5.2v1.6M12 17.2v1.6M5.2 12h1.6M17.2 12h1.6" stroke="{{iconMuted}}" stroke-width="1.4"/>
    """),
    "brightness-medium": (['display-brightness-medium-symbolic', 'display-brightness-symbolic', 'video-display-brightness-medium', 'video-display-brightness-medium-symbolic'], """
        <circle cx="12" cy="12" r="3.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M12 8.2a3.8 3.8 0 0 1 0 7.6z" fill="{{iconAccent}}" opacity="0.7"/>
        <path d="M12 3.8v2M12 18.2v2M3.8 12h2M18.2 12h2M6.3 6.3l1.3 1.3M16.4 16.4l1.3 1.3M17.7 6.3l-1.3 1.3M7.6 16.4l-1.3 1.3" stroke="{{iconPrimary}}" stroke-width="1.4"/>
    """),
    "brightness-high": (['display-brightness', 'display-brightness-high-symbolic', 'video-display-brightness', 'video-display-brightness-symbolic', 'video-display-brightness-high', 'video-display-brightness-high-symbolic'], """
        <circle cx="12" cy="12" r="4.1" fill="{{iconAccent}}" fill-opacity="0.32" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="12" r="1.8" fill="{{iconPrimary}}"/>
        <path d="M12 2.6v2.6M12 18.8v2.6M2.6 12h2.6M18.8 12h2.6M5.3 5.3l1.9 1.9M16.8 16.8l1.9 1.9M18.7 5.3l-1.9 1.9M7.2 16.8l-1.9 1.9" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "input-keyboard-brightness": (['input-keyboard-brightness-symbolic'], """
        <rect x="3" y="12.5" width="18" height="7.5" rx="1.6" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="6.5" y1="15.5" x2="8.5" y2="15.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="11" y1="15.5" x2="13" y2="15.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="15.5" y1="15.5" x2="17.5" y2="15.5" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="8" y1="17.8" x2="16" y2="17.8" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <path d="M12 4.5v2.2M7.2 6.5l1.5 1.5M16.8 6.5l-1.5 1.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "power-profile": (['speedometer', 'battery-profile-performance'], """
        <path d="M13 3L5.5 13.5H12L11 21L18.5 10.5H12L13 3z" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "weather-clear": ([], """
        <circle cx="12" cy="12" r="4.2" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <path d="M12 3v2.2M12 18.8V21M3 12h2.2M18.8 12H21M5.6 5.6l1.6 1.6M16.8 16.8l1.6 1.6M18.4 5.6l-1.6 1.6M7.2 16.8l-1.6 1.6" stroke="{{iconPrimary}}" stroke-width="1.5"/>
    """),
    "weather-clear-night": ([], """
        <path d="M17.2 14.5A6.4 6.4 0 0 1 9.5 6.8a6.8 6.8 0 1 0 7.7 7.7z" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="16.8" cy="6.8" r="1.0" fill="{{iconPrimary}}"/>
        <circle cx="19.2" cy="10.2" r="0.7" fill="{{iconMuted}}"/>
    """),
    "weather-few-clouds": ([], """
        <circle cx="9" cy="9" r="3" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <path d="M9 3.6v1.4M3.6 9H5M5.2 5.2l1 1M12.8 5.2l-1 1" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <path d="M8.5 18.2h9a3.2 3.2 0 0 0 .4-6.35A4.6 4.6 0 0 0 9 10.7a3.4 3.4 0 0 0-.5 7.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "weather-few-clouds-night": ([], """
        <path d="M11.8 8.8A3.8 3.8 0 0 1 7.2 4.2a4.2 4.2 0 1 0 4.6 4.6z" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <path d="M8.5 18.2h9a3.2 3.2 0 0 0 .4-6.35A4.6 4.6 0 0 0 9 10.7a3.4 3.4 0 0 0-.5 7.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "weather-clouds": (['weather-many-clouds', 'weather-overcast'], """
        <path d="M7 17.8h10a3.5 3.5 0 0 0 .5-6.95A5 5 0 0 0 8 9.5a3.8 3.8 0 0 0-1 8.3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M14.5 9.2A3.2 3.2 0 0 1 19 11.4" stroke="{{iconMuted}}" stroke-width="1.3"/>
    """),
    "weather-fog": (['weather-mist'], """
        <path d="M7.5 13.5h9a3 3 0 0 0 .4-5.95A4.3 4.3 0 0 0 8.5 6.6a3.3 3.3 0 0 0-1 6.9z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <line x1="4.5" y1="16.5" x2="19.5" y2="16.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <line x1="6.5" y1="19.5" x2="17.5" y2="19.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
    """),
    "weather-showers": (['weather-rain', 'weather-showers-scattered'], """
        <path d="M7 14.5h10a3.2 3.2 0 0 0 .4-6.35A4.6 4.6 0 0 0 8.5 7.2a3.5 3.5 0 0 0-1.5 7.3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8.5" y1="17" x2="7.2" y2="20.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="12.5" y1="17" x2="11.2" y2="20.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="16.5" y1="17" x2="15.2" y2="20.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "weather-snow": ([], """
        <path d="M7 14.5h10a3.2 3.2 0 0 0 .4-6.35A4.6 4.6 0 0 0 8.5 7.2a3.5 3.5 0 0 0-1.5 7.3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <circle cx="8" cy="18.2" r="1.05" fill="{{iconAccent}}"/>
        <circle cx="12" cy="19.6" r="1.05" fill="{{iconAccent}}"/>
        <circle cx="16" cy="18.2" r="1.05" fill="{{iconAccent}}"/>
    """),
    "weather-storm": ([], """
        <path d="M7 14h10a3.2 3.2 0 0 0 .4-6.35A4.6 4.6 0 0 0 8.5 6.7a3.5 3.5 0 0 0-1.5 7.3z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="12.8,14 10,18 12.6,18 11.2,21.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "user-identity": (['system-users', 'preferences-desktop-user', 'im-user'], """
        <circle cx="12" cy="8.2" r="3.6" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M5 19.5c0-3.4 3.1-5.5 7-5.5s7 2.1 7 5.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "dialog-information": (['help-about'], """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="12" y1="11" x2="12" y2="16.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="8" r="0.9" fill="{{iconAccent}}"/>
    """),
    "dialog-warning": (['emblem-warning'], """
        <polygon points="12,3.5 21,19.5 3,19.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="12" y1="9.5" x2="12" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <circle cx="12" cy="17.2" r="0.9" fill="{{iconAccent}}"/>
    """),
    "dialog-error": (['emblem-error'], """
        <circle cx="12" cy="12" r="8.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8.8" y1="8.8" x2="15.2" y2="15.2" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="15.2" y1="8.8" x2="8.8" y2="15.2" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
}

# ==================== 3. ACTIONS & WINDOW / KDE CONTROLS (scalable/actions) ====================
ACTION_ICONS = {
    "system-shutdown": ([], """
        <path d="M7.5 6.5a7.5 7.5 0 1 0 9 0" stroke="{{iconPrimary}}" stroke-width="1.7"/>
        <line x1="12" y1="3.5" x2="12" y2="11.5" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "system-lock-screen": (['object-locked'], """
        <rect x="5" y="10.5" width="14" height="9.5" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M8.5 10.5V7.5a3.5 3.5 0 0 1 7 0v3" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <circle cx="12" cy="15.2" r="1.2" fill="{{iconAccent}}"/>
    """),
    "system-suspend": (['system-suspend-hibernate'], """
        <path d="M17.5 14.5A6.5 6.5 0 0 1 9.5 6.5a6.5 6.5 0 1 0 8 8z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "system-reboot": (['view-refresh'], """
        <path d="M19 12a7 7 0 1 1-2.1-5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="17,3.8 19.2,7.2 15.3,7.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "system-log-out": (['application-exit'], """
        <path d="M10 4.5H5.5a1.5 1.5 0 0 0-1.5 1.5v12a1.5 1.5 0 0 0 1.5 1.5H10" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <polyline points="14.5,8 19,12 14.5,16" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="9.5" y1="12" x2="19" y2="12" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "edit-find": (['search', 'system-search'], """
        <circle cx="10.5" cy="10.5" r="6" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="15" y1="15" x2="20" y2="20" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "edit-clear": (['edit-clear-all', 'edit-clear-locationbar-rtl'], """
        <path d="M8.5 6h11a1.5 1.5 0 0 1 1.5 1.5v9a1.5 1.5 0 0 1-1.5 1.5h-11L3.5 12z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="11.5" y1="9.5" x2="16.5" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="16.5" y1="9.5" x2="11.5" y2="14.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "document-edit": (['edit-rename', 'entry-edit'], """
        <path d="M4.5 19.5l3.8-.9 10.5-10.5-2.9-2.9L5.4 15.7z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="13.8" y1="7.2" x2="16.8" y2="10.2" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "document-open": (['folder-open'], """
        <path d="M3 7.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M3 10.5h18l-2 8.5H5z" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "document-save": (['document-save-as'], """
        <path d="M5 4h11l3 3v13H5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <rect x="8" y="4" width="6" height="4.5" stroke="{{iconMuted}}" stroke-width="1.4"/>
        <rect x="8" y="13.5" width="8" height="6.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "edit-copy": ([], """
        <rect x="8.5" y="7.5" width="11" height="12.5" rx="1.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M15.5 7.5V5.5A1.5 1.5 0 0 0 14 4H6a1.5 1.5 0 0 0-1.5 1.5v10A1.5 1.5 0 0 0 6 17h2.5" stroke="{{iconPrimary}}" stroke-width="1.5"/>
    """),
    "edit-delete": (['delete', 'trash-empty'], """
        <polyline points="5,7 19,7" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M8.5 7V5a1.5 1.5 0 0 1 1.5-1.5h4A1.5 1.5 0 0 1 15.5 5v2" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <path d="M6.8 7l1 12.5A1.5 1.5 0 0 0 9.3 21h5.4a1.5 1.5 0 0 0 1.5-1.5L17.2 7" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="10.2" y1="10.5" x2="10.2" y2="17" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <line x1="13.8" y1="10.5" x2="13.8" y2="17" stroke="{{iconAccent}}" stroke-width="1.4"/>
    """),
    "window-close": (['dialog-close', 'dialog-cancel'], """
        <line x1="6" y1="6" x2="18" y2="18" stroke="{{iconAccent}}" stroke-width="1.8"/>
        <line x1="18" y1="6" x2="6" y2="18" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "window-minimize": ([], """
        <line x1="5.5" y1="16.5" x2="18.5" y2="16.5" stroke="{{iconPrimary}}" stroke-width="1.8"/>
    """),
    "window-maximize": ([], """
        <rect x="5" y="5" width="14" height="14" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="5" y1="8.5" x2="19" y2="8.5" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "window-restore": ([], """
        <rect x="4.5" y="8" width="11.5" height="11.5" rx="1.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <path d="M8 8V6a1.5 1.5 0 0 1 1.5-1.5H18A1.5 1.5 0 0 1 19.5 6v8.5A1.5 1.5 0 0 1 18 16h-2" stroke="{{iconPrimary}}" stroke-width="1.5"/>
    """),
    "window-new": (['tab-new', 'list-add'], """
        <rect x="4" y="5" width="16" height="14" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="12" y1="9" x2="12" y2="15" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="9" y1="12" x2="15" y2="12" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "window-pin": (['pin'], """
        <path d="M9 4.5h6l-1 5 3 2.5v1.5H7V12l3-2.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="12" y1="13.5" x2="12" y2="20" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "window-unpin": ([], """
        <path d="M9 4.5h6l-1 5 3 2.5v1.5H7V12l3-2.5z" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <line x1="5" y1="5" x2="19" y2="19" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "view-calendar": (['office-calendar'], """
        <rect x="3.5" y="5" width="17" height="15.5" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="3.5" y1="9.5" x2="20.5" y2="9.5" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <line x1="8" y1="3" x2="8" y2="6.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <line x1="16" y1="3" x2="16" y2="6.5" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "media-playback-start": ([], """
        <polygon points="7,5 19,12 7,19" stroke="{{iconAccent}}" stroke-width="1.7"/>
    """),
    "media-playback-pause": ([], """
        <rect x="6.5" y="5" width="3.8" height="14" rx="1" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <rect x="13.7" y="5" width="3.8" height="14" rx="1" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "media-skip-forward": ([], """
        <polygon points="5,6 14,12 5,18" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="17.5" y1="6" x2="17.5" y2="18" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "media-skip-backward": ([], """
        <polygon points="19,6 10,12 19,18" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="6.5" y1="6" x2="6.5" y2="18" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "go-previous": (['arrow-left'], """
        <polyline points="15,5.5 8.5,12 15,18.5" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "go-next": (['arrow-right'], """
        <polyline points="9,5.5 15.5,12 9,18.5" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "go-up": (['arrow-up'], """
        <polyline points="5.5,15 12,8.5 18.5,15" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "go-down": (['arrow-down'], """
        <polyline points="5.5,9 12,15.5 18.5,9" stroke="{{iconAccent}}" stroke-width="1.8"/>
    """),
    "go-home": (['user-home'], """
        <polyline points="4,11.5 12,4.5 20,11.5" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <path d="M6.5 10.5V19h11v-8.5" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
}

# ==================== 4. PLACES & FOLDERS (scalable/places) ====================
PLACE_ICONS = {
    "folder": (['inode-directory', 'folder-blue', 'folder-violet'], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="3" y1="10" x2="21" y2="10" stroke="{{iconMuted}}" stroke-width="1.2"/>
    """),
    "folder-downloads": (['folder-download'], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <line x1="12" y1="10.2" x2="12" y2="16" stroke="{{iconAccent}}" stroke-width="1.6"/>
        <polyline points="9.5,13.8 12,16.2 14.5,13.8" stroke="{{iconAccent}}" stroke-width="1.6"/>
    """),
    "folder-documents": (['folder-text'], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <line x1="8" y1="12" x2="16" y2="12" stroke="{{iconAccent}}" stroke-width="1.4"/>
        <line x1="8" y1="15.2" x2="13.5" y2="15.2" stroke="{{iconMuted}}" stroke-width="1.4"/>
    """),
    "folder-pictures": (['folder-images', 'folder-image'], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <polyline points="7.5,16.5 10.5,13 13,15.5 15,13.5 17,16.5" stroke="{{iconAccent}}" stroke-width="1.4"/>
    """),
    "folder-music": (['folder-sound'], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <path d="M10.5 16v-4.8l4.5-1V15" stroke="{{iconAccent}}" stroke-width="1.5"/>
        <circle cx="9.5" cy="16" r="1.1" fill="{{iconAccent}}"/>
        <circle cx="14" cy="15" r="1.1" fill="{{iconAccent}}"/>
    """),
    "folder-videos": ([], """
        <path d="M3 6.5a1.5 1.5 0 0 1 1.5-1.5H9l2 2h8.5A1.5 1.5 0 0 1 21 8.5v9A1.5 1.5 0 0 1 19.5 19h-15A1.5 1.5 0 0 1 3 17.5z" stroke="{{iconPrimary}}" stroke-width="1.5"/>
        <polygon points="10.2,10.8 15.2,13.5 10.2,16.2" stroke="{{iconAccent}}" stroke-width="1.5"/>
    """),
    "user-desktop": (['desktop'], """
        <rect x="3" y="4.5" width="18" height="12.5" rx="1.8" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="8.5" y1="20" x2="15.5" y2="20" stroke="{{iconAccent}}" stroke-width="1.7"/>
        <line x1="12" y1="17" x2="12" y2="20" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "user-trash": (['user-trash-full'], """
        <polyline points="5,7 19,7" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <path d="M8.5 7V5a1.5 1.5 0 0 1 1.5-1.5h4A1.5 1.5 0 0 1 15.5 5v2" stroke="{{iconMuted}}" stroke-width="1.5"/>
        <path d="M6.8 7l1 12.5A1.5 1.5 0 0 0 9.3 21h5.4a1.5 1.5 0 0 0 1.5-1.5L17.2 7" stroke="{{iconPrimary}}" stroke-width="1.6"/>
    """),
    "drive-harddisk": (['drive-harddisk-root', 'drive-removable-media'], """
        <rect x="4" y="6" width="16" height="12" rx="2" stroke="{{iconPrimary}}" stroke-width="1.6"/>
        <line x1="4" y1="14" x2="20" y2="14" stroke="{{iconMuted}}" stroke-width="1.3"/>
        <circle cx="16.8" cy="16" r="0.9" fill="{{iconAccent}}"/>
    """),
}

def render(svg: str) -> str:
    out = svg
    for k, v in DEFAULT_COLORS.items():
        out = out.replace(k, v)
    return out

def write_group(subdir: str, table: dict) -> int:
    tpl_dir = ICON_ROOT / "templates" / subdir
    out_dir = ICON_ROOT / "scalable" / subdir
    tpl_dir.mkdir(parents=True, exist_ok=True)
    out_dir.mkdir(parents=True, exist_ok=True)
    n = 0
    for main_name, (aliases, body) in table.items():
        tpl = wrap_svg(body)
        rendered = render(tpl)
        for name in [main_name] + list(aliases):
            (tpl_dir / f"{name}.svg").write_text(tpl, encoding="utf-8")
            (out_dir / f"{name}.svg").write_text(rendered, encoding="utf-8")
            n += 1
    return n

def main():
    total = 0
    total += write_group("apps", APP_ICONS)
    total += write_group("status", STATUS_ICONS)
    total += write_group("actions", ACTION_ICONS)
    total += write_group("places", PLACE_ICONS)

    index_theme = """[Icon Theme]
Name=Splashy Icons
Name[tr]=Splashy İkon Seti
Comment=Minimal monochrome/lavender wireframe SVG icons synced with App.Splashy.ThemeManager
Inherits=breeze-dark,breeze,hicolor
Directories=scalable/apps,scalable/status,scalable/actions,scalable/places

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

[scalable/actions]
Size=24
MinSize=16
MaxSize=64
Context=Actions
Type=Scalable

[scalable/places]
Size=48
MinSize=16
MaxSize=256
Context=Places
Type=Scalable
"""
    (ICON_ROOT / "index.theme").write_text(index_theme, encoding="utf-8")
    print(f"[icons] Generated {total} SVG icon files + templates across 4 KDE contexts in {ICON_ROOT}")

if __name__ == "__main__":
    main()
