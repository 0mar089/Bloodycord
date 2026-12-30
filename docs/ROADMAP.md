# Roadmap

Pending work only. What is already done is in the [changelog](../CHANGELOG.md), and known limits are in [Limitations](LIMITACIONES.md).

## Next: validate against real Discord

Sign-in, chat, profile pictures, server icons, stickers and GIFs work with a real account. Still to check:

1. That a large server delivers live messages.
2. Sending files, stickers, GIFs and replies, GIF search, loading older messages and opening a direct message.
3. Typing notices, statuses, the member list, and changing your own status and custom status.
4. Record the result in [QR_LOGIN.md](QR_LOGIN.md) and fix what fails.

## Discord features

- GIF favorites and search suggestions. Animated avatars and server icons.
- Paste or drop files into the chat, and save downloaded pictures on disk.
- Edit, delete and react to messages. Threads.
- Server nicknames in chat, members beyond the first 100, and Discord's unread state.
- Microphone and headphone menus of the user panel (with calls), profile banners and badges, and switching accounts.
- Gateway resume and compression.

## Interface

- Compare the window with the official client and record the result in [UI_PARITY.md](UI_PARITY.md).
- Color emoji inside the text field and real italics, which depend on what Blood's text engine supports.
- Remaining offline Markdown, media and forum flows.

## Checks and measurements

- Close button of the GNOME window decoration on Wayland.
- The portable package on real desktops: Fedora, Arch, openSUSE, KDE and NVIDIA. Containers already pass. [Current state](PAQUETES.md).
- Memory with a large account, startup time, and frame latency with long histories.

## Decisions pending

- Project license.
- Voice, video and calls are outside the current scope. They need a reviewed native library for WebRTC and audio.
