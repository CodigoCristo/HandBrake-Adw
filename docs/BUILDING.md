# Building HandBrake-Adw

This guide explains how to build HandBrake-Adw by hand on **Linux** (native
build, AppImage, Arch package, Flatpak) and for **Windows** (portable `.exe` and
installer, cross-compiled from Linux). macOS is covered at the end.

The official releases are made this way:

| Platform | Built by |
|---|---|
| Linux (AppImage, Flatpak, Arch package), macOS | GitHub Actions (`.github/workflows/build.yml`) |
| Windows (portable `.exe`, installer) | By hand on Linux with `pkg/mingw/build-local.sh` |

HandBrake's build system downloads and compiles its own copies of FFmpeg, x264,
x265, SVT-AV1 and the other codec libraries ("contribs"), so the first build
takes a while (15–40 minutes depending on the machine) and needs an internet
connection. Later builds only recompile what changed.

- [Get the source](#get-the-source)
- [Linux](#linux)
  - [Dependencies](#dependencies)
  - [Build and run](#build-and-run)
  - [Rebuilding after changes](#rebuilding-after-changes)
  - [AppImage](#appimage)
  - [Arch Linux package](#arch-linux-package)
  - [Flatpak](#flatpak)
- [Windows](#windows)
  - [Requirements on the Linux machine](#requirements-on-the-linux-machine)
  - [Build the portable and the installer](#build-the-portable-and-the-installer)
  - [What the script does](#what-the-script-does)
  - [Testing on Windows](#testing-on-windows)
- [macOS](#macos)
- [Build options](#build-options)
- [Troubleshooting](#troubleshooting)

---

## Get the source

```bash
git clone https://github.com/CodigoCristo/HandBrake-Adw.git
cd HandBrake-Adw
```

Keep the full git history (do not use `--depth 1`): HandBrake reads its version
from the repository.

---

## Linux

HandBrake-Adw needs **GTK ≥ 4.14**, **libadwaita ≥ 1.7** and **GStreamer**
(for the built-in player), plus HandBrake's usual build tools. Current Arch,
Fedora, openSUSE Tumbleweed, Debian 13 and Ubuntu 25.04 or newer have
everything in their repositories.

### Dependencies

**Arch Linux / Manjaro / EndeavourOS**

```bash
sudo pacman -S --needed base-devel git cmake meson ninja nasm python autoconf \
    automake libtool m4 patch clang llvm gettext appstream desktop-file-utils \
    gtk4 libadwaita gstreamer gst-plugins-base gst-plugins-good gst-plugins-bad \
    gst-libav libass libvorbis opus speex libtheora lame x264 jansson libvpx \
    libva libdrm numactl bzip2 zlib xz libjpeg-turbo libxml2 fontconfig \
    freetype2 fribidi harfbuzz
```

**Debian 13 / Ubuntu 25.04 or newer**

```bash
sudo apt install autoconf automake build-essential cmake git libtool \
    libtool-bin m4 make meson nasm ninja-build patch pkg-config python3 tar \
    curl xz-utils bzip2 zlib1g-dev libbz2-dev liblzma-dev libnuma-dev \
    libjansson-dev libxml2-dev libass-dev libfontconfig-dev libfreetype-dev \
    libfribidi-dev libharfbuzz-dev libmp3lame-dev libogg-dev libopus-dev \
    libspeex-dev libtheora-dev libvorbis-dev libvpx-dev libx264-dev \
    libturbojpeg0-dev libsamplerate0-dev libva-dev libdrm-dev clang llvm \
    gettext appstream desktop-file-utils libglib2.0-dev libglib2.0-dev-bin \
    libgtk-4-dev libgtk-4-bin libadwaita-1-dev libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev gstreamer1.0-plugins-base \
    gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-libav
```

This is the same list the CI uses for the AppImage (Debian 13 container).

Optional: with Rust's `cargo` and `cargo-c` installed, `configure` also enables
**libdovi** (Dolby Vision metadata). Without them it is simply left out.

### Build and run

```bash
./configure --enable-gtk --launch-jobs=0 --launch
./build/gtk/src/ghb-adw
```

- `--launch` starts the build right after configuring; `--launch-jobs=0` uses
  all CPU cores.
- The program can be run straight from the build folder; translations are found
  there too.
- To install it system-wide (`/usr/local` by default):
  `sudo meson install -C build/gtk`. For a different prefix add
  `--prefix=/usr` to `configure`.

HandBrake-Adw installs alongside the official HandBrake: it uses its own binary
(`ghb-adw`), application id (`fr.handbrake.HandBrakeAdw`) and translation
domain (`ghb-adw`). Presets and preferences are shared with HandBrake's GTK app
(`~/.config/ghb`).

### Rebuilding after changes

If only the interface (`gtk/`) changed, rebuild just that part:

```bash
ninja -C build/gtk
```

After changes in `libhb/`, `contrib/` or `make/`, run `make -C build`. To start
over, delete `build/` and configure again.

### AppImage

After the build above:

```bash
gtk/appimage/build-appimage.sh
```

Output: `dist/HandBrake-Adw-x86_64.AppImage`. It bundles GTK, libadwaita,
GStreamer and the player plugins, the translations and the Adwaita icons; it
uses the system's glibc and graphics drivers (Mesa, NVIDIA, Vulkan/OpenGL).

The script needs `patchelf`, `squashfs-tools` (`mksquashfs`), `rsync` and
`curl` (it downloads the official AppImage type 2 runtime when no other
AppImage is available to take it from).

An AppImage only runs on systems with a glibc at least as new as the one it was
built with. Build it on an older distribution (the CI uses Debian 13, glibc
2.41) so it runs on more systems.

### Arch Linux package

From source, the same way the CI does it (clones the `v<pkgver>` tag):

```bash
cd pkg/arch
makepkg -si
```

Or package the build you already have, without compiling again:

```bash
pkg/arch/build-local.sh 1.0.0
sudo pacman -U dist/handbrake-adw-1.0.0-1-x86_64.pkg.tar.zst
```

### Flatpak

Needs `flatpak`, `flatpak-builder` and the GNOME 51 SDK from Flathub:

```bash
flatpak install flathub org.gnome.Platform//51 org.gnome.Sdk//51 \
    org.freedesktop.Sdk.Extension.llvm22//26.08 \
    org.freedesktop.Sdk.Extension.rust-stable//26.08
./configure --flatpak --enable-qsv --enable-vce --enable-nvdec --enable-libdovi
make -C build pkg.create.gui.flatpak
flatpak install --user build/pkg/flatpak/fr.handbrake.HandBrakeAdw-*.flatpak
```

The optional Intel Media SDK (QSV) plugin is built with
`make -C build pkg.create.plugins.flatpak`.

---

## Windows

The Windows packages are **cross-compiled on Linux**; no Windows machine or
Visual Studio is needed to build them (only to test them).

- **libhb** (the encoding engine) and its codec libraries are built with
  HandBrake's own mingw-w64 UCRT toolchain, exactly as upstream HandBrake does.
- **GTK 4, libadwaita and GStreamer** come prebuilt from
  [MSYS2](https://www.msys2.org/)'s UCRT64 repository (same UCRT ABI).
- Everything is collected into a folder and packed with **NSIS** into a
  single-file portable `.exe` and an installer.

The commands below were written for Arch Linux; the same works on Debian or
Ubuntu with the equivalent packages.

### Requirements on the Linux machine

Everything from [Linux → Dependencies](#dependencies), plus:

```bash
# Arch (nsis is in the AUR)
sudo pacman -S --needed zstd zip rsync curl python
yay -S nsis

# Debian / Ubuntu
sudo apt install zstd zip rsync curl python3 nsis yasm pax gzip
```

`glib-compile-schemas` (GLib) and `gtk4-update-icon-cache` (GTK 4) are also
used; they come with the Linux GTK packages listed above.

Disk space: about 2 GB for the toolchain and the MSYS2 libraries (kept in
`~/.cache/handbrake-adw-win`) plus 3–4 GB for the build folder.

### Build the portable and the installer

```bash
pkg/mingw/build-local.sh 1.0.0
```

The argument is the version written in the file names and in the installer.
When it finishes, `dist/` contains:

| File | What it is |
|---|---|
| `HandBrake-Adw-1.0.0-x86_64-Win_Portable.exe` | Single-file portable: double click and it runs, nothing is installed |
| `HandBrake-Adw-1.0.0-x86_64-Win_Setup.exe` | Installer (Start menu and desktop shortcuts, uninstaller) |
| `HandBrake-Adw/` | The unpacked program folder (`HandBrake-Adw.exe`, DLLs, `share/`, `lib/`) |

The command-line version is built too: `build.win/HandBrakeCLI.exe`.

Running the script again only rebuilds what changed; after a change in
`gtk/`, a rebuild takes a few minutes.

### What the script does

`pkg/mingw/build-local.sh` repeats the steps that used to run in the CI:

1. **Toolchain.** Downloads HandBrake's mingw-w64 12.0.0 UCRT toolchain from
   [HandBrake-toolchains](https://github.com/HandBrake/HandBrake-toolchains/releases),
   checks its SHA-1 and unpacks it into `~/.cache/handbrake-adw-win/toolchain`.
2. **GTK libraries.** `pkg/mingw/msys2-sysroot.py` reads the MSYS2 UCRT64
   package database, resolves the dependencies of gtk4, libadwaita, gstreamer,
   gst-plugins-base/good/bad, gst-libav, libxml2, adwaita-icon-theme and librsvg,
   downloads them into `~/.cache/handbrake-adw-win/msys2` and rewrites their
   pkg-config files to point there. Run it again to update the libraries:

   ```bash
   MSYS2_ENV=ucrt64 python3 pkg/mingw/msys2-sysroot.py ~/.cache/handbrake-adw-win/msys2 \
       gtk4 libadwaita gstreamer gst-plugins-base gst-plugins-good gst-plugins-bad \
       gst-libav libxml2 adwaita-icon-theme librsvg
   ```

3. **libhb and HandBrakeCLI.** Configures `build.win/` with
   `./configure --cross=x86_64-w64-mingw32 --enable-gtk --enable-qsv --enable-vce --enable-nvenc --enable-nvdec`
   and builds `libhb.build test.build`.
4. **Interface.** Builds `ghb-adw.exe` against the MSYS2 GTK libraries
   (`make -C build.win gtk.build`). Before that it removes HandBrake's own
   copies of harfbuzz, freetype, zlib… from the pkg-config search, removes
   MSYS2's C++ runtime import libraries and its static archives, so GTK links
   through its DLLs and libhb keeps its static codecs.
5. **Packaging.** `pkg/mingw/bundle-gtk.sh`:
   - copies `HandBrake-Adw.exe` and every DLL it needs (found by walking the
     imports with `objdump`) to the top of the folder;
   - adds the GStreamer plugins used by the player (including `gio`, which GTK's
     player needs to read files), `gst-plugin-scanner.exe`, GLib's spawn
     helpers, the gdk-pixbuf SVG loader, GSettings schemas, the Adwaita icons
     and the GTK/libadwaita translations;
   - builds the portable (`pkg/mingw/handbrake-adw-portable.nsi`, with the
     loading screen `pkg/mingw/splash.bmp`) and the installer
     (`pkg/mingw/handbrake-adw.nsi`) with `makensis`.

The executable has the HandBrake-Adw icon and version information from
`gtk/src/ghb-adw.rc`.

### Testing on Windows

Copy the two `.exe` files to a Windows 10/11 (64-bit) machine.

- **Portable:** the first run unpacks the program into
  `%LOCALAPPDATA%\HandBrake-Adw\<version>-<build>` (a loading screen with the
  logo is shown meanwhile) and starts it; later runs start it directly. Each
  new build uses its own folder and removes the older ones.
- **Installer:** installs into `C:\Program Files\HandBrake-Adw`.

Before testing a new build, uninstall the previous one and delete
`%LOCALAPPDATA%\HandBrake-Adw` (it also holds GStreamer's plugin cache).

Logs: every run writes `%LOCALAPPDATA%\ghb\Activity.log.<number>`. The built-in
player reports what it is doing in lines that start with `Player:`. To see the
messages live, open a terminal in the program folder and run:

```bat
HandBrake-Adw.exe --console
```

---

## macOS

Built natively on a Mac (the CI uses an Apple Silicon `macos-15` runner) with
GTK, libadwaita and GStreamer from [Homebrew](https://brew.sh/):

```bash
brew install autoconf automake libtool nasm meson ninja cmake pkgconf gettext \
    gtk4 libadwaita gstreamer librsvg adwaita-icon-theme dylibbundler libxml2 \
    rsync cargo-c
export PKG_CONFIG_PATH="$(brew --prefix libxml2)/lib/pkgconfig:$(brew --prefix)/lib/pkgconfig"
./configure --disable-xcode --enable-gtk --launch-jobs=0 --launch
pkg/darwin-adw/bundle-app.sh 1.0.0
```

Output in `dist/`: `HandBrake-Adw.app`, a `.dmg` and a portable `.zip`. The app
is ad-hoc signed only (no Apple Developer ID); the first time, open it with
right click → Open, or run `xattr -dr com.apple.quarantine HandBrake-Adw.app`.

Intel Macs are not built: Homebrew no longer has prebuilt GTK for them.

---

## Build options

Useful `./configure` options (see `./configure --help` for all of them):

| Option | Effect |
|---|---|
| `--enable-gtk` | Build the HandBrake-Adw interface (default on Linux) |
| `--enable-vaapi` / `--disable-vaapi` | AMD/Intel hardware encoding on Linux (on by default) |
| `--enable-nvenc` / `--enable-nvdec` | NVIDIA hardware encoding / decoding |
| `--enable-qsv` | Intel Quick Sync (Windows, Flatpak) |
| `--enable-vce` | AMD AMF (Windows; on Linux it needs AMD's proprietary runtime) |
| `--enable-libdovi` | Dolby Vision metadata (needs Rust and cargo-c) |
| `--flatpak` | Build for the Flatpak package |
| `--cross=x86_64-w64-mingw32` | Cross-compile for Windows |
| `--build=DIR` | Use another build folder (e.g. `build.win`) |
| `--prefix=DIR` | Install prefix |

---

## Troubleshooting

- **`Dependency gtk4/libadwaita-1 found: NO`**: the distribution's GTK or
  libadwaita is too old (GTK ≥ 4.14 and libadwaita ≥ 1.7 are needed) or the
  `-dev`/`-devel` packages are missing.
- **The first build stops while downloading a contrib**: it was a network
  error; run the same command again, it continues where it stopped.
- **The window crashes with NVIDIA drivers**: HandBrake-Adw already uses GTK's
  OpenGL renderer on Linux and macOS because the Vulkan renderer crashed with
  NVIDIA. To try another renderer: `GSK_RENDERER=vulkan ./build/gtk/src/ghb-adw`.
- **Windows: only still images, no ▶ in the preview**: the player could not
  start. Delete `%LOCALAPPDATA%\HandBrake-Adw`, try again and look at the
  `Player:` lines in the activity log.
- **Windows: `makensis: command not found`**: install NSIS (`yay -S nsis` on
  Arch, `sudo apt install nsis` on Debian/Ubuntu).
