<div align="center">

# Splashy Suite — KDE Plasma 6

[English](README.md) | **Türkçe**

*Serial Experiments Lain esintili, C++20 ve QML ile geliştirilmiş Aero-Wired KDE Plasma 6 masaüstü paketi.*

<br/>

<img src="docs/screenshots/desktop-hero.png" alt="Splashy Suite KDE Plasma 6 Masaüstü" width="860"/>

</div>

> [!WARNING]
> **Uyarı:** Bu proje **tamamen vibecode edilmiştir**. Tüm donanım ve KDE Plasma yapılandırmalarında **yeterince test edilmediğini** göz önünde bulundurunuz — kurulum ve kullanım riski **tamamen size aittir**.

---

## Öne Çıkan Özellikler

- **C++20 Çekirdek Motoru (`libsplashycore.so`)** — Canlı XML/HTML tema motoru (`QFileSystemWatcher` + D-Bus), kilit ekranı ve tam ekranda sensör durdurma (`malloc_trim`), `/proc` & DRM/NVML donanım izleyici, gerçek zamanlı PipeWire/FFTW ses spektrumu, `dlopen` C ABI hava durumu eklenti yükleyicisi ve Kontrol Merkezi Pro arka ucu (`org.kde.ScreenBrightness`, `pactl`, `nmcli`, `bluetoothctl`).
- **4 Bağımsız Yüzen Üst Panel Adası (`panels/`)** — *Pencerelerden Kaçın* (`dodgewindows`) destekli, her öğesi özel Aero-Wired hover kartlarına sahip modüler panel düzeni:
  - **Bilgi Adası (`InfoIsland`):** Kalıcı bildirim merkezi (hover: son 5 uygulama + bildirim sayısı), not eklemeli takvim (hover: uzun tarih + bugünün notları) ve dinamik hava durumu kartı.
  - **Sanal Masaüstleri (`Workspaces`):** Orta tıkla masaüstü kapatma ve **16:9 canlı PipeWire masaüstü önizlemesi** + açık uygulama logoları şeridi.
  - **Uygulama Adası (`AppsIsland`):** Kategorize başlat menüsü, KDE kullanıcı profili, sabitli ve açık uygulamaları sürükle-bırak ile sıralama ve **Basamaklı Pencere Önizleme Destesi** (önde tek canlı önizleme, altta basamak hâlinde diğer pencereler — mouse tekerleğiyle akıcı seçim).
  - **Sistem Adası (`SystemIsland`):** Kontrol Merkezi Pro + Ses (seviye + giriş/çıkış cihazları), Wi-Fi (SSID, sinyal, IP), Bluetooth (bağlı cihazlar, A2DP/HFP/Giriş modları ve pil %) ve Pil (kalan süre, Watt, güç profili) hover kartları.
- **Bağımsız C++20 Uygulamalar (`apps/`):**
  - **`App.Splashy.Runner` (`Meta+Space`):** Spotlight / Ulauncher tarzı başlatıcı; bulanık arama, sıklık sıralaması, web kısayolları (`g`, `yt`, `gh`, `aw`, ...), dosya tarayıcı (`~/`), canlı hesap makinesi ve 3 sekmeli ayar penceresi.
  - **`App.Splashy.ThemeManager` (Tema Stüdyosu):** Sekmeye göre değişen canlı önizlemeli kenar çubuğu arayüzüyle palet, yazı tipi, widget özelleştirmeleri, paneller, hover & basamaklı önizlemeler, KWin pencere çerçevesi, Runner, terminal renkleri, `wired` CLI ve özel `~/.local/bin` komutlarının tamamını tek yerden yönetir.
- **Bütünleşik Aero-Wired Görünüm (Uygulama İçi %100 Opak):**
  - **KWin Pencere Dekorasyonu (`Splashy Aero-Wired`)** — `App.Splashy.Runner` ile birebir uyumlu yarı saydam yuvarlak mor cam başlık çubuğu ve ince kenar parlaması; normal uygulamaların gövdesi %100 opak kalır.
  - **Canlı Senkronize Temalar:** Plasma Stili (`Splashy-Wired`), `Splashy.colors`, otomatik yeniden renklendirilen 368 `Splashy-Icons` SVG simgesi, GTK 3/4, **Alacritty / Konsole / Kitty**, **Fish & Bash prompt'ları** ve **`wired` Fastfetch aracı** (`--portrait`, `--navi`, `--image`, `--classic`).
- **Donanım Hızlandırmalı GIF Duvar Kağıtları & Kilit Ekranı Eklentisi** — `giflib` + Qt6 Scene Graph masaüstü duvar kağıdı (`KDEAnimatedGifWP`), KDE Plasma 6 kilit ekranı GIF oynatıcı eklentisi (`Wallpaper.Splashy.Animated`), 4K kilit ekranı GIF'i (`lain_lockscreen_4k.gif`) ve uyumlu statik 4K duvar kağıdı görseli (`lain_lockscreen_4k.png`).
- **Canlı Çoklu Dil (`tr` / `en`)** — 574 çeviri anahtarı, Plasma'yı yeniden başlatmadan anlık dil değişimi.

---

## Galeri

### Yüzen Üst Panel Adaları (Bilgi · Uygulamalar · Kontrol Merkezi Pro)
<p align="center">
  <img src="docs/screenshots/panels-showcase.png" alt="Splashy Yüzen Panel Adaları" width="860"/>
</p>

### Canlı Hover Kartları & 16:9 Sanal Masaüstü Önizlemesi
<p align="center">
  <img src="docs/screenshots/hover-cards.png" alt="Splashy Hover Kartları ve Sanal Masaüstü Önizleme" width="820"/>
</p>

### Masaüstü Widget Paketi
<p align="center">
  <img src="docs/screenshots/widgets-gallery.png" alt="Splashy Masaüstü Widgetları" width="820"/>
</p>

### Splashy Tema Stüdyosu & Aero-Wired Pencere Çerçevesi
<p align="center">
  <img src="docs/screenshots/theme-studio.png" alt="Splashy Tema Stüdyosu" width="820"/>
</p>

### 4K Animasyonlu GIF Duvar Kağıdı & `wired` CLI
<p align="center">
  <img src="wallpapers/assets/lain_ascii_4k_fixed_loop.gif" alt="4K Lain Animasyonlu GIF Duvar Kağıdı" width="480"/>
</p>

---

## Tek Komutla Kurulum

> Kurulum için `sudo` gerekmez. Önce Arch / CachyOS bağımlılıklarını yükleyin:
> ```bash
> sudo pacman -S --needed git base-devel qt6-base qt6-declarative qt6-tools \
>     plasma-workspace curl libpulse fftw giflib python fastfetch
> ```

### Otomatik Tek Satır Kurulum

```bash
curl -fsSL https://raw.githubusercontent.com/Splash5756/-KDE-Rice-SE-Lain/main/scripts/quick-install.sh | bash
```

### Manuel / Yerel Kurulum

```bash
git clone https://github.com/Splash5756/-KDE-Rice-SE-Lain.git
cd -KDE-Rice-SE-Lain

./scripts/install.sh all                 # Çekirdek, uygulamalar, widget'lar, paneller, temalar ve ikonları kurar
./scripts/apply-floating-panels.sh       # 3 yüzen üst panel adasını uygular (Dodge Windows)
./scripts/apply-terminal-theme.sh        # Alacritty, Konsole, Kitty & Fish/Bash prompt'larını bağlar
./scripts/apply-kwin-polish.sh           # Splashy Aero-Wired pencere çerçevesi + KWin Blur + GTK 3/4 etkinleştirir
systemctl --user restart plasma-plasmashell
```

Kurulumdan sonra **Sistem Ayarları → Renkler ve Temalar** bölümünden **Splashy Wired** (Plasma Stili), **Splashy** (Renkler) ve **Splashy Icons** (Simgeler) seçeneklerini aktif edin.

### Kilit Ekranı ve Hareketli Duvar Kağıtları

`install.sh`, hem masaüstü hem kilit ekranı eklentilerini (`KDEAnimatedGifWP` ve `Wallpaper.Splashy.Animated`) otomatik kurar ve 4K görsel/GIF dosyalarını `~/.local/share/splashy/` altına kopyalar (KDE kilit ekranı ayarlarını otomatik değiştirmez; pakette **SDDM / giriş yöneticisi teması bulunmaz**):

- **Hareketli Kilit Ekranı (KDE Ekran Kilitleyici):** **Sistem Ayarları → Ekran Kilitleme → Görünümü Yapılandır** bölümünden Duvar Kağıdı Türünü **Splashy Hareketli Duvar Kağıdı (GIF)** seçin — `~/.local/share/splashy/lockscreen/lain_lockscreen_4k.gif` otomatik yüklenir.
- **Statik 4K Görsel:** İstersen kilit ekranında, masaüstünde veya kullandığın giriş yöneticisinde kullanabilmen için uyumlu statik 4K görsel (`~/.local/share/splashy/lockscreen/lain_lockscreen_4k.png`) de pakete dahildir.
- **Hareketli Masaüstü Duvar Kağıdı:** Masaüstüne sağ tık → **Masaüstü ve Duvar Kağıdı** → **Animated GIF Wallpaper** seçip `~/.local/share/splashy/wallpapers/lain_ascii_4k_fixed_loop.gif` dosyasını gösterin.

---

## Bileşen Özeti

| Katman | Modüller |
| :--- | :--- |
| **Çekirdek (`core/`)** | `SplashyThemeEngine`, `SplashyPowerMonitor`, `SplashySystemInfo`, `SplashyAudioVis`, `SplashyWeatherLoader`, `SplashySystemControl`, `SplashyQuickRun`, `SplashyNotesStore` |
| **Uygulamalar (`apps/`)** | `App.Splashy.Runner` (`splashy-runner`), `App.Splashy.ThemeManager` (`splashy-theme-manager`) |
| **Paneller (`panels/`)** | `Panel.Splashy.InfoIsland`, `Panel.Splashy.Workspaces`, `Panel.Splashy.AppsIsland`, `Panel.Splashy.SystemIsland` |
| **Widget'lar (`widgets/`)** | `SystemInfo`, `ClockWeather`, `MediaPlayer`, `SoundVisualizer`, `Notes`, `QuickRun`, `Design` |
| **Temalar (`themes/`)** | Plasma Stili, Renk Şeması, KWin QML Dekorasyonu (`Splashy Aero-Wired`), GTK 3/4, Alacritty/Konsole/Kitty, Fish/Bash |
| **Duvar Kağıdı & Kilit Ekranı** | `KDEAnimatedGifWP` (`lain_ascii_4k_fixed_loop.gif`), `Wallpaper.Splashy.Animated` (`lain_lockscreen_4k.gif` + statik `lain_lockscreen_4k.png`) |
| **CLI & Araçlar (`scripts/`)** | `wired`, `splashy-edit-mode` (Güvenli Düzenleme Modu), `quick-install.sh`, `apply-*.sh`, `check-qml.sh`, `uninstall.sh` |

---

## Yararlı Komutlar

```bash
splashy-theme-manager                     # Splashy Tema Stüdyosunu aç
splashy-runner --settings                 # Kısayol & web arama anahtarlarını yapılandır
wired                                     # Lain Braille Fastfetch (--navi | --image | --classic)
splashy-edit-mode                         # Güvenli Düzenleme Modu (düzenlerken üst panelleri gizler, çıkınca geri getirir)

./scripts/apply-kwin-polish.sh --restore  # Varsayılan Breeze pencere çerçevesi ve GTK'ya dön
./scripts/restore-default-panel.sh        # Standart KDE alt paneline dön
./scripts/uninstall.sh                    # Splashy Suite'i kaldır (~/.config/splashy için --purge-config ekle)
```

---

## Lisans

**GNU General Public License v3.0 (GPL-3.0-or-later)** kapsamında lisanslanmıştır. Ayrıntılar için [`LICENSE`](LICENSE) dosyasına bakın.

---

<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/antigravity-logo-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/assets/antigravity-logo-light.png">
    <img src="docs/assets/antigravity-logo-dark.png" alt="Google Antigravity" width="240"/>
  </picture>
  <br/>
  <sub><b>Gemini 4 Neon</b> tarafından yapılmıştır.</sub>
</div>
