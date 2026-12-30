# Pending work

## Discord

- [x] QR sign-in, keyring storage and sign-out (verified against a local server).
- [x] Gateway connection, servers, channels, direct messages, friends and recent messages.
- [ ] **Next:** decide what to do about the CAPTCHA that Discord asks for at sign-in (see `docs/QR_LOGIN.md`).
- [ ] Load older messages, then threads, avatars, presence and the full member list.
- [ ] Gateway resume and compression. Measure memory with a large account.
- [x] Sending text messages and replies (not yet validated against real Discord).
- [ ] Check the GNOME Wayland close button.

## Other

- Compare the window with the official client and record the result in `docs/UI_PARITY.md`.
- Color emoji and italics, once Blood supports them.
- Avatars, server icons, attachments and embeds as images.
- Profile frame latency with large cached histories.
- Complete the remaining offline Markdown, media and forum flows.
- Record an explicit project license decision.
- See [the roadmap](docs/ROADMAP.md) and [limitations](docs/LIMITACIONES.md) for the next implementation milestones.
