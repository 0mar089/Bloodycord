# Bloodycord

<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Icono de Bloodycord">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>Una carcasa nativa de cliente estilo Discord escrita en Blood.</strong><br>
  Sin navegador integrado. Arranque local. Alcance pre-alpha honesto.
</p>

<p align="center">
  <a href="README.md">README</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="https://github.com/0mar089/Bloodycord/actions">CI</a> ·
  <a href="docs/UI.md">Inventario de UI</a>
</p>

<p align="center">
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.28-7b61ff" alt="Blood 0.0.28"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/estado-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="Estado de CI"></a>
</p>

> [!WARNING]
> **Bloodycord es un cliente no oficial.** Discord no permite usarlos con cuentas de usuario y puede cerrar la cuenta. Ante Discord se presenta como Firefox, y eso no evita el riesgo. No entres con tu cuenta personal ni con ninguna que no quieras perder: para probarlo, usa la [demo sin cuenta](#ver-la-demo-sin-cuenta).

## Capturas

Es la ventana real de Bloodycord en Linux, conectada a un servidor falso local. Las personas, las conversaciones y los dibujos son inventados.

<p align="center">
  <img src="docs/demo/server.png" alt="Un canal de servidor con una imagen, reacciones, respuestas y la lista de miembros">
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/demo/profile.png" alt="Tarjeta de perfil sobre la conversación"><br><b>Perfiles</b>: banner, actividad, biografía y roles</td>
    <td width="50%"><img src="docs/demo/direct.png" alt="Conversación directa con el panel de perfil"><br><b>Mensajes directos</b>: imágenes, respuestas y reacciones</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/friends.png" alt="Lista de amigos conectados"><br><b>Amigos</b>: estados, actividad y solicitudes</td>
    <td width="50%"><img src="docs/demo/formatting.png" alt="Canal con títulos, listas, código, citas y un spoiler"><br><b>Formato</b>: títulos, listas, código, citas y spoilers</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/emoji.png" alt="Selector de emoji abierto"><br><b>Selector</b> de GIF, emoji y stickers</td>
    <td width="50%"><img src="docs/demo/switcher.png" alt="Buscador rápido abierto"><br><b>Buscador rápido</b> con Ctrl+K</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/themes.png" alt="Ajustes de apariencia con los temas"><br><b>Temas</b> claros y oscuros, y un editor propio</td>
    <td width="50%"><img src="docs/demo/light.png" alt="El mismo canal con el tema claro Lavender"><br>El tema claro <b>Lavender</b></td>
  </tr>
</table>

La interfaz está en inglés. Parte de los menús se traduce a otros 11 idiomas.

## ¿Qué es Bloodycord?

Bloodycord es una carcasa experimental de escritorio nativa inspirada en la densidad de información y la distribución de las aplicaciones modernas de chat. Está escrita en [Blood](https://github.com/anomalyco/blood), utiliza su paquete de UI nativa y carga el estado local antes de cualquier futura capa de red.

El objetivo es construir una base rápida y transparente para un cliente de chat nativo: sin navegador embebido, sin servicios ocultos y sin fingir que las partes inacabadas ya funcionan.

## ¿Qué funciona ahora?

- Ventana nativa con rail de servidores, sidebar de canales, timeline de mensajes y panel de miembros.
- Caché SQLite en `~/.local/share/bloodycord/cache.db`.
- Migraciones versionadas para servidores, canales, mensajes, preferencias e historial local.
- Carga tipada de la caché antes del primer frame de la UI.
- Chat offline, DMs, búsqueda, borradores, perfiles, ajustes y eventos locales simulados.
- 21 paletas integradas y catálogos de navegación para 12 idiomas.
- Tests headless de storage/UI y smoke test que genera un PNG offscreen.
- Build GPU de Linux verificado con `wgpu-native v29.0.1.1`.

Linux incluye inicio de sesión por QR, token en el llavero, varias cuentas, sincronización mediante Gateway y enviar, editar, borrar y reaccionar a mensajes: servidores, categorías, canales, DMs, amigos y los últimos 50 mensajes por canal. El inicio de sesión y el chat se han usado con una cuenta real. El resto solo se ha probado contra un servidor local.

## ¿Por qué una aplicación nativa?

Bloodycord explora una alternativa más pequeña e inspeccionable a una aplicación de escritorio basada en navegador. SQLite permite mostrar el último espacio local inmediatamente, mientras que los límites entre UI y almacenamiento dejan sitio para una futura capa de red auditada.

Esto es una base técnica, no un reemplazo terminado de Discord.

## Compatibilidad

El paquete `ui` de Blood ofrece backends nativos para Linux, macOS y Windows.

| Sistema | Compila y pasa las pruebas | Ventana | Entrar en Discord |
|---|---|---|---|
| **Linux x86-64** | ✅ En cada cambio (CI) | ✅ Probada en Ubuntu 24.04 | ✅ Con código QR |
| **Windows 10/11 x86-64** | ✅ En cada cambio (CI) | ⚠️ Sin probar | ⚠️ Con código QR, sin probar |
| **macOS** | ⚠️ Sin comprobar: la prueba de CI es manual | ⚠️ Sin probar | ⚠️ Con código QR, sin probar |

En Windows y macOS el código para entrar y para las llamadas está hecho, pero nadie ha abierto todavía la ventana ahí. Lo comprobado en cada sistema está en [Llamadas de voz](docs/VOZ.md#windows-y-macos).

**Distribuciones de Linux**

| Distribución | Resultado |
|---|---|
| Ubuntu 24.04 | Probada en un equipo real, con su tarjeta gráfica |
| Ubuntu 26.04, Debian 13, Fedora 45, Arch y openSUSE Tumbleweed | La ventana abre en contenedores, con gráficos por software. Sin probar en un escritorio real |
| Ubuntu 22.04 y Alpine | No funcionan: hace falta glibc 2.38 o posterior |

Tampoco se han probado KDE ni las tarjetas NVIDIA. [Detalles](docs/PAQUETES.md).

El workflow de macOS se puede lanzar desde GitHub Actions → **Run workflow**. El wrapper `wgpu-native` de Linux no se utiliza en macOS ni Windows.

## Instalación

### Requisitos

| Sistema | Para compilar | Para usarlo |
|---|---|---|
| Linux x86-64 | Blood 0.0.28, clang 19 o posterior, `wgpu-native v29` y las bibliotecas de [Compilar desde el código](#compilar-desde-el-código) | glibc 2.38 o posterior y un controlador gráfico con Vulkan. Para conservar la sesión, `secret-tool` y un llavero como GNOME Keyring o KWallet |
| Windows 10/11 x86-64 | Blood 0.0.28, Clang, lld-link, MSVC Build Tools, Windows SDK y [vcpkg](https://vcpkg.io) | Sin comprobar |
| macOS | Blood 0.0.28 y Xcode Command Line Tools 16.3+, con [Homebrew](https://brew.sh) | Sin comprobar |

### Ver la demo sin cuenta

Lo más sencillo es abrir Bloodycord y pulsar **Continue offline**: enseña un chat de ejemplo sin conectarse a nada.

En Linux también puedes ver lo mismo que en las capturas. Estos comandos usan un servidor falso en tu equipo y una carpeta temporal; no se conectan a Discord ni leen tu sesión:

```sh
./scripts/yapfast-reference.sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build bloodycord.session_check.main -o target/check
python3 tools/yapfast/readme_demo.py "$PWD/target/demo"
python3 tools/yapfast/window.py show --fake "--env $PWD/target/demo/env.json"
```

Pulsa **Show QR code** y espera unos segundos: el servidor falso acepta solo. Para terminar, cierra la ventana.

El primer comando prepara [Yapfast](https://github.com/yapfast/yapfast), que trae el servidor falso, y tarda porque lo compila entero. Hacen falta `cargo`, `ffmpeg`, `dbus`, `gnome-keyring` y los paquetes de Python `aiohttp`, `cryptography` y `Pillow`.

### Compilar desde el código

Instala Blood 0.0.28 para tu sistema. Para abrir una ventana real en Linux, instala también `wgpu-native v29` y los paquetes nativos indicados en la [guía de `pkg/ui` de Blood](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh
./bloodycord
```

En Windows PowerShell:

```powershell
.\scripts\check.ps1
.\scripts\build.ps1
.\bloodycord.exe
```

La primera vez, los dos scripts compilan con vcpkg las bibliotecas que faltan y descargan `libdave.dll`, que tiene que quedar junto al programa. En macOS lo hace `./scripts/native-deps.sh`, antes de `./scripts/build.sh`; después copia `native-deps/bin/libdave.dylib` junto al programa.

Pulsa **Continue offline** para la demo o **Show QR code** para entrar. En Linux, el login requiere OpenSSL 3 y, para conservar sesiones, `secret-tool` y un llavero Secret Service. Windows usa su Administrador de credenciales y macOS su llavero. Sin llavero, la sesión dura hasta cerrar la app.

La primera compilación descarga AWS-LC de `anoma.ly` y comprueba su SHA-256. El build de Linux también necesita clang 19 o posterior, `libssl-dev`, `libharfbuzz-dev`, `libpng-dev`, `libjpeg-dev`, `libwebp-dev`, `libavformat-dev`, `libopus-dev`, `libsodium-dev`, `libspeexdsp-dev`, `libpulse-dev` y `libavcodec-dev`. Los stickers Lottie se mueven si está instalado `librlottie0-1`.

### Paquete para Debian y Ubuntu

`./scripts/package-deb.sh` crea en `target/` un `.deb` que incluye `wgpu-native` y declara todas las dependencias, también `secret-tool` y `zenity`. Se instala con `sudo apt install ./ARCHIVO.deb`. Solo se ha comprobado en Ubuntu 24.04.

### Paquete portátil para otros Linux

`./scripts/package-portable.sh` crea en `target/` un `.AppImage` y un `.tar.gz` con todas las bibliotecas dentro, además de `secret-tool` y sustitutos de `zenity` y `xdg-open`. Los archivos ya preparados están en [Releases](https://github.com/0mar089/Bloodycord/releases). No hay que instalar nada: abre el AppImage, o descomprime la carpeta y ejecuta `./bloodycord`.

El sistema tiene que aportar glibc 2.38 o posterior, un controlador gráfico con Vulkan y, para conservar la sesión, un servicio de llavero como GNOME Keyring o KWallet. Comprobado en Ubuntu 24.04 y, en contenedores con gráficos por software, en Ubuntu 26.04, Debian 13, Fedora, Arch y openSUSE. Ubuntu 22.04 y Alpine no sirven. [Detalles](docs/PAQUETES.md).

### Build GPU en Linux

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

Consulta [docs/INVESTIGACION.md](docs/INVESTIGACION.md) para el renderer y [docs/BENCHMARKS.md](docs/BENCHMARKS.md) para las condiciones medidas.

## Desarrollo

```sh
blood check
blood test --show-output
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
```

Mantén los cambios acotados, conserva los namespaces del paquete y ejecuta las comprobaciones antes de abrir un pull request. Consulta [CONTRIBUTING.md](CONTRIBUTING.md).

## Seguridad y alcance

Las conexiones usan AWS-LC, incluido en el programa mediante `tls.awslc` de Blood. La clave de la sesión QR usa OpenSSL del sistema. El token va al llavero del sistema, nunca a SQLite. Cerrar sesión borra las credenciales locales y la caché de Discord, pero no revoca la sesión remota. Discord puede suspender cuentas que usan clientes no oficiales. El adaptador de AWS-LC y el paquete HTTP de Blood no tienen auditoría externa.

Los canales de voz y las llamadas privadas funcionan en Linux, comprobados solo contra un servidor local ([detalle](docs/VOZ.md)). Necesitan `libdave.so`, que compila `scripts/build-libdave.sh`. Vídeo, compartir pantalla, plugins y Rich Presence siguen pendientes. Consulta [QR](docs/QR_LOGIN.md), [seguridad](docs/SEGURIDAD.md) y [limitaciones](docs/LIMITACIONES.md).

## Roadmap

1. Mejorar la UI offline y la cobertura de interacciones.
2. Verificar los builds nativos en todas las plataformas de escritorio.
3. Validar el QR y la sincronización y el envío contra Discord real.
4. Ampliar la sincronización y comprobar las llamadas de voz en el Discord real.

Qué incluye cada versión: [historial de cambios](CHANGELOG.es.md). Trabajo pendiente: [roadmap detallado](docs/ROADMAP.md).

## Licencia

Bloodycord es software libre con la [Licencia Pública General de GNU](LICENSE), versión 3 o posterior. Parte de la interfaz es un port de [Yapfast](https://github.com/yapfast/yapfast), que usa la misma licencia. En los [avisos de terceros](THIRD-PARTY-NOTICES.md) se indica qué partes, junto con los demás componentes.

Bloodycord es software independiente y no está afiliado con Discord.
