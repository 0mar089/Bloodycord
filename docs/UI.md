# Offline desktop UI

The GPU build opens a native Blood window backed by a local SQLite database. It shares the general navigation pattern of [Yapfast 0.5.0](https://github.com/yapfast/yapfast/releases/tag/v0.5.0), [0.5.1](https://github.com/yapfast/yapfast/releases/tag/v0.5.1) and the [0.6 nightly](https://github.com/yapfast/yapfast/releases/tag/v0.6.0-nightly.20261222.32). The Bloodstone palette, components and fixture data belong to Bloodycord.

| Area | Available in this build |
| --- | --- |
| Window | Server rail, back and forward, independently scrolling navigation, channel groups, status, member search and activity, inbox |
| Local chat | Windowed history, grouping, spoilers, formatted runs, search and pagination, pins, replies, forward, edit/delete own messages, reactions and unread marker |
| Composer | Per-channel drafts, preview, simple suggestions, sample emoji/GIF/sticker pickers, filename preview and optional Zenity chooser |
| People | Local DMs and groups, friend filters, sample requests, profiles, notes, nicknames and ignore |
| Servers | Create local server, text channel, forum and thread, follow/unfollow channels, preview an invite and RSVP to the demo event |
| Settings | Fourteen pages, live theme and language selection, keybinds, persisted control values and local diagnostics |

Open Home for the people views. Choose **workbench** for a sample poll and a forum-style local channel. Right-click a channel to edit its local settings. Right-click a message or use its action button. Alt-click opens a cached preview. On the rail, right-click for folder actions, middle-click to clear the server's unread marker and drag a server vertically to swap positions. Dragging right moves it into the local folder.

Settings → Advanced starts the simulated event stream and displays the process RSS, CPU sample, database file size, loaded message count and time to initialize the cache. See [Limitations](LIMITACIONES.md) for scope.
