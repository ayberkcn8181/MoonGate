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

## Derleme

Bağımlılıklar:

```sh
# Fedora / Nobara
sudo dnf install cmake gcc-c++ qt6-qtbase-devel qt6-qttools-devel
# Arch / CachyOS
sudo pacman -S cmake qt6-base qt6-tools
# Debian / Ubuntu
sudo apt install cmake g++ qt6-base-dev qt6-tools-dev qt6-l10n-tools
# openSUSE
sudo zypper install cmake gcc-c++ qt6-base-devel qt6-tools-devel qt6-linguist-devel
```

Derleme ve çalıştırma:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/moongate            # dil zorlamak için: ./build/moongate --lang en
sudo cmake --install build  # isteğe bağlı: /usr/local altına kurar
```

Çalışma zamanı gereksinimleri: `polkit` (`pkexec`) ve bir polkit kimlik doğrulama aracı (KDE/GNOME'da hazır gelir). DNS ayarı için NetworkManager (`nmcli`).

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
  distros.json             Dağıtıma özel bağlantılar
translations/
  moongate_tr.ts           Türkçe çeviri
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
