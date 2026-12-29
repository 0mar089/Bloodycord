# Roadmap

1. Conectar `storage` a `sql.sqlite.Open` con creación de `~/.local/share/bloodycord/cache.db` y tablas `servers`, `channels`, `messages`.
2. Añadir datos simulados y cargar la caché antes de cualquier red.
3. Implementar transporte con WebSocket/HTTP solo detrás de una interfaz y FFI TLS auditado.
4. Añadir lista virtualizada, markdown, replies, búsqueda y settings por incrementos pequeños.
5. Investigar FFI a WebRTC y audio nativo antes de prometer voz/video.
6. Instalar el renderer Linux y repetir benchmark de RSS, CPU y arranque.
