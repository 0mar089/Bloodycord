# Changelog

## Unreleased

- The window has its own title bar and can be moved, resized, minimized and maximized. The power button is gone.
- The interface uses Yapfast's sizes, layout and default theme (Bonfire), with DM Sans and filled icons built in. Added the Yap theme.
- Profile pictures, server icons, images in chat, link previews, server emoji and stickers are downloaded and shown. A click opens an image at full size.
- Send images and other files, up to ten per message, and stickers.
- Emoji are drawn in color in messages and reactions. The picker has 1906 emoji with search, categories and recent ones, plus the server's own.
- Message times and dates use the local time zone.
- Send text messages and replies with a Discord account, load older messages and open a direct message from the friends list.
- Subscribe to the open server so large servers deliver live messages.
- Tested only against the loopback server.
- When Discord asks for a CAPTCHA at sign-in, the person completes it in their browser.
- Added a `.deb` package that installs the keyring tool and the other dependencies.

## v0.0.6-ui-parity

- Rebuilt the interface with Discord's measurements and colors: rail, channels, messages, members, composer, overlays, friends and settings.
- Added vector icons from Lucide.
- Added pixel scrolling, channel unread counts and direct message previews.
- Fixed letters being lost, or sent with the wrong message, when several keys arrived in one frame.

## v0.0.5-qr-login

- Added QR sign-in on Linux through the system OpenSSL, with the token in the desktop keyring.
- Added read-only sync of servers, channels, direct messages, friends and recent messages.
- The newest message stays fully visible when messages have different heights.
- Added a loopback server and `scripts/check-session.sh`. Not tested against Discord yet.

## v0.0.4-repo-organizado

- Grouped the application, UI, core, SQLite, mock events and platform code under `src/`.
- Separated tests, built-in theme data and translation catalogs.
- Added a build script, a headless CI workflow and an offscreen PNG smoke command.
- Kept the existing entry symbol and SQLite schema.

## v0.0.3-ui-alpha

- Added local chat, windowed history, drafts, profiles, themes and mock events to the offline UI.

## v0.0.2-alpha

- Added persistent SQLite caching and migrations.
