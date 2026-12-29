# Limitaciones de la fase 1–2

- No hay autenticación real de Discord ni tokens de usuario.
- No hay conexión real al gateway, HTTP operativo ni TLS.
- No se usa `std.crypto` ni TLS de Blood para credenciales.
- Voz, video, screen share, cancelación de eco, supresión de ruido y Go Live requieren FFI a WebRTC/Audio nativo auditado.
- Plugins QuickJS, Rich Presence, Matrix, auto-update, captchas y multi-cuenta real no están implementados.
- La UI es una carcasa nativa mínima; no declara paridad funcional con Yapfast.
- La persistencia SQLite está definida como contrato, pero aún no está conectada al arranque; se deja explícito para no simular una medición o integración que no se ha verificado.
- En este Linux falta `wgpu-native v29` y sus dependencias; el ejemplo de UI solo pudo verificarse en modo sin renderer.
- Los objetivos `<30 MB`, `<1 s` y `<0.1% CPU idle` están pendientes de medición real.
