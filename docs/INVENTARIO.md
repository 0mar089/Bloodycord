# Repository inventory before the reorganization

Repository: `/home/omar/Documentos/OMAR/Bloodycord`. Baseline: `2640030` on `master`. The existing `origin` uses SSH. Blood 0.0.26 resolves symbols by `namespace` across the package, including nested directories. The import scan found zero `import` statements.

```text
.
./.git
./.gitattributes
./.gitignore
./AGENTS.md
./PROGRESO.md
./README.md
./app.blood
./assets
./assets/bloodycord-icon.svg
./bloodycord
./bloodycord-bench
./cache.blood
./discord_api.blood
./docs
./docs/ARQUITECTURA.md
./docs/BENCHMARKS.md
./docs/INVESTIGACION.md
./docs/KEYBINDS.md
./docs/LIMITACIONES.md
./docs/MOCK_BUS.md
./docs/ROADMAP.md
./docs/TEMAS.md
./docs/UI.md
./gateway.blood
./main.blood
./mock_bus.blood
./models.blood
./package.blood
./package.lock
./performance.blood
./scripts
./scripts/bench.sh
./storage.blood
./storage_tests.blood
./stubs.blood
./theme.blood
./ui
./ui.blood
./ui/chat.blood
./ui/components.blood
./ui/composer.blood
./ui/dms.blood
./ui/i18n.blood
./ui/keybinds.blood
./ui/local_store.blood
./ui/markdown.blood
./ui/modals.blood
./ui/profiles.blood
./ui/rail.blood
./ui/search.blood
./ui/servers.blood
./ui/settings.blood
./ui/shell.blood
./ui/state.blood
./ui/telemetry.blood
./ui/themes.blood
./ui/update.blood
./ui_tests.blood
./wgpu-clang

Import statements
```

| Existing files | Destination or disposition |
| --- | --- |
| `main.blood` | `bloodycord.blood`, the root entry point. The manifest still selects `bloodycord.main`. |
| `package.blood`, `package.lock`, Git metadata, `AGENTS.md`, `README.md`, `PROGRESO.md` | Repository root |
| `app.blood`, `ui/state.blood`, `ui/update.blood` | `src/app/` |
| `models.blood`; panel, picker and action enums from `ui/state.blood` | `src/core/models.blood`, `src/core/events.blood` |
| Language names/translations and the translation functions in `ui/i18n.blood` | Catalog data in `locales/`, lookup in `src/core/i18n.blood` |
| `discord_api.blood`, `gateway.blood` | `src/stubs/`, beside `stubs.blood` |
| `storage.blood`, `cache.blood`, `ui/local_store.blood` | `src/storage/`, with database setup, cache queries and preferences in separate files |
| `ui.blood`, all other `ui/*.blood` | `src/ui/`, with shared controls in `src/ui/components/`. Composer pickers and modal message actions are extracted as separate files. |
| Built-in palette data from `ui/themes.blood`, `theme.blood` | `themes/`, keeping appearance resolution in `src/ui/themes.blood` |
| `mock_bus.blood` | `src/mock/` |
| `performance.blood`, `ui/telemetry.blood` | `src/platform/`, keeping Linux procfs sampling together |
| `storage_tests.blood`, `ui_tests.blood` | `tests/`, split by responsibility |
| `wgpu-clang`, `scripts/bench.sh` | `scripts/`, beside a build entry point |
| All files already in `docs/` and `assets/` | Stay in their current directories |
| `bloodycord`, `bloodycord-bench` | Ignored build artifacts. The older executables may be preserved outside the repository. |

The initial file listing includes ignored artifacts for completeness. The final tree lists tracked source and project files separately from generated files.
