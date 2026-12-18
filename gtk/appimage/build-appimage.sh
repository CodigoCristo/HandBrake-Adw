#!/usr/bin/env bash
# HandBrake-Adw: build a self-contained AppImage from the existing meson build.
#
#   gtk/appimage/build-appimage.sh [RUNTIME]
#
# RUNTIME is an AppImage type2 runtime (static). If not given, the script takes
# the one at the head of the first existing AppImage it is pointed to with
# $RUNTIME_FROM (default ~/.local/bin/PatchyLinux.AppImage), so no download is
# needed. Output: dist/HandBrake-Adw-x86_64.AppImage at the repo root.
#
# What gets bundled: ghb-adw (libhb is linked in statically), GTK4, libadwaita,
# GStreamer + the plugins the built-in player needs, translations, GSettings
# schemas and the Adwaita icon theme. Left to the host system: glibc, the GPU
# stack (Mesa/EGL/Vulkan/libdrm), X11/xcb, fontconfig/freetype and ALSA.

set -euo pipefail

REPO="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$REPO/build/gtk"
WORK="$REPO/build/appimage"
APPDIR="$WORK/AppDir"
DIST="$REPO/dist"
OUT="$DIST/HandBrake-Adw-x86_64.AppImage"
APP_ID="fr.handbrake.HandBrakeAdw"
SYSLIB=/usr/lib
GST_SYS_PLUGINS="$(pkg-config --variable=pluginsdir gstreamer-1.0)"
GST_SYS_SCANNER="$(pkg-config --variable=pluginscannerdir gstreamer-1.0)/gst-plugin-scanner"

log() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }

# ---------------------------------------------------------------- runtime ----
RUNTIME="${1:-}"
RUNTIME_URL="https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64"
SRC="${RUNTIME_FROM:-$HOME/.local/bin/PatchyLinux.AppImage}"
if [[ -z "$RUNTIME" && ! -x "$SRC" ]]; then
    # No local AppImage to take the runtime from (e.g. CI): fetch the official one.
    mkdir -p "$WORK"
    RUNTIME="$WORK/runtime-x86_64"
    curl -fsSL -o "$RUNTIME" "$RUNTIME_URL"
fi
if [[ -z "$RUNTIME" ]]; then
    OFF=$("$SRC" --appimage-offset)
    RUNTIME="$WORK/runtime-x86_64"
    mkdir -p "$WORK"
    head -c "$OFF" "$SRC" > "$RUNTIME"
    # Blank the embedded update info / signature of the donor AppImage.
    while read -r name off size; do
        dd if=/dev/zero of="$RUNTIME" bs=1 seek=$((16#$off)) count=$((16#$size)) \
           conv=notrunc status=none
    done < <(readelf -SW "$RUNTIME" | \
             awk '$2 ~ /^\.(upd_info|sha256_sig|sig_key)$/ {print $2, $5, $6}')
fi

# ------------------------------------------------------------------ build ----
log "Compilando ghb-adw"
ninja -C "$BUILD"

log "Instalando en AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR"
meson install -C "$BUILD" --no-rebuild --destdir "$WORK/stage" >/dev/null
mv "$WORK/stage/usr/local" "$APPDIR/usr"
rm -rf "$WORK/stage"
strip --strip-unneeded "$APPDIR/usr/bin/ghb-adw"

# -------------------------------------------------------------- gstreamer ----
log "Copiando GStreamer"
GST_DST="$APPDIR/usr/lib/gstreamer-1.0"
mkdir -p "$GST_DST"
GST_PLUGINS=(
    # core + base
    coreelements app audioconvert audiomixer audiorate audioresample
    audiotestsrc compositor gio opengl overlaycomposition pbtypes playback
    rawparse subparse typefindfunctions videoconvertscale videorate volume
    pango ogg opus theora vorbis alsa
    # good
    autodetect pulseaudio isomp4 matroska audioparsers id3demux apetag
    icydemux avi flv wavparse deinterlace videofilter alpha audiofx
    equalizer mpg123 vpx flac png jpeg multifile dv
    # bad (parsers and demuxers needed for H.264/H.265/AV1/TS sources)
    videoparsersbad mpegtsdemux pcapparse dvdspu
    # libav (FFmpeg decoders)
    libav
)
for p in "${GST_PLUGINS[@]}"; do
    f="$GST_SYS_PLUGINS/libgst$p.so"
    [[ -f "$f" ]] && cp -L "$f" "$GST_DST/" || echo "   (sin plugin $p)"
done
cp -L "$GST_SYS_SCANNER" "$GST_DST/"

# --------------------------------------------------------------- libraries ---
# Host-provided: glibc, GPU/driver stack, X11/xcb, font config, ALSA.
EXCLUDE='^(ld-linux.*|libc|libm|libmvec|libdl|libpthread|librt|libresolv|libutil|libanl|libBrokenLocale|libnsl|libGL|libGLX|libEGL|libGLESv2|libGLdispatch|libOpenGL|libgbm|libdrm|libvulkan|libX11|libX11-xcb|libxcb.*|libXau|libXdmcp|libfontconfig|libfreetype|libasound|libjack|libpipewire-0\.3)\.so'

log "Reuniendo librerías"
mkdir -p "$APPDIR/usr/lib"
mapfile -t ELFS < <(echo "$APPDIR/usr/bin/ghb-adw"; find "$GST_DST" -type f)
declare -A SEEN=()
for elf in "${ELFS[@]}"; do
    while read -r soname path; do
        [[ -z "$path" || "$path" == "not" ]] && { echo "   FALTA $soname ($elf)"; continue; }
        soname="${soname##*/}"
        [[ "$soname" =~ $EXCLUDE ]] && continue
        [[ -n "${SEEN[$soname]:-}" ]] && continue
        SEEN[$soname]=1
        cp -L "$path" "$APPDIR/usr/lib/$soname"
    done < <(ldd "$elf" | awk '/=>/ {print $1, $3}')
done
echo "   ${#SEEN[@]} librerías"

log "Ajustando RUNPATH"
patchelf --set-rpath '$ORIGIN/../lib' "$APPDIR/usr/bin/ghb-adw"
for f in "$APPDIR"/usr/lib/*.so*; do
    chmod u+w "$f"
    patchelf --set-rpath '$ORIGIN' "$f"
done
for f in "$GST_DST"/*; do
    chmod u+w "$f"
    patchelf --set-rpath '$ORIGIN/..' "$f"
done
strip --strip-unneeded "$APPDIR"/usr/lib/*.so* "$GST_DST"/*.so 2>/dev/null || true

# ------------------------------------------------------------- data files ----
log "Esquemas GSettings e íconos"
SCHEMAS="$APPDIR/usr/share/glib-2.0/schemas"
mkdir -p "$SCHEMAS"
cp /usr/share/glib-2.0/schemas/org.gtk.gtk4.*.gschema.xml "$SCHEMAS/"
glib-compile-schemas "$SCHEMAS"

ICONS="$APPDIR/usr/share/icons"
mkdir -p "$ICONS"
rsync -a --exclude cursors /usr/share/icons/Adwaita "$ICONS/"
cp /usr/share/icons/hicolor/index.theme "$ICONS/hicolor/"
gtk4-update-icon-cache -q -f -t "$ICONS/Adwaita" || true
gtk4-update-icon-cache -q -f -t "$ICONS/hicolor" || true

# ---------------------------------------------------------------- AppDir -----
log "AppRun y escritorio"
cp "$APPDIR/usr/share/applications/$APP_ID.desktop" "$APPDIR/"
cp "$APPDIR/usr/share/icons/hicolor/scalable/apps/$APP_ID.svg" "$APPDIR/"
ln -sf "$APP_ID.svg" "$APPDIR/.DirIcon"

cat > "$APPDIR/AppRun" <<'EOF'
#!/bin/sh
HERE="$(dirname "$(readlink -f "$0")")"
export XDG_DATA_DIRS="$HERE/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
export GSETTINGS_SCHEMA_DIR="$HERE/usr/share/glib-2.0/schemas"
export GST_PLUGIN_SYSTEM_PATH_1_0="$HERE/usr/lib/gstreamer-1.0"
export GST_PLUGIN_PATH_1_0=""
export GST_PLUGIN_SCANNER_1_0="$HERE/usr/lib/gstreamer-1.0/gst-plugin-scanner"
export GST_REGISTRY_1_0="${XDG_CACHE_HOME:-$HOME/.cache}/handbrake-adw/gstreamer-registry.bin"
# Host GIO modules (gvfs, dconf...) are built for the host GLib; skip them.
export GIO_MODULE_DIR="$HERE/usr/lib/gio/modules"
export TEXTDOMAINDIR="$HERE/usr/share/locale"
# VAAPI (AMD/Intel hardware encoding): the bundled libva must find the host's
# drivers (radeonsi, iHD, i965...), whose location differs between distros.
if [ -z "$LIBVA_DRIVERS_PATH" ]; then
    export LIBVA_DRIVERS_PATH="/usr/lib/x86_64-linux-gnu/dri:/usr/lib64/dri:/usr/lib/dri:/usr/local/lib/dri"
fi

# Desktop integration: the shell (GNOME, KDE...) finds the window's icon
# through a .desktop file named after the app id, so install one (and the
# icon) in the user's data dir, pointing at this AppImage. Refreshed whenever
# the AppImage moves. Opt out with HANDBRAKE_ADW_NO_INTEGRATE=1.
APP_ID=fr.handbrake.HandBrakeAdw
if [ -n "$APPIMAGE" ] && [ -z "$HANDBRAKE_ADW_NO_INTEGRATE" ]; then
    DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
    DESKTOP="$DATA/applications/$APP_ID.desktop"
    ICON="$DATA/icons/hicolor/scalable/apps/$APP_ID.svg"
    if ! grep -qF "Exec=\"$APPIMAGE\"" "$DESKTOP" 2>/dev/null || [ ! -f "$ICON" ]; then
        mkdir -p "$DATA/applications" "$(dirname "$ICON")"
        cp "$HERE/$APP_ID.svg" "$ICON"
        sed -e "s|^Exec=.*|Exec=\"$APPIMAGE\" %f|" \
            -e "s|^TryExec=.*||" \
            "$HERE/$APP_ID.desktop" > "$DESKTOP"
        command -v update-desktop-database >/dev/null && \
            update-desktop-database -q "$DATA/applications" 2>/dev/null
        command -v gtk-update-icon-cache >/dev/null && \
            gtk-update-icon-cache -q -t "$DATA/icons/hicolor" 2>/dev/null
    fi
fi

exec "$HERE/usr/bin/ghb-adw" "$@"
EOF
chmod +x "$APPDIR/AppRun"
mkdir -p "$APPDIR/usr/lib/gio/modules"

# --------------------------------------------------------------- squashfs ----
log "Creando AppImage"
mkdir -p "$DIST"
rm -f "$WORK/app.squashfs"
mksquashfs "$APPDIR" "$WORK/app.squashfs" -root-owned -noappend -comp zstd \
    -Xcompression-level 19 -b 1M -quiet
cat "$RUNTIME" "$WORK/app.squashfs" > "$OUT"
chmod +x "$OUT"
log "Listo: $OUT ($(du -h "$OUT" | cut -f1))"
