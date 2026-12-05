# Splashy Suite (KDEWApps) — KDE Plasma 6

[English](README.md) | **Türkçe**

**Splashy Suite**, yüksek performanslı **C++20 + QML** çekirdeği, canlı **XML / HTML** tema motoru, **Ulauncher özellikli C++20 Spotlight başlatıcısı (`Meta+Space`)**, 304 simgelik yeniden renklendirilebilir monokrom SVG ikon seti, çoklu dil desteği (`en` / `tr` + topluluk JSON dil dosyaları), 3 parçalı yüzen panel adaları, renkli `wired` terminal fetch aracı, Güvenli Düzenleme Kipi ve donanım hızlandırmalı hareketli GIF duvar kağıdı motorlarıyla **KDE Plasma 6** için geliştirilmiş kapsamlı bir masaüstü ortamı paketidir.

Varsayılan estetiği *Serial Experiments Lain / Wired* temasına dayanır; ancak tüm renk paletleri, tipografi, çerçeve/hitbox/kenarlık ayarları, paneller, dil ve cam/parlama (Aero) efektleri tek bir `theme.xml` dosyasından veya `splashy-theme-manager` arayüzünden anlık olarak değiştirilebilir.

---

## Özellikler & Bileşenler

### 1. C++20 Çekirdek Motoru (`core/` → `libsplashycore.so`)
* **`SplashyThemeEngine`**: `~/.config/splashy/theme.xml` dosyasını `QFileSystemWatcher` ve D-Bus (`org.splashy.ThemeManager`) ile canlı izler; tüm widget'ları, panelleri, `Splashy-Wired` Plasma stilini, `Splashy.colors` renk şemasını ve 304 adet `Splashy-Icons` SVG simgesini tek tıkla günceller. Ayrıca reaktif JSON dil motorunu (`auto`, `en`, `tr` + özel kullanıcı dilleri) yönetir.
* **`SplashyPowerMonitor`**: Ekran kilidi (`org.freedesktop.ScreenSaver`), uyku (`login1`), tam ekran ve ekranı kaplayan (maximized) pencerelerde arka plan sensörlerini/animasyonlarını otomatik durdurur ve `malloc_trim(0)` ile bellek temizliği yapar.
* **`SplashySystemInfo`**: `/proc`, `/sys`, DRM (`i915`/`amdgpu`), dinamik `dlopen("libnvidia-ml.so.1")` ve `statvfs` tabanlı sıfır harici süreçli donanım & ağ monitörü.
* **`SplashyAudioVis`**: PipeWire/PulseAudio (`libpulse-simple`, `@DEFAULT_MONITOR@`) + `fftw3f` gerçek zamanlı ses spektrum analizörü ve MPRIS2 medya varlığı algılaması.
* **`SplashyWeatherLoader`**: Çalışma zamanında `dlopen()` ile değiştirilebilen C ABI (`include/splashy_weather_api.h`) hava durumu eklenti yükleyicisi (varsayılan: `plugins/weather-openmeteo` → `WeatherAPI.so`).
* **`SplashySystemControl`**: `pactl`, `nmcli`, `bluetoothctl`, `brightnessctl`/Solid, `powerprofilesctl`, KWin Gece Işığı, `org.freedesktop.Notifications` Rahatsız Etme, uygulama bazlı ses mikseri ve mikrofon giriş seçicisi ile Kontrol Merkezi Pro + KDE kullanıcı hesabı (`~/.face.icon`, `kcm_users`) arka ucu.
* **`SplashyQuickRun` & `SplashyNotesStore`**: `.desktop` uygulama indeksleyici + matematik değerlendirici, global kısayol & KRunner devre dışı bırakma yardımcıları, D-Bus odak köprüsü ve atomik JSON not deposu.

### 2. Bağımsız Masaüstü Uygulamaları (`apps/`)
* **`App.Splashy.Runner` (`splashy-runner` — Varsayılan Kısayol: `Meta+Space`)**:
  Pencereler masaüstünü kapattığında bile her yerden açılan, yarı saydam Wired tasarımlı, Ulauncher esintili C++20 Qt6 hızlı başlatıcı (`--smart` ile masaüstü görünürse önce `Widget.Splashy.QuickRun` widget'ına odaklanır).
  * **Web Kısayolları (Keywords):** `g <sorgu>` (Google), `ddg`, `yt`, `gh`, `wiki`, `aw` (Arch Wiki), `tr` (Google Çeviri) — Ayarlar menüsünden tamamen özelleştirilebilir.
  * **Dosya & Klasör Gezgini:** `~/` veya `/` yazarak dizinlerde gezme ve `Tab` ile yol otomatik tamamlama.
  * **Bulanık Arama + Sıklık Sıralaması:** `vsc` → *Visual Studio Code* gibi kısaltmaları eşleştirir ve sık kullandığın uygulamaları otomatik üste taşır.
  * **Canlı Hesap Makinesi:** Yazarken anlık hesaplar, `Enter` ile sonucu doğrudan panoya kopyalar.
  * **Doğrudan URL & Sistem Komutları:** Adres açma veya `lock`, `sleep`, `reboot`, `shutdown`, `logout`, `edit mode`, `theme`, `runner settings`.
  * **3 Sekmeli Yapılandırma Menüsü (`Ctrl+,` veya `splashy-runner --settings`):** Pencere boyutu, global kısayollar, KDE KRunner (KÇalıştır) aç/kapa, web kısayol tablosu, özellik anahtarları ve geçmiş temizleme.
* **`App.Splashy.ThemeManager` (`splashy-theme-manager`)**:
  6 sekmeli görsel tema editörü: renk paleti, tipografi, çerçeve & köşe vurguları, panel & Aero cam efektleri, **Runner / Sanal Masaüstleri / `wired` CLI tema renkleri** (Runner Ayarları kısayolu ile), canlı dil seçimi, ham XML/HTML editörü ve **Özel Terminal Komutları** (`~/.local/bin/*` altında `wired` gibi komutları güvenle yönetir).

### 3. Masaüstü Widget'ları (`widgets/`)
Tüm widget ve panel yapılandırma sayfaları **kaydırma çubuklu (`ScrollView`) responsive tasarıma** ve widget bazlı **Hitbox, Kenarlık, İç Boşluk, Köşe & Taşma (`fit`) ince ayarlarına** sahiptir.

| Widget | Açıklama |
| :--- | :--- |
| **`Widget.Splashy.SystemInfo`** | CPU/iGPU/dGPU/RAM/Swap/Pil/Ağ/Disk monitörü. `Text`, `Bar`, `Table`, `LineChart` ve `PieChart` modları; her satır için ayrı açılır menü (`Bar + Yazı`, `Sadece Bar`, `Sadece Yazı`, `Gizli`). |
| **`Widget.Splashy.ClockWeather`** | Tema fontlarıyla uyumlu saat/tarih ve tak-çalıştır `WeatherAPI.so` hava durumu widget'ı. |
| **`Widget.Splashy.MediaPlayer`** | MPRIS2 medya kontrolcüsü (tema tonlu albüm kapağı, tek satır taşma koruması, tıklanabilir ilerleme çubuğu ve `Duraklatıldığında gizle` seçeneği). |
| **`Widget.Splashy.SoundVisualizer`** | Gerçek zamanlı FFT spektrum görselleştirici (`bars`, `mirror`, `wave`, `dots`) ve MPRIS2 destekli `Medya varken görünür kal` seçeneği. |
| **`Widget.Splashy.Notes`** | Terminal prompt (`lain@wired:~$`) tarzı kalıcı JSON not & görev listesi. |
| **`Widget.Splashy.QuickRun`** | `App.Splashy.Runner` (`Meta+Space`) ile eşgüdümlü masaüstü komut/uygulama çalıştırıcısı ve tek tıkla KRunner devre dışı bırakma/geri yükleme ayarı. |
| **`Widget.Splashy.Design`** | Orijinal *Serial Experiments Lain* vektör SVG logosu (`shared/assets/lain-logo.svg`), 6 animasyon (`cursor_blink`, `pulse`, `flicker`, `glitch`, `scanline`, `float`), yanıp sönen terminal imleci şablonu, Wired tipografi ve ayraç çizgileri. |

### 4. Parçalı Yüzen Panel Adaları (`panels/`) & Güvenli Düzenleme Kipi
Tek bir birleşik görev çubuğu yerine üst kenara sabitlenen, **"Pencerelerden Kaçın" (`dodgewindows`)** modunda çalışan 3 bağımsız yüzen ada:
* **Sol Ada — `Panel.Splashy.InfoIsland` + `Panel.Splashy.Workspaces`**: Canlı bildirim paneli + tıklanabilir takvim & tarih notları + genişletilebilir hava durumu kartı; yanında **bağımsız ve istenirse çıkarılabilir Sanal Masaüstleri değiştiricisi** (`kapsüller`, `noktalar`, `roma rakamları` veya `masaüstü adları`, fare tekerleği ile geçiş, açık pencere göstergesi ve sağ tıkla masaüstü ekleme/silme).
* **Orta Ada — `Panel.Splashy.AppsIsland`**: Kategorili Başlat Menüsü + KDE tarzı kullanıcı profili bölümü (`~/.face.icon` avatar + hesap ayarları/oturum menüsü) + ikon tabanlı Tema Yöneticisi butonu + gruplu pencere geçişli görev çubuğu + sağ tık bağlam menüsü.
* **Sağ Ada — `Panel.Splashy.SystemIsland` + Sistem Tepsisi**: Gizli uygulamalar (`^`) oku ile uyumlu sistem tepsisi ve **Kontrol Merkezi Pro**: Wi-Fi (IPv4 + Bağlantıyı Kes/Unut), Bluetooth (aktif tarama), Ses Çıkışı & Mikrofon Girişi seçicileri, Uygulama Bazlı Ses Mikseri, Parlaklık, Güç Profilleri, Gece Işığı, Rahatsız Etme ve KDE Sistem Ayarları (`kcm_*`) kısayolları.
* **Güvenli Düzenleme Kipi (`splashy-edit-mode` / `scripts/toggle-edit-mode.sh`)**: Plasma 6'nın üst yüzen panellerle düzenleme kipinde masaüstü alanını küçültme sorununu çözer; düzenleme kipinde 3 paneli geçici olarak gizler (sabitlenen uygulamaları ve hava durumu şehrini kaydederek) ve düzenleme kipinden çıktığın anda 3 paneli otomatik geri yükler.

### 5. Hazır Temalar, Plasma Stili, İkon Seti & `wired` Komutu
* **Hazır Temalar (`shared/themes/`)**: `wired-lain.xml`, `monochrome.xml`, `crt-green.xml`, `amber.xml`, `aero-glass.xml`.
* **`themes/plasma-style/Splashy-Wired/`**: KWin bulanıklık maskeli (`mask-*`) yarı saydam mor-cam Plasma stili + `Splashy.colors`.
* **`icons/Splashy-Icons/`**: `scripts/generate-icons.py` ile 4 KDE kategorisinde (`apps`, `status`, `actions`, `places`) üretilen ve aktif temaya göre otomatik renklendirilen **304 monokrom SVG ikon**.
* **`wired` Terminal Fetch (`shared/scripts/wired` → `~/.local/bin/wired`)**: 24-bit TrueColor çok tonlu gradyan Copland/Navi ASCII logosu, aktif temaya uyarlanan renk paleti, canlı RAM/Disk kullanım barları ve renk kartelası ile sıfır bağımlılıklı Python 3 sistem özeti.

### 6. Çoklu Dil Desteği (i18n)
* Varsayılan olarak `language="auto"` ile sistem dilini otomatik algılar (**Türkçe** sistemlerde Türkçe, diğer tüm dillerde **İngilizce** açılır; 487 tam çeviri anahtarı).
* `splashy-theme-manager` üst çubuğundan dili canlı değiştirip kaydettiğinde tüm widget'lar, paneller, hava durumu ve Runner ayarları anında yeni dile geçer.
* Kendi dilini eklemek için [`shared/locales/en.json`](shared/locales/en.json) dosyasını `~/.local/share/splashy/locales/<kod>.json` olarak kopyalayıp çevirmen yeterlidir.

### 7. Hareketli Duvar Kağıdı Motorları
* **Masaüstü — `wallpapers/KDEAnimatedGifWP` (`com.kdeanimatedgifwp.wallpaper`)**: `giflib` + Qt6 Scene Graph tabanlı optimize C++ GIF duvar kağıdı motoru + temizlenmiş 4K Wired Lain masaüstü GIF'i (`wallpapers/assets/lain_ascii_4k_fixed_loop.gif` → kurulumda `~/.local/share/splashy/wallpapers/` altına kopyalanır).
* **Kilit Ekranı — `lockscreen/Wallpaper.Splashy.Animated`**: Kilit ekranında sorunsuz çalışan animasyonlu GIF duvar kağıdı eklentisi ve dahilî 4K Lain kilit ekranı animasyonu (`lockscreen/assets/`).

---

## Gereksinimler (Build & Runtime)

Arch Linux / CachyOS için örnek bağımlılık kurulumu:

```bash
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-tools \
    plasma-workspace curl libpulse fftw giflib python
```

İsteğe bağlı çalışma zamanı araçları (Kontrol Merkezi Pro özellikleri için):
`networkmanager` (`nmcli`), `bluez-utils` (`bluetoothctl`), `pipewire-pulse` (`pactl`), `brightnessctl`, `power-profiles-daemon` (`powerprofilesctl`).

---

## Tek Komutla Kurulum ve Kullanım (`sudo` gerektirmez)

```bash
# 1. Tüm C++20 bileşenlerini, uygulamaları, widget'ları, panelleri, dilleri, temaları, ikonları ve duvar kağıtlarını kur:
#    Meta+Space kısayolunu otomatik Splashy Runner'a atar ve KDE KRunner (KÇalıştır) devre dışı bırakılsın mı diye sorar.
#    (Etkileşimsiz kurulum için --disable-krunner veya --keep-krunner bayrağı verilebilir.)
./scripts/install.sh all

# 2. Plasma kabuğunu yeniden başlat:
systemctl --user restart plasma-plasmashell

# 3. Üstte 3 bağımsız yüzen paneli ("Pencerelerden Kaçın" / dodgewindows moduyla) uygula:
./scripts/apply-floating-panels.sh

# 4. Tema Yöneticisini, Runner Ayarlarını veya Wired Fetch'i başlat:
splashy-theme-manager
splashy-runner --settings
wired
```

Kurulumdan sonra **Sistem Ayarları → Renkler & Temalar** bölümünden seç:
* **Plasma Stili:** `Splashy Wired`
* **Renkler:** `Splashy (Wired Lain)`
* **Simgeler:** `Splashy Icons`
* **Masaüstü Duvar Kağıdı Türü:** `Hareketli GIF (Optimize C++)` (`~/.local/share/splashy/wallpapers/lain_ascii_4k_fixed_loop.gif`)
* **Ekran Kilitleme → Görünüm → Duvar Kağıdı Türü:** `Splashy Hareketli Duvar Kağıdı (GIF)`

### Yardımcı Komutlar

```bash
# KRunner'ı devre dışı bırakarak kur (Meta+Space ve Alt+Space doğrudan Splashy Runner'ı açar):
./scripts/install.sh all --disable-krunner

# Sadece tek bir widget veya paneli güncelle:
./scripts/install.sh Widget.Splashy.SystemInfo

# Tam ekran Güvenli Düzenleme Kipi (panelleri geçici gizler, çıkınca otomatik geri yükler):
splashy-edit-mode

# Orijinal standart KDE Plasma 6 alt paneline geri dön:
./scripts/restore-default-panel.sh

# Tüm Splashy Suite bileşenlerini temizce kaldır (~/.config/splashy korunur):
./scripts/uninstall.sh

# Kullanıcı ayarlarıyla (~/.config/splashy) birlikte tamamen kaldır:
./scripts/uninstall.sh --purge-config

# Tüm QML, XML ve JSON dosyalarını doğrula:
./scripts/check-qml.sh
```

---

## Özel `WeatherAPI.so` Eklentisi Geliştirme

Kendi hava durumu sağlayıcınızı yazmak için [`include/splashy_weather_api.h`](include/splashy_weather_api.h) C ABI başlığını implemente edip shared library olarak derlemeniz yeterlidir:

```bash
g++ -std=c++20 -O3 -fPIC -shared my_weather.cpp -o MyWeatherAPI.so
```

Ardından `.so` dosyasını doğrudan `Widget.Splashy.ClockWeather` ayarlarından seçebilirsiniz.

---

## İsteğe Bağlı: Intel RAPL CPU/iGPU Watt Okuma İzni

```text
SUBSYSTEM=="powercap", ACTION=="add|change", RUN+="/bin/chmod a+r /sys/class/powercap/intel-rapl:0/energy_uj /sys/class/powercap/intel-rapl:0:1/energy_uj"
```

---

## Emeği Geçenler & Teşekkür (Credits)

* **Proje Sahibi & Tasarım Vizyonu:** Selim — masaüstü konsepti, UX geri bildirimleri, test ve tema yönlendirmesi.
* **Mimari, C++20/QML Geliştirme & Entegrasyon:** **Antigravity (Google DeepMind)** — C++20 çekirdek motoru, `App.Splashy.Runner` (Ulauncher tarzı başlatıcı), `App.Splashy.ThemeManager`, 7 masaüstü widget'ı, 3 yüzen panel adası, çoklu dil altyapısı, Plasma stili, 304 ikonluk SVG seti, `wired` CLI fetch, Güvenli Düzenleme Kipi, kilit ekranı duvar kağıdı ve kurulum/bakım altyapısının geliştirilmesi.
* **Masaüstü GIF Görsel Tarzı:** Orijinal masaüstü hareketli duvar kağıdının ilk görsel tasarımı ve ASCII/Wired estetik fikri **GPT** kullanılarak hazırlanmıştır.
* **Esin Kaynağı:** *Serial Experiments Lain* (Wired estetiği) ve açık kaynak KDE Plasma 6 ekosistemi.

---

## Lisans

Bu proje **GNU General Public License v3.0 (GPL-3.0-or-later)** altında lisanslanmıştır. Ayrıntılar için [`LICENSE`](LICENSE) dosyasına bakın.
