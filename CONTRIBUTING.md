# Contributing

Contributions are under the project's license, [GPL-3.0-or-later](LICENSE). Code ported from another project keeps its notice in the file and in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

Use Blood 0.0.28. Keep changes scoped to an area and run `blood check` and `blood test` before committing.

| Path | What goes there |
| --- | --- |
| `bloodycord.blood`, `package.blood` | Program entry and package configuration |
| `src/app/` | Application state, action handling and window loop |
| `src/core/` | Models, events and translation lookup |
| `src/ui/` | Views, with reusable widgets under `components/` |
| `src/storage/` | SQLite schema, preferences and bounded cache queries |
| `src/mock/`, `src/stubs/` | Simulated events and deferred integrations |
| `src/platform/` | Platform metrics and renderer diagnostics |
| `tests/` | Test blocks |
| `themes/`, `locales/` | Built-in palettes and translations |
| `scripts/`, `docs/`, `assets/` | Developer commands, documentation and visual assets |

Blood discovers declarations by namespace across the package. When moving a `.blood` file, keep its namespace and exported symbols unless the change explicitly involves the API.

For the Linux GPU smoke test, install the renderer prerequisites from [the investigation notes](docs/INVESTIGACION.md), then run:

```sh
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
```

The smoke test uses an in-memory SQLite fixture. The GitHub workflow runs the headless checks and a native build.
