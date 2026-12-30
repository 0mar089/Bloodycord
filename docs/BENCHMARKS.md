# Benchmarks

## 2026-12-29 · Offline UI alpha

- Linux x86-64 on Wayland, Blood 0.0.27, `wgpu-native v29.0.1.1`, AMD Radeon integrated graphics.
- `./scripts/bench.sh /absolute/path/to/bloodycord` used an isolated freshly seeded database, with mock events disabled.
- Startup RSS at 2 s and process CPU during the following 8 s are sampled from `/proc`.
- Startup RSS was **127,472 KiB** (approximately **124.5 MiB**). The 30 MB target was not reached.
- Idle CPU was **0.043% of one logical core** in this run. This is a single sample with the window open and no input.
- First visible content and frame latency with 1,000 messages remain unmeasured. The 1,000-message test exercises the memory and query window bounds.

## 2026-12-29 · Phase 2 before renderer installation

- Blood: `0.0.26`.
- Plataforma: Linux x86-64, entorno compartido del agente.
- Comando: `scripts/bench.sh`.
- Caché: file-backed abierta y sembrada en `~/.local/share/bloodycord/cache.db` antes de iniciar la UI.
- RSS: no medido: wgpu-native v29 ausente. El proceso termina con código 2 antes de existir una ventana estable que medir.
- CPU idle: no medido.
- Tiempo hasta contenido visible: no medido: wgpu-native v29 ausente.

No hay todavía una medición comparable para macOS o Windows. El script
`scripts/bench.sh` sale de forma segura en esos hosts porque `/proc` no existe;
se necesita un proveedor de RSS/CPU nativo antes de publicar cifras.

No se inventan números. Repetir después de instalar `wgpu-native v29` y las dependencias de Wayland/XCB/Fontconfig/HarfBuzz/FreeType.
