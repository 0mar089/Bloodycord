# Benchmarks

## 2026-12-29

- Blood: `0.0.26`.
- Plataforma: Linux x86-64, entorno compartido del agente.
- Comando: `scripts/bench.sh`.
- RSS: no medido de forma válida; el renderer `wgpu-native v29` no está disponible y el proceso UI termina inmediatamente.
- CPU idle: no medido.
- Tiempo hasta contenido visible: no medido; no hubo renderer disponible.

No se inventan números. Repetir después de instalar `wgpu-native v29` y las dependencias de Wayland/XCB/Fontconfig/HarfBuzz/FreeType.
