# Inventario de la reorganización

La referencia previa es el commit `2640030` en `master`. Las rutas de la primera columna son las que existían antes del traslado. La clasificación se cotejó con `git ls-tree --name-only 2640030` y `git log --summary --find-renames 2640030..v0.0.4-repo-organizado`.

## Archivos Blood de la raíz original

| Archivo actual | Área destino | Justificación |
| --- | --- | --- |
| `app.blood` | `src/app/app.blood` | Identidad, versión y orden de arranque. |
| `cache.blood` | `src/storage/policy.blood` | Define la política de caché. El nombre lo distingue de las consultas en `src/storage/cache.blood`. |
| `discord_api.blood` | `src/stubs/discord_api.blood` | Agrupa el contrato pendiente de la API. |
| `gateway.blood` | `src/stubs/gateway.blood` | Agrupa el contrato pendiente del gateway. |
| `main.blood` | `bloodycord.blood` y `src/app/desktop.blood` | El símbolo de entrada queda en raíz. El bucle de escritorio pasa a la aplicación. |
| `mock_bus.blood` | `src/mock/mock_bus.blood` | Aísla la secuencia de eventos simulados. |
| `models.blood` | `src/core/models.blood` | Contiene los tipos compartidos y las filas de caché. |
| `package.blood` | Raíz | Blood descubre el manifiesto desde la raíz y selecciona `bloodycord.main`. |
| `performance.blood` | `src/platform/performance.blood` | Conserva los objetivos de rendimiento junto a la instrumentación. |
| `storage.blood` | `src/storage/db.blood` | Reúne las rutas de base de datos, las migraciones y la carga inicial. |
| `storage_tests.blood` | `tests/storage_tests.blood` | Mantiene juntas las pruebas de esquema y caché. |
| `stubs.blood` | `src/stubs/stubs.blood` | Centraliza los mensajes de servicios pendientes. |
| `theme.blood` | `themes/theme.blood` | Separa las constantes de catálogo del tema de presentación. |
| `ui.blood` | `src/ui/contracts.blood` | Conserva los contratos de layout y virtualización junto a las vistas. |
| `ui_tests.blood` | `tests/{keybinds,markdown,mock,preferences,themes,ui,virtualize}_tests.blood` | Distribuye las pruebas existentes por responsabilidad. |

## Otras rutas

| Archivo actual | Área destino | Justificación |
| --- | --- | --- |
| `ui/state.blood`, `ui/update.blood` | `src/app/` y `src/core/events.blood` | Separa estado, reductor y tipos de eventos. |
| `ui/i18n.blood` | `src/core/i18n.blood` y `locales/catalog.blood` | Separa la función de traducción de los datos. |
| `ui/local_store.blood` | `src/storage/cache.blood` y `src/storage/settings_store.blood` | Agrupa las consultas de caché y extrae el guardado de preferencias. |
| `ui/components.blood` y las demás vistas | `src/ui/` y `src/ui/components/` | Agrupa las vistas y sus controles reutilizables. Los selectores y las acciones de mensajes tienen archivos propios. |
| `ui/themes.blood` | `src/ui/themes.blood` y `themes/builtins.blood` | Separa la resolución de colores del catálogo. |
| `ui/telemetry.blood` | `src/platform/linux.blood` | Agrupa las lecturas de procfs de Linux. |
| `wgpu-clang`, `scripts/bench.sh` | `scripts/` | Coloca el wrapper junto al build y el benchmark. |
| `docs/`, `assets/` | Sus carpetas originales | La documentación y el icono ya estaban separados. |
| `bloodycord`, `bloodycord-bench` | Fuera del índice de Git | Son ejecutables generados y se mantienen ignorados. |

## Colisiones de nombres resueltas

El archivo raíz `cache.blood` y el módulo `ui/local_store.blood` habrían competido por el nombre `src/storage/cache.blood`. Las consultas quedaron en `cache.blood` y la política en `policy.blood`. Blood 0.0.26 resuelve los símbolos por `namespace`, y el inventario no encontró declaraciones `import` por ruta.

## Archivos que quedaron en raíz

- `package.blood` y `package.lock` definen la identidad del paquete y fijan las dependencias.
- `bloodycord.blood` expone `bloodycord.main` como punto de entrada.
- `README.md` y `AGENTS.md` quedan como puntos de acceso para usuarios y colaboradores.
- `.gitattributes` y `.gitignore` aplican al repositorio completo. `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `LICENSE` y `THIRD-PARTY-NOTICES.md` se añadieron en raíz para que su alcance sea visible.
- `PROGRESO.md` y `TODO.md` se retiraron después. Su contenido está en el [historial de cambios](../CHANGELOG.md) y el [roadmap](ROADMAP.md).

## Listado original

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
