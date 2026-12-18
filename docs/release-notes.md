**HandBrake-Adw** is HandBrake with a modern GTK4 + libadwaita interface. Same engine, same presets, same features as HandBrake, with a new adaptive interface.

> Unofficial fork, not affiliated with or endorsed by the HandBrake Team. Report problems [here](https://github.com/CodigoCristo/HandBrake-Adw/issues), not to HandBrake.

![HandBrake-Adw](https://raw.githubusercontent.com/CodigoCristo/HandBrake-Adw/main/docs/screenshots/editor-dark.png)

### Highlights
- Adaptive libadwaita interface (desktop to phone widths), welcome screen with drag & drop
- Built-in video player and trim bar with thumbnails and chapter snapping
- Multiple clips: convert all of them with the same settings in one click
- "Change dimensions" switch to keep the source size exactly
- AMD and Intel hardware encoding on Linux via VAAPI (open drivers, no AMF needed); NVIDIA NVENC
- Full Spanish translation of the new interface

### Downloads
| File | How to install |
|---|---|
| `HandBrake-Adw-x86_64.AppImage` | Any recent Linux distro (glibc ≥ 2.41): `chmod +x HandBrake-Adw-x86_64.AppImage` and run it |
| `fr.handbrake.HandBrakeAdw-*.flatpak` | `flatpak install --user fr.handbrake.HandBrakeAdw-*.flatpak` (needs the Flathub GNOME 51 runtime) |
| `handbrake-adw-*.pkg.tar.zst` | Arch Linux: `sudo pacman -U handbrake-adw-*.pkg.tar.zst` |

HandBrake-Adw installs alongside the official HandBrake and shares its presets.
Checksums are in `SHA256SUMS.txt`.
