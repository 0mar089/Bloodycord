# Offline desktop UI

The GPU build opens a native Blood window backed by a local SQLite database. It shares the general navigation pattern of [Yapfast 0.5.0](https://github.com/yapfast/yapfast/releases/tag/v0.5.0), [0.5.1](https://github.com/yapfast/yapfast/releases/tag/v0.5.1) and the [0.6 nightly](https://github.com/yapfast/yapfast/releases/tag/v0.6.0-nightly.20261222.32). Bonfire is the default palette. Saved theme choices remain active, and Ember and Bloodstone are available in the theme gallery.

| Area | Available in this build |
| --- | --- |
| Window | Server rail, back and forward, independently scrolling navigation, channel groups, status, member search and activity, inbox |
| Local chat | Windowed history, grouping, spoilers, formatted runs, search and pagination, pins, replies, forward, edit/delete own messages, reactions and unread marker |
| Composer | Per-channel drafts, preview, simple suggestions, emoji and sticker picker, sample GIFs in the demo, and a tray for files chosen with Zenity |
| People | Local DMs and groups, friend filters, sample requests, profiles, notes, nicknames and ignore |
| Servers | Create local server, text channel, forum and thread, follow/unfollow channels, preview an invite and RSVP to the demo event |
| Settings | Fourteen pages, live theme and language selection, keybinds, persisted control values and local diagnostics |

Open Home for the people views. Choose **workbench** for a sample poll and a forum-style local channel. Right-click a channel to edit its local settings. Hover a message to reveal its action button. You can also reach the button with Tab or right-click the message. Alt-click opens a cached preview. On the rail, right-click for folder actions, middle-click to clear the server's unread marker and drag a server vertically to swap positions. Dragging right moves it into the local folder.

Settings → Advanced starts the simulated event stream and displays the process RSS, CPU sample, database file size, loaded message count and time to initialize the cache. See [Limitations](LIMITACIONES.md) for scope.

## Startup

The native window opens on a Discord account linking screen. It shows a sign-in QR code on request and offers **Continue offline** to open the existing SQLite workspace. The startup screen is available in English and Spanish. `--headless-render PATH --frames 2 --welcome` captures the startup screen, while `--headless-render PATH --frames 2` captures the workspace.

The startup and preview layout is based on [Yapfast's v0.5.1 sign-in screen](https://github.com/yapfast/yapfast/blob/v0.5.1/crates/yapfast-iced/src/signin.rs). The QR shown by the official Discord clients signs in a Discord session. Discord documents [desktop QR login](https://support.discord.com/hc/en-us/articles/360039213771-QR-Code-Login-FAQ) and a separate [OAuth device authorization flow for the Social SDK](https://docs.discord.com/developers/discord-social-sdk/development-guides/account-linking-on-consoles). Bloodycord implements the first one. See [QR sign-in](QR_LOGIN.md).

## Layout

The layout follows Discord's desktop measurements. [UI_PARITY.md](UI_PARITY.md) lists each section, its captures and the remaining differences.

| File | Contents |
| --- | --- |
| `src/ui/tokens.blood` | Colors, sizes, radii and type scale |
| `src/ui/icons.blood`, `icons_data.blood` | Glyphs of the embedded icon font. `scripts/build-fonts.py` writes the font and the data file |
| `src/ui/components/` | Shared text, buttons, fields, avatars, badges and switches |
| `src/ui/rail.blood`, `shell.blood`, `chat.blood`, `members.blood`, `composer.blood` | Main window areas |
| `src/ui/popovers.blood`, `modals.blood`, `profiles.blood`, `context_menus.blood` | Overlays |

Channel folding and its 120/300 ms delays follow [Yapfast PR #119](https://github.com/yapfast/yapfast/pull/119).

### Verification on Linux

With Blood 0.0.27 and wgpu-native v29, the window opens at 1280 × 800 under Xvfb, and Ctrl+Q returns exit code 0. `blood check` and all 24 tests pass. The GNOME Wayland decoration close button still needs separate verification.
