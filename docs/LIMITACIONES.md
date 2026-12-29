# Limitaciones de la fase 1–2

- No hay autenticación real de Discord ni tokens de usuario.
- No hay conexión real al gateway, HTTP operativo ni TLS.
- No se usa `std.crypto` ni TLS de Blood para credenciales.
- Blood Browser demuestra que Blood puede realizar HTTPS/TLS, pero su propia documentación advierte que ese TLS no ha sido auditado. Eso no es suficiente para autenticación real de Bloodycord.
- Voz, video, screen share, cancelación de eco, supresión de ruido y Go Live requieren FFI a WebRTC/Audio nativo auditado.
- Plugins QuickJS, Rich Presence, Matrix, auto-update, captchas y multi-cuenta real no están implementados.
- La UI es una carcasa nativa mínima; no declara paridad funcional con Yapfast.
- SQLite file-backed ya se conecta al arranque y se carga antes de construir la UI. `sql.sqlite.Open` usa `synchronous = NORMAL` en Blood 0.0.26: ofrece mejor rendimiento, pero un corte de luz puede perder commits recientes. No se fuerza `synchronous = FULL` porque la API pública de `OpenOptions` no expone ese ajuste en esta versión; cambiarlo requerirá una API posterior o FFI cuidadosamente auditado.
- En este Linux falta `wgpu-native v29` y sus dependencias; el ejemplo de UI solo pudo verificarse en modo sin renderer.
- Los objetivos `<30 MB`, `<1 s` y `<0.1% CPU idle` están pendientes de medición real.
