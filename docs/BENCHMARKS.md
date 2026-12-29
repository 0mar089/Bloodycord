# Benchmarks

## 2026-12-29

- Blood: `0.0.26`.
- Plataforma: Linux x86-64, entorno compartido del agente.
- Comando: `scripts/bench.sh`.
- Caché: file-backed abierta y sembrada en `~/.local/share/bloodycord/cache.db` antes de iniciar la UI.
- RSS: no medido: wgpu-native v29 ausente. El proceso termina con código 2 antes de existir una ventana estable que medir.
- CPU idle: no medido.
- Tiempo hasta contenido visible: no medido: wgpu-native v29 ausente.

No se inventan números. Repetir después de instalar `wgpu-native v29` y las dependencias de Wayland/XCB/Fontconfig/HarfBuzz/FreeType.
