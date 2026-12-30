<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Bloodycord mascot: a curious blood drop with eyes">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>A lightweight, native Discord-style client shell written in Blood.</strong><br>
  A small foundation for a fast desktop chat app — with an honest pre-alpha scope.
</p>

<p align="center">
  <a href="docs/UI.md"><img src="https://img.shields.io/badge/version-0.0.3--ui--alpha-cb3154" alt="Version 0.0.3 UI alpha"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.27-7b61ff" alt="Built with Blood 0.0.27"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/status-pre--alpha-f0b232" alt="Pre-alpha status"></a>
</p>

<p align="center">
  <a href="#english">English</a> · <a href="#español">Español</a> ·
  <a href="#quick-start">Quick start</a> · <a href="docs/ARQUITECTURA.md">Architecture</a> ·
  <a href="docs/ROADMAP.md">Roadmap</a>
</p>

<p align="center">
  <em>Native UI · SQLite-first startup · No browser engine · No real network yet</em>
</p>

## English

### What is this?

Bloodycord is an experimental desktop client shell inspired by the information density of modern chat apps. It is built in [Blood](https://github.com/anomalyco/blood), uses Blood's native UI package, and keeps its first frame local: SQLite is opened and loaded before any future network layer would start.

This repository is deliberately small. It is not a finished Discord client and it does not pretend to be one.

### Current state

**Offline UI alpha.** The current build expands the Phase 2 foundation. Phase 3 remains pending.

- A native window layout with a server rail, channel sidebar, message area and member panel.
- A file-backed SQLite cache at `~/.local/share/bloodycord/cache.db`.
- Versioned migrations for `servers`, `channels` and `messages`.
- The base cache fixture has two servers, four channels and 20 messages. A fresh UI workspace adds local sample conversations.
- Typed cache loading into the first UI state before any network work.
- Headless storage tests for seed/load and migration idempotency.
- Separate modules for app, UI, theme, gateway, API, models, storage, cache and performance.

The native GPU build has been verified with `wgpu-native v29.0.1.1`. The offline UI includes navigation, local chat and DMs, message actions, search, drafts, profiles, settings, 22 palettes and a simulated event stream. See the [UI inventory](docs/UI.md) and [remaining gaps](docs/LIMITACIONES.md).

### Performance goals

These are the performance targets:

| Goal | Target | Current measurement |
|---|---:|---|
| Startup RSS | `< 30 MB` idle budget | 127,472 KiB at 2 s on Wayland |
| First visible content | `< 1 second` | Not measured |
| Idle CPU | `< 0.1%` | 0.043% of one logical core over 8 s |

See [benchmark results and conditions](docs/BENCHMARKS.md).

### Platform support

Blood's `ui` package has native backends for Linux, macOS and Windows. Bloodycord
keeps the application, SQLite cache, tests and headless logic platform-neutral.

| Platform | Repository status | Native window prerequisites |
|---|---|---|
| Linux x86-64 | Verified here and in CI | Clang, Blood 0.0.27, Vulkan, wgpu-native v29 and Blood's Linux development packages |
| macOS | Manual GitHub Actions target | Xcode Command Line Tools 16.3+ and Blood 0.0.27 |
| Windows 10/11 x86-64 | CI build/test target (Blood marks its Windows toolchain experimental) | Blood 0.0.27, Clang 16+, lld-link, MSVC Build Tools and Windows SDK |

The macOS path is available through the `workflow_dispatch` button in GitHub
Actions. It is manual because GitHub's hosted macOS runner has repeatedly
remained queued without assigning a machine in this repository. Linux's
`wgpu-native` wrapper is only selected on Linux; it is not required on macOS or
Windows.

### Quick start

Install Blood 0.0.27 for your operating system. For an actual Linux window,
also install `wgpu-native v29` and the native dependencies listed in Blood's
[`pkg/ui` guide](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh                 # Linux/macOS
./bloodycord                      # Linux/macOS
# Windows PowerShell:
# .\scripts\build.ps1
# .\bloodycord.exe
```

The window opens on the Discord linking screen. Choose **Continue offline** to open the local workspace. On Linux, **Show QR code** signs in with the Discord mobile app. This is read-only and has only been tested against a local server. Discord may suspend accounts that use unofficial clients. See [QR sign-in](docs/QR_LOGIN.md).

#### Linux GPU build

For a real native window, install `wgpu-native v29` and place its headers and library under `/usr/local` as described in [docs/INVESTIGACION.md](docs/INVESTIGACION.md). Then build with the repository wrapper:

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

On macOS, use `./scripts/build.sh`. On Windows, use
`.\scripts\build.ps1`; the script selects Clang when available and keeps
`BLOOD_CC` overridable for custom toolchains.

### Development commands

```sh
blood check
blood test --show-output
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
./scripts/bench.sh                 # Linux RSS/CPU sample; reports unavailable elsewhere
```

### Security boundary

Bloodycord does not accept Discord user tokens and does not implement real authentication. Blood's cryptography and TLS components are pre-alpha and unaudited; they are not used for credentials here. A future real connection must use FFI to an audited TLS implementation such as OpenSSL or rustls.

Voice, video, screen sharing, noise suppression, echo cancellation, plugins and Rich Presence are also outside this phase and require native FFI work. Details live in [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

### Project structure

```text
Bloodycord/
├── package.blood, package.lock
├── bloodycord.blood
├── src/
│   ├── app/
│   ├── core/
│   ├── mock/
│   ├── platform/
│   ├── storage/
│   ├── stubs/
│   └── ui/components/
├── tests/
├── themes/
├── locales/
├── scripts/
├── assets/
├── docs/
└── .github/workflows/
```

See [Architecture](docs/ARQUITECTURA.md) for module boundaries and [Contributing](CONTRIBUTING.md) for where to place new files.

### Roadmap

1. Verify native window builds on macOS and Windows runners and collect host-specific renderer notes.
2. Measure first paint and frame latency with each supported renderer active.
3. Expand offline coverage in Markdown, media previews, forum cards and interaction tests.
4. Design a network boundary without using Blood TLS for credentials.
5. Evaluate audited FFI options before any gateway, auth or voice implementation.

## Español

### ¿Qué es?

Bloodycord es una carcasa experimental de escritorio inspirada en la densidad visual de las aplicaciones modernas de chat. Está escrita en [Blood](https://github.com/anomalyco/blood), usa su UI nativa y carga primero el estado local: abre SQLite y lee la caché antes de cualquier futura capa de red.

El proyecto es pre-alpha. No es un cliente completo de Discord y no afirma serlo.

### Estado actual

**Alpha de interfaz offline.** El build amplía la base de Fase 2. La Fase 3 queda pendiente.

- Ventana nativa con rail de servidores, sidebar de canales, mensajes y miembros.
- Caché SQLite en `~/.local/share/bloodycord/cache.db`.
- Migraciones versionadas para `servers`, `channels` y `messages`.
- La caché de prueba contiene dos servidores, cuatro canales y 20 mensajes. Un espacio de trabajo nuevo añade conversaciones locales de ejemplo.
- Carga tipada de la caché en el primer estado de la UI, antes de la red.
- Tests headless de seed/load e idempotencia de migraciones.
- Módulos separados para app, UI, tema, gateway, API, modelos, storage, caché y rendimiento.

El build GPU se verificó con `wgpu-native v29.0.1.1`. La interfaz offline incluye navegación, chat, DMs, búsqueda, borradores, perfiles, ajustes, 22 paletas y eventos simulados. Consulta el [inventario de la interfaz](docs/UI.md) y las [limitaciones](docs/LIMITACIONES.md).

### Arranque rápido

Blood 0.0.27 tiene backends nativos de `ui` para Linux, macOS y Windows. La
caché SQLite, los tests y el modo headless no dependen del sistema. En Linux,
una ventana real necesita además `wgpu-native v29` y las dependencias nativas
de Blood.

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh
./bloodycord
```

En Windows PowerShell usa `.\scripts\build.ps1` y después
`.\bloodycord.exe`.

La ventana abre en la pantalla de enlace con Discord. Pulsa **Entrar sin conexión** para abrir el espacio local. En Linux, **Mostrar código QR** inicia sesión con la app móvil de Discord. Es de solo lectura y solo se ha probado con un servidor local. Discord puede suspender las cuentas que usan clientes no oficiales. Consulta [el inicio de sesión por QR](docs/QR_LOGIN.md).

#### Build con GPU en Linux

Para abrir una ventana nativa, instala `wgpu-native v29` y coloca sus headers y librería en `/usr/local` siguiendo [docs/INVESTIGACION.md](docs/INVESTIGACION.md). Después compila con el wrapper del repositorio:

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

### Seguridad y límites

Bloodycord no pide que pegues tokens. El inicio de sesión por QR usa el OpenSSL del sistema y guarda el token en el llavero. La criptografía propia de Blood no está auditada y no se usa para credenciales. Consulta [Seguridad](docs/SEGURIDAD.md).

Voz, vídeo, compartir pantalla, supresión de ruido, cancelación de eco, plugins y Rich Presence quedan fuera de esta fase. Consulta [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

### Documentación

El punto de entrada está en `bloodycord.blood`. El [árbol del proyecto](#project-structure) muestra cómo se distribuyen el código, las pruebas y los recursos.

- [Arquitectura](docs/ARQUITECTURA.md)
- [Investigación](docs/INVESTIGACION.md)
- [Limitaciones](docs/LIMITACIONES.md)
- [Roadmap](docs/ROADMAP.md)
- [Benchmarks](docs/BENCHMARKS.md)
- [Progreso de sesiones](PROGRESO.md)

## License

No license has been selected for this pre-alpha repository yet. Do not copy or redistribute it as if a license had already been granted.
