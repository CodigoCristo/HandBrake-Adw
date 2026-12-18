#!/usr/bin/env bash
# HandBrake-Adw for macOS: wrap the GTK build (GTK4/libadwaita/GStreamer from
# Homebrew) into HandBrake-Adw.app, then a DMG and a portable ZIP.
#
#   pkg/darwin-adw/bundle-app.sh [VERSION]
#
# Needs: dylibbundler, librsvg (rsvg-convert), iconutil, hdiutil, codesign.
# The app is ad-hoc signed only (no Apple Developer ID): on first launch use
# right click > Open, or: xattr -dr com.apple.quarantine HandBrake-Adw.app

set -euo pipefail

VERSION="${1:-1.0.0}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$REPO/build"
DIST="$REPO/dist"
APP="$DIST/HandBrake-Adw.app"
C="$APP/Contents"
BREW="$(brew --prefix)"
ARCH="$(uname -m)"
log() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }

rm -rf "$APP"
mkdir -p "$C/MacOS" "$C/Resources" "$C/lib" "$C/libexec" "$C/share"

log "Instalando ghb-adw"
STAGE="$BUILD/mac-stage"
rm -rf "$STAGE"
meson install -C "$BUILD/gtk" --no-rebuild --destdir "$STAGE" >/dev/null
BIN="$( (find "$STAGE" -type f -name ghb-adw || true) | head -1)"
PFX="$(dirname "$BIN")/.."
cp "$BIN" "$C/MacOS/ghb-adw"
cp -R "$PFX/share/." "$C/share/"

log "GStreamer y cargadores de imágenes"
GST="$C/lib/gstreamer-1.0"
mkdir -p "$GST"
for p in coreelements typefindfunctions playback app audioconvert audioresample \
         audiorate videoconvertscale videorate volume pbtypes autodetect isomp4 \
         matroska audioparsers id3demux icydemux apetag wavparse deinterlace \
         videofilter flac vpx opus vorbis ogg theora libav osxaudio applemedia \
         videoparsersbad; do
    f="$BREW/lib/gstreamer-1.0/libgst$p.dylib"
    [[ -f "$f" ]] && cp "$f" "$GST/" || echo "   (sin plugin $p)"
done
SCANNER="$( (find "$BREW/libexec" "$BREW/opt/gstreamer/libexec" -name gst-plugin-scanner \
            2>/dev/null || true) | head -1)"
[[ -n "$SCANNER" ]] && cp "$SCANNER" "$C/libexec/"

PIX="lib/gdk-pixbuf-2.0/2.10.0"
mkdir -p "$C/$PIX/loaders"
cp "$BREW/$PIX/loaders/"*.so "$C/$PIX/loaders/" 2>/dev/null || true
# Paths in the cache must be absolute: keep a template, the launcher fills it.
GDK_PIXBUF_MODULEDIR="$C/$PIX/loaders" "$BREW/bin/gdk-pixbuf-query-loaders" \
    | sed "s|$C|@CONTENTS@|g" > "$C/$PIX/loaders.cache.in" || true

log "Bibliotecas (dylibbundler)"
mkdir -p "$C/Frameworks"
ARGS=()
for f in "$C/MacOS/ghb-adw" "$GST"/*.dylib "$C/libexec/"* "$C/$PIX/loaders/"*.so; do
    [[ -f "$f" ]] && ARGS+=(-x "$f")
done
dylibbundler -of -b "${ARGS[@]}" -s "$BREW/lib" -d "$C/Frameworks/" -p @executable_path/../Frameworks/ < /dev/null

log "Datos de GTK"
mkdir -p "$C/share/glib-2.0/schemas" "$C/share/icons"
cp "$BREW/share/glib-2.0/schemas/"org.gtk.gtk4.*.xml "$C/share/glib-2.0/schemas/"
glib-compile-schemas "$C/share/glib-2.0/schemas"
rsync -a --exclude cursors "$BREW/share/icons/Adwaita" "$C/share/icons/"
mkdir -p "$C/share/icons/hicolor"
cp "$BREW/share/icons/hicolor/index.theme" "$C/share/icons/hicolor/"
for mo in gtk40 libadwaita glib20; do
    for f in "$BREW"/share/locale/*/LC_MESSAGES/$mo.mo; do
        [[ -f "$f" ]] || continue
        lang="$(basename "$(dirname "$(dirname "$f")")")"
        mkdir -p "$C/share/locale/$lang/LC_MESSAGES"
        cp "$f" "$C/share/locale/$lang/LC_MESSAGES/"
    done
done

log "Lanzador, icono e Info.plist"
cat > "$C/MacOS/HandBrake-Adw" <<'EOF'
#!/bin/sh
C="$(cd "$(dirname "$0")/.." && pwd)"
CACHE="$HOME/Library/Caches/HandBrake-Adw"
mkdir -p "$CACHE"
export XDG_DATA_DIRS="$C/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
export GSETTINGS_SCHEMA_DIR="$C/share/glib-2.0/schemas"
export GST_PLUGIN_SYSTEM_PATH_1_0="$C/lib/gstreamer-1.0"
export GST_PLUGIN_PATH_1_0=""
export GST_PLUGIN_SCANNER_1_0="$C/libexec/gst-plugin-scanner"
export GST_REGISTRY_1_0="$CACHE/gstreamer-registry.bin"
if [ -f "$C/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache.in" ]; then
    sed "s|@CONTENTS@|$C|g" "$C/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache.in" > "$CACHE/loaders.cache"
    export GDK_PIXBUF_MODULE_FILE="$CACHE/loaders.cache"
fi
export GIO_MODULE_DIR="$C/lib/gio/modules"
export TEXTDOMAINDIR="$C/share/locale"
exec "$C/MacOS/ghb-adw" "$@"
EOF
chmod +x "$C/MacOS/HandBrake-Adw"
mkdir -p "$C/lib/gio/modules"

ICONSET="$BUILD/HandBrakeAdw.iconset"
rm -rf "$ICONSET"; mkdir -p "$ICONSET"
SVG="$REPO/gtk/icons/scalable/apps/fr.handbrake.ghb.svg"
for s in 16 32 128 256 512; do
    rsvg-convert -w $s -h $s "$SVG" -o "$ICONSET/icon_${s}x${s}.png"
    rsvg-convert -w $((s*2)) -h $((s*2)) "$SVG" -o "$ICONSET/icon_${s}x${s}@2x.png"
done
iconutil -c icns "$ICONSET" -o "$C/Resources/HandBrakeAdw.icns"

cat > "$C/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>HandBrake-Adw</string>
  <key>CFBundleDisplayName</key><string>HandBrake-Adw</string>
  <key>CFBundleIdentifier</key><string>fr.handbrake.HandBrakeAdw</string>
  <key>CFBundleExecutable</key><string>HandBrake-Adw</string>
  <key>CFBundleIconFile</key><string>HandBrakeAdw</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>$VERSION</string>
  <key>CFBundleVersion</key><string>$VERSION</string>
  <key>LSMinimumSystemVersion</key><string>13.0</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSHumanReadableCopyright</key><string>GPL-2.0. Unofficial fork of HandBrake, not affiliated with the HandBrake Team.</string>
</dict>
</plist>
EOF
cp "$REPO/LICENSE" "$C/Resources/LICENSE.txt"

log "Firma ad-hoc"
find "$C" -type f \( -name '*.dylib' -o -name '*.so' -o -perm -u+x \) -print0 | \
    while IFS= read -r -d '' f; do
        file "$f" | grep -q Mach-O && codesign --force -s - "$f" 2>/dev/null || true
    done
codesign --force --deep -s - "$APP"

log "DMG y ZIP portable"
DMG="$DIST/HandBrake-Adw-$VERSION-macos-$ARCH.dmg"
ZIP="$DIST/HandBrake-Adw-$VERSION-macos-$ARCH-portable.zip"
DMGROOT="$BUILD/dmg-root"
rm -rf "$DMGROOT" "$DMG" "$ZIP"
mkdir -p "$DMGROOT"
cp -R "$APP" "$DMGROOT/"
ln -s /Applications "$DMGROOT/Applications"
hdiutil create -volname "HandBrake-Adw" -srcfolder "$DMGROOT" -ov -format UDZO "$DMG"
(cd "$DIST" && ditto -c -k --keepParent HandBrake-Adw.app "$ZIP")
ls -la "$DIST"
