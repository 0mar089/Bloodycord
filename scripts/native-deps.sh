#!/usr/bin/env bash
# macOS: puts the libraries that Bloodycord links in native-deps, and libdave.dylib, which calls open, beside them.
# Needs Homebrew. Linux takes the same libraries from its packages, as the README says.
# Usage: scripts/native-deps.sh
set -euo pipefail
cd "$(dirname "$0")/.."
[ "$(uname)" = Darwin ] || { echo "On Linux, install the packages that the README names." >&2; exit 2; }
formulas=(opus libsodium speexdsp libpng jpeg-turbo webp)
for one in "${formulas[@]}"; do brew list --versions "$one" > /dev/null || brew install --quiet "$one"; done
rm -rf native-deps
mkdir -p native-deps/include native-deps/lib
for one in "${formulas[@]}"; do
    from=$(brew --prefix "$one")
    cp -RL "$from/include/." native-deps/include/
    # The static ones, so that the program runs on a Mac without Homebrew.
    cp "$from"/lib/*.a native-deps/lib/
done

# Discord's own build, from the same release as scripts/build-libdave.sh, checked against a fixed hash.
case $(uname -m) in
    arm64) build=macOS-ARM64 hash=111e46c61f2fa7ef23c7a2f7840330e59bcdb75e77728d2244536a031e601e02 ;;
    *) build=macOS-X64 hash=041140b9fe4059e777d512219f796d00c8a3e38e98eb14cd49c9c5804b64367a ;;
esac
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
curl --fail --silent --show-error --location -o "$work/dave.zip" \
    "https://github.com/discord/libdave/releases/download/v1.3.0%2Fcpp/libdave-$build-boringssl.zip"
echo "$hash  $work/dave.zip" | shasum -a 256 -c - > /dev/null
unzip -q "$work/dave.zip" -d "$work/dave"
mkdir -p native-deps/bin native-deps/licenses
cp "$work/dave/lib/libdave.dylib" native-deps/bin/
cp "$work"/dave/licenses/* native-deps/licenses/
echo "native-deps is ready. Put native-deps/bin/libdave.dylib beside the program."
