#!/usr/bin/env bash
# Runs the real sign-in, resume and sign-out code against a loopback server.
# Needs python3 with aiohttp and cryptography, curl, secret-tool, gnome-keyring and dbus-run-session.
# CHECK_MODES="sign-in people sign-out" runs only those rounds, without the checks that need all of them.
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
python3 - "$work/photo.png" <<'PHOTO'
import struct, sys, zlib
part = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
rows = b"".join(b"\0" + bytes((x * y) % 251 for x in range(1200)) for y in range(300))
open(sys.argv[1], "wb").write(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", 400, 300, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b""))
PHOTO
export BLOODYCORD_CHECK_FILE="$work/photo.png"
# No account's session may be left in the keyring.
no_sessions() {
    [ -z "$(secret-tool search --all application bloodycord 2>/dev/null)" ]
}
# Each round has its own port and server, so rounds that never save a session can run together.
round() (
    port=$1 flags=$2; shift 2
    # shellcheck disable=SC2086
    python3 tools/fake_discord.py "$port" "$work/$port" $flags >"$work/server-$port.log" 2>&1 &
    server=$!
    trap 'kill "$server" 2>/dev/null || true' EXIT
    for _ in $(seq 50); do curl -sk "https://localhost:$port/stats" >/dev/null && break; sleep 0.1; done
    for mode in "$@"; do
        echo "== $mode $flags"
        timeout 40 "$work/check" "$port" "$work/$port/ca.pem" "$mode"
    done
    # What was written while another account was on its way must not have left.
    case $flags in *--two*) curl -sk "https://localhost:$port/stats" | grep -q '"sent": 0' ;; esac
    if [ -z "$flags" ] && [ -z "${CHECK_MODES:-}" ]; then
        # The open server must have been subscribed to.
        curl -sk "https://localhost:$port/stats" | grep -q '"watched": \["2000000000000000001"'
        # The status went to the settings and to the Gateway, and the typing notice to its channel.
        curl -sk "https://localhost:$port/stats" | python3 -c '
import json, sys
s = json.load(sys.stdin)
last = s["presence"][-1]
assert last["status"] == "dnd" and last["activities"][0]["state"] == "busy", s["presence"]
assert s["presence"][0]["status"] == "idle" and len(s["changes"]) == 2
assert s["typing"] == ["3000000000000000002"], s["typing"]'
        # Friendships, the note, the profile and the linked accounts, in the order in which they were asked for.
        curl -sk "https://localhost:$port/stats" | python3 -c '
import hashlib, json, sys
seen = json.load(sys.stdin)["people"]
photo = "sha256:" + hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest()
mara, me = "1000000000000000002", "/users/@me"
expected = [["POST", me + "/relationships", {"username": name, "discriminator": None}] for name in ("captcha", "nobody", "vera")] + [
    ["PUT", f"{me}/notes/{mara}", {"note": "Owes me \"coffee\""}], ["PUT", f"{me}/relationships/{mara}", {"type": 2}], ["DELETE", f"{me}/relationships/{mara}", {}],
    ["PATCH", me, {"global_name": "Omar \"O\"", "avatar": photo}], ["PATCH", me + "/profile", {"bio": "Before\nSecond"}],
    ["PATCH", me + "/connections/github/77", {"visibility": 0}], ["DELETE", "/oauth2/tokens/88", {}], ["DELETE", me + "/connections/github/77", {}]]
assert seen == expected, seen' "$work/photo.png"
        # Each change to a message once, in order. Read marks may come in between.
        curl -sk "https://localhost:$port/stats" | python3 -c '
import json, sys
seen = json.load(sys.stdin)["deeds"]
at = "/channels/3000000000000000002/messages/"
marks = [d for d in seen if d[1].endswith("/ack") or d[1].endswith("ack-bulk")]
assert any(d[2].get("manual") is True and d[2]["mention_count"] == 0 for d in marks if d[1].endswith("/ack")), marks
react = lambda verb, emoji: [verb, f"{at}MESSAGE/reactions/{emoji}/@me", None]
expected = [["PATCH", at + "MESSAGE", {"content": "Edited <:spark:6000000000000000001>"}], react("PUT", "\U0001f44d"), react("PUT", "spark:6000000000000000001"), react("DELETE", "\U0001f44d"),
    react("PUT", "\U0001f525"), ["PUT", at + "pins/MESSAGE", None], ["POST", "/channels/4000000000000000001/messages", {"forward": True, "content": ""}], ["DELETE", at + "MESSAGE", None]]
assert [d for d in seen if d not in marks] == expected, seen'
        # The server got the same bytes that are on disk.
        curl -sk "https://localhost:$port/stats" | grep -q "$(sha256sum "$work/photo.png" | cut -d' ' -f1)"
    fi
)
if [ -n "${CHECK_MODES:-}" ]; then
    # shellcheck disable=SC2086
    round 18801 "${CHECK_FLAGS:-}" $CHECK_MODES
    echo "chosen checks passed"
    exit
fi
round 18803 --captcha-refused untrusted >"$work/refused.log" 2>&1 & refused=$!
round 18804 --bad-fingerprint untrusted >"$work/fingerprint.log" 2>&1 & fingerprint=$!
# These use the keyring, so they go one after another.
round 18801 "" sign-in resume dm older send upload sticker gif status people deeds sign-out
no_sessions
# An older version had one entry for one account. It moves to an entry of its own, and signs out from there.
printf 'fake.session.token' | secret-tool store --label="Bloodycord session" application bloodycord kind session
round 18806 --older legacy
[ -z "$(secret-tool lookup application bloodycord kind session || true)" ]
[ "$(secret-tool lookup application bloodycord kind account account 1000000000000000001)" = fake.session.token ]
round 18807 --older sign-out
round 18808 "--two --scan=0.2" accounts
round 18802 --captcha sign-in sign-out
round 18805 --revoked untrusted
failed=0
wait "$refused" || failed=1
wait "$fingerprint" || failed=1
cat "$work/refused.log" "$work/fingerprint.log"
[ "$failed" = 0 ]
echo "session checks passed"
