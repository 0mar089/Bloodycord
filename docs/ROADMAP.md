# Roadmap

Pending work only. What is already done is in the [changelog](../CHANGELOG.md), and known limits are in [Limitations](LIMITACIONES.md).

## Next: validate against real Discord

On 2026-12-31 Discord closed the account that the owner used with Bloodycord. The exact reason is not known, so these checks are on hold until the owner decides whether to risk another account.

Sign-in, chat, profile pictures, server icons, stickers and GIFs worked with a real account before that. Still to check:

1. That a large server delivers live messages.
2. Sending files, stickers, GIFs and replies, GIF search, loading older messages and opening a direct message.
3. Typing notices, statuses, the member list, and changing your own status and custom status.
4. Friends and requests, blocking, profiles, private notes, saving the own profile (with and without Nitro), linked accounts and authorized apps.
5. Editing, deleting, reacting, pinning, forwarding, read marks, locked channels and switching between two accounts.
6. Record the result in [QR_LOGIN.md](QR_LOGIN.md) and fix what fails.

## Discord features

- Threads, server events, creating and closing polls, who voted, bot buttons and lists, and the "View Reactions" window.
- Editing profile decorations, effects, frames and name styles. Neon and gradient names.
- Search on Discord, with a results panel.
- Notification settings, invites, channel management and leaving a server from its menu.
- Favorite emoji, stickers and GIFs from the account, sticker packs by name, and GIF search suggestions. Animated server icons.
- Paste or drop files into the chat, and save downloaded pictures on disk.
- Members beyond the first 100, and Discord's unread state.
- Audio library and calls. The device menus of the bottom bar, the Voice & Video page, sounds and the soundboard wait for them.
- Playing activity and Spotify.
- Gateway resume and compression.

## Interface

- Compare the window with the official client and record the result in [UI_PARITY.md](UI_PARITY.md).
- `discord://` links, proxy and an update service.
- Try the tray on KDE and GNOME panels, and the global shortcuts with a desktop that has the portal.
- What Yapfast has and Bloodycord does not yet: the floating profile editor, custom shortcuts, marketplace previews, the search filters popover, and plugins pages. [Differences](UI_PARITY.md).
- Color emoji inside the text field and right-to-left text, which depend on what Blood's text engine supports.
- Plugins, after deciding on a sandbox and permissions.
- Remaining offline Markdown, media and forum flows.

## Checks and measurements

- Close button of the GNOME window decoration on Wayland.
- The portable package on real desktops: Fedora, Arch, openSUSE, KDE and NVIDIA. Containers already pass. [Current state](PAQUETES.md).
- Memory with a large account, startup time, and frame latency with long histories.

## Decisions pending

- Voice, video and calls are outside the current scope. They need a reviewed native library for WebRTC and audio.
