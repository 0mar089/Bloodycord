# Offline desktop UI

The GPU build opens a native Blood window backed by a local SQLite database. It shares the general navigation pattern of [Yapfast 0.5.0](https://github.com/yapfast/yapfast/releases/tag/v0.5.0), [0.5.1](https://github.com/yapfast/yapfast/releases/tag/v0.5.1) and the [0.6 nightly](https://github.com/yapfast/yapfast/releases/tag/v0.6.0-nightly.20261222.32). Bonfire is the default palette. Bloodstone and the other built-in palettes remain available in Appearance.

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

## Visual comparison with Yapfast 0.5.1

The comparison uses a fresh Bloodycord fixture rendered with `--headless-render out.png --frames 2` and the [DM screenshot shipped at Yapfast v0.5.1](https://github.com/yapfast/yapfast/blob/v0.5.1/assets/images/yapfast.png). Bloodycord shows a server channel, while the reference shows a group DM.

| Area | Bloodycord preview | Difference from the reference |
| --- | --- | --- |
| Color and type | Bonfire uses graphite backgrounds, a blue accent and 16 px system sans. Authors are bold and timestamps are 12 px. | The reference screenshot uses a darker palette with amber highlights. Yapfast uses DM Sans by default. |
| Layout | 72 px rail, 240 px side panels, 48 px channel header and a 44 px composer input. The titlebar includes local navigation and **Quit**. | The reference puts conversation controls in a single header and combines its composer tools in one bar. |
| Chat and members | 40 px message avatars, 32 px member avatars, initials and local status dots. Hover actions open the existing message menu. | The reference uses artwork, account avatars and a richer conversation timeline. |
| Channel folding | **Fold channels** reduces the sidebar to 34 px. The pointer opens it after 120 ms and closes it after 300 ms. The workspace reflows when the sidebar opens. | [Yapfast PR #119](https://github.com/yapfast/yapfast/pull/119) describes an overlay with channel icons, DM avatars and voice stacks. Bloodycord uses a reopen button in the folded strip and a separate member toggle. |
| Profile and Appearance | Avatar clicks open a 360 px profile card inside the workspace. Appearance has theme rows and live hex fields. | The profile card opens at the workspace edge. Yapfast's [Appearance documentation](https://github.com/yapfast/yapfast/blob/main/docs/client/settings.md) describes 150 px theme tiles, custom fonts and a ColourPad editor. |

DM Sans was unavailable on the test machine. This build uses Blood's system font and keeps the existing 12–24 px text size setting.

### Verification on Linux

With Blood 0.0.27 and wgpu-native v29, the desktop window opened at 1280 × 800 under Xvfb. The X11 window-manager close event, **Quit** and **Ctrl+Q** each returned exit code 0. Pointer tests confirmed that the channel sidebar opens and closes, the message actions appear over the message body, and clicking an avatar opens the profile card. The close button on the GNOME Wayland window decoration still needs a separate check.

`blood check` passed, `blood test` passed all 12 tests, and the GPU build and two-frame RGBA render succeeded. The render measured 2560 × 1600 pixels.
