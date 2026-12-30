# Offline desktop UI

The GPU build opens a native Blood window backed by a local SQLite database. It shares the general navigation pattern of [Yapfast 0.5.0](https://github.com/yapfast/yapfast/releases/tag/v0.5.0), [0.5.1](https://github.com/yapfast/yapfast/releases/tag/v0.5.1) and the [0.6 nightly](https://github.com/yapfast/yapfast/releases/tag/v0.6.0-nightly.20261222.32). Bonfire is the default palette. Saved theme choices remain active, and Ember and Bloodstone are available in the theme gallery.

| Area | Available in this build |
| --- | --- |
| Window | Server rail, back and forward, independently scrolling navigation, channel groups, status, member search and activity, inbox |
| Local chat | Windowed history, grouping, spoilers, formatted runs, search and pagination, pins, replies, forward, edit/delete own messages, reactions and unread marker |
| Composer | Per-channel drafts, preview, simple suggestions, sample emoji/GIF/sticker pickers, filename preview and optional Zenity chooser |
| People | Local DMs and groups, friend filters, sample requests, profiles, notes, nicknames and ignore |
| Servers | Create local server, text channel, forum and thread, follow/unfollow channels, preview an invite and RSVP to the demo event |
| Settings | Fourteen pages, live theme and language selection, keybinds, persisted control values and local diagnostics |

Open Home for the people views. Choose **workbench** for a sample poll and a forum-style local channel. Right-click a channel to edit its local settings. Hover a message to reveal its action button. You can also reach the button with Tab or right-click the message. Alt-click opens a cached preview. On the rail, right-click for folder actions, middle-click to clear the server's unread marker and drag a server vertically to swap positions. Dragging right moves it into the local folder.

Settings → Advanced starts the simulated event stream and displays the process RSS, CPU sample, database file size, loaded message count and time to initialize the cache. See [Limitations](LIMITACIONES.md) for scope.

## Startup

The native window opens on a Discord account linking screen. It shows a sign-in QR code on request and offers **Continue offline** to open the existing SQLite workspace. The startup screen is available in English and Spanish. `--headless-render PATH --frames 2 --welcome` captures the startup screen, while `--headless-render PATH --frames 2` captures the workspace.

The startup and preview layout is based on [Yapfast's v0.5.1 sign-in screen](https://github.com/yapfast/yapfast/blob/v0.5.1/crates/yapfast-iced/src/signin.rs). The QR shown by the official Discord clients signs in a Discord session. Discord documents [desktop QR login](https://support.discord.com/hc/en-us/articles/360039213771-QR-Code-Login-FAQ) and a separate [OAuth device authorization flow for the Social SDK](https://docs.discord.com/developers/discord-social-sdk/development-guides/account-linking-on-consoles). Bloodycord implements the first one. See [QR sign-in](QR_LOGIN.md).

## Conversation layout reference

This revision follows the main desktop conversation from Yapfast v0.5.1. The source walkthrough covered window composition, the channel header, sidebar rows, server rail, account strip, timeline grouping, member roster, composer, and theme settings. [Yapfast desktop source at v0.5.1](https://github.com/yapfast/yapfast/tree/v0.5.1/crates/yapfast-iced/src)

| Area | Bloodycord implementation |
| --- | --- |
| Window | A single channel header with search, pins, members, inbox and an overflow menu. The account controls sit at the base of the sidebar. |
| Dimensions | 72 px server rail with 48 px tiles, 240 px side panels, 34 px folded channel strip, 48 px header, and 44 px composer input. Channel rows are 32 px and DM avatars are 24 px. |
| Timeline | An opening note, UTC date separators, consecutive messages grouped by author, 8 px vertical message padding, 40 px avatars, a 16 px gap and hover actions. A fresh workspace includes an original sample conversation. |
| Composer | One input bar for attachments, formatting, GIFs, stickers, emoji and send. Formatting controls open on demand. |
| Appearance | Bonfire uses dark grey panels and a blue accent. The original server and profile marks remain color-coded. Themes are shown in 150 px preview cards. The system font remains in use. |
| Remaining differences | The reference screenshot shows a group DM with downloaded artwork. Bloodycord uses local fixtures and its own marks, keeps configurable hex fields, and reflows the content when the channel sidebar opens. The settings editor, positioning of overlays, and secondary views still differ. |

The implementation is written in Blood using the app's existing state and actions. Channel folding and its 120/300 ms delays are based on the behavior described in [Yapfast PR #119](https://github.com/yapfast/yapfast/pull/119). Theme previews follow the layout described in [Yapfast Appearance settings](https://github.com/yapfast/yapfast/blob/v0.5.1/docs/client/settings.md).

### Verification on Linux

With Blood 0.0.27 and wgpu-native v29, the desktop window opens at 1280 × 800 under Xvfb. The X11 close event and Ctrl+Q return exit code 0. `blood check` and all 13 tests in that version passed. The GPU build and the two-frame offscreen render produced a 2560 × 1600 RGBA PNG. The GNOME Wayland decoration close button still needs separate verification.
