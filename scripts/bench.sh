#!/usr/bin/env sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
if [ -d "${HOME:-}/.blood/bin" ]; then PATH="$HOME/.blood/bin:$PATH"; fi
bench_dir=$(mktemp -d)
binary=${1:-"$bench_dir/bloodycord"}
pid=
trap 'if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; fi' EXIT

if [ "$#" -eq 0 ]; then
    "$root/scripts/build.sh" -o "$binary"
fi
printf 'Bloodycord benchmark %s\n' "$(date +%F)"
blood --version
BLOODYCORD_DATA_DIR="$bench_dir/data" "$binary" >"$bench_dir/window.log" 2>&1 &
pid=$!
sleep 2
if [ "$(uname -s)" != Linux ]; then
    printf 'RSS not measured: /proc is Linux-only; use the native profiler on this host.\n'
    exit 0
fi
if ! kill -0 "$pid" 2>/dev/null || [ ! -r "/proc/$pid/status" ]; then
    printf 'RSS not measured. See %s/window.log\n' "$bench_dir"
    exit 1
fi
printf 'Startup RSS sample at 2 s: '
awk '/^VmRSS:/ { print $2, $3 }' "/proc/$pid/status"
if [ -r "/proc/$pid/schedstat" ]; then
    start_cpu=$(awk '{ print $1 }' "/proc/$pid/schedstat")
    sleep 8
    if [ -r "/proc/$pid/schedstat" ]; then
        end_cpu=$(awk '{ print $1 }' "/proc/$pid/schedstat")
        awk -v start="$start_cpu" -v end="$end_cpu" 'BEGIN { printf "Idle CPU estimate over 8 s: %.3f%% of one logical core\n", (end - start) / 80000000 }'
    fi
fi
printf 'Logs and isolated cache: %s\n' "$bench_dir"
