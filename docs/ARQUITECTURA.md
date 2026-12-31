# Arquitectura

`bloodycord.blood` opens SQLite before starting `src/app/desktop.blood`. Blood 0.0.28 requires a pure UI event callback for the external UI package, so the callback queues actions and the desktop loop applies them with the database open. The next frame reads the updated application state.

| Módulo | Responsabilidad actual | Próximo límite |
|---|---|---|
| `src/app/` | State, desktop loop and reducer | Application lifecycle |
| `src/ui/` | Window shell, navigation, dialogs and shared components | Broader interaction coverage |
| `src/core/` | Data models, actions and translation lookup | More local domain models |
| `src/storage/` | SQLite schemas v1–v4, preferences, bounded cache reads and search | Query performance at larger scales |
| `src/mock/`, `src/stubs/` | Simulated events and deferred integrations | More of the demo |
| `tools/` | Loopback server and session check, not part of the app binary | Wider protocol coverage |
| `src/platform/` | Host-neutral metrics boundary plus the offscreen smoke test | Reproducible benchmarks without leaking Linux `/proc` into the app |
| `themes/`, `locales/`, `tests/` | Palette data, translation catalogs and verification | Broader coverage |

Blood loads these directories as one package. The manifest still selects `bloodycord.main` by namespace. No path imports or source-root changes were needed.

The `--headless-render` diagnostic opens a native offscreen surface with a seeded in-memory SQLite database. It renders the production shell and writes a PNG through the same GPU renderer used by the desktop window.

`src/platform/linux.blood` reads `/proc/self/status` and
`/proc/self/schedstat` only when `std.os.linux()` is true. macOS and Windows
keep the same state shape and explicitly report that the RSS/CPU provider is
unavailable. This keeps the UI and storage portable while leaving room for
native providers later.

The timeline reads only the active channel. SQLite uses an index on channel and message ID. Each window shows 9 messages in normal density or 14 in compact mode. The buffer keeps at most 50 additional rows. Wheel movement and keyboard paging shift the visible window. Crossing a buffer boundary replaces the cached rows and releases the previous vector. Search uses a separate bounded result page of 16 rows plus one lookahead. Wide-history tests exercise the bounds at 1,000 messages. The 16 ms rendering target remains unmeasured.

Preferences and drafts are written to SQLite on change. Set `BLOODYCORD_DATA_DIR` to an isolated directory to run the application against independent fixtures.

## Discord session

`desktop.blood` starts one background task, `bloodycord.session.work`. Two channels connect them: commands go to the task, and notices come back. The task owns the token, the sockets and the keyring. The window loop applies each notice to SQLite and to the state through `src/storage/sync.blood`, so only one thread uses the database. Closing the window cancels the task.

Discord rows share the tables with the local demo. Discord ids are always at least 2^32 and demo ids are below that, so each view selects its own range. Migration 5 adds channel order, parent categories and the `people` table.

Each account has its own keyring entry and its own database. `src/app/accounts.blood` keeps the list, and the worker connects one account at a time and drops what was meant for the one before.

`src/platform/desk.blood` and `native/desktop_bus.c` own the tray icon, the global shortcuts and the search for capture programs. They talk to the session bus and never see the token. `src/ui/privacy.blood` decides what streamer mode covers.

## Voice

`src/platform/calls.blood` is a second background task with its own socket, so neither the window nor the main Gateway waits for sound. It never sees the account's token: the session task passes it only what the voice server needs. `src/app/calls.blood` keeps the state on screen and gives the orders. C code under `src/platform/native/voice_*.c` wraps Opus, the ciphers, libdave and PulseAudio. [Details](VOZ.md).

## Timeline and input

`src/app/scroll.blood` runs after each frame. It keeps the timeline at the newest message while the reader is there, loads the next window of rows near either end, and holds the visible message still when rows change above it.

Typed text is applied to the state as soon as each key arrives. The database write follows in the same loop. Without this, keys that arrive in one frame would overwrite each other.
