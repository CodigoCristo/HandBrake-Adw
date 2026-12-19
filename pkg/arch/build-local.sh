#!/usr/bin/env bash
# Package the existing local Linux build (build/gtk) as an Arch package, without
# rebuilding HandBrake: dist/handbrake-adw-<ver>-1-x86_64.pkg.tar.zst
#
#   pkg/arch/build-local.sh [VERSION]
#
# For a clean build from source use pkg/arch/PKGBUILD (as the CI does).

set -euo pipefail

VERSION="${1:-1.0.0}"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="$REPO/build/arch-local"

ninja -C "$REPO/build/gtk" >/dev/null
rm -rf "$WORK"
mkdir -p "$WORK"
# Metadata (name, deps...) from the real PKGBUILD, package() from this build
sed -n '/^pkgname=/,/^options=/p' "$REPO/pkg/arch/PKGBUILD" \
    | sed "s/^pkgver=.*/pkgver=$VERSION/" > "$WORK/PKGBUILD"
cat >> "$WORK/PKGBUILD" <<EOF

package() {
    DESTDIR="\$pkgdir" meson install -C "$REPO/build/gtk" --no-rebuild >/dev/null
    # build/gtk is configured for /usr/local
    cp -a "\$pkgdir/usr/local/." "\$pkgdir/usr/"
    rm -rf "\$pkgdir/usr/local"
    install -Dm644 "$REPO/LICENSE" "\$pkgdir/usr/share/licenses/\$pkgname/LICENSE"
}
EOF
cd "$WORK"
PKGDEST="$REPO/dist" makepkg -f --nodeps
