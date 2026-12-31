Bloodycord is a native Linux client for Discord written in Blood. This **alpha for testing** includes the latest profiles, friends, settings, message actions and multi-account changes.

> Discord does not allow unofficial clients and may suspend the account. Use a test account.

## Download

- **`.deb`**: install or update on Ubuntu 24.04 with `sudo apt install ./bloodycord_*.deb` from the directory containing the downloaded package.
- **`.AppImage`**: a single file. Allow it to run as a program and open it. Nothing has to be installed.
- **`.tar.gz`**: the same program in a folder. Unpack it and run `./bloodycord`.

Your system needs an x86-64 processor, glibc 2.38 or later, a graphics driver with Vulkan and, to stay signed in, a keyring such as GNOME Keyring or KWallet. Ubuntu 22.04, Debian 12 and Alpine are not supported.

If the AppImage does not open, run it from a terminal with `--appimage-extract-and-run`.

## Not tested yet

- Signing in to Discord with this build, whose TLS library changed. An earlier build did sign in.
- Real desktops other than Ubuntu 24.04, KDE, and NVIDIA cards. Other distributions were only opened in containers with software graphics.
- Voice, video and calls are not included.

[What it does](https://github.com/0mar089/Bloodycord/blob/master/CHANGELOG.en.md) · [Package details](https://github.com/0mar089/Bloodycord/blob/master/docs/PAQUETES.md)

---

Bloodycord es un cliente nativo de Discord para Linux escrito en Blood. Esta **alfa para probar** incluye los últimos cambios de perfiles, amigos, ajustes, acciones de mensajes y multi-cuenta.

> Discord no permite clientes no oficiales y puede suspender la cuenta. Usa una cuenta de pruebas.

## Descarga

- **`.deb`**: instala o actualiza en Ubuntu 24.04 con `sudo apt install ./bloodycord_*.deb` desde la carpeta que contiene el paquete descargado.
- **`.AppImage`**: un solo archivo. Permite que se ejecute como programa y ábrelo. No hay que instalar nada.
- **`.tar.gz`**: el mismo programa en una carpeta. Descomprímela y ejecuta `./bloodycord`.

El sistema necesita un procesador x86-64, glibc 2.38 o posterior, un controlador gráfico con Vulkan y, para conservar la sesión, un llavero como GNOME Keyring o KWallet. No funciona en Ubuntu 22.04, Debian 12 ni Alpine.

Si el AppImage no se abre, ejecútalo desde una terminal con `--appimage-extract-and-run`.

## Sin probar todavía

- Iniciar sesión en Discord con esta versión, que cambia la biblioteca TLS. Una versión anterior sí lo consiguió.
- Escritorios reales distintos de Ubuntu 24.04, KDE y tarjetas NVIDIA. Las demás distribuciones solo se abrieron en contenedores, con gráficos por software.
- No incluye voz, vídeo ni llamadas.

[Qué hace](https://github.com/0mar089/Bloodycord/blob/master/CHANGELOG.es.md) · [Detalles del paquete](https://github.com/0mar089/Bloodycord/blob/master/docs/PAQUETES.md)
