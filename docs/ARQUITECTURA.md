# Arquitectura

`main.blood` opens SQLite before the native window. Blood 0.0.26 requires a pure UI event callback for the external UI package, so the callback queues actions and the desktop loop applies them with the database open. The next frame reads the updated application state.

| Módulo | Responsabilidad actual | Próximo límite |
|---|---|---|
| `app` | identidad y orden de arranque | ciclo de vida |
| `ui/shell.blood`, `ui/rail.blood` | Window shell, navigation, folders and member panel | Broader interaction coverage |
| `theme` | catálogo de temas | carga de paquetes |
| `discord_api` | stub de API y requisito TLS | FFI TLS auditado |
| `gateway` | stub de gateway/voz | WebSocket y FFI multimedia |
| `models` | entidades mínimas | permisos, roles, threads |
| `storage`, `ui/local_store.blood` | SQLite, schemas v1–v4, preferences, chat windows and search | Query performance at larger scales |
| `cache` | política de caché | eviction medible |
| `performance` | objetivos y estado de medición | benchmark reproducible |

The core UI state lives in `ui/state.blood`. Its reducer is in `ui/update.blood`. Chat, composer, profiles, server controls, settings, themes, catalogs, keyboard bindings and dialogs have separate files. `mock_bus.blood` defines the event schedule and `stubs.blood` records unavailable service actions.

The timeline reads only the active channel. SQLite uses an index on channel and message ID. Each window shows 9 messages in normal density or 14 in compact mode. The buffer keeps at most 50 additional rows. Wheel movement and keyboard paging shift the visible window. Crossing a buffer boundary replaces the cached rows and releases the previous vector. Search uses a separate bounded result page of 16 rows plus one lookahead. Wide-history tests exercise the bounds at 1,000 messages. The 16 ms rendering target remains unmeasured.

Preferences and drafts are written to SQLite on change. Set `BLOODYCORD_DATA_DIR` to an isolated directory to run the application against independent fixtures.
