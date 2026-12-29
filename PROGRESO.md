# Progreso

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

Validar scroll con alturas variables y medir el objetivo de 16 ms. Completar markdown, medios y los flujos locales restantes antes de declarar paridad. El inventario y los límites están en [UI](docs/UI.md) y [Limitaciones](docs/LIMITACIONES.md).
