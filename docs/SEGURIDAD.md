# Seguridad

## Token de sesión

- Solo lo maneja el proceso de red (`src/platform/session.blood`). La interfaz recibe eventos que no lo contienen.
- Se guarda en el llavero del sistema con `secret-tool` (libsecret), en una entrada por cuenta. Viaja por una tubería, nunca como argumento. En Windows se usa el Administrador de credenciales y en macOS el llavero.
- Si el llavero no está disponible, la sesión dura hasta cerrar la app. No hay copia en SQLite ni en archivos.
- **Cerrar sesión** borra el token de esa cuenta y sus datos de Discord en SQLite. Las demás cuentas no cambian. No revoca la sesión en Discord: hazlo en Ajustes > Dispositivos.
- El token pasa por memoria normal. Se borra la copia principal, pero no se garantiza que no quede ninguna otra.

## Red

- TLS 1.3 con AWS-LC (`tls.awslc`), incluido en el ejecutable, con verificación de certificado y nombre. No se usan `tls.Unaudited` ni conexiones sin cifrar.
- La adaptación de Blood sobre AWS-LC y su paquete `http` son recientes y no tienen auditoría externa.
- AWS-LC no se actualiza con el sistema: sus parches de seguridad llegan al actualizar Blood y volver a compilar. La clave RSA de la sesión QR sigue usando OpenSSL 3 del sistema.
- `std.crypto` solo interviene en la clave de aceptación de WebSocket, que no es una credencial, y en utilidades internas del paquete TLS.
- La huella que devuelve Discord se compara con la clave propia antes de mostrar el QR.
- Las redirecciones HTTP están desactivadas.
- Las imágenes solo se piden a los servidores de Discord (`cdn.discordapp.com`, `media.discordapp.net` e `images-ext-1` y `-2.discordapp.net`), sin el token. Una imagen de otra web solo se carga a través del proxy de Discord, para no enseñar tu IP a esa web.
- La excepción es la pestaña de GIF: sus miniaturas se piden, sin el token, a Klipy, Tenor o Giphy, que ven tu IP. Lo que buscas se envía a Discord. Solo ocurre al abrir esa pestaña.
- Las imágenes se decodifican con libpng, libjpeg y libwebp, los stickers Lottie con rlottie y los enlaces de GIF con FFmpeg, con límites de tamaño. Se decodifican dentro del proceso de la app, sin aislamiento.

## Voz

- El token de voz, las claves y los identificadores de sesión solo viven en memoria durante la llamada y no se escriben en ningún registro.
- El sonido va cifrado dos veces: hacia el servidor (AES-256-GCM o XChaCha20-Poly1305) y de extremo a extremo con libdave, la biblioteca de Discord. Sin la segunda no se envía ni se reproduce nada.
- El servidor de voz ve tu IP. Las demás personas de la llamada no.
- El micrófono solo está abierto durante una llamada conectada y sin silenciar.
- La conexión de voz se presenta con el nombre de Bloodycord, no como Firefox.

## Datos en disco

Los mensajes, canales y nombres sincronizados se guardan **sin cifrar** en `cache.db`, dentro de `~/.local/share/bloodycord`.

## Cuenta

La app solo escribe en Discord cuando haces algo que lo pide (enviar, editar, reaccionar, guardar un perfil…), y con los avisos de escritura, el ausente automático y las marcas de lectura, que se pueden desactivar en Ajustes. No reintenta sola. Escribir desde un cliente no oficial aumenta el riesgo de suspensión frente a solo leer.

**Bloodycord se presenta a Discord como Firefox 162 en Linux**, no con su nombre, tanto en las peticiones HTTP y WebSocket (`User-Agent`) como en las propiedades del Gateway. Los valores están en `src/platform/tls_ws.blood` y `src/platform/gateway.blood`.

Eso no lo convierte en Firefox ni en un cliente oficial. Discord no permite clientes no oficiales con cuentas de usuario y puede suspender o cerrar cualquier cuenta que se use con Bloodycord. Presentarse como otro programa no evita ese riesgo y puede contar en contra de la cuenta. No uses una cuenta que no quieras perder.
