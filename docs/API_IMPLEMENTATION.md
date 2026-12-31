# Handoff

Read this first if you are continuing the work. Update it in the same commit as each feature.

## Goal (from the owner)

QR sign-in, friends, servers, the data needed to use them, and chat over the Gateway.
Voice channels and private calls between two people, asked for on 2026-12-31. No video, screen sharing or group calls. One commit per feature, pushed as soon as it passes.

The [changelog](../CHANGELOG.md) has what each version contains and how it was checked. The [roadmap](ROADMAP.md) has the pending work.

## Already on `master` (do not rebuild)

QR sign-in, keyring, Gateway v9, servers, categories, channels, DMs, friends, last 50 messages,
live messages. See [QR_LOGIN.md](QR_LOGIN.md). The `feat/api-implementation` branch, already merged, added:

- [x] Send messages and replies (`POST /channels/{id}/messages`; the Gateway echoes them). Plain text only, never retried.
- [x] Subscribe to the open server (op 37), so large servers deliver live messages.
- [x] Load older messages (`?before=`). Reopening a channel goes back to the newest 50.
- [x] Open a DM with a friend (`POST /users/@me/channels`), from the Message button only.

Presence and typing are in `src/core/presence.blood` (decoding, member list), `src/core/own_status.blood` (the protobuf part of the settings),
`src/app/around.blood` (state, memory only) and `src/ui/account.blood` (account card):

- [x] `TYPING_START` lasts 10 s or until the message; the own notice is `POST /channels/{id}/typing`, at most every 8 s.
- [x] `PRESENCE_UPDATE`, `READY` presences and `GUILD_MEMBER_LIST_UPDATE` (op 37 with rows 0 to 99). List ids are a murmur3 hash of the channel's permissions.
- [x] Own status: `GET`/`PATCH /users/@me/settings-proto/1`, then op 3 at most every 4 s. A write returns the whole status part, with unknown fields; settings that cannot be read are never written.

Friends, profiles and settings are in `src/platform/social.blood` (requests), `src/core/profile.blood` (decoding), `src/app/people.blood`,
`src/app/profile.blood` and `src/app/options.blood` (state). The screens are listed in [UI_PARITY.md](UI_PARITY.md).
What people wear is in `src/core/cosmetics.blood` (decoding) and `src/app/stage.blood` (what the pointer is on, which alone moves). Their nickname, avatar and roles in each server are in `src/core/members.blood` and `Around.members`, memory only.

- [x] Every request is a `Command.Social` of the session worker, which is the only one with the token. Its answer comes back as `Notice.Social`, and the state changes only then.
- [x] Relationships, message requests, `GET /users/{id}/profile`, notes, `PATCH /users/@me` and `/users/@me/profile`, connections and `oauth2/tokens`.
- [x] A CAPTCHA answer becomes a message that sends the person to the official client.
- [x] A setting without an effect goes in `settings_catalog.blood` as `missing(name, why)`, never as a switch that does nothing.

- [x] Edit, delete, react, pin and forward messages, and read marks (`src/app/deeds.blood`, `src/app/unread.blood`, `src/ui/message_actions.blood`). The screen changes only when Discord answers, and a write is never repeated.
- [x] Several accounts (`src/app/accounts.blood`), with one keyring entry and one database each. One is connected at a time.
- [x] Voice calls ([VOZ.md](VOZ.md), in Spanish). Checked against a local voice server only; the manual test with real Discord is pending. Written on `feat/voice-calls`, not merged.
- [x] Tray, global shortcuts and streamer mode (`src/platform/desk.blood`, `src/ui/privacy.blood`). `tools/fake_desktop.py` stands in for the desktop, on a private bus only.

On 2026-12-31 Discord closed the account that the owner used with Bloodycord; the exact reason is not known. The new friends, profiles, settings, message actions and accounts are not confirmed on real Discord.

What is left, if the owner decides to risk another account, is a test on real Discord:
sign in, open a large server, look at its member list, change the own status, send a message and a reply, load older messages, open a DM.
`CHECK_MODES="sign-in people sign-out" scripts/check-session.sh` runs only the friends and profile round.
`python3 tools/fake_discord.py PORT DIR --long` serves two full pages of history to check scrolling.

## Rules

- `blood check` and `blood test` before each commit; `scripts/check-session.sh` for network changes.
- Token only in `src/platform/session.blood`; never in SQLite, logs or arguments.
- No `tls.Unaudited`. No automatic CAPTCHA solving: only the person completes it.
- Since `725c9c8` the app identifies to Discord as Firefox on Linux, in HTTP, WebSocket and the Gateway (`src/platform/tls_ws.blood`, `src/platform/gateway.blood`). It is still an unofficial client and accounts can be banned. Do not extend this or add other ways to look like another client.
- Bloodycord is GPL-3.0-or-later, like Yapfast, so interface code can be ported from it. Put a `Ported from Yapfast` note at the top of the file and add it to the table in [THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md). Do not take its name, its logo, or anything that identifies the program as another client.
- On 2026-12-30 the owner reported that sign-in, chat, profile pictures, server icons, stickers and GIFs work against real Discord. Sending files, stickers and GIFs, GIF search, live messages in large servers, typing, statuses and the member list are not confirmed there yet.

## Environment

Blood 0.0.28, `BLOOD_CC=clang-19` for check and test; the GPU build needs wgpu-native v29
(see the README). Without `libharfbuzz-dev` the build finishes but the window does not open.
The window can be tested without a screen in Xvfb with software Vulkan. `check-session.sh` needs python3-aiohttp, cryptography, gnome-keyring,
libsecret-tools and dbus. If a check run is interrupted, look for a leftover
`tools/fake_discord.py` process holding port 18801.
