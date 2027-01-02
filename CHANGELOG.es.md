# Historial de cambios

[Resumen](CHANGELOG.md) · [English](CHANGELOG.en.md) · [简体中文](CHANGELOG.zh-CN.md)

## Sin publicar

**Documentación**

- Los README en los tres idiomas enseñan capturas de la ventana real con gente inventada, explican en qué sistemas se ha probado y en cuáles no, y cómo ver la demo sin cuenta. Las hace `tools/yapfast/readme_demo.py`. La ventana no se ha probado en Windows ni en macOS.

**Seguridad**

- Los documentos dicen ahora que Bloodycord se presenta a Discord como Firefox, que sigue siendo un cliente no oficial y que la cuenta puede acabar baneada.

**Llamadas de voz**

- En Linux puedes entrar en canales de voz de servidor y llamar o responder a una persona, con sonido en los dos sentidos: silenciar, ensordecer, elegir micrófono y salida, ver quién habla y seguir en la llamada mientras navegas. La interfaz sigue a Yapfast. Comprobado contra un servidor de voz local con el cifrado de Discord y sonido sintético, **no con el Discord real**. Sin vídeo, pantalla compartida ni llamadas de grupo. Al compilar hacen falta `libopus-dev`, `libsodium-dev`, `libspeexdsp-dev` y `libpulse-dev`, y `scripts/build-libdave.sh` para el cifrado. [Detalle](docs/VOZ.md).
- Las llamadas suenan más seguidas: la espera se adapta a la red, y los altavoces y el micrófono llevan cada uno su ritmo. En las pruebas locales no hay cortes con PulseAudio ni PipeWire, con relojes que no coinciden, con parones de red ni con el equipo cargado.
- El borde verde ya no se queda en tu cuenta por un ventilador o por la voz del otro en los altavoces. El micrófono aprende cómo suena la habitación.
- Supresión de ruido, cancelación de eco, ganancia automática y los dos volúmenes, en Ajustes, Voz. Sin auriculares puede quedar algo de eco.
- Sonidos suaves, hechos por el programa, al silenciar, ensordecer, entrar y salir de una llamada, y para las llamadas entrantes y salientes. En Ajustes, Sonidos hay un interruptor y un volumen.
- El código de las llamadas y del inicio de sesión ya existe para Windows y macOS: micrófono, altavoces, cifrado y el llavero del sistema. Compila y pasa las pruebas en las máquinas de GitHub, pero nadie ha abierto ahí la ventana, ni ha entrado, ni ha llamado. `scripts/native-deps.ps1` y `scripts/native-deps.sh` consiguen las bibliotecas.

**Mensajes**

- Con una cuenta de Discord puedes editar y borrar mensajes, responder, reaccionar, fijar, reenviar a un máximo de cinco sitios y marcar como no leído. El menú, la barra bajo el puntero, las reacciones, el cuadro de edición, los mensajes fijados y los dos diálogos siguen a Yapfast. Nada cambia en pantalla antes de que Discord acepte, un rechazo dice por qué y nada se envía dos veces. El menú solo ofrece lo que permiten los permisos. Comprobado contra el servidor falso local y con pruebas unitarias, no contra el Discord real. Un mensaje fijado que este equipo no ha cargado todavía no se puede abrir desde la lista.
- Las marcas de lectura van a Discord y vuelven de él (Ajustes, Discord). Las lecturas de un mismo segundo viajan juntas y un canal solo cuenta como leído mientras la ventana tiene el teclado. X11 no dice qué ventana lo tiene, así que allí un canal abierto cuenta siempre. Los canales sin acceso se pueden mostrar bloqueados; Bloodycord nunca pide lo que contienen. Los cambios de roles hechos con la conexión abierta no actualizan los permisos hasta la siguiente conexión.
- `tools/yapfast/reference.py` ejecuta Yapfast con sus propias personas inventadas y hace capturas, para comparar los dos programas. Nunca usa una cuenta.
- La barra de escribir, el cuadro que edita un mensaje y «About me» admiten varias líneas: Mayús+Intro añade una, las largas saltan solas y el cuadro crece hasta media ventana. En los tres funcionan la selección con ratón y teclado, el paso por palabras, copiar, cortar, pegar, deshacer y rehacer, y un emoji va donde está el cursor. El texto de un método de entrada se ve mientras se compone, pero su ventana de candidatos no sigue al cursor.
- La conversación sigue a Yapfast: la cabecera de un mensaje directo con la actividad de la persona, la bienvenida al principio, los separadores y el espacio entre mensajes. La barra sobre un mensaje ya no desaparece cuando el puntero llega a sus botones.
- Una segunda comparación con Yapfast, en vivo y con dos tamaños de ventana, corrigió los mensajes: títulos, citas, listas, marcas anidadas, cursiva real, fechas, enlaces con nombre, menciones con el nombre actual, tarjetas de enlace completas, imágenes con spoiler y letras chinas, japonesas, coreanas, tailandesas y devanagari, que salían en blanco. Las respuestas enseñan a quién y a qué responden y pueden dejar de avisar. El tema del canal está en la cabecera y una línea «NEW» marca dónde lo dejaste.
- Las encuestas de Discord, que salían como mensajes vacíos, se leen y se votan. Los mensajes que los bots hacen por piezas enseñan su texto, imágenes y botones, pero solo se pulsan los enlaces. Todavía no se crean ni se cierran encuestas.
- El selector de GIF, emoji y stickers sigue a Yapfast, y los stickers de Discord ya cargan. Antes no lo hacían nunca.
- El buscador rápido enseña los sitios que abriste y los que tienen menciones, filtra por tipo (`@`, `#`, `!`, `*`) y funciona con las flechas. Los servidores y los canales tienen un menú real en vez de ajustes de muestra. Silenciar ahí solo cuenta en este equipo. Con una cuenta ya no salen «Events» ni «Browse Channels», porque solo tenían datos de muestra.
- Los mensajes fijados conservan su formato y los avisos ya no destapan los spoilers. Todo esto se comprobó con pruebas unitarias y el servidor falso local, no con el Discord real.

**Licencia**

- Bloodycord pasa a ser software libre con la GPL, versión 3 o posterior, la licencia de Yapfast. Así se pueden portar partes de su interfaz, que los avisos enumeran archivo por archivo.

**Perfiles, estados, amigos y ajustes**

- Los avatares animados, los marcos de avatar, las placas y los efectos de perfil se mueven. Antes se quedaban en el primer fotograma. Como en Yapfast, empiezan al poner el puntero sobre la tarjeta, la fila o el grupo de mensajes, y el resto del tiempo están quietos. Los banners animados se mueven siempre. Se apagan en Ajustes, Accesibilidad y Apariencia. Comparado en ventana real con Yapfast y el servidor falso, no con el Discord real.
- Marcos alrededor de la tarjeta de perfil, letras propias de los nombres, y placas con los colores de Yapfast.
- En un servidor cada persona sale con su apodo, avatar, color de rol y adornos de ese servidor. La lista de miembros añade el icono de rol, la corona, la gema de mejora, el reloj de silenciado, la etiqueta de aplicación y el icono de lo que hace cada uno.
- La actividad del perfil usa el icono del juego si no trae imagen, y sus botones preguntan antes de abrir la página, con el sitio al que van.
- La tarjeta de perfil se abre junto a la lista o al avatar y ya no se mueve al pulsar dentro. El banner sale centrado. El clic derecho sobre el avatar lo muestra en grande.
- Barra inferior nueva: avatar con estado, segunda línea con el estado personalizado, y micrófono, auriculares y ajustes. Al lado del micrófono y de los auriculares se abre un menú que explica que todavía no hay audio.
- Tarjeta de cuenta con editar perfil, estado, estado personalizado, copiar ID y ajustes.
- Estado personalizado con selector de emoji, caducidad y borrado. La ventana sigue abierta hasta que Discord contesta y enseña el error si lo rechaza.
- Editor del perfil propio, principal o por servidor: nombre, pronombres, avatar, banner, color y «About me», con vista previa, contador y aviso de cambios sin guardar. Lo que exige Nitro sale desactivado y lo dice.
- Perfiles de otras personas en tarjeta, panel lateral de los mensajes directos y ventana completa: banner, insignias, roles, actividad, nota privada, cuentas enlazadas, amigos y servidores en común.
- Amigos: enviar solicitudes, aceptar, rechazar, cancelar, eliminar, bloquear y desbloquear. Página de solicitudes con las recibidas, las enviadas, las de mensajes y el spam. Apodos que solo ves tú.
- Ajustes rehechos: 19 páginas con buscador. Entre los nuevos: notificaciones de escritorio, vistas previas de enlaces, acortar mensajes largos, dividir los de más de 2000 caracteres, quitar el rastreo de los enlaces, no avisar al responder, formato de fecha, fuente, inicio con el sistema, ausente automático, modo streamer y grabar atajos pulsando las teclas.
- Cuentas enlazadas y aplicaciones autorizadas: ver, mostrar en el perfil, desvincular y retirar el acceso.
- Lo que necesita algo que Bloodycord no tiene (audio, plugins, actualizaciones) sale desactivado y explica qué falta.
- Discord puede pedir un CAPTCHA al añadir a alguien. Bloodycord no lo resuelve: indica que se haga en el cliente oficial.
- La ventana de ajustes, el menú de cuenta, el diálogo de estado, las pantallas de amigos y solicitudes y la barra de inicio están ahora portadas de Yapfast, con sus iconos, y comparadas lado a lado con él a 1280×800. Con ellas llegan la columna «Active Now» con lo que hacen tus amigos, un campo que filtra conversaciones, una sola fila para la solicitud y el mensaje de una persona, y restablecer los ajustes tarjeta a tarjeta. Probado solo con cuentas inventadas.
- Temas: los 21 de Yapfast con sus colores exactos (siete son nuevos, y Void, Graphite y Lavender pasan a ser los de Yapfast), una miniatura de cada uno, un editor para los 44 colores con selector, importar y exportar en el formato de Yapfast, y su catálogo público de GitHub, del que solo se toman los colores. Los dos «colores propios» se convierten en un tema tuyo. Probado con archivos y paquetes inventados para las pruebas. El catálogo no se abrió desde el programa.
- Las páginas de ajustes siguen los nombres, explicaciones, barras con marcas y botones de información de Yapfast. Mensajes y Accesibilidad enseñan un ejemplo que cambia con ellos, Discord lista las cuentas bloqueadas, y Modo streamer y Acerca de tienen sus tarjetas. Comparado con Yapfast a 1280×800.
- Los perfiles están ahora portados de Yapfast: la tarjeta, el panel lateral y la ventana completa con las pestañas de tablón, actividad, lista de deseos y amigos y servidores en común. Enseñan decoraciones de avatar, placas, etiquetas de servidor, efectos de perfil, los dos colores del tema y los colores de los nombres. Cada cosa se puede apagar. Los efectos y las decoraciones no se mueven, las tipografías de los nombres no se dibujan y los botones de las actividades no están.
- En un ordenador puede haber más de una cuenta con la sesión iniciada. «Switch Accounts», en el menú de la cuenta, las enseña, y «Manage Accounts» añade una con el código QR, cambia de una a otra y cierra la sesión de una en una. Cada cuenta tiene su entrada en el llavero, su archivo de caché y sus preferencias. La cuenta en pantalla sigue conectada mientras otra inicia sesión, y nada de lo escrito para una puede salir como otra. La sesión guardada por una versión anterior pasa a su propia entrada. Solo hay una cuenta conectada a la vez, así que las demás no reciben avisos. Probado solo contra el servidor falso local.
- La página «Profiles» sigue la de Yapfast: pestañas «Main Profile» y «Per-server Profiles», color del banner con su código y nueve muestras, los dos colores del tema con un selector (solo con Nitro) y una vista previa con la decoración, el estado y el tema que tendrá el perfil. No se puede salir con cambios sin guardar: la barra se pone roja y tiembla. Los colores del tema no se han probado en Discord real.
- Icono en la bandeja con menú (abrir, modo streamer, salir). «Close to tray» cierra la ventana y mantiene la sesión, y el icono la vuelve a abrir. Sin bandeja, cerrar la ventana sigue saliendo del programa. Comprobado en X11 y en una sesión GNOME Wayland sin pantalla, con un sustituto de la bandeja; no se ha probado en un panel real de KDE o GNOME.
- Atajos globales para abrir Bloodycord y cambiar el modo streamer, a través del portal GlobalShortcuts del escritorio. El ajuste lo avisa si el escritorio no lo tiene, como GNOME 46. Comprobado solo con un sustituto del portal.
- El modo streamer tapa lo que elijas (usuarios, nombres, avatares, mensajes, detalles del perfil, estados, servidores y más) con formas o barras, lo enseña bajo el puntero y se activa mientras corre un programa de captura. Soft y Strong se dibujan como Hidden, igual que Yapfast con la GPU. No tapa los nombres dentro de los menús ni las etiquetas de accesibilidad.
- El registro de Advanced tiene «Copy» y «Clear».
- Comparado con Yapfast a 1280 × 800 y 960 × 600. Los menús de personas y servidores tienen su tamaño y sus iconos, una solicitud de mensaje larga ocupa dos líneas, la placa de nombre solo sale en la conversación abierta o señalada, y el perfil sigue junto al mensaje directo en una ventana de 960 px. Lo que aún difiere está en UI_PARITY.md.

Probado con datos de prueba, un servidor local que imita a Discord y la ventana en una pantalla virtual. **Sin probar** con una cuenta real de Discord, ni las notificaciones y el inicio automático en un escritorio real.

## v0.0.6-alpha · 30/12/2026

**Cuenta de Discord (solo Linux)**

- Inicio de sesión por QR, con el token en el llavero del sistema y nunca en SQLite.
- Servidores, categorías, canales, mensajes directos, amigos y los últimos 50 mensajes de cada canal.
- Mensajes en directo por el Gateway, con suscripción al servidor abierto para que lleguen también en servidores grandes.
- Enviar texto y respuestas, cargar mensajes anteriores y abrir un mensaje directo desde la lista de amigos.
- Fotos de perfil, iconos de servidor, imágenes del chat, vistas previas de enlaces, emojis del servidor y stickers. Un clic abre la imagen en grande.
- Enviar imágenes y otros archivos, hasta diez por mensaje, y stickers.
- Aviso de que alguien está escribiendo en mensajes directos, grupos y canales de servidor, en los dos sentidos: Discord también sabe cuándo escribes tú.
- Estado de cada persona (conectado, ausente, no molestar, desconectado o en el móvil) y su estado personalizado o actividad, en mensajes directos, amigos, perfiles y lista de miembros. La pestaña Online de amigos funciona con una cuenta.
- Lista de miembros del propio servidor, con los grupos de Discord y las primeras 100 personas.
- Tarjeta de cuenta sobre el panel de usuario, para cambiar tu estado y poner un estado personalizado que puede borrarse solo.
- Los emojis y stickers animados (también los Lottie), los archivos GIF y los enlaces de GIF se mueven mientras están en pantalla. Con **Reduced motion** se quedan quietos.
- Pestaña de GIF en el selector: búsquedas populares, GIF del momento y buscador. Un clic envía el GIF.
- Si Discord pide un CAPTCHA, el usuario lo completa en su navegador. Bloodycord nunca lo resuelve.

**Interfaz**

- La ventana tiene su propia barra de título y se puede mover, redimensionar, minimizar y maximizar. El botón de apagado ya no está.
- Tamaños, disposición y tema predeterminado (Bonfire) de Yapfast, con DM Sans e iconos rellenos incluidos. Se añade el tema Yap.
- Emojis en color en mensajes y reacciones. El selector tiene 1906 emojis con buscador, categorías y recientes.
- Las horas y fechas de los mensajes usan la zona horaria local.
- Iconos vectoriales, desplazamiento por píxel, contador de no leídos y vista previa de mensajes directos.
- Cada paso de la rueda mueve el chat 120 px en vez de 24, con una animación corta.
- Corregido: se perdían letras cuando llegaban varias teclas en el mismo fotograma, y el último mensaje aparecía cortado.
- Corregido: tras subir por un historial largo, la rueda no volvía al último mensaje.

**Paquete y plataformas**

- Paquete `.deb` que declara todas las dependencias, incluidos la herramienta del llavero y el diálogo de archivos.
- `.AppImage` y `.tar.gz` portátiles con las bibliotecas, la herramienta del llavero y un diálogo de archivos dentro, para otros Linux con glibc 2.38 o posterior. [Detalles](docs/PAQUETES.md).
- [Descargas en GitHub](https://github.com/0mar089/Bloodycord/releases), compiladas y publicadas automáticamente a partir de una etiqueta.
- Actualización a Blood 0.0.28. TLS usa ahora AWS-LC, incluido en el programa, en lugar del OpenSSL del sistema.
- Scripts de compilación para Linux, macOS y Windows. La comprobación de macOS en CI se inicia a mano.
- README en inglés, español y chino.

**Verificación**

- `blood check`, 46 de 46 pruebas y `scripts/check-session.sh` contra un servidor local, con sustitutos del navegador y de `secret-tool`.
- Primera prueba con Discord real el 30/12/2026: el móvil aprobó el QR y después Discord pidió un CAPTCHA. La página para completarlo se añadió más tarde.
- Ese mismo día, más tarde, el propietario inició sesión en Discord real, chateó y vio las fotos de perfil de los demás. En una versión posterior confirmó que los stickers, los GIF y las fotos de los servidores funcionan.
- **Sin confirmar en Discord real:** la nueva biblioteca TLS (aquel inicio de sesión usó OpenSSL), el envío de archivos, stickers y GIF, la búsqueda de GIF, los mensajes en directo en servidores grandes, el aviso de escritura, los estados, la lista de miembros y el cambio de tu propio estado.
- El `.deb` se comprobó con una instalación simulada en Ubuntu 24.04, no con una real.
- Antes de cada publicación, GitHub abre el paquete portátil en contenedores de Debian 13, Ubuntu 26.04, Fedora, Arch y openSUSE, con gráficos por software. **Sin comprobar:** escritorios reales de esos sistemas, KDE, tarjetas NVIDIA y el inicio de sesión en Discord desde los archivos publicados.
- Tras probar la aplicación el 30/12/2026, el propietario dijo que funciona bien, sin detallar qué funciones.

## v0.0.5-ui-parity · 30/12/2026

- Bonfire pasa a ser la paleta predeterminada, con la fuente del sistema y medidas al estilo de Yapfast.
- Barra de canales plegable, acciones al pasar el puntero por un mensaje y tarjetas de perfil.
- La ventana se cierra correctamente desde la propia aplicación.
- Actualización a Blood 0.0.27.
- **Verificación:** `blood check`, 12 de 12 pruebas, compilación con GPU y ventana real en Xvfb. No se comprobó el botón de cierre de GNOME en Wayland.

## v0.0.4-repo-organizado · 29/12/2026

- Aplicación, interfaz, núcleo, almacenamiento y plataforma agrupados en `src/`, con carpetas propias para pruebas, temas y traducciones.
- Script de compilación, comprobaciones automáticas en GitHub y un comando que dibuja la interfaz en un PNG.
- Sin funciones nuevas para el usuario.
- **Verificación:** `blood check`, 11 de 11 pruebas, compilación con GPU y render del PNG.

## v0.0.3-ui-alpha · 29/12/2026

- Interfaz sin conexión: navegación, chat, búsqueda, borradores, mensajes directos, amigos, perfiles y ajustes, con datos de ejemplo.
- 21 temas que cambian al momento y navegación en 12 idiomas.
- Preferencias e historial local guardados en SQLite.
- **Verificación:** 11 de 11 pruebas y ventana real en Xvfb. En una sola muestra, la memoria fue de unos 124,5 MiB a los 2 s, por encima del objetivo de 30 MB, y la CPU en reposo, del 0,043 % de un núcleo. [Condiciones](docs/BENCHMARKS.md).

## v0.0.2-alpha · 29/12/2026

- Caché SQLite en disco con migraciones versionadas, cargada antes de la interfaz.
- **Verificación:** 2 de 2 pruebas. Aún no se podía abrir la ventana porque faltaba `wgpu-native v29`.

## v0.0.1-alpha · 29/12/2026

- Primera interfaz nativa que compila: servidores, canales, mensajes y miembros.
- Documentos iniciales de arquitectura, limitaciones y roadmap.
- **Verificación:** `blood check` y compilación. No había pruebas y no se podía abrir la ventana.
