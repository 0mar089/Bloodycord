# Progreso

## Cierre de la reorganización · 2026-12-30

1. **Binario e ignorados.** `bloodycord` está fuera del índice. `.gitignore` cubre el ejecutable, `out.png`, las capturas de prueba, `*.tmp`, `.env` y la caché SQLite con sus archivos auxiliares.
2. **Rama final.** Se conserva `master`. Aunque la referencia local `origin/HEAD` no existe, `git ls-remote --symref origin HEAD` confirmó que GitHub anuncia `refs/heads/master`.
3. **Inventario completo.** [INVENTARIO.md](docs/INVENTARIO.md) incluye una fila por cada uno de los 15 archivos `.blood` de la raíz original, la justificación de sus destinos, los archivos que quedan en raíz y la colisión del nombre `cache.blood`.
4. **SQLite en memoria.** `--headless-render` es un flag propio de Bloodycord. El diagnóstico usa intencionalmente `sql.sqlite.Memory` para sembrar una base aislada y preservar la caché de usuario. [Detalles del diagnóstico](docs/INVESTIGACION.md#headless-render).
5. **Verificación reproducida.** `blood check` pasó y `blood test` ejecutó 11 pruebas con 11 aprobadas y 0 fallos. El build GPU enlazó correctamente y el render de dos frames generó un PNG RGBA de 2560 × 1600. Blood deshabilitó la caché de resultados de pruebas para esta ejecución porque no pudo verificar las entradas del enlace nativo. Las pruebas se ejecutaron.

El tag `v0.0.4-repo-organizado` sigue en `c527dac`. El cierre es documental y queda en local.

## Reorganización del repositorio

- La entrada es `bloodycord.blood`. Los módulos se agrupan en `src/` y Blood conserva los namespaces originales.
- Las 11 pruebas existentes se distribuyen en `tests/`. Los datos de temas y las traducciones pasan a `themes/` y `locales/`.
- `scripts/build.sh` y `scripts/wgpu-clang` centralizan el build GPU. El diagnóstico offscreen genera un PNG con SQLite en memoria.
- El [inventario inicial](docs/INVENTARIO.md) conserva las rutas anteriores.

## Alpha de interfaz offline

- La aplicación abre SQLite antes de la ventana. Las migraciones v3/v4 incorporan preferencias e historial local de demostración.
- La interfaz enlaza navegación, chat, búsqueda, borradores, DMs, amistades, perfiles y ajustes. Los 21 temas cambian en vivo y hay catálogos de navegación para 12 idiomas.
- La caché y el renderizado del chat usan una ventana acotada. Los eventos simulados se activan en ajustes avanzados.
- Entradas y preferencias viajan por el mismo reductor local. Los handlers de servicios pendientes reportan su estado en la UI.
- La Fase 3 queda pendiente.

## Verificación

- `blood check` y `blood test --show-output` con Blood 0.0.26. 11 pruebas pasaron.
- `BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord` con renderer GPU.
- Ventana real verificada en Xvfb a 1280 × 800. Validación con una base aislada para el envío y los ajustes.
- La muestra Wayland usa una base aislada. RSS a los 2 s de 127.472 KiB y CPU de 0,043 % de un núcleo lógico en los 8 s siguientes. Los tiempos de primer frame y render siguen pendientes.

## Pendiente

El renderer `wgpu-native v29` está operativo. El siguiente paso recomendado es planificar la Fase 3, con un transporte TLS auditado y el gateway. La Fase 3 sigue pendiente. La cobertura offline restante se recoge en [UI](docs/UI.md) y [Limitaciones](docs/LIMITACIONES.md).
