#!/usr/bin/env bash
# Builds a .deb that installs Bloodycord together with everything it needs to run.
# Usage: scripts/package-deb.sh [OUTPUT_DIRECTORY]   (default: target/)
# Needs the GPU build requirements plus dpkg-dev.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
out=$(realpath -m "${1:-$root/target}")
wgpu=${WGPU_NATIVE_LIB:-/usr/local/lib/libwgpu_native.so}
[ -f "$wgpu" ] || { echo "wgpu-native v29 not found: $wgpu" >&2; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
pkg="$work/bloodycord"
lib=usr/lib/bloodycord
install -d -m 755 "$pkg/DEBIAN" "$pkg/usr/bin" "$pkg/$lib" "$out"

# The program looks for the bundled renderer next to itself before /usr/local/lib.
BLOODYCORD_RUNPATH="\$ORIGIN/../lib/bloodycord" BLOOD_CC="$root/scripts/wgpu-clang" \
    "${BLOOD:-blood}" build -o "$work/program"
readelf -d "$work/program" | grep -q 'RUNPATH.*ORIGIN/../lib/bloodycord' || {
    echo "the build ignored the library path" >&2; exit 1; }
install -m 755 "$work/program" "$pkg/usr/bin/bloodycord"
install -m 644 "$wgpu" "$pkg/$lib/libwgpu_native.so"
"$root/scripts/motion-libs.sh" "$pkg/$lib" "$work/motion-licenses"
"$root/scripts/build-libdave.sh" "$pkg/$lib" "$work/motion-licenses"
install -D -m 644 packaging/bloodycord.desktop "$pkg/usr/share/applications/bloodycord.desktop"
install -D -m 644 assets/bloodycord-icon.svg "$pkg/usr/share/icons/hicolor/scalable/apps/bloodycord.svg"
doc="$pkg/usr/share/doc/bloodycord"
install -d -m 755 "$doc"
{ cat LICENSE; printf '\n'; cat THIRD-PARTY-NOTICES.md; printf '\n## wgpu-native license\n\n'; cat packaging/wgpu-native-LICENSE; for f in packaging/licenses/* "$work"/motion-licenses/*; do printf '\n## %s\n\n' "$(basename "$f" .txt)"; cat "$f"; done; } > "$doc/copyright"
chmod 644 "$doc/copyright"

# Library packages come from the binaries. secret-tool and zenity are run as programs, and
# Vulkan is loaded at run time, so dpkg-shlibdeps cannot see them.
mkdir "$work/debian"
printf 'Source: bloodycord\n\nPackage: bloodycord\nArchitecture: any\n' > "$work/debian/control"
libs=$(cd "$work" && dpkg-shlibdeps -O -l"$pkg/$lib" "$pkg/usr/bin/bloodycord" "$pkg/$lib/libwgpu_native.so" "$pkg/$lib/librlottie.so.0" "$pkg/$lib/libdave.so" | sed -n 's/^shlibs:Depends=//p')
[ -n "$libs" ] || { echo "could not work out the library packages" >&2; exit 1; }

base=$(sed -n 's/^ *version: "\([0-9.]*\).*/\1/p' package.blood | head -1)
version="$base~alpha.$(git rev-list --count HEAD)"
arch=$(dpkg --print-architecture)
cat > "$pkg/DEBIAN/control" <<C
Package: bloodycord
Version: $version
Architecture: $arch
Maintainer: 0mar089 <0mar089@users.noreply.github.com>
Section: net
Priority: optional
Installed-Size: $(du -sk "$pkg/usr" | cut -f1)
Depends: $libs, libsecret-tools, libsystemd0, zenity, libvulkan1
Recommends: gnome-keyring, mesa-vulkan-drivers | vulkan-icd
Homepage: https://github.com/0mar089/Bloodycord
Description: Native Discord client written in Blood
 Unofficial alpha client. Discord does not allow unofficial clients and may
 suspend the account.
C
file="$out/bloodycord_${version}_$arch.deb"
dpkg-deb --root-owner-group --build "$pkg" "$file" >/dev/null
echo "$file"
