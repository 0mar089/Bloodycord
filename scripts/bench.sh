#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PATH="$HOME/.blood/bin:$PATH"

echo "Bloodycord benchmark $(date -u +%F)"
echo "Blood: $(blood --version)"
echo "Building..."
blood build -o "$ROOT/bloodycord-bench" >/tmp/bloodycord-build.log 2>&1 || {
    echo "build failed; see /tmp/bloodycord-build.log"
    exit 1
}

"$ROOT/bloodycord-bench" >/tmp/bloodycord-run.log 2>&1 &
PID=$!
sleep 1
if [ -r "/proc/$PID/status" ]; then
    RSS=$(awk '/VmRSS:/ {print $2 " " $3}' "/proc/$PID/status")
    echo "RSS after 1s: $RSS"
    kill "$PID" 2>/dev/null || true
else
    echo "RSS: no medido: wgpu-native v29 ausente"
fi
wait "$PID" 2>/dev/null || true
echo "CPU idle: no medido"
echo "Logs: /tmp/bloodycord-run.log"
