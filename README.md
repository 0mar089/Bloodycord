# Bloodycord

Carcasa nativa experimental de un cliente estilo Discord escrita en Blood. Es pre-alpha: la UI mínima compila, pero no existe conexión real a Discord, autenticación, TLS auditado, voz ni video.

La prioridad es una base pequeña y medible: evitar runtime web, mantener módulos separados y no materializar todo el historial de mensajes. Los objetivos son RSS idle menor de 30 MB, contenido visible en menos de 1 segundo y CPU idle menor de 0.1%; todavía no están medidos.

## Ejecutar

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood check
blood build
blood run
```

En Linux, abrir la ventana requiere `wgpu-native v29` y las dependencias indicadas por `pkg/ui/README.md`. Sin ellas, Blood puede comprobar el código, pero `ui.run` no puede mostrar el renderer.

## Seguridad

No pongas tokens de Discord en este proyecto. TLS y criptografía de Blood son pre-alpha y no auditados. Una futura conexión real debe usar FFI a OpenSSL, rustls u otra librería auditada.

Consulta [docs/LIMITACIONES.md](docs/LIMITACIONES.md), [docs/ARQUITECTURA.md](docs/ARQUITECTURA.md) y [PROGRESO.md](PROGRESO.md).
