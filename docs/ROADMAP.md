# Roadmap

Pending work only. What is already done is in the [changelog](../CHANGELOG.md), and known limits are in [Limitations](LIMITACIONES.md).

## Next: validate against real Discord

On 2026-12-31 Discord closed the account that the owner used with Bloodycord. The exact reason is not known, so these checks are on hold until the owner decides whether to risk another account.

Sign-in, chat, profile pictures, server icons, stickers and GIFs worked with a real account before that. Still to check:

1. That a large server delivers live messages.
2. Sending files, stickers, GIFs and replies, GIF search, loading older messages and opening a direct message.
3. Typing notices, statuses, the member list, and changing your own status and custom status.
4. Friends and requests, blocking, profiles, private notes, saving the own profile (with and without Nitro), linked accounts and authorized apps.
5. Record the result in [QR_LOGIN.md](QR_LOGIN.md) and fix what fails.

## Discord features

- GIF favorites and search suggestions. Animated avatars and server icons.
- Paste or drop files into the chat, and save downloaded pictures on disk.
- Edit, delete and react to messages. Threads.
- Server nicknames in chat, members beyond the first 100, and Discord's unread state.
- Audio library and calls. The device menus of the bottom bar, the Voice & Video page, sounds and the soundboard wait for them.
- Switching accounts: the keyring keeps one session.
- Avatar decorations, profile effects, theme colors, name plates and server tags.
- Marking messages as read on Discord, and channels without access.
- Playing activity and Spotify.
- Gateway resume and compression.

## Interface

- Compare the window with the official client and record the result in [UI_PARITY.md](UI_PARITY.md).
- Color emoji inside the text field and real italics, which depend on what Blood's text engine supports.
- "About me" with soft wrapping, once Blood has a multiline field that draws its own text.
- Tray icon, global shortcuts through the desktop portal, `discord://` links, proxy and an update service.
- Plugins, after deciding on a sandbox and permissions.
- Run Yapfast beside Bloodycord and compare captures of the same screen.
- Remaining offline Markdown, media and forum flows.

## Checks and measurements

- Close button of the GNOME window decoration on Wayland.
- The portable package on real desktops: Fedora, Arch, openSUSE, KDE and NVIDIA. Containers already pass. [Current state](PAQUETES.md).
- Memory with a large account, startup time, and frame latency with long histories.

## Decisions pending

- Project license.
- Voice, video and calls are outside the current scope. They need a reviewed native library for WebRTC and audio.
