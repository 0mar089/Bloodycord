# Handoff

Read this first if you are continuing the work. Update it in the same commit as each feature.

## Goal (from the owner)

QR sign-in, friends, servers, the data needed to use them, and chat over the Gateway.
No voice, video or calls. One commit per feature, pushed as soon as it passes.

The [changelog](../CHANGELOG.md) has what each version contains and how it was checked. The [roadmap](ROADMAP.md) has the pending work.

## Already on `master` (do not rebuild)

QR sign-in, keyring, Gateway v9, servers, categories, channels, DMs, friends, last 50 messages,
live messages. See [QR_LOGIN.md](QR_LOGIN.md). The `feat/api-implementation` branch, already merged, added:

- [x] Send messages and replies (`POST /channels/{id}/messages`; the Gateway echoes them). Plain text only, never retried.
- [x] Subscribe to the open server (op 37), so large servers deliver live messages.
- [x] Load older messages (`?before=`). Reopening a channel goes back to the newest 50.
- [x] Open a DM with a friend (`POST /users/@me/channels`), from the Message button only.

What is left is the owner's test with a real secondary account:
sign in, open a large server, send a message and a reply, load older messages, open a DM.
`python3 tools/fake_discord.py PORT DIR --long` serves two full pages of history to check scrolling.

## Rules

- `blood check` and `blood test` before each commit; `scripts/check-session.sh` for network changes.
- Token only in `src/platform/session.blood`; never in SQLite, logs or arguments.
- No `tls.Unaudited`. No automatic CAPTCHA solving: only the person completes it.
- Identify as Bloodycord. Do not imitate the official client to avoid detection.
- Yapfast is GPL-3.0: use it for protocol facts, do not copy its code.
- Against real Discord, sign-in reached a CAPTCHA (2026-12-30, see [QR_LOGIN.md](QR_LOGIN.md)). The page to complete it, and everything after it, has not run there yet. Say so until the owner reports a result.

## Environment

Blood 0.0.27, `BLOOD_CC=clang-19` for check and test; the GPU build needs wgpu-native v29
(see the README). Without `libharfbuzz-dev` the build finishes but the window does not open.
The window can be tested without a screen in Xvfb with software Vulkan. `check-session.sh` needs python3-aiohttp, cryptography, gnome-keyring,
libsecret-tools and dbus. If a check run is interrupted, look for a leftover
`tools/fake_discord.py` process holding port 18801.
