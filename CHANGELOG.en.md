# Changelog

[Summary](CHANGELOG.md) · [Español](CHANGELOG.es.md) · [简体中文](CHANGELOG.zh-CN.md)

## Unreleased (`master`)

**Discord account (Linux only)**

- QR sign-in, with the token in the system keyring and never in SQLite.
- Servers, categories, channels, direct messages, friends and the latest 50 messages per channel.
- Live messages over the Gateway, including a subscription to the open server so that large servers deliver them.
- Send text messages and replies, load older messages and open a direct message from the friends list.
- If Discord asks for a CAPTCHA, the person completes it in their browser. Bloodycord never solves it.

**Interface**

- Rail, channels, messages, members, composer, friends, settings and dialogs rebuilt with Discord's measurements and colors.
- Vector icons, pixel scrolling, unread counts and direct message previews.
- Fixed letters being lost when several keys arrived in one frame, and the newest message being cut off.

**Packaging and platforms**

- `.deb` package that declares every dependency, including the keyring tool.
- Build scripts for Linux, macOS and Windows. The macOS CI job is started by hand.
- README in English, Spanish and Chinese.

**Verification**

- `blood check`, 26 of 26 tests and `scripts/check-session.sh` against a local server, with stand-ins for the browser and `secret-tool`.
- First test with real Discord on 2026-12-30: the phone approved the QR code, and Discord then asked for a CAPTCHA. The CAPTCHA page was added afterwards.
- **Not tested against real Discord:** whether it accepts the CAPTCHA answer, and everything after sign-in.
- The `.deb` was checked with a simulated installation on Ubuntu 24.04, not a real one.

## v0.0.5-ui-parity · 2026-12-30

- Bonfire became the default palette, with the system font and Yapfast-style dimensions.
- Folding channel sidebar, message actions on hover and profile cards.
- The window closes correctly from inside the application.
- Updated to Blood 0.0.27.
- **Verification:** `blood check`, 12 of 12 tests, GPU build and a real window in Xvfb. The GNOME close button on Wayland was not checked.

## v0.0.4-repo-organizado · 2026-12-29

- Application, interface, core, storage and platform code grouped under `src/`, with separate folders for tests, themes and translations.
- Build script, automatic checks on GitHub and a command that renders the interface to a PNG.
- No new features for the user.
- **Verification:** `blood check`, 11 of 11 tests, GPU build and PNG render.

## v0.0.3-ui-alpha · 2026-12-29

- Offline interface: navigation, chat, search, drafts, direct messages, friends, profiles and settings, with sample data.
- 21 themes that change live and navigation in 12 languages.
- Preferences and local history stored in SQLite.
- **Verification:** 11 of 11 tests and a real window in Xvfb. In one sample, memory was about 124.5 MiB after 2 s, above the 30 MB goal, and idle CPU was 0.043% of one core. [Conditions](docs/BENCHMARKS.md).

## v0.0.2-alpha · 2026-12-29

- SQLite cache on disk with versioned migrations, loaded before the interface.
- **Verification:** 2 of 2 tests. The window could not be opened yet because `wgpu-native v29` was missing.

## v0.0.1-alpha · 2026-12-29

- First native interface that compiles: servers, channels, messages and members.
- Initial architecture, limitations and roadmap documents.
- **Verification:** `blood check` and build. There were no tests, and the window could not be opened.
