#!/bin/sh
# Prepares the Yapfast that Bloodycord is compared with. Ubuntu 24.04, no root: the packages are
# only unpacked under ~/.cache. Needs clang-19, libclang-19, cargo, git, curl, unzip and ffmpeg.
# Then: python3 tools/yapfast/reference.py start
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
ref=${YAPFAST_REFERENCE:-$HOME/.cache/bloodycord/yapfast}
# YAPFAST_COMMIT=e737dc7f25b36c34859d53de2b3e7563ae6c0cd8 is the one that the calls were ported from.
commit=${YAPFAST_COMMIT:-98f12cab8900c511b83dca69e79a438a44d301a8}
bun=95e57eecbe15d4570b0353bad0e9eee33656c8a4e533aee867781adbe2da701d
mkdir -p "$ref/debs" "$ref/root" "$ref/bun" "$ref/state"
cd "$ref"
root=$ref/root
libs=$root/usr/lib/x86_64-linux-gnu
if [ ! -x "$root/usr/bin/weston" ]; then
    (cd debs && apt-get download weston libweston-13-0 libweston-13-dev libneatvnc0 libaml0t64 \
        libfreerdp-server2-2t64 libturbojpeg protobuf-compiler libprotoc32t64 nasm)
    for deb in debs/*.deb; do dpkg-deb -x "$deb" root; done
fi
if [ ! -x bun/bun ]; then
    curl -fsSL -o bun.zip https://github.com/oven-sh/bun/releases/download/bun-v1.5.0/bun-linux-x64-baseline.zip
    echo "$bun  bun.zip" | sha256sum -c -
    unzip -qoj bun.zip -d bun
fi
[ -d yapfast ] || git clone "${YAPFAST_SOURCE:-https://github.com/yapfast/yapfast}" yapfast
git -C yapfast checkout -q "$commit"
# Weston's software renderer already gives upright captures.
sed -i "s/return \[\] if software else \['vflip'\]/return []/" yapfast/testing/ui_session.py
[ -e seat.so ] || clang-19 -shared -fPIC -O2 -o seat.so "$here/tools/yapfast/seat-weston13.c" \
    -I"$root/usr/include" -I"$root/usr/include/libweston-13" $(pkg-config --cflags pixman-1 xkbcommon wayland-server) \
    -L"$libs" -lweston-13
export PATH="$ref/bun:$root/usr/bin:$PATH" LD_LIBRARY_PATH="$libs:$libs/weston"
export PROTOC="$root/usr/bin/protoc" PROTOC_INCLUDE="$root/usr/include" LIBCLANG_PATH=/usr/lib/llvm-19/lib CC=clang-19 CXX=clang++-19
(cd yapfast && cargo build --locked --profile fast -p yapfast --bin yapfast)
cp yapfast/target/fast/yapfast yapfast-bin
echo "Ready in $ref"
