#!/usr/bin/env bash
# Build the Windows (x86_64) packages of HandBrake-Adw on this Linux machine,
# with the same steps as the GitHub Actions job, to test before pushing.
#
#   pkg/mingw/build-local.sh [VERSION]
#
# Downloads (once) HandBrake's mingw-w64 UCRT toolchain and the MSYS2 GTK4 /
# libadwaita / GStreamer packages into ~/.cache/handbrake-adw-win, builds into
# build.win/ and writes dist/HandBrake-Adw-<ver>-x86_64-Win_GUI.{zip,exe}.

set -euo pipefail

VERSION="${1:-1.0.0}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
CACHE="$HOME/.cache/handbrake-adw-win"
TC=mingw-w64-toolchain-12.0.0-ucrt-linux-x86_64
TOOLBIN="$CACHE/toolchain/$TC/mingw-w64-x86_64/bin"
SYSROOT="$CACHE/msys2"
export MSYS2_ENV=ucrt64
export BUILD="$REPO/build.win"

cd "$REPO"
if [[ ! -x "$TOOLBIN/x86_64-w64-mingw32-gcc" ]]; then
    mkdir -p "$CACHE/toolchain"
    curl -fsSL --retry 5 -o "$CACHE/$TC.tar.gz" \
        "https://github.com/HandBrake/HandBrake-toolchains/releases/download/1.0/$TC.tar.gz"
    echo "43abbe33e79d273da2cd102fe45e196b56b5bc92  $CACHE/$TC.tar.gz" | sha1sum -c -
    tar xf "$CACHE/$TC.tar.gz" -C "$CACHE/toolchain" && rm "$CACHE/$TC.tar.gz"
fi
if [[ ! -d "$SYSROOT/ucrt64/lib" ]]; then
    python3 -I pkg/mingw/msys2-sysroot.py "$SYSROOT" gtk4 libadwaita gstreamer \
        gst-plugins-base gst-plugins-good gst-plugins-bad gst-libav libxml2 adwaita-icon-theme librsvg
fi
export PATH="$TOOLBIN:$PATH"

if [[ ! -f "$BUILD/GNUmakefile" ]]; then
    ./configure --cross=x86_64-w64-mingw32 --build=build.win --enable-gtk \
        --enable-qsv --enable-vce --enable-nvenc --enable-nvdec --launch-jobs=0
fi
make -C "$BUILD" -j"$(nproc)" libhb.build test.build

# GTK links against MSYS2's text/compression libraries and its DLLs, with the
# toolchain's C++ runtime (same as .github/workflows/build.yml).
for n in harfbuzz harfbuzz-subset harfbuzz-icu harfbuzz-cairo harfbuzz-gobject \
         freetype2 fribidi zlib bzip2 liblzma libpng libpng16 libxml-2.0 \
         fontconfig expat libiconv; do
    rm -f "$BUILD/contrib/lib/pkgconfig/$n.pc"
done
rm -f "$SYSROOT"/ucrt64/lib/lib{c++,unwind,stdc++,gcc_s}*.a
for a in "$SYSROOT"/ucrt64/lib/*.a; do
    case "$a" in *.dll.a) continue ;; esac
    [[ -f "${a%.a}.dll.a" ]] && rm -f "$a"
done
PKG_CONFIG_LIBDIR="$BUILD/contrib/lib/pkgconfig:$SYSROOT/ucrt64/lib/pkgconfig" \
PKG_CONFIG_PATH= make -C "$BUILD" gtk.build

pkg/mingw/bundle-gtk.sh "$SYSROOT" "$TOOLBIN" "$VERSION"
