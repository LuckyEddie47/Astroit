#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only
# Build an x86_64 AppImage of astroit.
#
#   tools/appimage/build-appimage.sh            # from the repo root (or anywhere)
#
# Environment overrides:
#   QT_DIR      Qt SDK prefix (default ~/Qt/6.10.3/gcc_64). It must contain QtMqtt,
#               which the Qt online installer does not ship: see CLAUDE.md.
#   BUILD_DIR   release build dir (default build-appimage)
#   TOOLS_DIR   where linuxdeploy is downloaded to (default $BUILD_DIR/tools)
#   OUT_DIR     where the .AppImage is written (default dist)
#
# Qt, QtMqtt, yaml-cpp and the QML imports the app uses are bundled. The result runs on
# distributions with a glibc at least as new as the build machine's.
set -euo pipefail

REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
QT_DIR=${QT_DIR:-$HOME/Qt/6.10.3/gcc_64}
BUILD_DIR=$(realpath -m "${BUILD_DIR:-$REPO/build-appimage}")
TOOLS_DIR=$(realpath -m "${TOOLS_DIR:-$BUILD_DIR/tools}")
OUT_DIR=$(realpath -m "${OUT_DIR:-$REPO/dist}")
APPDIR=$BUILD_DIR/AppDir

LINUXDEPLOY_URL=https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
QT_PLUGIN_URL=https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage

[ -x "$QT_DIR/bin/qmake" ] || { echo "Qt not found at $QT_DIR (set QT_DIR)" >&2; exit 1; }
[ -e "$QT_DIR/lib/libQt6Mqtt.so.6" ] || { echo "QtMqtt is not installed in $QT_DIR" >&2; exit 1; }

# --- tools -------------------------------------------------------------------------
mkdir -p "$TOOLS_DIR"
fetch() {   # fetch <url> <file>
    if [ ! -x "$TOOLS_DIR/$2" ]; then
        echo "Downloading $2"
        curl -fL --retry 3 -o "$TOOLS_DIR/$2.part" "$1"
        chmod +x "$TOOLS_DIR/$2.part"
        mv "$TOOLS_DIR/$2.part" "$TOOLS_DIR/$2"
    fi
}
fetch "$LINUXDEPLOY_URL" linuxdeploy-x86_64.AppImage
fetch "$QT_PLUGIN_URL" linuxdeploy-plugin-qt-x86_64.AppImage

# --- build and install into the AppDir ------------------------------------------------
cmake -S "$REPO" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$QT_DIR" \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$BUILD_DIR" --target astroit

rm -rf "$APPDIR"
# only the monitor: the simulator is a dev tool, and an AppImage runs one program
DESTDIR="$APPDIR" cmake --install "$BUILD_DIR" --component monitor

VERSION=$(sed -n 's/^project(Astroit VERSION \([0-9.]*\).*/\1/p' "$REPO/CMakeLists.txt")

# --- bundle and pack ----------------------------------------------------------------
mkdir -p "$OUT_DIR"
cd "$OUT_DIR"
export PATH="$TOOLS_DIR:$PATH"                     # linuxdeploy finds its Qt plugin on PATH
# The Qt plugin deploys every image-format plugin in the SDK, and the SDK's TIFF plugin
# needs libtiff.so.5, which current distros don't have (the app loads no TIFF images).
# So it is shown a symlinked copy of the plugin folder without it, through a qmake wrapper.
PLUGINS_VIEW=$BUILD_DIR/qt-plugins
rm -rf "$PLUGINS_VIEW"
cp -rs "$QT_DIR/plugins" "$PLUGINS_VIEW"
rm -f "$PLUGINS_VIEW/imageformats/libqtiff.so"
cat > "$BUILD_DIR/qmake" <<WRAPPER
#!/bin/sh
"$QT_DIR/bin/qmake" "\$@" | sed 's|^QT_INSTALL_PLUGINS:.*|QT_INSTALL_PLUGINS:$PLUGINS_VIEW|'
WRAPPER
chmod +x "$BUILD_DIR/qmake"

export QMAKE="$BUILD_DIR/qmake"
export LD_LIBRARY_PATH="$QT_DIR/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QML_SOURCES_PATHS="$REPO/resources/qml"     # QML is compiled in; scan the sources for imports
export EXTRA_PLATFORM_PLUGINS="libqwayland.so"     # xcb is always deployed
export APPIMAGE_EXTRACT_AND_RUN=1                  # no FUSE needed to run the tools
export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"

# loads imported glTF models; the Qt plugin doesn't know that RuntimeLoader needs it
IMPORTERS=$APPDIR/usr/plugins/assetimporters
mkdir -p "$IMPORTERS"
cp "$QT_DIR/plugins/assetimporters/libassimp.so" "$IMPORTERS/"

linuxdeploy-x86_64.AppImage \
    --appdir "$APPDIR" \
    --deploy-deps-only "$IMPORTERS" \
    --executable "$APPDIR/usr/bin/astroit" \
    --desktop-file "$APPDIR/usr/share/applications/astroit.desktop" \
    --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/astroit.png" \
    --plugin qt \
    --output appimage

echo
ls -l "$OUT_DIR"/Astroit-"$VERSION"-x86_64.AppImage
