# HandBrake-Adw

**HandBrake with a modern GTK4 + libadwaita interface.**

HandBrake-Adw is a redesign of HandBrake's Linux (GTK) frontend following the GNOME Human
Interface Guidelines. The encoding engine (`libhb`), presets and every feature of the
original GTK app are unchanged: only the interface is new.

> **Unofficial project.** HandBrake-Adw is an independent fork. It is **not affiliated with,
> endorsed by, or supported by the HandBrake Team**. Please do not report HandBrake-Adw
> issues to the HandBrake project; use [this repository's issues](https://github.com/CodigoCristo/HandBrake-Adw/issues)
> instead. "HandBrake" and the HandBrake logo belong to their respective owners and are used
> here only to identify the software this fork is based on. The long-term goal is to offer
> this work upstream.

| Welcome | Editor (dark) | Editor (light) |
|---|---|---|
| ![Welcome screen](docs/screenshots/welcome.png) | ![Editor, dark](docs/screenshots/editor-dark.png) | ![Editor, light](docs/screenshots/editor-light.png) |

## What's new

- **Adaptive layout** built with `AdwApplicationWindow`, `AdwOverlaySplitView`, `AdwNavigationView`
  and `AdwBreakpoint`: works from wide desktop windows down to phone-sized widths.
- **Welcome screen** with drag & drop, "Add videos", "Folder" and "Disc".
- **Built-in player** (GTK + GStreamer) and a **trim bar** with thumbnails, chapter names
  and handles that snap to chapters.
- **Multiple clips**: a clip list with per-clip removal, and "All clips / Only this one" to
  convert every clip with the same settings in one click ("Convert N clips").
- **Settings as boxed lists**: Save (name, format by extension, folder), and Dimensions,
  Video, Filters, Audio, Subtitles, Chapters and Tags pages, each with a one-line summary.
- **Dimensions switch**: keep the source size/aspect exactly, or open the full
  resolution, cropping and padding options.
- Inline audio and subtitle track editors (no more dialogs), light/dark style via
  `AdwStyleManager`, toasts instead of message boxes.
- **AMD and Intel hardware encoding on Linux through VAAPI** (H.264, H.265, AV1, VP8, VP9)
  with the open Mesa/Intel drivers, enabled by default. NVIDIA NVENC as before.
- Complete Spanish translation of the new interface.

Technical notes and the full change log (in Spanish) are in
[`gtk/HANDBRAKE-ADW.md`](gtk/HANDBRAKE-ADW.md).

## Download

Get the latest build from [Releases](https://github.com/CodigoCristo/HandBrake-Adw/releases):

| Platform | Package |
|---|---|
| Windows | `HandBrake-Adw-<ver>-x86_64-Win_Portable.exe`: double click and it runs, nothing installed |
| Windows | `HandBrake-Adw-<ver>-x86_64-Win_Setup.exe`: installer |
| macOS (Apple Silicon) | `HandBrake-Adw-<ver>-arm64.dmg` |
| Linux (any distro) | `HandBrake-Adw-<ver>-x86_64.AppImage`: make it executable and run it |
| Linux (Flatpak) | `HandBrake-Adw-<ver>-x86_64.flatpak`: `flatpak install --user <file>` |
| Arch Linux | `handbrake-adw-<ver>-1-x86_64.pkg.tar.zst`: `sudo pacman -U <file>` |

HandBrake-Adw installs side by side with the official HandBrake: it uses its own binary
(`ghb-adw`), app id (`fr.handbrake.HandBrakeAdw`) and translation domain, and shares
presets and preferences with HandBrake's GTK app (`~/.config/ghb`).

## Building from source

See **[docs/BUILDING.md](docs/BUILDING.md)** for step-by-step instructions:

- **Linux**: dependencies for Arch and Debian/Ubuntu, native build, AppImage, Arch
  package and Flatpak.
- **Windows**: portable `.exe` and installer, cross-compiled from Linux with one script.
- **macOS**: native build with Homebrew.

Quick start on Linux (GTK ≥ 4.14, libadwaita ≥ 1.7 and GStreamer):

```bash
./configure --enable-gtk --launch-jobs=0 --launch
./build/gtk/src/ghb-adw
```

## License

GPL-2.0, like HandBrake. See [LICENSE](LICENSE) and [COPYING](COPYING).

---

## About HandBrake (upstream README)

### HandBrake [![macOS Build](https://github.com/HandBrake/HandBrake/workflows/macOS%20build/badge.svg)](https://github.com/HandBrake/HandBrake/actions?query=workflow%3A%22macOS+build%22) [![Windows Build](https://github.com/HandBrake/HandBrake/workflows/Windows%20Build/badge.svg)](https://github.com/HandBrake/HandBrake/actions?query=workflow%3A%22Windows+Build%22) [![Linux Build](https://github.com/HandBrake/HandBrake/workflows/Linux%20Build/badge.svg)](https://github.com/HandBrake/HandBrake/actions?query=workflow%3A%22Linux+Build%22)


HandBrake is an open-source video transcoder available for Linux, Mac, and Windows, licensed under the [GNU General Public License (GPL) Version 2](LICENSE).

HandBrake takes videos you already have and makes new ones that work on your mobile phone, tablet, TV media player, game console, computer, or web browser—nearly anything that supports modern video formats.

HandBrake works with most common video files and formats, including ones created by consumer and professional video cameras, mobile devices such as phones and tablets, game and computer screen recordings, and DVD and Blu-ray discs. HandBrake leverages tools such as FFmpeg, x264, and x265, SVT-AV1 to create new MP4, MKV or WebM video files from these *Sources*.

For information on downloading, building/installing, and using HandBrake, see the official [HandBrake Documentation](https://handbrake.fr/docs).

## Community Support

For information on HandBrake's community support channels, please see [Community Support](https://handbrake.fr/docs/en/latest/help/community-support.html).

Please familiarise yourself with our [code of conduct](https://github.com/HandBrake/HandBrake/blob/master/CODE_OF_CONDUCT.md).

## Contributing

We welcome most contributions. While it is our goal to allow everyone to contribute, contributions not meeting the project's goals or standards may be rejected.

Please read our [guide to contributing](https://handbrake.fr/docs/en/latest/contributing/contribute.html). This will provide you with all the information you need to start contributing to the project. 

## Translations

We are now accepting translations via  [Transifex](https://explore.transifex.com/HandBrakeProject/) 

Please read our [Translations Guide](https://github.com/HandBrake/HandBrake/blob/master/TRANSLATION.markdown) and follow the instructions if you are interested in joining the translation effort.


## Additional Information

[Application / Project Information](https://github.com/HandBrake/HandBrake/wiki/Application-Information)  
[Authors](AUTHORS.markdown)  
[License](LICENSE)  
[News](NEWS.markdown)  

## Special Thanks

To all those who have contributed! [Thanks](THANKS.markdown)
