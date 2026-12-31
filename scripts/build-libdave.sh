#!/usr/bin/env bash
# Builds libdave.so, Discord's own library for the end-to-end encryption that every call needs.
# Bloodycord opens it by name when a call starts. Without it calls say so, and everything else works.
# Usage: scripts/build-libdave.sh DIRECTORY [LICENSE_DIRECTORY]
#   Bloodycord looks next to its executable, in lib/ beside it, in ../lib/bloodycord/ and in the system's paths.
#   CHECK_SENDER=1 also builds the part of a voice server that scripts/check-voice.sh plays.
# Needs git, cmake, ninja, a C++20 compiler, OpenSSL's headers, nlohmann-json3-dev and, the first time, a network connection.
set -euo pipefail
[ $# -ge 1 ] || { echo "usage: $0 DIRECTORY [LICENSE_DIRECTORY]" >&2; exit 2; }
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(realpath -m "$1")
cache=${BLOODYCORD_CACHE:-$HOME/.cache/bloodycord}/dave
# libdave names the mlspp commit that it is made for. Git checks both, because the names are hashes of the content.
libdave=b5463c443df74db75a713c775b09a847621e6d62
mlspp=1cc50a124a3bc4e143a787ec934280dc70c1034d
built="$cache/$libdave"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fetch() {
    git init -q "$work/$1"
    git -C "$work/$1" fetch -q --depth 1 "https://github.com/$2" "$3"
    git -C "$work/$1" checkout -q FETCH_HEAD
}
quietly() { "$@" > "$work/log" 2>&1 || { tail -40 "$work/log" >&2; exit 1; }; }

if [ ! -f "$built/done" ] || { [ -n "${CHECK_SENDER:-}" ] && [ ! -f "$built/libsender.so" ]; }; then
    fetch libdave discord/libdave "$libdave"
    fetch mlspp cisco/mlspp "$mlspp"
    # Test programs of mlspp that need more libraries. libdave uses none of them.
    sed -i '/mls_ds\|mls_vectors/d' "$work/mlspp/lib/CMakeLists.txt"
    # The same names inside as Discord's build, so that nothing clashes with another mlspp.
    quietly cmake -S "$work/mlspp" -B "$work/mlspp/b" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DTESTING=OFF -DDISABLE_GREASE=ON -DMLS_CXX_NAMESPACE=mlspp -DCMAKE_INSTALL_PREFIX="$work/inst"
    quietly cmake --build "$work/mlspp/b" --target install
    quietly cmake -S "$work/libdave/cpp" -B "$work/libdave/b" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
        -DTESTING=OFF -DCMAKE_PREFIX_PATH="$work/inst"
    quietly cmake --build "$work/libdave/b" --target libdave
    mkdir -p "$built"
    install -m 644 "$(find "$work/libdave/b" -name libdave.so | head -1)" "$built/libdave.so"
    strip --strip-unneeded "$built/libdave.so"
    cp "$work/libdave/LICENSE" "$built/LICENSE.libdave"
    cp "$work/mlspp/LICENSE" "$built/LICENSE.mlspp"
    if [ -n "${CHECK_SENDER:-}" ]; then
        test="$work/libdave/cpp"
        quietly "${CXX:-c++}" -std=c++20 -O1 -fPIC -shared -o "$built/libsender.so" "$root/tools/voice_sender.cpp" "$test/test/external_sender.cpp" \
            -I"$test/test" -I"$test/src" -I"$test/includes" -I"$work/inst/include/mlspp" -L"$work/inst/lib" -lmlspp -lhpke -ltls_syntax -lbytes -lcrypto
    fi
    touch "$built/done"
fi
install -d -m 755 "$out"
install -m 644 "$built/libdave.so" "$out/libdave.so"
[ -z "${CHECK_SENDER:-}" ] || install -m 644 "$built/libsender.so" "$out/libsender.so"
if [ $# -ge 2 ]; then
    install -d -m 755 "$2"
    { printf 'libdave, MIT. Source: https://github.com/discord/libdave, commit %s\nBuilt by scripts/build-libdave.sh, without changes.\n\n' "$libdave"
      cat "$built/LICENSE.libdave"; } > "$2/libdave-MIT.txt"
    { printf 'mlspp, inside libdave.so, BSD 2-Clause. Source: https://github.com/cisco/mlspp, commit %s\nBuilt without its test programs.\n\n' "$mlspp"
      cat "$built/LICENSE.mlspp"; } > "$2/mlspp-BSD-2-Clause.txt"
fi
