#!/usr/bin/env bash
# Builds MoonGate-<version>-x86_64.AppImage with linuxdeploy + linuxdeploy-plugin-qt.
#
# Requirements: cmake, a C++20 compiler, Qt 6 (Widgets, Svg, LinguistTools; Wayland
# optional), wget or curl. For the widest compatibility build on an old distribution
# (the release workflow uses Ubuntu 22.04 with Qt from aqtinstall).
#
# Usage: packaging/appimage/build-appimage.sh [output-dir]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$(mkdir -p "${1:-$ROOT/dist}" && cd "${1:-$ROOT/dist}" && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build-appimage}"
APPDIR="$BUILD/AppDir"
TOOLS="$BUILD/tools"
ARCH="$(uname -m)"
VERSION="$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' "$ROOT/CMakeLists.txt" | head -n1)"

echo "==> MoonGate $VERSION ($ARCH)"

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD" -j"$(nproc)"
rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD"

mkdir -p "$TOOLS"
fetch() {
    local url="$1" dest="$2"
    [ -x "$dest" ] && return
    if command -v wget >/dev/null 2>&1; then wget -q -O "$dest" "$url"; else curl -fsSL -o "$dest" "$url"; fi
    chmod +x "$dest"
}
fetch "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-$ARCH.AppImage" \
      "$TOOLS/linuxdeploy"
fetch "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-$ARCH.AppImage" \
      "$TOOLS/linuxdeploy-plugin-qt"
export PATH="$TOOLS:$PATH"

# linuxdeploy-plugin-qt finds Qt through qmake.
if [ -z "${QMAKE:-}" ]; then
    for q in qmake6 qmake-qt6 qmake /usr/lib64/qt6/bin/qmake /usr/lib/qt6/bin/qmake; do
        if command -v "$q" >/dev/null 2>&1 && "$q" -query QT_VERSION 2>/dev/null | grep -q '^6'; then
            QMAKE="$(command -v "$q")"
            break
        fi
    done
fi
export QMAKE
echo "==> Using qmake: ${QMAKE:?Qt 6 qmake not found, set QMAKE=/path/to/qmake}"

# Bundle the SVG plugins (icons, theme assets) and, when available, Wayland support.
export EXTRA_QT_MODULES="svg"
export EXTRA_QT_PLUGINS="svg;iconengines;imageformats"
PLUGINS="$("$QMAKE" -query QT_INSTALL_PLUGINS)"
WAYLAND=""
for p in libqwayland-generic.so libqwayland-egl.so libqwayland.so; do
    [ -e "$PLUGINS/platforms/$p" ] && WAYLAND="${WAYLAND:+$WAYLAND;}$p"
done
if [ -n "$WAYLAND" ]; then
    export EXTRA_PLATFORM_PLUGINS="$WAYLAND"
    echo "==> Bundling Wayland platform plugins: $WAYLAND"
fi

export APPIMAGE_EXTRACT_AND_RUN=1  # works inside containers without FUSE
export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
export OUTPUT="$OUT/MoonGate-$VERSION-$ARCH.AppImage"

linuxdeploy \
    --appdir "$APPDIR" \
    --desktop-file "$APPDIR/usr/share/applications/moongate.desktop" \
    --icon-file "$APPDIR/usr/share/icons/hicolor/scalable/apps/moongate.svg" \
    --plugin qt \
    --output appimage

echo "==> Created $OUTPUT"
