# Roadmap

Pending work only. What is already done is in the [changelog](../CHANGELOG.md), and known limits are in [Limitations](LIMITACIONES.md).

## Next: validate against real Discord

1. Repeat the QR sign-in with the owner's secondary account and complete the CAPTCHA page.
2. Check that servers and friends load, and that a large server delivers live messages.
3. Send a message and a reply, load older messages and open a direct message.
4. Record the result in [QR_LOGIN.md](QR_LOGIN.md) and fix what fails.

## Discord features

- Avatars, server icons, images, attachments and embeds.
- Edit, delete and react to messages. Threads.
- Presence, server nicknames, the full member list and Discord's unread state.
- Gateway resume and compression.

## Interface

- Compare the window with the official client and record the result in [UI_PARITY.md](UI_PARITY.md).
- Color emoji and italics, which depend on what Blood's text engine supports.
- Remaining offline Markdown, media and forum flows.

## Checks and measurements

- Close button of the GNOME window decoration on Wayland.
- Real installation of the `.deb`, and other distributions.
- Memory with a large account, startup time, and frame latency with long histories.

## Decisions pending

- Project license.
- Voice, video and calls are outside the current scope. They need a reviewed native library for WebRTC and audio.
