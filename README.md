# MoonGate

**CachyOS Welcome**'dan esinlenen, **dağıtımdan bağımsız** bir Linux karşılama ve bakım uygulaması.
C++20 ve Qt6 Widgets ile yazılmıştır. Arayüz Türkçe ve İngilizcedir; dil sistem diline göre seçilir.

## Özellikler

| Sayfa | Ne yapar |
|---|---|
| **Hoş geldiniz** | Dağıtım logosu ve adı, dağıtıma özel bağlantılar (web sitesi, wiki, forum, sohbet, hata bildirimi, bağış), hızlı eylemler, "Başlangıçta çalıştır", dil seçimi |
| **Uygulama yükle** | 7 kategoride ~50 popüler uygulama. Yerel paket varsa onu, yoksa Flatpak'i (Flathub) kullanır. İşaretleyip kurma, işareti kaldırıp silme, arama, "Flatpak'i tercih et" |
| **İnce ayarlar** | Bluetooth, yazdırma (CUPS), güvenlik duvarı (ufw/firewalld), SSH, SSD TRIM, systemd-oomd, güç profilleri, profile-sync-daemon, açılışta ağ bekleme. Eksik paketler etkinleştirirken otomatik kurulur. DNS sunucusu seçimi (Cloudflare, Google, Quad9, AdGuard, OpenDNS) |
| **Onarım ve bakım** | Sistemi güncelle, aynaları/depoları yenile, paket kilidini kaldır, anahtarlıkları yeniden kur, önbelleği temizle, sahipsiz paketleri kaldır, paket veritabanını onar, oyun paketleri, Flathub, Flatpak güncelle/onar, initramfs, önyükleyici (GRUB/systemd-boot/Limine), donanım yazılımı (fwupd) |
| **Sistem bilgisi** | İşletim sistemi, çekirdek, masaüstü, işlemci, ekran kartı, bellek, disk vb.; panoya kopyalama |
| **Ayarlar** | Tema seçimi (önizlemeli), renk modu, vurgu rengi, arayüz dili |

## Temalar

| Tema | Görünüm |
|---|---|
| **Modern** (varsayılan) | Yuvarlatılmış kartlar, açma/kapama anahtarları, ince kaydırma çubukları. **Açık** ve **koyu** mod; mor tonlarında 6 vurgu rengi (Lavanta, Ametist, Menekşe, Üzüm, Orkide, Fuşya). İlk açılışta açık/koyu mod masaüstü ayarınıza göre seçilir |
| **Windows Vista** | Explorer tarzı Aero cam adres çubuğu (yuvarlak geri/ileri düğmeleri, gezinti yolu, arama), koyu mavi parlak komut çubuğu, Welcome Center tarzı ikonlar, açık mavi seçim kutuları, Vista onay kutuları, ağaç okları ve kaydırma çubukları, gri alt şeritli diyaloglar, yeşil ilerleme çubuğu; Segoe UI / Selawik kuruluysa onu kullanır |
| **Windows 9x** | Gri 3D kabartmalı klasik görünüm, lacivert başlık şeritleri |

Tema anında uygulanır, yeniden başlatma gerekmez. Açık/koyu moda göre ikon temasının uygun varyantı
(ör. Papirus ↔ Papirus-Dark, breeze ↔ breeze-dark) otomatik seçilir.
Temalar `src/ui/theme.cpp` içindedir; bileşenler yalnızca bir `role` özelliği taşır
(`title`, `muted`, `primary`, `tile`, `link`, `switch`, `badge`…), görünümü tema belirler.

Root gerektiren işlemler `pkexec` (polkit) ile çalışır; her işlemin çıktısı canlı olarak bir pencerede gösterilir.

## Desteklenen dağıtımlar

Dağıtım `/etc/os-release` (`ID`, `ID_LIKE`) üzerinden algılanır, bulunamazsa kurulu paket yöneticisine bakılır.

| Aile | Örnekler | Paket yöneticisi |
|---|---|---|
| Arch | Arch, CachyOS, Manjaro, EndeavourOS, Garuda, Artix | pacman |
| Debian | Debian, Ubuntu, Linux Mint, Pop!_OS, Zorin, Pardus | apt |
| Fedora | Fedora, Nobara, RHEL, Rocky, Alma | dnf / dnf5 |
| Fedora Atomic | Silverblue, Kinoite, Bazzite | rpm-ostree |
| SUSE | openSUSE Tumbleweed / Leap | zypper |
| Void | Void Linux | xbps |
| Alpine | Alpine, postmarketOS | apk |
| Solus | Solus | eopkg |
| Gentoo | Gentoo | portage (emerge) |
| NixOS | NixOS | yalnızca Flatpak + bakım işlemleri |

Init sistemleri: **systemd**, **OpenRC**, **runit**.

## Kurulum

Hazır paketler ve AppImage [Releases](https://github.com/ayberkcn8181/MoonGate/releases) sayfasındadır.
Dağıtımınıza uygun dosyayı indirip aşağıdaki komutla kurun (`0.1.0` yerine indirdiğiniz sürümü yazın).

| Dağıtım | Dosya | Kurulum |
|---|---|---|
| **Debian 13** | `moongate_0.1.0_debian-13_amd64.deb` | `sudo apt install ./moongate_0.1.0_debian-13_amd64.deb` |
| **Debian 12** | `moongate_0.1.0_debian-12_amd64.deb` | `sudo apt install ./moongate_0.1.0_debian-12_amd64.deb` |
| **Ubuntu 24.04+**, Linux Mint 22, Pop!_OS, Zorin, Pardus | `moongate_0.1.0_ubuntu-24.04_amd64.deb` | `sudo apt install ./moongate_0.1.0_ubuntu-24.04_amd64.deb` |
| **Fedora 44+**, Nobara | `moongate-0.1.0-1.fc44.x86_64.rpm` | `sudo dnf install ./moongate-0.1.0-1.fc44.x86_64.rpm` |
| **openSUSE Tumbleweed** | `moongate-0.1.0-1.opensuse-tumbleweed.x86_64.rpm` | `sudo zypper install --allow-unsigned-rpm ./moongate-0.1.0-1.opensuse-tumbleweed.x86_64.rpm` |
| **Arch**, CachyOS, EndeavourOS, Manjaro, Garuda | `moongate-0.1.0-1-x86_64.pkg.tar.zst` | `sudo pacman -U ./moongate-0.1.0-1-x86_64.pkg.tar.zst` |
| **Diğer tüm dağıtımlar** (x86_64) | `MoonGate-0.1.0-x86_64.AppImage` | aşağıya bakın |

Arch tabanlı sistemlerde paketi kendiniz de derleyebilirsiniz:

```sh
git clone https://github.com/ayberkcn8181/MoonGate.git
cd MoonGate/packaging/arch && makepkg -si
```

Fedora / openSUSE için `.spec` dosyası `packaging/rpm/moongate.spec` içindedir (COPR ve OBS ile de kullanılabilir).

### AppImage (her dağıtım)

Kurulum gerektirmez; Qt dahil her şey dosyanın içindedir.

```sh
chmod +x MoonGate-0.1.0-x86_64.AppImage
./MoonGate-0.1.0-x86_64.AppImage
```

- "FUSE" hatası alırsanız: `libfuse2` (Debian/Ubuntu: `sudo apt install libfuse2t64`, Fedora: `sudo dnf install fuse-libs`)
  paketini kurun ya da `./MoonGate-*.AppImage --appimage-extract-and-run` ile çalıştırın.
- **NixOS**: `nix-shell -p appimage-run --run "appimage-run ./MoonGate-0.1.0-x86_64.AppImage"`
- Menüye eklemek için [Gear Lever](https://flathub.org/apps/it.mijorus.gearlever) veya AppImageLauncher kullanılabilir.

### Kaynak koddan kurulum

Paketi olmayan dağıtımlar (Void, Alpine, Solus, Gentoo…) ya da en güncel kodu isteyenler için.
Kurulum betiği dağıtımı tanır, derleme bağımlılıklarını kurar, derler ve `/usr/local` altına kurar:

```sh
git clone https://github.com/ayberkcn8181/MoonGate.git
cd MoonGate
./scripts/install-from-source.sh                 # bağımlılıklar + derleme + kurulum
./scripts/install-from-source.sh --uninstall     # kaldırma
```

Seçenekler: `--no-deps` (bağımlılıkları kurma), `--prefix /usr` (farklı kurulum dizini).

Elle yapmak isterseniz önce derleme bağımlılıklarını kurun:

| Dağıtım | Komut |
|---|---|
| Debian / Ubuntu | `sudo apt install cmake g++ make libgl-dev qt6-base-dev qt6-tools-dev qt6-l10n-tools qt6-svg-dev pkexec` (Debian 13+ için ayrıca `qt6-svg-plugins`) |
| Fedora / Nobara | `sudo dnf install cmake gcc-c++ 'cmake(Qt6Widgets)' 'cmake(Qt6LinguistTools)' 'cmake(Qt6Svg)' polkit` |
| openSUSE | `sudo zypper install cmake gcc-c++ 'cmake(Qt6Widgets)' 'cmake(Qt6LinguistTools)' 'cmake(Qt6Svg)' polkit` |
| Arch / CachyOS | `sudo pacman -S --needed cmake gcc make qt6-base qt6-svg qt6-tools polkit` |
| Void | `sudo xbps-install -S cmake gcc make qt6-base-devel qt6-tools-devel qt6-svg-devel polkit` |
| Alpine | `doas apk add cmake g++ make qt6-qtbase-dev qt6-qttools-dev qt6-qtsvg-dev polkit` |
| Solus | `sudo eopkg it -c system.devel && sudo eopkg it cmake qt6-base-devel qt6-tools-devel qt6-svg-devel` |
| Gentoo | `sudo emerge dev-build/cmake dev-qt/qtbase:6 dev-qt/qttools:6 dev-qt/qtsvg:6 sys-auth/polkit` |

Sonra derleyip kurun:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build -j"$(nproc)"
./build/moongate                  # kurmadan denemek için (dil: --lang en / --lang tr)
sudo cmake --install build        # kurulum
sudo xargs -d '\n' rm -f < build/install_manifest.txt   # kaldırma
```

Gereksinimler: CMake 3.21+, C++20 derleyici (GCC 11+ / Clang 14+), Qt 6.4+ (Widgets, Svg, LinguistTools).
Çalışma zamanında `polkit` (`pkexec`) ve bir polkit kimlik doğrulama aracı gerekir (KDE/GNOME'da hazır gelir);
DNS ayarı için NetworkManager (`nmcli`).

### Paketleri kendiniz üretmek

| Paket | Komut |
|---|---|
| `.deb` | `cmake -B build -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build && (cd build && cpack -G DEB)` |
| `.rpm` | kaynak arşivi `~/rpmbuild/SOURCES` içine koyup `rpmbuild -ba packaging/rpm/moongate.spec` |
| Arch | `cd packaging/arch && makepkg -si` |
| AppImage | `packaging/appimage/build-appimage.sh dist` |

GitHub Actions (`.github/workflows/packages.yml`) her gönderimde tüm paketleri kendi dağıtımlarının
konteynerlerinde derler, temiz bir konteynere kurup uygulamanın açıldığını test eder; `v*` etiketi
gönderildiğinde paketleri bir GitHub Release olarak yayınlar.

## Proje yapısı

```
src/
  main.cpp                 Uygulama girişi, dil seçimi
  appinfo.h                Uygulama adı/sürümü (yeniden adlandırma buradan)
  core/
    distro.*               os-release ayrıştırma, dağıtım ailesi tespiti
    packagemanager.*       pacman, apt, dnf, rpm-ostree, zypper, xbps, apk, eopkg, portage, nix
    flatpak.*              Flatpak/Flathub işlemleri
    servicemanager.*       systemd / OpenRC / runit servis yönetimi
    appcatalog.*           resources/apps.json okuma
    installer.*            Seçilen uygulamalardan kurulum/kaldırma adımları üretme
    systeminfo.*           Donanım/yazılım bilgisi
    autostart.*            ~/.config/autostart girdisi
  ui/
    mainwindow.*           Kenar çubuğu + sayfalar
    homepage.*             Hoş geldiniz sayfası
    appspage.*             Uygulama yükleyici
    tweakspage.*           Servis ayarları + DNS
    fixespage.*            Onarım ve bakım işlemleri
    sysinfopage.*          Sistem bilgisi
    rundialog.*            pkexec ile komut çalıştırma ve canlı çıktı
    settingspage.*         Tema, renk modu, vurgu rengi ve dil ayarları
    theme.*                Modern / Windows Vista / Windows 9x temaları
resources/
  apps.json                Uygulama kataloğu (dağıtım başına paket adları)
  moongate.desktop         Menü girdisi
  io.github.ayberkcn8181.moongate.metainfo.xml   AppStream bilgisi (yazılım merkezleri)
  distros.json             Dağıtıma özel bağlantılar
translations/
  moongate_tr.ts           Türkçe çeviri
packaging/
  arch/PKGBUILD            Arch tabanlı dağıtımlar
  rpm/moongate.spec        Fedora / openSUSE
  appimage/build-appimage.sh
scripts/
  install-from-source.sh   Kaynaktan kurulum / kaldırma
.github/workflows/packages.yml   Paketleri derleyen ve yayınlayan CI
```

## Yeni uygulama eklemek

`resources/apps.json` içinde ilgili kategoriye bir girdi ekleyin:

```json
{"id": "ornek", "name": "Örnek", "icon": "ornek",
 "desc": "English description", "desc_tr": "Türkçe açıklama",
 "packages": {"arch": "ornek", "debian": "ornek", "ubuntu": [], "fedora": ["ornek", "ornek-extra"]},
 "flatpak": "org.example.Ornek"}
```

Paket anahtarları en özelden en genele doğru aranır: os-release `ID` → `ID_LIKE` → aile
(`arch`, `debian`, `fedora`, `suse`, `void`, `alpine`, `solus`, `gentoo`).
Boş liste (`[]`) "bu dağıtımda yerel paket yok, Flatpak kullan" anlamına gelir.

## Çeviriler

Kaynak metinler İngilizcedir. Yeni metin ekledikten sonra:

```sh
cmake --build build --target update_translations   # .ts dosyasını günceller
linguist6 translations/moongate_tr.ts              # veya elle düzenleyin
```

## Lisans

[MIT](LICENSE) © 2026 ayberkcn8181
