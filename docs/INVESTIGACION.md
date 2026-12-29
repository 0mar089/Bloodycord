# Investigación

## Entorno

- Blood instalado: `0.0.26` (`blood 0.0.26`, commit `#9278c48e`).
- El repositorio de Blood se inspeccionó en `/home/omar/Documentos/OMAR/blood`.
- El ejemplo `pkg/ui/examples/checklist.blood` se ejecutó con `blood run ui.checklist.main`.
- Resultado: el comando terminó correctamente, pero el entorno Linux no tiene `wgpu-native v29`; por tanto no se abrió una ventana GPU real. Blood informó que la UI fue compilada sin el renderer.

## APIs verificadas

- `ui`: ventanas nativas mediante `ui.run`, `ui.View`, `ui.Box`, estilos, botones y callbacks.
- `http`: cliente HTTP y servidores; requiere capacidades de red y otras capas. `http.tls` existe, pero TLS está marcado como no auditado por Blood.
- `sql`: queries parametrizadas, `sql.exec_script`, `sql.Row` y capas `sql.Db`.
- `sql.sqlite`: `Memory`, `Open(path, options)` y exportación de imágenes SQLite. `Open` requiere filesystem y reloj.
- WebSocket: no se encontró una API de WebSocket estable en las guías revisadas; queda como investigación posterior.

## Yapfast

Se inspeccionó su repositorio y las notas de las releases 0.5.x y 0.6.0-nightly. La arquitectura observable separa escritorio, UI iced, audio/voz, plugins y cachés. Conceptos adaptables sin copiar código GPL-3.0: rail de servidores separado del listado de canales, paneles independientes, renderizado bajo demanda, caché acotada, listas virtualizadas y módulos de integración aislados.

La referencia de UI de Bloodycord conserva esa jerarquía, pero esta fase solo implementa la carcasa local.

## Limitaciones

Blood declara `std.crypto`, TLS y componentes relacionados como pre-alpha y no auditados. No se usan para credenciales. Cualquier conexión TLS real requerirá FFI a una librería auditada, como OpenSSL o rustls. Voz/video requiere FFI a WebRTC y códecs nativos.

## Renderer Linux instalado

Se instaló `wgpu-native v29.0.1.1` y se verificó Vulkan con una AMD Radeon integrada. El wrapper `scripts/wgpu-clang` activa `UI_LINUX_HAS_WGPU=1`. Instala los headers en `/usr/local/include/webgpu/` y `libwgpu_native.so` en `/usr/local/lib/`. Blood 0.0.26 acepta esas rutas del sistema declaradas en el paquete `ui`.

## Blood Browser y TLS

Se inspeccionó [blood-browser](https://github.com/context-dot-dev/blood-browser). El proyecto usa módulos `tls`/`tls12` de Blood para HTTPS y documenta explícitamente que el TLS de Blood no ha sido auditado. Por tanto, blood-browser confirma que Blood puede realizar handshakes TLS técnicamente, pero no cambia la decisión de Bloodycord: no usar ese TLS para tokens o credenciales; una futura autenticación requerirá FFI a OpenSSL, rustls u otra implementación auditada.

## Decisiones de eficiencia

Se evita una aplicación web embebida, un runtime JS y la materialización completa del historial. La UI usa una estructura fija y el módulo de caché declara una política acotada y lista virtualizada. RAM, CPU idle y arranque siguen pendientes de medición formal con el renderer activo.
