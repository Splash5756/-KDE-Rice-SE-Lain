# KDEAnimatedGifWP — Ultra-Optimize C++ Hareketli GIF Duvar Kâğıdı (KDE Plasma 6)

KDE Plasma 6 (Wayland & X11) için sıfırdan **C++20 + Qt6 Scene Graph / QRhi + `libgif`** ile yazılmış, düşük RAM, düşük VRAM ve sıfır boşa GPU tüketimi odaklı hareketli GIF duvar kâğıdı eklentisi.

## Öne Çıkan Optimizasyonlar ve Özellikler

- **Akış (Streaming) GIF Çözücü (`StreamingGifDecoder`)**
  - `DGifSlurp()` kullanmaz; tüm kareleri RAM'e açmaz.
  - 64 KB tamponlu dosya akışından kare kare okur; GIF 50 kare de olsa 5000 kare de olsa RAM'de yalnızca **tek bir RGBA8888 tuval (`Genişlik × Yükseklik × 4` bayt)** tutar (ör. 1080p için ~8.3 MB, 720p için ~3.7 MB).
  - Her kare için L1 önbelleğe sığan 256 girişlik RGBA renk paleti (LUT) kullanır; GIF89a disposal modlarının tamamını (`DoNot`, `Background`, `Previous`), şeffaflığı ve interlaced GIF'leri destekler.
  - Arka planda ayrı bir işçi iş parçacığında (worker thread) çalışır; `plasmashell` arayüzünü asla kilitlemez.
  - Tek kareli statik GIF'leri otomatik algılar ve ilk kareden sonra CPU'yu tamamen uyutur.

- **Tek GPU Texture + Kısmi Dirty-Rect Yükleme (`StreamingGifTexture` / QRhi)**
  - VRAM'de yalnızca **1 adet kalıcı `QRhiTexture` (`RGBA8`)** ayırır; kareler arasında GPU dokusu yeniden oluşturulmaz.
  - Her karede tüm ekranı değil, yalnızca değişen piksel dikdörtgenini (`dirtyRect`) PCIe üzerinden GPU'ya yükler.
  - Şeffaf pikseller CPU'da seçilen arka plan rengi üzerine opak (`A=255`) olarak işlenir; böylece Qt Scene Graph **alpha blending kapalı** (`QSGOpaqueTextureMaterial`) çizer ve tam ekran overdraw ortadan kalkar.

- **Akıllı Güç, Tam Ekran ve Kilit Ekranı Yönetimi (Sıfır Polling)**
  - **Tam Ekranda Durdurma (Wayland uyumlu)**: `org.kde.taskmanager` (`TasksModel`) üzerinden yalnızca ilgili monitördeki, geçerli sanal masaüstü ve aktivitedeki tam ekran / ekranı kaplayan (maximized) pencereleri anlık takip eder. "Masaüstünü Göster" (`Show Desktop`) aktifken oynatmaya devam eder.
  - **Kilit Ekranında ve Uykuda RAM/VRAM Boşaltma**: `QtDBus` üzerinden `org.freedesktop.ScreenSaver` (`ActiveChanged`) ve `org.freedesktop.login1` (`LockedHint`, `PrepareForSleep`) sinyallerini dinler. Kilitlendiğinde GPU dokusunu siler (**0 bayt VRAM**), CPU tuvalini ve çözücüyü kapatıp `malloc_trim(0)` çağırarak belleği işletim sistemine geri verir (**0 bayt RAM**). Kilit açıldığında otomatik kaldığı yerden devam eder.
  - **Tam Ekran Oyun Modu (VRAM Purge)**: Tam ekran bir uygulama/oyun açıldıktan belirli bir süre sonra (varsayılan 5 sn) duvar kâğıdının RAM ve VRAM'ini tamamen boşaltır.
  - **Pil Modunda Durdurma**: `org.freedesktop.UPower` (`OnBattery`) üzerinden pildeyken otomatik durdurma.
  - **Pixel-Art Desteği**: Yumuşak (Linear) veya Keskin Pixel-Art (Nearest Neighbor) ölçekleme, 5 dolgu modu (Kırp, Sığdır, Esnet, Ortala, Döşe), FPS sınırı ve oynatma hızı ayarı.
  - **Sürükle-Bırak**: `.gif` dosyasını doğrudan masaüstüne bırakarak duvar kâğıdı yapabilirsiniz.

## Gereksinimler

Arch Linux / KDE Plasma 6 için (çoğu Plasma 6 kurulumunda zaten yüklüdür):
- `qt6-base`, `qt6-declarative` (`qmake6`)
- `giflib`
- `gcc` veya `clang`, `make`

## Kurulum (Root / sudo gerekmez)

```bash
./install.sh
```

Ardından:
1. Masaüstüne sağ tıklayın -> **Masaüstünü ve Duvar Kâğıdını Yapılandır**
2. **Duvar kâğıdı türü** olarak **Hareketli GIF (Optimize C++)** seçin.
3. `.gif` dosyanızı seçin ve **Uygula**'ya basın.

> Eklenti ilk kurulumda listede görünmezse `systemctl --user restart plasma-plasmashell` çalıştırabilirsiniz.

## Testleri Çalıştırma

```bash
make test
```

## Kaldırma

```bash
./uninstall.sh
```

## Qt Güncelleme Notu

Eklenti, kısmi GPU doku yüklemesi (`QRhiTextureSubresourceUploadDescription`) için Qt6 Gui RHI başlıklarını kullanır. Büyük bir Qt6 güncellemesinden sonra gerekirse proje klasöründe `./install.sh` komutunu tekrar çalıştırmanız yeterlidir (veya RHI özel başlıkları olmadan derlemek için `qmake6 DEFINES+=DISABLE_QRHI_PARTIAL_UPLOAD ../kdeanimatedgifwp.pro` kullanabilirsiniz).
