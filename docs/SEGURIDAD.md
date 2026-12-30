# Seguridad

## Token de sesión

- Solo lo maneja el proceso de red (`src/platform/session.blood`). La interfaz recibe eventos que no lo contienen.
- Se guarda en el llavero del sistema con `secret-tool` (libsecret). Viaja por una tubería, nunca como argumento.
- Si el llavero no está disponible, la sesión dura hasta cerrar la app. No hay copia en SQLite ni en archivos.
- **Cerrar sesión** borra el token del llavero y los datos de Discord de SQLite. No revoca la sesión en Discord: hazlo en Ajustes > Dispositivos.
- El token pasa por memoria normal. Se borra la copia principal, pero no se garantiza que no quede ninguna otra.

## Red

- TLS 1.3 con OpenSSL 3 del sistema (`tls.openssl`), con verificación de certificado y nombre. No se usan `tls.Unaudited` ni conexiones sin cifrar.
- La adaptación de Blood sobre OpenSSL y su paquete `http` son recientes y no tienen auditoría externa.
- `std.crypto` solo interviene en la clave de aceptación de WebSocket, que no es una credencial, y en utilidades internas del paquete TLS.
- La huella que devuelve Discord se compara con la clave propia antes de mostrar el QR.
- Las redirecciones HTTP están desactivadas.
- Las imágenes solo se piden a los servidores de Discord (`cdn.discordapp.com`, `media.discordapp.net` e `images-ext-1` y `-2.discordapp.net`), sin el token. Una imagen de otra web solo se carga a través del proxy de Discord, para no enseñar tu IP a esa web.
- Las imágenes se decodifican con libpng, libjpeg y libwebp del sistema, con límites de tamaño.

## Datos en disco

Los mensajes, canales y nombres sincronizados se guardan **sin cifrar** en `cache.db`, dentro de `~/.local/share/bloodycord`.

## Cuenta

La app solo escribe en Discord cuando pulsas enviar, un sticker o **Message**, y no reintenta sola. Escribir desde un cliente no oficial aumenta el riesgo de suspensión frente a solo leer.

Discord no permite clientes no oficiales con cuentas de usuario y puede suspenderlas. Bloodycord se identifica como `Bloodycord` en el Gateway. Usa una cuenta secundaria para probar.
