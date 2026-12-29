# Limitaciones de la alpha de interfaz

- No hay autenticación real de Discord ni tokens de usuario.
- No hay conexión real al gateway, HTTP operativo ni TLS.
- No se usa `std.crypto` ni TLS de Blood para credenciales.
- Blood Browser demuestra que Blood puede realizar HTTPS/TLS, pero su propia documentación advierte que ese TLS no ha sido auditado. Eso no es suficiente para autenticación real de Bloodycord.
- Voz, video, screen share, cancelación de eco, supresión de ruido y Go Live requieren FFI a WebRTC/Audio nativo auditado.
- Plugins QuickJS, Rich Presence, Matrix, auto-update, captchas y multi-cuenta real no están implementados.
- La UI offline incluye navegación, chat y ajustes persistentes. La paridad completa con Yapfast sigue pendiente. Markdown tiene un parser acotado y representación parcial de estilos. Quedan pendientes el resaltado de sintaxis, los embeds multimedia, los emoji animados y los selectores avanzados. Los GIFs y stickers seleccionados son referencias locales de ejemplo.
- El historial virtualiza por filas y usa una cantidad visible fija por densidad. Falta validar scroll por píxel con contenido de altura variable y medir el objetivo de 16 ms por frame.
- Foros e hilos se representan como canales de demostración. Las fichas de foro con etiquetas/imagen, los formularios completos de roles y permisos y los efectos de perfil siguen pendientes. Los ajustes de dispositivos, permisos avanzados y apps conectadas son locales o de demostración.
- El catálogo de 12 idiomas traduce controles de navegación. Las vistas secundarias y parte del texto descriptivo siguen en inglés. Los atajos configurables cubren las acciones enumeradas en [KEYBINDS.md](KEYBINDS.md).
- El editor de temas aplica colores hexadecimales en vivo. Quedan pendientes la importación de paquetes, el modo automático del escritorio y la ventana con blur. El adjunto local registra su nombre sin subir ni reproducir el archivo.
- SQLite file-backed ya se conecta al arranque y se carga antes de construir la UI. `sql.sqlite.Open` usa `synchronous = NORMAL` en Blood 0.0.26: ofrece mejor rendimiento, pero un corte de luz puede perder commits recientes. No se fuerza `synchronous = FULL` porque la API pública de `OpenOptions` no expone ese ajuste en esta versión; cambiarlo requerirá una API posterior o FFI cuidadosamente auditado.
- La ventana GPU se verificó con `wgpu-native v29.0.1.1` instalado en el equipo de desarrollo. El binario enlaza la biblioteca nativa de Linux.
- Los objetivos `<30 MB`, `<1 s` y `<0.1% CPU idle` están pendientes de medición real.
