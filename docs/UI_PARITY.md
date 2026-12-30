# Paridad visual con Discord

Las medidas y los colores salen de la especificación del encargo. El entorno no tenía acceso a Discord, así que **no se ha comparado con capturas del cliente oficial**. Lo comprobado es que Bloodycord cumple esos valores.

Bloodycord conserva su marca. Los iconos de contorno son de [Lucide](https://lucide.dev) y los rellenos están dibujados para Bloodycord. Ninguno es de Discord ni de Yapfast.

## Cómo se ha comprobado

- `tools/ui_gallery.blood` dibuja 53 secciones a 1280 × 800 con densidad 2×, y `GALLERY_SIZE=960x600` cambia el tamaño. Se revisaron una a una buscando desalineaciones y tamaños distintos en el mismo componente.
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
| Imágenes | Hasta 550 × 350, dos por fila si hay varias, radio 8, stickers de 160, vistas previas de 432 | [imágenes](capturas/media.png) |
| Menú contextual | 188 px, filas de 32, se abre en el puntero | [menú](capturas/context-menu.png) |
| Ajustes | Barra lateral de 266 px, contenido de 696 como máximo (960 en perfiles y temas), interruptores de 48 × 24 | [perfil](capturas/settings.png), [voz](capturas/set-voice.png), [atajos](capturas/set-keybinds.png), [búsqueda](capturas/set-search.png), [accesibilidad](capturas/accessibility.png), [temas](capturas/themes.png) |
| Cambio rápido y búsqueda | 500 px de ancho, 400 de alto como máximo, filtros en pastillas | [Ctrl+K](capturas/switcher.png), [búsqueda](capturas/search.png) |
| Amigos | Pestañas, filas de 64 | [todos](capturas/friends.png), [pendientes](capturas/pending.png), [añadir](capturas/add-friend.png), [bloqueados](capturas/blocked.png), [menú](capturas/person-menu.png) |
| Mensajes directos | Avatar de 32, vista previa de 12 px, contador | [conversación](capturas/direct.png) |
| Diálogos | Confirmar y explorar canales | [borrar](capturas/delete.png), [explorar](capturas/browse.png) |

Los valores exactos están en `src/ui/tokens.blood`. Solo Bonfire usa todos; los demás temas conservan sus colores.

## Yapfast y Bloodycord, pieza a pieza

Referencia: Yapfast en `98f12ca`, carpeta `crates/yapfast-iced/src`. Las medidas se leyeron de su código y el código de Bloodycord es propio. **No se han comparado capturas de los dos programas**: Yapfast necesita herramientas que no estaban en el equipo (Weston, Deno, protoc y sus dependencias de Rust). Solo se miró la captura de su README.

| Yapfast | Bloodycord |
| --- | --- |
| Barra de usuario y menús de audio | `src/ui/account.blood` |
| Menú de cuenta y elección de estado | `src/ui/account.blood`, `src/ui/status.blood` |
| Diálogo de estado personalizado | `src/ui/status.blood`, `src/app/around.blood` |
| Tarjeta de perfil y panel lateral | `src/ui/profiles.blood` |
| Perfil completo | `src/ui/profile_full.blood` |
| Editor del perfil propio | `src/ui/profile_edit.blood`, `src/app/profile.blood` |
| Amigos, añadir y bloqueados | `src/ui/friends.blood`, `src/app/people.blood` |
| Solicitudes de amistad, mensajes y spam | `src/ui/requests.blood` |
| Marco, navegación y búsqueda de ajustes | `src/ui/settings.blood`, `src/ui/settings_catalog.blood` |
| Controles de los formularios | `src/ui/settings_form.blood`, `src/ui/components/controls.blood` |
| Páginas de ajustes | `src/ui/settings_pages.blood`, `src/app/options.blood` |
| Operaciones con Discord | `src/platform/social.blood`, `src/core/profile.blood` |

## Diferencias que quedan

- **Perfiles y ajustes.** Los textos son propios. Faltan decoraciones, efectos y colores del perfil, el cambio de cuenta y las páginas de plugins en marcha. «About me» no ajusta las líneas largas. Las causas están en [LIMITACIONES.md](LIMITACIONES.md).

- **Emoji en el campo de texto.** Se ve el nombre (`:thumbs_up:`) hasta enviar el mensaje. En los mensajes salen en color.
- **Cursiva.** Blood no permite elegir la variante cursiva de una familia. El énfasis usa un peso mayor.
- **Fuente.** DM Sans va dentro del ejecutable, como en Yapfast.
- **Imágenes animadas.** Los avatares e iconos de servidor animados se quedan en el primer fotograma. En el selector, los stickers se mueven con el puntero encima.
- **GIF.** La búsqueda no tiene favoritos ni sugerencias. Los de la demo son ejemplos locales.
- **Datos de Discord.** La lista de miembros enseña las primeras 100 filas y los perfiles no muestran roles, insignias ni portada.
- **Etiqueta de bot.** No se muestra, porque la sincronización no guarda ese dato.
- **Marca.** El logo y el dibujo de los iconos son distintos a propósito.

## Interpretaciones

- El espacio de 8 px se aplica entre grupos de mensajes. Dentro de un grupo no hay separación.
- El estado de una persona combina color y forma, para no depender solo del color.
