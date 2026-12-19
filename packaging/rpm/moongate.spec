# Fedora, Nobara, RHEL-likes and openSUSE (Tumbleweed / Leap 16+).
# Build:  rpmbuild -ba moongate.spec   (with the source tarball in ~/rpmbuild/SOURCES)
Name:           moongate
Version:        0.1.0
Release:        1%{?dist}
Summary:        Distribution-agnostic Linux welcome and maintenance app
License:        MIT
URL:            https://github.com/ayberkcn8181/MoonGate
Source0:        %{url}/archive/v%{version}/MoonGate-%{version}.tar.gz

BuildRequires:  cmake >= 3.21
BuildRequires:  gcc-c++
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6LinguistTools)
BuildRequires:  cmake(Qt6Svg)
%if 0%{?suse_version}
BuildRequires:  hicolor-icon-theme
Requires:       hicolor-icon-theme
%endif

Requires:       polkit
Recommends:     flatpak
Recommends:     NetworkManager
Recommends:     fwupd

%description
MoonGate is a welcome and maintenance assistant inspired by CachyOS Welcome
that adapts to the distribution it runs on: install popular applications from
native packages or Flathub, toggle system services, choose a DNS server, update
the system and fix common package manager problems.

%prep
%autosetup -n MoonGate-%{version}

%build
%cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo
%cmake_build

%install
%cmake_install

%files
%license LICENSE
%doc README.md
%{_bindir}/moongate
%{_datadir}/applications/moongate.desktop
%{_datadir}/icons/hicolor/scalable/apps/moongate.svg
%{_datadir}/metainfo/io.github.ayberkcn8181.moongate.metainfo.xml

%changelog
* Sat Dec 19 2026 ayberkcn8181 <147531267+ayberkcn8181@users.noreply.github.com> - 0.1.0-1
- First release
