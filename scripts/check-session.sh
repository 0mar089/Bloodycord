#!/usr/bin/env bash
# Runs the real sign-in, resume and sign-out code against a loopback server.
# Needs python3 with aiohttp and cryptography, curl, secret-tool, gnome-keyring and dbus-run-session.
# It uses a throwaway home and D-Bus session, so your own keyring is never touched.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
if [ "${1:-}" != --inside ]; then
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    BLOOD_CC="${BLOOD_CC:-$root/scripts/wgpu-clang}" "${BLOOD:-blood}" build bloodycord.session_check.main -o "$work/check"
    dbus-run-session -- "$0" --inside "$work"
    exit
fi
work=$2
export HOME="$work/home" XDG_RUNTIME_DIR="$work/run" XDG_DATA_HOME="$work/data"
mkdir -p "$HOME" "$XDG_RUNTIME_DIR" "$XDG_DATA_HOME"
chmod 700 "$XDG_RUNTIME_DIR"
printf 'test' | gnome-keyring-daemon --unlock --components=secrets >/dev/null 2>&1
# Stands in for the browser and the person: the fake server accepts a fixed answer, not a real CAPTCHA.
mkdir -p "$work/bin"
cat >"$work/bin/xdg-open" <<'BROWSER'
#!/bin/sh
[ "$(curl -s -o /dev/null -w '%{http_code}' "${1%/*}/")" = 404 ] || exit 1
curl -s "$1" | grep -q fake-sitekey || exit 1
curl -s --data-binary answer-from-the-page "$1"
BROWSER
chmod +x "$work/bin/xdg-open"
export PATH="$work/bin:$PATH"
port=18801
round() {
    flags=$1; shift
    # shellcheck disable=SC2086
    python3 tools/fake_discord.py "$port" "$work/$port" $flags >"$work/server.log" 2>&1 &
    server=$!
    trap 'kill "$server" 2>/dev/null || true' EXIT
    for _ in $(seq 50); do curl -sk "https://localhost:$port/stats" >/dev/null && break; sleep 0.1; done
    for mode in "$@"; do
        echo "== $mode $flags"
        timeout 40 "$work/check" "$port" "$work/$port/ca.pem" "$mode"
    done
    if [ -z "$flags" ]; then
        # The open server must have been subscribed to.
        curl -sk "https://localhost:$port/stats" | grep -q '"watched": \["2000000000000000001"'
    fi
    kill "$server"; wait "$server" 2>/dev/null || true
    port=$((port + 1))
}
round "" sign-in resume dm older send sign-out
[ -z "$(secret-tool lookup application bloodycord kind session || true)" ]
round --captcha sign-in sign-out
round --captcha-refused untrusted
round --bad-fingerprint untrusted
round --revoked untrusted
echo "session checks passed"
