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

if command -v timeout >/dev/null 2>&1; then
    timeout 10 "$ROOT/bloodycord-bench" >/tmp/bloodycord-run.log 2>&1 || true
else
    "$ROOT/bloodycord-bench" >/tmp/bloodycord-run.log 2>&1 || true
fi

echo "RSS: no medido de forma válida si el proceso terminó antes de 10s"
echo "CPU idle: no medido"
echo "Logs: /tmp/bloodycord-run.log"
