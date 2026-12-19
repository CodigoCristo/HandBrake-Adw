#!/usr/bin/env bash
# HandBrake-Adw for Windows: turn the cross-compiled ghb-adw.exe into a
# self-contained folder (portable ZIP) and an NSIS installer.
#
#   pkg/mingw/bundle-gtk.sh SYSROOT TOOLCHAIN_BIN [VERSION]
#
# SYSROOT is the MSYS2 tree made by msys2-sysroot.py, TOOLCHAIN_BIN the bin/
# of the mingw-w64 toolchain used for the build. MSYS2_ENV (ucrt64 or
# clangarm64) selects the architecture.
# Output in dist/: HandBrake-Adw-<ver>-<arch>-Win_Portable.exe (single-file
# portable) and HandBrake-Adw-<ver>-<arch>-Win_Setup.exe (installer).

set -euo pipefail

MSYS2_ENV="${MSYS2_ENV:-ucrt64}"
case "$MSYS2_ENV" in
    ucrt64)     TRIPLET=x86_64-w64-mingw32;  ARCHNAME=x86_64 ;;
    clangarm64) TRIPLET=aarch64-w64-mingw32; ARCHNAME=arm64 ;;
esac
SYSROOT="$(cd "$1" && pwd)/$MSYS2_ENV"
TOOLBIN="$2"
VERSION="${3:-1.0.0}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${BUILD:-$REPO/build}"
DIST="$REPO/dist"
APP="$DIST/HandBrake-Adw"
OBJDUMP=$TRIPLET-objdump

log() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }

rm -rf "$APP"
mkdir -p "$APP/lib" "$APP/share"

log "Instalando ghb-adw"
STAGE="$BUILD/win-stage"
rm -rf "$STAGE"
meson install -C "$BUILD/gtk" --no-rebuild --destdir "$STAGE" >/dev/null
PREFIX_DIR="$(find "$STAGE" -type f -name 'ghb-adw.exe' -printf '%h\n' | head -1)/.."
# Portable layout: the program at the top of the folder, DLLs next to it.
cp "$PREFIX_DIR/bin/ghb-adw.exe" "$APP/HandBrake-Adw.exe"
cp -r "$PREFIX_DIR/share/." "$APP/share/"
[[ -f "$BUILD/HandBrakeCLI.exe" ]] && cp "$BUILD/HandBrakeCLI.exe" "$APP/"

# ------------------------------------------------------------- DLL walker --
declare -A DONE=()
find_dll() {
    local name="$1" d
    for d in "$SYSROOT/bin" "$TOOLBIN" "$TOOLBIN/../$TRIPLET/bin" \
             "$TOOLBIN/../$TRIPLET/lib"; do
        [[ -f "$d/$name" ]] && { echo "$d/$name"; return; }
    done
    # case-insensitive fallback
    find "$SYSROOT/bin" "$TOOLBIN/.." -maxdepth 3 -iname "$name" 2>/dev/null | head -1 || true
}
copy_deps() {
    local file="$1" dll src
    for dll in $($OBJDUMP -p "$file" | awk '/DLL Name:/ {print $3}'); do
        [[ -n "${DONE[${dll,,}]:-}" ]] && continue
        DONE[${dll,,}]=1
        src="$(find_dll "$dll")"
        [[ -z "$src" ]] && continue          # Windows system DLL
        cp "$src" "$APP/"
        copy_deps "$src"
    done
}

log "GStreamer"
GST_DST="$APP/lib/gstreamer-1.0"
mkdir -p "$GST_DST"
# gio: GTK's player reads the file through giostreamsrc (gtkgstbin.c);
# audiofx: scaletempo. Without "gio" the player has no source at all.
for p in coreelements typefindfunctions playback app gio audiofx audioconvert audioresample \
         audiorate videoconvertscale videorate volume pbtypes autodetect isomp4 \
         matroska audioparsers id3demux icydemux apetag wavparse deinterlace \
         videofilter flac vpx opus vorbis ogg theora libav directsound wasapi \
         wasapi2 d3d11 d3d12 mediafoundation videoparsersbad dav1d opengl \
         equalizer alpha mpg123 png jpeg; do
    f="$SYSROOT/lib/gstreamer-1.0/libgst$p.dll"
    [[ -f "$f" ]] && cp "$f" "$GST_DST/" || echo "   (sin plugin $p)"
done
# Next to the DLLs: Windows resolves a program's DLLs from its own folder.
cp "$SYSROOT/libexec/gstreamer-1.0/gst-plugin-scanner.exe" "$APP/" || true

log "Cargadores de imágenes (gdk-pixbuf)"
PIX="lib/gdk-pixbuf-2.0/2.10.0"
mkdir -p "$APP/$PIX/loaders"
cp "$SYSROOT/$PIX/loaders/"*.dll "$APP/$PIX/loaders/" 2>/dev/null || true
# The cache is normally generated at install time by running
# gdk-pixbuf-query-loaders.exe; write the SVG entry ourselves (relative path,
# resolved against the install prefix by gdk-pixbuf on Windows).
SVG_LOADER="$(cd "$APP/$PIX/loaders" && ls | grep -i svg | head -1 || true)"
if [[ -n "$SVG_LOADER" ]]; then
    cat > "$APP/$PIX/loaders.cache" <<EOF
"lib\\\\gdk-pixbuf-2.0\\\\2.10.0\\\\loaders\\\\$SVG_LOADER"
"svg" 6 "gdk-pixbuf" "Scalable Vector Graphics" "LGPL"
"image/svg+xml" "image/svg" "image/svg-xml" "image/vnd.adobe.svg+xml" "text/xml-svg" "image/svg+xml-compressed" ""
"svg" "svgz" "svg.gz" ""
" <svg" "*    " 100
" <!DOCTYPE svg" "*             " 100

EOF
fi

# GLib needs its spawn helpers to start other programs (open folder, etc.)
cp "$SYSROOT"/bin/gspawn-win64-helper*.exe "$APP/" 2>/dev/null || true

log "DLLs"
for f in "$APP/"*.exe "$GST_DST/"*.dll \
         "$APP/$PIX/loaders/"*.dll; do
    [[ -f "$f" ]] && copy_deps "$f"
done
echo "   $(ls "$APP"/*.dll | wc -l) DLLs"

log "Datos de GTK"
mkdir -p "$APP/share/glib-2.0/schemas"
cp "$SYSROOT/share/glib-2.0/schemas/"org.gtk.gtk4.*.xml "$APP/share/glib-2.0/schemas/"
glib-compile-schemas "$APP/share/glib-2.0/schemas"
mkdir -p "$APP/share/icons"
rsync -a --exclude cursors "$SYSROOT/share/icons/Adwaita" "$APP/share/icons/"
rsync -a "$SYSROOT/share/icons/hicolor/index.theme" "$APP/share/icons/hicolor/"
gtk4-update-icon-cache -q -f -t "$APP/share/icons/Adwaita" || true
gtk4-update-icon-cache -q -f -t "$APP/share/icons/hicolor" || true
# GTK/libadwaita own translations (file dialogs, about window...)
for mo in gtk40 libadwaita glib20 gstreamer-1.0 gst-plugins-base-1.0; do
    for f in "$SYSROOT"/share/locale/*/LC_MESSAGES/$mo.mo; do
        [[ -f "$f" ]] || continue
        lang="$(basename "$(dirname "$(dirname "$f")")")"
        mkdir -p "$APP/share/locale/$lang/LC_MESSAGES"
        cp "$f" "$APP/share/locale/$lang/LC_MESSAGES/"
    done
done
# Settings so GTK draws its own window decorations with the Adwaita look.
mkdir -p "$APP/etc/gtk-4.0"
printf '[Settings]\ngtk-font-name=Segoe UI 10\n' > "$APP/etc/gtk-4.0/settings.ini"

cp "$REPO/LICENSE" "$APP/LICENSE.txt"
cat > "$APP/README.txt" <<EOF
HandBrake-Adw $VERSION (Windows)

Run HandBrake-Adw.exe (or use the installer, which adds Start menu shortcuts).
Unofficial fork of HandBrake with a GTK4/libadwaita interface.
Not affiliated with the HandBrake Team. GPL-2.0.
https://github.com/CodigoCristo/HandBrake-Adw
EOF

log "Portable (.exe)"
BUILDID="$(git -C "$REPO" rev-parse --short HEAD 2>/dev/null || echo local)-$(date +%Y%m%d%H%M)"
makensis -V2 -DVERSION="$VERSION" -DBUILDID="$BUILDID" -DSRCDIR="$APP" \
    -DSPLASH="$REPO/pkg/mingw/splash.bmp" -DSPLASH_W=422 -DSPLASH_H=282 \
    -DICON="$REPO/gtk/icons/fr.handbrake.HandBrakeAdw.ico" \
    -DOUTFILE="$DIST/HandBrake-Adw-$VERSION-$ARCHNAME-Win_Portable.exe" \
    "$REPO/pkg/mingw/handbrake-adw-portable.nsi"

log "Instalador"
makensis -V2 -DVERSION="$VERSION" -DSRCDIR="$APP" \
    -DICON="$REPO/gtk/icons/fr.handbrake.HandBrakeAdw.ico" \
    -DOUTFILE="$DIST/HandBrake-Adw-$VERSION-$ARCHNAME-Win_Setup.exe" -DARCH="$ARCHNAME" \
    "$REPO/pkg/mingw/handbrake-adw.nsi"

ls -la "$DIST"
