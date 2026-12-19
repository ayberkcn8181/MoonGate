#!/usr/bin/env bash
# Build and install MoonGate from source on any distribution.
#
#   ./scripts/install-from-source.sh              install build dependencies, build, install to /usr/local
#   ./scripts/install-from-source.sh --no-deps    skip installing build dependencies
#   ./scripts/install-from-source.sh --prefix /usr
#   ./scripts/install-from-source.sh --uninstall  remove a previous installation
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build-install"
PREFIX="/usr/local"
INSTALL_DEPS=1
UNINSTALL=0

while [ $# -gt 0 ]; do
    case "$1" in
        --no-deps) INSTALL_DEPS=0 ;;
        --prefix) PREFIX="${2:?--prefix needs a directory}"; shift ;;
        --uninstall) UNINSTALL=1 ;;
        -h|--help) sed -n '2,8p' "$0"; exit 0 ;;
        *) echo "Unknown option: $1" >&2; exit 2 ;;
    esac
    shift
done

MANIFEST="$PREFIX/share/moongate/install_manifest.txt"

if [ "$(id -u)" -eq 0 ]; then
    AS_ROOT=()
elif command -v sudo >/dev/null 2>&1; then
    AS_ROOT=(sudo)
elif command -v doas >/dev/null 2>&1; then
    AS_ROOT=(doas)
else
    echo "Neither sudo nor doas found; run this script as root." >&2
    exit 1
fi
run_root() { echo "+ ${AS_ROOT[*]} $*"; "${AS_ROOT[@]}" "$@"; }

refresh_caches() {
    command -v gtk-update-icon-cache >/dev/null 2>&1 &&
        "${AS_ROOT[@]}" gtk-update-icon-cache -q -t -f "$PREFIX/share/icons/hicolor" 2>/dev/null || true
    command -v update-desktop-database >/dev/null 2>&1 &&
        "${AS_ROOT[@]}" update-desktop-database -q "$PREFIX/share/applications" 2>/dev/null || true
}

# ------------------------------------------------------------------ uninstall --
if [ "$UNINSTALL" -eq 1 ]; then
    if [ ! -f "$MANIFEST" ]; then
        echo "No installation found under $PREFIX ($MANIFEST is missing)." >&2
        exit 1
    fi
    echo "==> Removing MoonGate from $PREFIX"
    while IFS= read -r file; do
        [ -n "$file" ] && run_root rm -f -- "$file"
    done < "$MANIFEST"
    run_root rm -f -- "$MANIFEST"
    run_root rmdir --ignore-fail-on-non-empty "$PREFIX/share/moongate" 2>/dev/null || true
    refresh_caches
    echo "==> MoonGate has been removed."
    exit 0
fi

# --------------------------------------------------------------- dependencies --
install_deps() {
    # shellcheck disable=SC1091
    . /etc/os-release
    local ids=" ${ID:-} ${ID_LIKE:-} "
    echo "==> Installing build dependencies for ${PRETTY_NAME:-this system}"
    case "$ids" in
        *" arch "*|*" cachyos "*|*" manjaro "*|*" endeavouros "*|*" artix "*)
            run_root pacman -S --needed --noconfirm cmake gcc make qt6-base qt6-svg qt6-tools polkit ;;
        *" debian "*|*" ubuntu "*)
            run_root apt-get update
            run_root apt-get install -y cmake g++ make libgl-dev qt6-base-dev qt6-tools-dev qt6-l10n-tools \
                qt6-svg-dev pkexec
            # Debian 13+ ships the SVG plugins separately (older releases include them in libqt6svg6).
            run_root apt-get install -y qt6-svg-plugins 2>/dev/null || true ;;
        *" fedora "*|*" rhel "*|*" centos "*)
            if [ -e /run/ostree-booted ]; then
                echo "Image based (rpm-ostree) system: build inside a toolbox/distrobox or use the AppImage." >&2
                exit 1
            fi
            run_root dnf install -y cmake gcc-c++ 'cmake(Qt6Widgets)' 'cmake(Qt6LinguistTools)' 'cmake(Qt6Svg)' polkit ;;
        *" suse "*|*" opensuse "*|*" opensuse-tumbleweed "*|*" opensuse-leap "*)
            run_root zypper -n install cmake gcc-c++ 'cmake(Qt6Widgets)' 'cmake(Qt6LinguistTools)' 'cmake(Qt6Svg)' polkit ;;
        *" void "*)
            run_root xbps-install -Sy cmake gcc make qt6-base-devel qt6-tools-devel qt6-svg-devel polkit ;;
        *" alpine "*|*" postmarketos "*)
            run_root apk add cmake g++ make qt6-qtbase-dev qt6-qttools-dev qt6-qtsvg-dev polkit ;;
        *" solus "*)
            run_root eopkg install -y -c system.devel
            run_root eopkg install -y cmake qt6-base-devel qt6-tools-devel qt6-svg-devel ;;
        *" gentoo "*)
            run_root emerge --noreplace --ask=n dev-build/cmake dev-qt/qtbase:6 dev-qt/qttools:6 dev-qt/qtsvg:6 sys-auth/polkit ;;
        *" nixos "*)
            echo "NixOS: use the AppImage (appimage-run MoonGate-*.AppImage) or build in a nix-shell, see README." >&2
            exit 1 ;;
        *)
            echo "Unknown distribution. Install CMake, a C++20 compiler and Qt 6 (base, svg, tools)," >&2
            echo "then run this script again with --no-deps." >&2
            exit 1 ;;
    esac
}

[ "$INSTALL_DEPS" -eq 1 ] && install_deps

# ------------------------------------------------------------- build & install --
echo "==> Building MoonGate"
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build "$BUILD" -j"$(nproc 2>/dev/null || echo 2)"

echo "==> Installing to $PREFIX"
run_root cmake --install "$BUILD"
run_root install -Dm644 "$BUILD/install_manifest.txt" "$MANIFEST"
refresh_caches

echo
echo "==> MoonGate is installed. Start it from the application menu or run: moongate"
echo "    To remove it later: $0 --uninstall${PREFIX:+ --prefix $PREFIX}"
