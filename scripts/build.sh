#!/usr/bin/env sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ -d "${HOME:-}/.blood/bin" ]; then
    PATH="$HOME/.blood/bin:$PATH"
fi

case "$(uname -s)" in
    Linux)
        # Linux's pkg/ui renderer needs the project-local wgpu-native v29
        # wrapper. Keep BLOOD_CC overridable for CI and contributors.
        export BLOOD_CC="${BLOOD_CC:-$root/scripts/wgpu-clang}"
        ;;
    Darwin)
        # Blood's macOS UI backend uses the system Clang/Xcode toolchain.
        export BLOOD_CC="${BLOOD_CC:-clang}"
        ;;
    MINGW*|MSYS*|CYGWIN*)
        printf '%s\n' "Use scripts/build.ps1 from PowerShell on Windows." >&2
        exit 2
        ;;
    *)
        printf 'Unsupported host OS: %s\n' "$(uname -s)" >&2
        exit 2
        ;;
esac
cd "$root"

if [ "$#" -eq 0 ]; then
    set -- -o bloodycord
fi

exec blood build "$@"
