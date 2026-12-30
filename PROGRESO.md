# Progreso

## Imágenes, stickers y emoji · 2026-12-30

- **Completado:** fotos de perfil, iconos de servidor, imágenes, vistas previas de enlaces, stickers y emoji del servidor. Se envían archivos (diálogo de `zenity`) y stickers. Los emoji se dibujan en color con Twemoji. El código está en `src/platform/media.blood` (descarga y decodificación), `src/app/pictures.blood` (qué se pide y qué se libera), `src/ui/attachments.blood`, `src/ui/picker.blood` y `src/ui/glyphs.blood`.
- **Verificado:** `blood check`, 31 de 31 pruebas, `scripts/check-session.sh` (sube una imagen, comprueba que llegan los mismos bytes y envía un sticker), 22 secciones de la galería y una ventana real en un GNOME Wayland aislado contra el servidor local.
- **Sin verificar:** nada contra Discord real. Tampoco el diálogo real de `zenity` (se usó un sustituto), X11 ni KDE.
- **Pendiente:** stickers Lottie, imágenes animadas, pegar o arrastrar archivos y búsqueda de GIF. [Limitaciones](docs/LIMITACIONES.md).

## CAPTCHA en el navegador · 2026-12-30

- **Completado:** si Discord pide un CAPTCHA al iniciar sesión, se abre una página local, el usuario lo completa y el login continúa. Bloodycord no lo resuelve. [Detalle](docs/QR_LOGIN.md#captcha).
- **Verificado:** `blood check`, 26 de 26 pruebas y `scripts/check-session.sh`, con un sustituto de `secret-tool` y otro del navegador. La página carga el hCaptcha real con su clave pública de pruebas, sin completarlo.
- **Sin verificar:** que Discord acepte la respuesta.
- **Próximo paso:** que el propietario repita el inicio de sesión con la cuenta de prueba.

## Primera prueba con Discord real · 2026-12-30

- **Resultado:** el QR y la aprobación en el móvil funcionan. Al canjear el ticket, Discord pide un CAPTCHA y el inicio de sesión se detiene. [Detalle](docs/QR_LOGIN.md).
- **Decisión:** el propietario eligió que el usuario complete el CAPTCHA a mano. Todo lo posterior al login sigue sin probarse con Discord.

## Paquete .deb · 2026-12-30

- **Completado:** `scripts/package-deb.sh` crea un paquete con la aplicación, `wgpu-native`, el icono y la entrada de menú. Declara `libsecret-tools` y las demás dependencias, así que `apt` las instala solo.
- **Verificado:** `blood check`, 24 de 24 pruebas, render del programa extraído del paquete con la biblioteca incluida y simulación de `apt-get install`. `scripts/check-session.sh` pasó con un sustituto de `secret-tool`, porque el equipo no lo tenía.
- **Sin verificar:** la instalación real, que pide la contraseña del usuario, y otras distribuciones.

## Interfaz con las medidas de Discord · 2026-12-30

- **Completado:** ramas `ui/yapfast-parity` y `docs/readme-multilingual` integradas, tokens, iconos y todas las secciones rediseñadas. [Detalle por sección](docs/UI_PARITY.md).
- **Verificado:** `blood check` y 24 de 24 pruebas en cada commit, build GPU, `scripts/check-session.sh`, 21 capturas y uso en una ventana real en Xvfb.
- **Corregido:** se perdían letras al escribir varias en el mismo fotograma.
- **Sin verificar:** no se ha comparado con capturas de Discord ni se ha probado con una cuenta real.
- **Bloqueado por Blood:** emoji en color y cursiva.
- **Próximo paso:** iniciar sesión con una cuenta secundaria y comparar la ventana con el cliente oficial.

## Datos y chat · rama `feat/api-implementation` · 2026-12-30

- **Completado:** enviar texto y respuestas, suscripción al servidor abierto (op 37), cargar mensajes anteriores y abrir un DM desde la lista de amigos. Se recibe por el Gateway (WebSocket) y se envía por la API REST.
- **Verificado:** `blood check`, 24 de 24 pruebas, `scripts/check-session.sh` y build GPU. En Xvfb, escribir y pulsar Enter envió el mensaje al servidor local y apareció una sola vez.
- **Sin verificar:** nada contra Discord real. Queda por confirmar, sobre todo, el envío y la recepción en servidores grandes.
- **Próximo paso:** probar con una cuenta secundaria. Voz, video y llamadas quedan fuera a propósito.

## Inicio de sesión por QR y carga de datos · 2026-12-30

- **Completado:** login por QR (Remote Auth v2), token en el llavero, Gateway, servidores, categorías, canales, DMs, amigos y mensajes recientes. En la rama `feat/api-implementation` también envía texto y respuestas.
- **Verificado:** `blood check`, 24 de 24 pruebas, build GPU y `scripts/check-session.sh` contra un servidor local con TLS 1.3. En X11, el evento de cierre devuelve 0 en 123 ms con el login bloqueado a medias.
- **Sin verificar:** nada se ha probado contra Discord, porque el entorno no tenía acceso. Tampoco el botón de cierre de GNOME en Wayland.
- **Entorno:** contenedor Ubuntu 24.04 con Vulkan por software y wgpu-native v29.0.1.1. El motor de texto necesita `libharfbuzz-dev`: sin él, el build termina bien pero la ventana no abre.
- **Último build correcto:** el del tag `v0.0.5-qr-login`.
- **Próximo paso:** iniciar sesión con una cuenta secundaria real y anotar el resultado en [QR_LOGIN.md](docs/QR_LOGIN.md).

## Bonfire y revisión del enlace con Discord · 2026-12-30

- Blood 0.0.27 y OpenSSL 3.0.13 verificados. Un proyecto aislado resolvió `tls.openssl` y compiló con el proveedor nativo.
- Bonfire vuelve a ser la paleta predeterminada. Se ajustaron las medidas del rail, la cabecera, los mensajes y los avatares de DM.
- El cierre nativo en X11 devuelve 0. Queda por comprobar el botón de la decoración de GNOME en Wayland.
- El QR de sesión de usuario, Gateway, carga posterior al login y medición RSS con datos de Discord siguen pendientes. El espacio local conserva la carga de SQLite antes de dibujar el chat. [Estado del enlace](docs/QR_LOGIN.md).

## Actualización de Blood y de la interfaz offline · 2026-12-30

- Blood 0.0.27 queda fijado en el manifiesto y en CI. El render de prueba conserva SQLite en memoria y la ventana normal usa la caché en disco.
- Bonfire es la paleta inicial. La interfaz incluye el plegado de la barra de canales, acciones por mensaje al pasar el puntero y tarjetas de perfil. Se usa la fuente del sistema.
- `blood check`, 12 de 12 pruebas, build con wgpu-native v29 y render de dos frames completados. En X11, el cierre nativo, el botón **Quit** y `Ctrl+Q` devolvieron código 0.
- Queda pendiente comprobar el botón de cierre del compositor GNOME en Wayland. La [comparación visual](docs/UI.md#visual-comparison-with-yapfast-051) recoge las diferencias con Yapfast 0.5.1. La Fase 3 sigue pendiente.

## Cierre de la reorganización · 2026-12-30

1. **Binario e ignorados.** `bloodycord` está fuera del índice. `.gitignore` cubre el ejecutable, `out.png`, las capturas de prueba, `*.tmp`, `.env` y la caché SQLite con sus archivos auxiliares.
2. **Rama final.** Se conserva `master`. Aunque la referencia local `origin/HEAD` no existe, `git ls-remote --symref origin HEAD` confirmó que GitHub anuncia `refs/heads/master`.
3. **Inventario completo.** [INVENTARIO.md](docs/INVENTARIO.md) incluye una fila por cada uno de los 15 archivos `.blood` de la raíz original, la justificación de sus destinos, los archivos que quedan en raíz y la colisión del nombre `cache.blood`.
4. **SQLite en memoria.** `--headless-render` es un flag propio de Bloodycord. El diagnóstico usa intencionalmente `sql.sqlite.Memory` para sembrar una base aislada y preservar la caché de usuario. [Detalles del diagnóstico](docs/INVESTIGACION.md#headless-render).
5. **Verificación reproducida.** `blood check` pasó y `blood test` ejecutó 11 pruebas con 11 aprobadas y 0 fallos. El build GPU enlazó correctamente y el render de dos frames generó un PNG RGBA de 2560 × 1600. Blood deshabilitó la caché de resultados de pruebas para esta ejecución porque no pudo verificar las entradas del enlace nativo. Las pruebas se ejecutaron.

El tag `v0.0.4-repo-organizado` sigue en `c527dac`. La verificación de la reorganización se registró después de ese tag.

## Reorganización del repositorio

- La entrada es `bloodycord.blood`. Los módulos se agrupan en `src/` y Blood conserva los namespaces originales.
- Las 11 pruebas existentes se distribuyen en `tests/`. Los datos de temas y las traducciones pasan a `themes/` y `locales/`.
- `scripts/build.sh` y `scripts/wgpu-clang` centralizan el build GPU. El diagnóstico offscreen genera un PNG con SQLite en memoria.
- El [inventario inicial](docs/INVENTARIO.md) conserva las rutas anteriores.

## Alpha de interfaz offline

- La aplicación abre SQLite antes de la ventana. Las migraciones v3/v4 incorporan preferencias e historial local de demostración.
- La interfaz enlaza navegación, chat, búsqueda, borradores, DMs, amistades, perfiles y ajustes. Los 21 temas cambian en vivo y hay catálogos de navegación para 12 idiomas.
- La caché y el renderizado del chat usan una ventana acotada. Los eventos simulados se activan en ajustes avanzados.
- Entradas y preferencias viajan por el mismo reductor local. Los handlers de servicios pendientes reportan su estado en la UI.
- La Fase 3 queda pendiente.

## Verificación

- `blood check` y `blood test --show-output` con Blood 0.0.26. 11 pruebas pasaron.
- `BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord` con renderer GPU.
- Ventana real verificada en Xvfb a 1280 × 800. Validación con una base aislada para el envío y los ajustes.
- La muestra Wayland usa una base aislada. RSS a los 2 s de 127.472 KiB y CPU de 0,043 % de un núcleo lógico en los 8 s siguientes. Los tiempos de primer frame y render siguen pendientes.

## Pendiente

El renderer `wgpu-native v29` está operativo. El siguiente paso recomendado es planificar la Fase 3, con un transporte TLS auditado y el gateway. La Fase 3 sigue pendiente. La cobertura offline restante se recoge en [UI](docs/UI.md) y [Limitaciones](docs/LIMITACIONES.md).
