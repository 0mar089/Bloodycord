#!/usr/bin/env sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PATH="$HOME/.blood/bin:$PATH"
export BLOOD_CC="${BLOOD_CC:-$root/scripts/wgpu-clang}"
cd "$root"

if [ "$#" -eq 0 ]; then
    set -- -o bloodycord
fi

exec blood build "$@"
