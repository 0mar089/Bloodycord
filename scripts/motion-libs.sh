#!/usr/bin/env bash
# Prepares the libraries that play Lottie stickers and the videos of GIF links, for the packages.
# The program opens them by name and also works without them: those pictures then stay still.
# Usage: scripts/motion-libs.sh LIBRARY_DIRECTORY LICENSE_DIRECTORY
#   rlottie comes from the build system's own package, checked by apt.
#   FFmpeg is built with only its MP4 reader and H.264 decoder, from the source below.
# Needs apt, dpkg-dev, make, a C compiler and, the first time, a network connection.
set -euo pipefail
[ $# = 2 ] || { echo "usage: $0 LIBRARY_DIRECTORY LICENSE_DIRECTORY" >&2; exit 2; }
libs=$(realpath -m "$1") licenses=$(realpath -m "$2")
# Same major versions as the headers that src/platform/native/motion.inc is compiled with.
ffmpeg=ffmpeg-6.1.7
ffmpeg_sha=bda602e66efa78163a8c6d3280b984f75e680d6fe4d521761fa8d72c816e2e08
cache=${BLOODYCORD_CACHE:-$HOME/.cache/bloodycord}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
install -d -m 755 "$libs" "$licenses" "$cache"

built="$cache/$ffmpeg-h264"
if [ ! -f "$built/done" ]; then
    source="$cache/$ffmpeg.tar.xz"
    [ -f "$source" ] || { curl -fsS -o "$work/source" "https://ffmpeg.org/releases/$ffmpeg.tar.xz"; mv "$work/source" "$source"; }
    echo "$ffmpeg_sha  $source" | sha256sum -c --quiet || { echo "unexpected FFmpeg source: $source" >&2; exit 1; }
    tar -C "$work" -xf "$source"
    # Assembly needs nasm. Without it the small videos of GIF links still play in time.
    asm=--disable-x86asm
    command -v nasm >/dev/null && asm=
    (cd "$work/$ffmpeg"
        # shellcheck disable=SC2016
        ./configure --prefix=/usr $asm --enable-shared --disable-static --disable-autodetect --disable-everything \
            --disable-programs --disable-doc --disable-network --disable-avdevice --disable-avfilter --disable-swscale \
            --disable-swresample --disable-debug --enable-demuxer=mov --enable-decoder=h264 --enable-parser=h264 > "$work/log" 2>&1
        make -j"$(nproc)" >> "$work/log" 2>&1) || { tail -30 "$work/log" >&2; exit 1; }
    rm -rf "$built"; mkdir -p "$built"
    for lib in avutil avcodec avformat; do
        for file in "$work/$ffmpeg/lib$lib/lib$lib.so".[0-9]*; do install -m 644 "$(readlink -f "$file")" "$built/$(basename "$file")"; done
    done
    cp "$work/$ffmpeg/COPYING.LGPLv2.1" "$built/"
    touch "$built/done"
fi
install -m 644 "$built"/lib*.so.* "$libs/"
{ printf 'FFmpeg (%s), LGPL 2.1 or later. Source: https://ffmpeg.org/releases/%s.tar.xz\nBuilt by scripts/motion-libs.sh, without changes.\n\n' "$ffmpeg" "$ffmpeg"
  cat "$built/COPYING.LGPLv2.1"; } > "$licenses/FFmpeg-LGPL-2.1.txt"

rlottie=$(cd "$work" && apt-get download librlottie0-1 >&2 && echo librlottie0-1_*.deb)
dpkg-deb -x "$work/$rlottie" "$work/rlottie"
install -m 644 "$(find "$work/rlottie" -type f -name 'librlottie.so.0*')" "$libs/librlottie.so.0"
{ printf 'rlottie, from the package %s. Source: https://packages.ubuntu.com/source/noble/rlottie\n\n' "$rlottie"
  cat "$work/rlottie/usr/share/doc/librlottie0-1/copyright"; } > "$licenses/rlottie.txt"
chmod 644 "$licenses/FFmpeg-LGPL-2.1.txt" "$licenses/rlottie.txt"
