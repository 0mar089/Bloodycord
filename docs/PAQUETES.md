# Paquetes para Linux

| Paquete | Script | Dependencias |
|---|---|---|
| `.deb` | `scripts/package-deb.sh` | Las instala `apt`. Incluye `wgpu-native`, rlottie y un FFmpeg mínimo. |
| `.AppImage` y `.tar.gz` | `scripts/package-portable.sh` | Van dentro. No se instala nada. |

## Qué lleva el paquete portátil

- **Bibliotecas:** el script recorre con `ldd` lo que enlaza el programa y lo copia, así que una dependencia nueva entra sola. El programa las busca primero en su carpeta (`DT_RPATH`).
- **Imágenes animadas:** rlottie (stickers Lottie) y FFmpeg con solo MP4 y H.264 (enlaces de GIF), unos 3 MB. El programa las abre en marcha y `ldd` no las ve, así que las prepara `scripts/motion-libs.sh`, también para el `.deb`. La primera vez descarga el código de FFmpeg y comprueba su SHA-256.
- **Compartidas con el controlador gráfico** (`lib/shared`: Wayland, XCB, Vulkan, expat, zlib…): se usa la copia del sistema y la incluida solo si falta. Una copia vieja podría impedir que cargue el controlador.
- **Herramientas** (`tools`): `secret-tool`, y `portal`, que sustituye a `zenity` y `xdg-open` mediante xdg-desktop-portal. Si el sistema tiene las suyas, se usan esas.
- **Fuente de reserva:** DM Sans. Sin ninguna fuente en el sistema, la ventana no se abre.
- **Licencias** (`licenses`): la de cada parte incluida y `packages.txt`, con la versión exacta del paquete fuente de Ubuntu.

## Qué no se puede incluir

- **glibc:** el controlador gráfico usa la del sistema. Hace falta la 2.38 o posterior, porque se compila en Ubuntu 24.04. Para sistemas más antiguos habría que compilar en uno más antiguo.
- **Controlador gráfico con Vulkan:** depende de la tarjeta y del núcleo.
- **Servicio de llavero** (GNOME Keyring, KWallet…): es del escritorio. Sin él, la sesión dura hasta cerrar la aplicación.
- **xdg-desktop-portal:** solo hace falta si tampoco hay `zenity` o `xdg-open`.

Solo hay versión para x86-64.

## Comprobado el 30/12/2026

| Sistema | Resultado |
|---|---|
| Ubuntu 24.04, el equipo de desarrollo | Render con la GPU, desde la carpeta y desde el AppImage |
| Ubuntu 26.04 (raíz de Ubuntu Core 26 aislada) | Render y ventana en Xvfb, con Vulkan por software |
| Debian 13 (contenedor sin escritorio) | Render y ventana en Xvfb, con Vulkan por software |
| Ubuntu 22.04 y Alpine | No sirven. Se cierra y explica qué falta |

`secret-tool` guardó, leyó y borró un dato en un llavero GNOME temporal. El diálogo de archivos y el navegador se probaron con un portal simulado.

**Sin comprobar:** Fedora, Arch, openSUSE, KDE, tarjetas NVIDIA, un escritorio real distinto de Ubuntu 24.04 y el inicio de sesión en Discord desde el paquete portátil.

## Arranque del AppImage

El script necesita el [arranque oficial 20251108](https://github.com/AppImage/type2-runtime/releases/tag/20251108) (`runtime-x86_64`) en `~/.cache/bloodycord/appimage-runtime-20251108-x86_64`, o en la ruta de `APPIMAGE_RUNTIME`, y comprueba su SHA-256. Si no está, solo crea el `.tar.gz`.

Si un sistema no permite montar AppImage, funciona con `./ARCHIVO.AppImage --appimage-extract-and-run`.
