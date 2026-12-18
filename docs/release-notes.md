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
| File | Platform |
|---|---|
| `HandBrake-Adw-<ver>-x86_64-Win_GUI.exe` / `-arm64-Win_GUI.exe` | Windows installer (Start menu and desktop shortcuts) |
| `HandBrake-Adw-<ver>-x86_64-Win_GUI.zip` / `-arm64-Win_GUI.zip` | Windows portable: unzip and run `bin\ghb-adw.exe` |
| `HandBrakeCLI-Adw-<ver>-win-*.zip`, `LibHB-Adw-<ver>-win-*.zip` | Windows command line and library |
| `HandBrake-Adw-<ver>-arm64.dmg` / `-x86_64.dmg` | macOS (Apple Silicon / Intel). Not notarized: right click > Open the first time |
| `HandBrake-Adw-<ver>-*-mac-portable.zip`, `HandBrakeCLI-Adw-<ver>-*.dmg` | macOS portable app and command line |
| `HandBrake-Adw-<ver>-x86_64.AppImage` | Any recent Linux distro (glibc ≥ 2.41): `chmod +x` and run |
| `HandBrake-Adw-<ver>-x86_64.flatpak` | `flatpak install --user <file>` (Flathub GNOME 51 runtime) |
| `HandBrake-Adw.Plugin.IntelMediaSDK-<ver>-x86_64.flatpak` | Optional Intel QSV plugin for the Flatpak |
| `handbrake-adw-<ver>-1-x86_64.pkg.tar.zst` | Arch Linux: `sudo pacman -U <file>` |
| `HandBrake-Adw-<ver>-source.tar.bz2` | Source code |

HandBrake-Adw installs alongside the official HandBrake and shares its presets.
Checksums are in `SHA256SUMS.txt`; every file has a GitHub build provenance attestation (`gh attestation verify <file> -R CodigoCristo/HandBrake-Adw`).
