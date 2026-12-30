# Changelog

## Unreleased

- Send text messages and replies with a Discord account. Tested only against the loopback server.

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
