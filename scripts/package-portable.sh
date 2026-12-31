#!/usr/bin/env bash
# Builds Bloodycord with its libraries inside, for Linux systems other than the one it was built on:
#   bloodycord-VERSION-x86_64.tar.gz   a folder to unpack and run
#   bloodycord-VERSION-x86_64.AppImage a single file, when the AppImage runtime is available
# Usage: scripts/package-portable.sh [OUTPUT_DIRECTORY]   (default: target/)
# Build on Debian or Ubuntu with the GPU build requirements, libglib2.0-dev, libsecret-tools and squashfs-tools.
# The libraries come from the build system, so its glibc decides the oldest system the result runs on.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
out=$(realpath -m "${1:-$root/target}")
runtime=${APPIMAGE_RUNTIME:-$HOME/.cache/bloodycord/appimage-runtime-20251108-x86_64}
runtime_url=https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64
runtime_sha=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
[ "$(uname -m)" = x86_64 ] || { echo "only x86-64 is supported" >&2; exit 1; }

# Part of every glibc system, or unusable from another one.
system='^(linux-vdso|ld-linux-x86-64|libc|libm|libdl|libpthread|librt|libresolv|libutil)\.so'
# Also loaded by the graphics drivers, which may need a newer copy than ours.
shared='^(libwayland-client|libxcb|libxcb-randr|libXau|libXdmcp|libbsd|libmd|libgcc_s|libstdc\+\+|libexpat|libz|libffi|libvulkan)\.so'

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=$(sed -n 's/^ *version: "\([0-9.]*\).*/\1/p' package.blood | head -1)
version="$base-alpha.$(git rev-list --count HEAD)"
name="bloodycord-$version-x86_64"
app="$work/$name"
install -d -m 755 "$app/bin" "$app/lib/shared" "$app/libexec" "$app/tools" "$app/licenses" "$out"

# DT_RPATH, unlike RUNPATH, also applies to the libraries that our libraries load.
BLOODYCORD_RUNPATH="\$ORIGIN/../lib" BLOODYCORD_RPATH=1 BLOOD_CC="$root/scripts/wgpu-clang" \
    "${BLOOD:-blood}" build -o "$app/bin/bloodycord" >/dev/null
readelf -d "$app/bin/bloodycord" | grep -q '(RPATH).*ORIGIN/../lib' || { echo "the build ignored the library path" >&2; exit 1; }
# shellcheck disable=SC2046
"${CC:-clang}" -std=gnu11 -O2 -Wall -Wextra packaging/portable/portal.c -o "$app/libexec/portal" $(pkg-config --cflags --libs gio-2.0)
install -m 755 "$(command -v secret-tool)" "$app/libexec/secret-tool"

# Opened by name while the program runs, so ldd does not list them.
"$root/scripts/motion-libs.sh" "$app/lib" "$app/licenses"
"$root/scripts/build-libdave.sh" "$app/lib" "$app/licenses"

vulkan=$(LC_ALL=C /sbin/ldconfig -p | sed -n 's/.*libvulkan\.so\.1 (libc6,x86-64.*=> //p' | head -1)
[ -n "$vulkan" ] || { echo "libvulkan.so.1 not found" >&2; exit 1; }
: > "$work/packages"
note() { # The package that owns a file, whose license has to travel with it.
    local real owner
    real=$(readlink -f "$1")
    owner=$(dpkg -S "$real" 2>/dev/null || dpkg -S "${real#/usr}" 2>/dev/null) || return 1
    owner=${owner%%:*}
    cp "/usr/share/doc/$owner/copyright" "$app/licenses/$owner.txt"
    # shellcheck disable=SC2016
    dpkg-query -W -f '${binary:Package} ${Version} (source ${source:Package} ${source:Version})\n' "$owner" | grep -v ':i386' >> "$work/packages"
}
{ for file in "$app/bin/bloodycord" "$app/libexec/portal" "$app/libexec/secret-tool" "$app/lib/librlottie.so.0" "$app/lib/libdave.so" "$vulkan"; do
      ldd "$file"
  done | awk '/not found/ { print "missing " $1 > "/dev/stderr"; exit 1 } $2 == "=>" { print $1, $3 }'
  echo "libvulkan.so.1 $vulkan"; } | sort -u > "$work/libraries"
while read -r lib path; do
    [[ $lib =~ $system ]] && continue
    if [[ $lib =~ $shared ]]; then dir=lib/shared; else dir=lib; fi
    install -m 644 "$(readlink -f "$path")" "$app/$dir/$lib"
    note "$path" || [ "$lib" = libwgpu_native.so ] || { echo "no license found for $path" >&2; exit 1; }
done < "$work/libraries"
note "$(command -v secret-tool)"
sort -u "$work/packages" > "$app/licenses/packages.txt"
cp LICENSE "$app/licenses/bloodycord.txt"
cp THIRD-PARTY-NOTICES.md packaging/wgpu-native-LICENSE packaging/licenses/* "$app/licenses/"
# Licenses that Debian's files refer to instead of repeating.
for text in $(grep -rhoE '/usr/share/common-licenses/[A-Za-z0-9.+-]+[A-Za-z0-9]' "$app/licenses" | sort -u); do
    [ -f "$text" ] && cp -L "$text" "$app/licenses/$(basename "$text")"
done

glibc=$(find "$app" -type f \( -name '*.so*' -o -path '*/bin/*' -o -path '*/libexec/*' \) -exec objdump -T {} + 2>/dev/null \
    | grep -oE 'GLIBC_2\.[0-9]+' | sort -Vu | tail -1 | sed 's/GLIBC_//')
fill() { sed -e "s/@GLIBC@/$glibc/g" -e "s/@VERSION@/$version/g" "packaging/portable/$1" > "$2"; }
fill bloodycord "$app/bloodycord"
fill README.txt "$app/README.txt"
install -m 644 packaging/portable/fonts.conf "$app/fonts.conf"
install -D -m 644 -t "$app/fonts" assets/fonts/DMSans-Regular.ttf assets/fonts/DMSans-Bold.ttf
install -m 755 packaging/portable/secret-tool "$app/tools/secret-tool"
install -m 755 packaging/portable/portal "$app/tools/zenity"
install -m 755 packaging/portable/portal "$app/tools/xdg-open"
chmod 755 "$app/bloodycord"
install -m 644 packaging/bloodycord.desktop assets/bloodycord-icon.svg "$app/"
mv "$app/bloodycord-icon.svg" "$app/bloodycord.svg"

tar -C "$work" --owner=0 --group=0 --sort=name -czf "$out/$name.tar.gz" "$name"
echo "$out/$name.tar.gz (glibc $glibc or later)"

if [ ! -f "$runtime" ]; then
    echo "AppImage skipped: save $runtime_url as $runtime" >&2
    exit
fi
echo "$runtime_sha  $runtime" | sha256sum -c --quiet || { echo "unexpected AppImage runtime" >&2; exit 1; }
cp packaging/portable/type2-runtime-LICENSE "$app/licenses/"
ln -s bloodycord "$app/AppRun"
ln -s bloodycord.svg "$app/.DirIcon"
mksquashfs "$app" "$work/image" -root-owned -noappend -comp zstd -quiet -no-progress
cat "$runtime" "$work/image" > "$work/$name.AppImage"
install -m 755 "$work/$name.AppImage" "$out/$name.AppImage"
echo "$out/$name.AppImage"
