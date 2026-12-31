# Paquetes para Linux

| Paquete | Script | Dependencias |
|---|---|---|
| `.deb` | `scripts/package-deb.sh` | Las instala `apt`. Incluye `wgpu-native`, rlottie y un FFmpeg mínimo. |
| `.AppImage` y `.tar.gz` | `scripts/package-portable.sh` | Van dentro. No se instala nada. |

## Qué lleva el paquete portátil

- **Bibliotecas:** el script recorre con `ldd` lo que enlaza el programa y lo copia, así que una dependencia nueva entra sola. El programa las busca primero en su carpeta (`DT_RPATH`).
- **Imágenes animadas:** rlottie (stickers Lottie) y FFmpeg con solo MP4 y H.264 (enlaces de GIF), unos 3 MB. El programa las abre en marcha y `ldd` no las ve, así que las prepara `scripts/motion-libs.sh`, también para el `.deb`. La primera vez descarga el código de FFmpeg y comprueba su SHA-256.
- **Cifrado de llamadas:** `libdave.so`, que compila `scripts/build-libdave.sh` desde una versión fija. Los scripts de paquetes ya la incluyen, pero todavía no se ha generado ninguno con ella.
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
| Ubuntu 26.04, Debian 13, Fedora 45, Arch y openSUSE Tumbleweed (contenedores en GitHub, sin fuentes ni escritorio) | El AppImage dibuja, el `.tar.gz` abre la ventana en Xvfb y `secret-tool` arranca, con Vulkan por software |
| Ubuntu 22.04 y Alpine | No sirven. Se cierra y explica qué falta |

`secret-tool` guardó, leyó y borró un dato en un llavero GNOME temporal. El diálogo de archivos y el navegador se probaron con un portal simulado.

**Sin comprobar:** escritorios reales distintos de Ubuntu 24.04, KDE, tarjetas NVIDIA y el inicio de sesión en Discord desde los archivos publicados.

## Publicar una versión

`.github/workflows/release.yml` compila los paquetes en Ubuntu 24.04, pasa `blood check` y `blood test`, y los abre en esas cinco distribuciones con `scripts/check-portable.sh`. En una rama solo comprueba, y solo si cambia algo del empaquetado.

1. Cambia la versión en `package.blood` y `src/app/app.blood`, los historiales de cambios y `packaging/release-notes.md`.
2. Con todo en `master`, sube una etiqueta `vX.Y.Z-alpha`. Si las comprobaciones pasan, se publica como prelanzamiento en [Releases](https://github.com/0mar089/Bloodycord/releases), con `SHA256SUMS`.

## Arranque del AppImage

El script necesita el [arranque oficial 20251108](https://github.com/AppImage/type2-runtime/releases/tag/20251108) (`runtime-x86_64`) en `~/.cache/bloodycord/appimage-runtime-20251108-x86_64`, o en la ruta de `APPIMAGE_RUNTIME`, y comprueba su SHA-256. Si no está, solo crea el `.tar.gz`.

Si un sistema no permite montar AppImage, funciona con `./ARCHIVO.AppImage --appimage-extract-and-run`.
