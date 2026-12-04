# Splashy Suite (KDEWApps) — KDE Plasma 6

**Splashy Suite**, yüksek performanslı **C++20** çekirdeği, canlı **XML / HTML** tema motoru, 3 parçalı yüzen panel adaları, yeniden renklendirilebilir monokrom SVG ikon seti ve optimize edilmiş hareketli GIF duvar kağıdı motorlarıyla **KDE Plasma 6** için geliştirilmiş kapsamlı bir masaüstü ortamı paketidir.

Varsayılan estetiği *Serial Experiments Lain / Wired* temasına dayanır; ancak tüm renk paletleri, tipografi, çerçeveler, paneller ve cam/parlama (Aero) efektleri tek bir `theme.xml` dosyasından veya `splashy-theme-manager` arayüzünden anlık olarak değiştirilebilir.

---

## Özellikler & Bileşenler

### 1. C++20 Çekirdek Motoru (`core/` → `libsplashycore.so`)
* **`SplashyThemeEngine`**: `~/.config/splashy/theme.xml` dosyasını `QFileSystemWatcher` ve D-Bus (`org.splashy.ThemeManager`) ile canlı izler; tüm widget'ları, panelleri, `Splashy-Wired` Plasma stilini, `Splashy.colors` renk şemasını ve `Splashy-Icons` SVG simgelerini tek tıkla günceller.
* **`SplashyPowerMonitor`**: Ekran kilidi (`org.freedesktop.ScreenSaver`), uyku (`login1`), tam ekran ve ekranı kaplayan (maximized) pencerelerde arka plan sensörlerini/animasyonlarını otomatik durdurur ve `malloc_trim(0)` ile bellek temizliği yapar.
* **`SplashySystemInfo`**: `/proc`, `/sys`, DRM (`i915`/`amdgpu`), dinamik `dlopen("libnvidia-ml.so.1")` ve `statvfs` tabanlı sıfır harici süreçli donanım & ağ monitörü.
* **`SplashyAudioVis`**: PipeWire/PulseAudio (`libpulse-simple`, `@DEFAULT_MONITOR@`) + `fftw3f` gerçek zamanlı ses spektrum analizörü.
* **`SplashyWeatherLoader`**: Çalışma zamanında `dlopen()` ile değiştirilebilen C ABI (`include/splashy_weather_api.h`) hava durumu eklenti yükleyicisi (varsayılan: `plugins/weather-openmeteo` → `WeatherAPI.so`).
* **`SplashySystemControl`**: `pactl`, `nmcli`, `bluetoothctl`, `brightnessctl`/Solid ve `powerprofilesctl` ile tam donanımlı Kontrol Merkezi arka ucu.
* **`SplashyQuickRun` & `SplashyNotesStore`**: `.desktop` uygulama indeksleyici + matematik değerlendirici ve atomik JSON not deposu.

### 2. Masaüstü Widget'ları (`widgets/`)
| Widget | Açıklama |
| :--- | :--- |
| **`Widget.Splashy.SystemInfo`** | CPU/iGPU/dGPU/RAM/Swap/Pil/Ağ/Disk monitörü. `Text`, `Bar`, `Table`, `LineChart` ve `PieChart` modları; satır bazlı özelleştirme ve açılır/kapanır barlar. |
| **`Widget.Splashy.ClockWeather`** | Tema fontlarıyla uyumlu saat/tarih ve tak-çalıştır `WeatherAPI.so` hava durumu widget'ı. |
| **`Widget.Splashy.MediaPlayer`** | MPRIS2 medya kontrolcüsü (tema tonlu albüm kapağı, tek satır taşma korumalı başlık, tıklanabilir ilerleme çubuğu). |
| **`Widget.Splashy.SoundVisualizer`** | Gerçek zamanlı FFT spektrum görselleştirici (`bars`, `mirror`, `wave`, `dots`). |
| **`Widget.Splashy.Notes`** | Terminal prompt (`lain@wired:~$`) tarzı kalıcı JSON not & görev listesi. |
| **`Widget.Splashy.QuickRun`** | Global kısayol (ör. `Super+Space`) ile odaklanan uygulama, komut ve matematik çalıştırıcı. |
| **`Widget.Splashy.Design`** | Masaüstü kompozisyonu için tema renkli orijinal *Serial Experiments Lain* vektör SVG logosu (`shared/assets/lain-logo.svg`), Wired tipografi ve ayraç çizgileri. |

### 3. Parçalı Yüzen Panel Adaları (`panels/`)
Tek bir birleşik görev çubuğu yerine üst kenara sabitlenen, **"Pencerelerden Kaçın" (`dodgewindows`)** modunda çalışan 3 bağımsız yüzen ada:
* **Sol Ada — `Panel.Splashy.InfoIsland`**: Canlı bildirim paneli + tıklanabilir takvim & tarih notları + genişletilebilir hava durumu kartı.
* **Orta Ada — `Panel.Splashy.AppsIsland`**: Kategorili Başlat Menüsü + KDE tarzı kullanıcı profili bölümü (`~/.face.icon` avatar + hesap ayarları/oturum menüsü) + ikon tabanlı Tema Yöneticisi butonu + gruplu pencere geçişli görev çubuğu + sağ tık bağlam menüsü.
* **Sağ Ada — `Panel.Splashy.SystemIsland` + Sistem Tepsisi**: Gizli uygulamalar (`^`) oku ile uyumlu sistem tepsisi ve Wi-Fi, Bluetooth, Ses Çıkışı, Parlaklık ve Güç Profilleri alt sayfalarına sahip Kontrol Merkezi.

### 4. Tema Yöneticisi, Plasma Stili & İkon Seti
* **`App.Splashy.ThemeManager` (`splashy-theme-manager`)**: Palet, tipografi, çerçeve/köşe vurguları, panel & Aero cam ayarları ve dahili XML/HTML kaynak editörü.
* **Hazır Temalar (`shared/themes/`)**: `wired-lain.xml`, `monochrome.xml`, `crt-green.xml`, `amber.xml`, `aero-glass.xml`.
* **`themes/plasma-style/Splashy-Wired/`**: KWin bulanıklık maskeli (`mask-*`) yarı saydam morumsu yuvarlatılmış Plasma stili + `Splashy.colors`.
* **`icons/Splashy-Icons/`**: `scripts/generate-icons.py` ile üretilmiş, tema rengine göre otomatik yeniden boyanabilen 90 monokrom SVG ikon.

### 5. Hareketli Duvar Kağıdı Motorları
* **Masaüstü — `wallpapers/KDEAnimatedGifWP` (`com.kdeanimatedgifwp.wallpaper`)**: `giflib` + Qt6 Scene Graph tabanlı, düşük CPU/RAM tüketimli, ekran kilidi ve tam ekran pencerelerde otomatik uyuyan optimize C++ GIF duvar kağıdı motoru + temizlenmiş 4K Wired Lain masaüstü GIF'i (`wallpapers/assets/lain_ascii_4k_fixed_loop.gif` → kurulumda `~/.local/share/splashy/wallpapers/` altına kopyalanır).
* **Kilit Ekranı — `lockscreen/Wallpaper.Splashy.Animated`**: Kilit ekranında sorunsuz çalışan animasyonlu GIF duvar kağıdı eklentisi ve dahilî 4K Lain kilit ekranı animasyonu (`lockscreen/assets/`).

---

## Gereksinimler (Build & Runtime)

Arch Linux / CachyOS için örnek bağımlılık kurulumu:

```bash
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-tools \
    plasma-workspace curl libpulse fftw giflib python
```

İsteğe bağlı çalışma zamanı araçları (Kontrol Merkezi özellikleri için):
`networkmanager` (`nmcli`), `bluez-utils` (`bluetoothctl`), `pipewire-pulse` (`pactl`), `brightnessctl`, `power-profiles-daemon` (`powerprofilesctl`).

---

## Tek Komutla Kurulum ve Kullanım (sudo gerektirmez)

```bash
# 1. Tüm C++20 bileşenlerini, widget'ları, panelleri, temaları, ikonları ve duvar kağıdı eklentilerini derle & kur:
./scripts/install.sh all

# 2. Plasma kabuğunu yeniden başlat:
systemctl --user restart plasma-plasmashell

# 3. Üstte 3 bağımsız yüzen paneli ("Pencerelerden Kaçın" / dodgewindows moduyla) uygula:
./scripts/apply-floating-panels.sh

# 4. Tema Yöneticisini başlat:
splashy-theme-manager
```

Kurulum sonrasında **Sistem Ayarları → Renkler & Temalar** altından şunları seçebilirsin:
* **Plasma Stili:** `Splashy Wired`
* **Renkler:** `Splashy (Wired Lain)`
* **Simgeler:** `Splashy Icons`
* **Masaüstü Duvar Kağıdı Türü:** `Hareketli GIF (Optimize C++)`
* **Ekran Kilitleme → Görünüm → Duvar Kağıdı Türü:** `Splashy Hareketli Duvar Kağıdı (GIF)`

### Yardımcı Komutlar

```bash
# Sadece tek bir widget veya paneli güncelle:
./scripts/install.sh Widget.Splashy.SystemInfo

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

Ardından `Widget.Splashy.ClockWeather` ayarlarından derlediğiniz `.so` dosyasını doğrudan seçebilirsiniz.

---

## İsteğe Bağlı: RAPL CPU/iGPU Watt Okuma İzni

Linux çekirdeği güvenlik nedeniyle `/sys/class/powercap/intel-rapl:*/energy_uj` dosyalarını varsayılan olarak yalnızca `root` okunabilir tutar. `SystemInfo` içinde anlık CPU/iGPU Watt değerlerini de görmek için şu udev kuralını ekleyebilirsiniz:

```text
SUBSYSTEM=="powercap", ACTION=="add|change", RUN+="/bin/chmod a+r /sys/class/powercap/intel-rapl:0/energy_uj /sys/class/powercap/intel-rapl:0:1/energy_uj"
```

---

## Emeği Geçenler & Teşekkür (Credits)

* **Proje Sahibi & Tasarım Vizyonu:** Selim — masaüstü konsepti, UX geri bildirimleri, test ve tema yönlendirmesi.
* **Mimari, C++20/QML Geliştirme & Entegrasyon:** **Antigravity (Google DeepMind)** — C++20 çekirdek motoru, 7 masaüstü widget'ı, 3 yüzen panel adası, Tema Yöneticisi uygulaması, Plasma stili, SVG ikon seti, kilit ekranı duvar kağıdı ve kurulum/bakım altyapısının geliştirilmesi.
* **Masaüstü GIF Görsel Tarzı:** Orijinal masaüstü hareketli duvar kağıdının ilk görsel tasarımı ve ASCII/Wired estetik fikri **GPT** kullanılarak hazırlanmıştır.
* **Esin Kaynağı:** *Serial Experiments Lain* (Wired estetiği) ve açık kaynak KDE Plasma 6 ekosistemi.

---

## Lisans

Bu proje **GNU General Public License v3.0 (GPL-3.0-or-later)** altında lisanslanmıştır. Ayrıntılar için [`LICENSE`](LICENSE) dosyasına bakın.
