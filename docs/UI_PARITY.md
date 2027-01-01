# Paridad visual con Discord

Las medidas y los colores salen de la especificación del encargo. El entorno no tenía acceso a Discord, así que **no se ha comparado con capturas del cliente oficial**. Lo comprobado es que Bloodycord cumple esos valores.

Bloodycord conserva su marca. Los iconos son de Solar y de [Lucide](https://lucide.dev), como en Yapfast; los avisos están en [THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md). Ningún logo es de Discord ni de Yapfast.

## Cómo se ha comprobado

- `tools/ui_gallery.blood` dibuja cada pantalla a 1280 × 800 con densidad 2×, y `GALLERY_SIZE=960x600` cambia el tamaño. Se revisaron una a una buscando desalineaciones y tamaños distintos en el mismo componente.
- En la captura del chat, los píxeles del fondo, la barra de canales y el rail miden `#313338`, `#2B2D31` y `#1E1F22`.
- En una ventana real (Xvfb, Vulkan por software) se probaron el scroll, **Jump to present**, los tooltips del rail, el menú contextual, Ctrl+K, el envío, el perfil, el cierre y el QR contra el servidor local.

Para repetir las capturas:

```sh
mkdir -p target/capturas
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build bloodycord.ui_gallery.main -o target/ui-gallery
target/ui-gallery target/capturas
```

## Secciones

| Sección | Medidas aplicadas | Captura |
| --- | --- | --- |
| Rail | 72 px, fichas de 48, radio 16 (24 al pasar el puntero), indicador de 4 px con alto 8/20/40 | [chat](capturas/chat.png) |
| Canales | 240 px, cabecera de 48, filas de 32, panel de usuario | [chat](capturas/chat.png), [voz](capturas/voice.png) |
| Cabecera | 48 px, iconos de 24 en cajas de 32 | [chat](capturas/chat.png) |
| Mensajes | Avatar de 40, texto de 16/22, autor de 16, hora de 12, agrupación por autor | [chat](capturas/chat.png), [acciones](capturas/hover.png), [no leídos](capturas/unread.png) |
| Miembros | 240 px, filas de 42, avatar de 32 con estado | [chat](capturas/chat.png) |
| Panel y tarjeta de cuenta | Panel de 58 px; tarjeta de 300 con banner, avatar de 80 y grupos de filas | [cuenta](capturas/account.png), [estado personalizado](capturas/status.png) |
| Estados y escritura | Punto de 12 px o móvil, pastilla de escritura en los mensajes directos y línea de 16 px sobre el composer | [servidor](capturas/around.png), [directos](capturas/around-direct.png) |
| Composer | 44 px de alto, radio 8, iconos de 24 | [composer](capturas/composer.png) |
| Perfil | Tarjeta de 300 px con banner de 105 y avatar de 80; ventana completa con pestañas | [tarjeta](capturas/profile.png), [completo](capturas/around-full.png) |
| Emoji, GIF y stickers | 498 × 486, casillas de 56 con emoji de 36, stickers de 96 | [emoji](capturas/emoji.png), [GIF](capturas/gifs.png), [stickers](capturas/stickers.png) |
| Imágenes | Hasta 550 × 350, en mosaico si hay varias, radio 4, stickers de 160, vistas previas de 432 | [imágenes](capturas/media.png) |
| Menú contextual | 254 px, filas de 36, se abre en el puntero | [menú](capturas/context-menu.png) |
| Ajustes | Barra lateral de 266 px, contenido de 696 como máximo (960 en perfiles y temas), interruptores de 48 × 24 | [perfil](capturas/settings.png), [voz](capturas/set-voice.png), [atajos](capturas/set-keybinds.png), [búsqueda](capturas/set-search.png), [accesibilidad](capturas/accessibility.png), [temas](capturas/themes.png) |
| Cambio rápido | 570 × 440 como máximo, filas de 40 | [Ctrl+K](capturas/switcher.png) |
| Búsqueda | 500 px de ancho, 400 de alto como máximo, filtros en pastillas | [búsqueda](capturas/search.png) |
| Amigos | Pestañas, filas de 64 | [todos](capturas/friends.png), [pendientes](capturas/pending.png), [añadir](capturas/add-friend.png), [bloqueados](capturas/blocked.png), [menú](capturas/person-menu.png) |
| Mensajes directos | Avatar de 32, vista previa de 12 px, contador | [conversación](capturas/direct.png) |
| Diálogos | Confirmar y explorar canales | [borrar](capturas/delete.png), [explorar](capturas/browse.png) |

Los valores exactos están en `src/ui/tokens.blood`. Solo Bonfire usa todos; los demás temas conservan sus colores.

## Yapfast y Bloodycord, pieza a pieza

Referencia: Yapfast en `98f12ca`, carpeta `crates/yapfast-iced/src`. Los dos programas se han ejecutado en este equipo con las mismas personas inventadas y se han comparado capturas de 1280 × 800 y 960 × 600, a escala 1 y con el tema Bonfire. Yapfast corre en una pantalla privada contra su propio servidor falso, nunca con una cuenta. Las capturas de Bloodycord salen de su galería, con datos equivalentes.

«Visual» dice si se comparó una captura de los dos programas. «Simulado» dice si la función se probó contra un servidor o un escritorio local. **Nada de esta tabla se ha probado con Discord real.**

| Componente | Bloodycord | Visual | Simulado | Diferencia que queda |
| --- | --- | --- | --- | --- |
| Barra inferior y menú de cuenta | `src/ui/account.blood` | Sí | Sí | El punto de estado del menú es algo mayor |
| Selector y diálogo de estado | `src/ui/status.blood` | Sí | Sí | Ninguna vista |
| Varias cuentas | `src/ui/accounts.blood`, `src/app/accounts.blood` | Sí | Sí | Sin «Use a token», a propósito |
| Tarjeta de perfil y panel lateral | `src/ui/profiles.blood`, `src/ui/profile_look.blood` | Sí | Sí | Sin tarjeta «In voice». El nombre usa su letra y su primer color, sin los efectos de neón o degradado. El campo de mensaje lleva la flecha de enviar en vez del botón de emoji |
| Perfil completo y pestañas | `src/ui/profile_full.blood` | Sí | Sí | Las mismas |
| Lista de miembros | `src/ui/members.blood` | Sí | Sí | Sin las tarjetas «Activity» de arriba |
| Editor del perfil | `src/ui/profile_edit.blood` | Sí | Sí | Falta la versión flotante. El color de banner por defecto es el de acento, no el del avatar |
| Amigos, añadir y bloqueados | `src/ui/friends.blood` | Sí | Sí | Sin botón de nuevo mensaje. «Add Friend» no se parte en dos líneas a 960 px |
| Solicitudes y spam | `src/ui/requests.blood` | Sí | Sí | El mensaje de quien pide se lee al abrirlo, no en la lista |
| Menú de persona | `src/ui/friends.blood`, `src/ui/context_menus.blood` | Sí | Sí | Sin «Invite to server». Añade «Remove Friend» |
| Lista de directos | `src/ui/shell.blood` | Sí | Sí | Sin la «x» de cerrar, ni crear grupos |
| Conversación y composer | `src/ui/chat.blood`, `src/ui/composer.blood` | Sí | Sí | Sin botones de micrófono, ojo, campana e hilos. Las menciones del tema de la cabecera no llevan pastilla |
| Canal de voz, barra de voz, llamada privada y aviso entrante | `src/ui/call.blood` | Sí (con Yapfast en `e737dc7`) | Sí | Sin vídeo, pantalla, soundboard, chat del canal ni menú «…». El aviso entrante, el cambio de canal, los errores y la reconexión siguen el código de Yapfast, sin captura equivalente. Dice «End-to-end encrypted» donde Yapfast dice «Secure connection» |
| Menús de micrófono y de salida | `src/ui/call.blood`, `src/ui/account.blood` | Sí | Sí | El volumen, el ruido, el eco y la ganancia se cambian en Ajustes, Voz. Sin medidor de nivel |
| Texto de los mensajes | `src/ui/markdown.blood`, `src/ui/rich_text.blood` | Sí | Sí | Sin resaltado de sintaxis. El árabe y el hebreo no se ordenan de derecha a izquierda |
| Tarjetas de enlace, archivos e imágenes | `src/ui/attachments.blood` | Solo imágenes y archivos | Sí | Los vídeos y las descargas se abren en el navegador. Un mensaje de voz sale como archivo |
| Encuestas | `src/ui/polls.blood` | No, se siguió el código de Yapfast | Sí | No se crean, no se cierran y no se ve quién votó |
| Botones y listas de bots | `src/ui/attachments.blood` | Sí | Solo el dibujo | Solo se pulsan los enlaces: el resto sale atenuado. Sin el marco de color ni las columnas de los mensajes por piezas |
| GIF, emoji y stickers | `src/ui/picker.blood` | Sí | Sí | Sin favoritos. Los stickers de Discord salen en un solo grupo, no por paquete |
| Buscador rápido | `src/ui/switcher.blood` | Sí | Sí | Ninguna vista |
| Menús de servidor y de canal | `src/ui/context_menus.blood` | Sí | Silenciar y copiar | Solo leer, silenciar en este equipo, carpeta, icono, enlace e identificador. Sin invitar, crear canales, editar ni salir del servidor |
| Búsqueda de mensajes | `src/ui/modals.blood` | Sí | Sí | Busca en lo guardado en este equipo y sale en una ventana. Yapfast pregunta a Discord y usa un panel a la derecha |
| Menú, edición, borrado, reacciones y fijados | `src/ui/message_actions.blood` | Sí | Sí | Sin hilos, aplicaciones ni «View Reactions» |
| Marco y búsqueda de ajustes | `src/ui/settings.blood` | Sí | Sí | El buscador de Yapfast encuentra más: también atajos y descripciones |
| Apariencia, temas y editor | `src/ui/theme_pages.blood`, `src/app/themes.blood` | Sí | Sí | Solo colores: ni arte, ni fuentes, ni «Performance and motion». Sin vistas previas en Marketplace |
| Mensajes, notificaciones, accesibilidad, idioma, Discord | `src/ui/settings_pages.blood` | Sí | Sí | Hora sin «Auto», sin idioma del sistema, sin gemas de mejora |
| Ventana y bandeja | `src/platform/desk.blood` | Sí | Sí | Icono, transparencia y barra del sistema, bloqueados por Blood |
| Modo streamer | `src/ui/privacy.blood` | Sí | Sí | Sin desenfoque. Las barras son siempre negras |
| Atajos | `src/ui/keybinds.blood` | Sí | Sí | Sin atajos propios que se añadan |
| Avanzado y Acerca de | `src/ui/settings_pages.blood` | Sí | Sí | Sin proxy, nivel de registro ni actualizaciones |
| Juegos y plugins | `src/ui/settings_catalog.blood` | Solo plugins | No | Salen desactivados con el motivo |

Bloodycord tiene además una barra propia de 32 px que Yapfast no muestra en estas capturas, así que todo queda 32 px más abajo. Las capturas no comparan animaciones, ni todos los estados de carga y error.

Para repetirlo, `scripts/yapfast-reference.sh` prepara Yapfast y `tools/yapfast/reference.py start --size 960x600 --discord` lo ejecuta. Las secciones `ref-…` de la galería dibujan los mismos estados y `tools/yapfast/sheets.py` los pone lado a lado.

## Diferencias que quedan

- **Emoji en el campo de texto.** Se ve el nombre (`:thumbs_up:`) hasta enviar el mensaje. En los mensajes salen en color.
- **Eventos y explorar canales.** Con una cuenta ya no salen, porque Bloodycord solo tenía datos de muestra. Yapfast los enseña con datos de Discord.
- **Lista de canales.** Sin hilos, sin quién está en cada sala de voz, sin el botón de invitar y sin el banner del servidor.
- **Imágenes animadas.** Como en Yapfast, avatares, marcos de avatar, placas y efectos están quietos en reposo y se mueven con el puntero encima de la tarjeta, de la fila o del grupo de mensajes. Los banners animados se mueven siempre. Los iconos de servidor animados se quedan en el primer fotograma. En el selector, los stickers se mueven con el puntero encima.
- **GIF.** La búsqueda no tiene favoritos ni sugerencias. Los de la demo son ejemplos locales.
- **Miembros.** La lista enseña las primeras 100 filas.
- **Voz, vídeo y sonidos.** Fuera del alcance.
- **Marca.** El nombre y el logo son distintos a propósito.

## Última revisión

El 31/12/2026 se repitió la comparación en vivo, los dos programas en ventana propia contra el mismo servidor falso, a 1280 × 800 y 960 × 600. Se corrigió:

- Marcos de avatar, placas y efectos se quedaban en el primer fotograma.
- Las encuestas y los mensajes de bots hechos por piezas salían vacíos.
- Los stickers de Discord nunca cargaban, porque la petición salía sin sesión.
- Pulsar el nombre de un servidor o el botón derecho en un canal abría ajustes de muestra.
- Al abrir un canal con mensajes sin leer no salía la línea «NEW».
- Los menús seguían abiertos después de copiar y se movían al pulsar entre dos filas.
- Los mensajes fijados enseñaban las marcas de formato, y los avisos, el texto de los spoilers.
- Letras chinas, japonesas, coreanas, tailandesas y devanagari salían en blanco.

De los ajustes se compararon, a 1280 × 800, My Account, Profiles, Discord, Connected Apps, Game Activity, Messages y Notifications. Quedan estas diferencias:

- Connected Apps enseña los servicios por su nombre, sin sus logos, y ofrece menos.
- De fábrica, Bloodycord oculta los mensajes de personas bloqueadas y pliega los largos, y no pone ausente solo. Yapfast hace lo contrario.

El resto de los ajustes, los temas, el cambio de cuenta, el reenvío y el inicio de sesión no se compararon otra vez. Las capturas de la galería enlazadas arriba son anteriores a estos cambios.

## Abrir la interfaz con datos inventados

`python3 tools/yapfast/window.py show` abre la ventana de `target/check` en la pantalla de quien lo ejecuta, contra el servidor falso. Usa una carpeta personal y un llavero temporales: no lee la sesión guardada ni se conecta a Discord. Necesita `target/check` y la carpeta de `tools/yapfast/reference.py`.

## Interpretaciones

- El espacio de 8 px se aplica entre grupos de mensajes. Dentro de un grupo no hay separación.
- El estado de una persona combina color y forma, para no depender solo del color.
