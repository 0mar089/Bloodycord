#!/usr/bin/env bash
# Runs real calls against a loopback voice server, with made-up sound devices and Discord's own libdave.
# CHECK_SOUND=pipewire uses PipeWire and WirePlumber instead of PulseAudio.
# Needs python3 with aiohttp, cryptography and numpy, libopus, PulseAudio's daemon and tools, ffmpeg, and what
# scripts/build-libdave.sh needs. It never opens a real microphone nor reaches Discord.
# Usage: scripts/check-voice.sh [smooth|busy|network|home|sounds|server|direct|moves|failures|devices]...
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
CHECK_SENDER=1 scripts/build-libdave.sh "$work"
BLOOD_CC="${BLOOD_CC:-$root/scripts/wgpu-clang}" "${BLOOD:-blood}" build bloodycord.call_check.main -o "$work/check"
python3 tools/call_check.py "$work/check" "$work" "$work/rounds" "$@"
