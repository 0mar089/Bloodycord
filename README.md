<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Bloodycord mascot: a curious blood drop with eyes">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>A lightweight, native Discord-style client shell written in Blood.</strong><br>
  A small foundation for a fast desktop chat app — with an honest pre-alpha scope.
</p>

<p align="center">
  <a href="https://github.com/0mar089/Bloodycord/releases/tag/v0.0.2-alpha"><img src="https://img.shields.io/badge/version-0.0.2--alpha-cb3154" alt="Version 0.0.2 alpha"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.26-7b61ff" alt="Built with Blood 0.0.26"></a>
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

**Phase 2 is closed.** The current build provides:

- A native window layout with a server rail, channel sidebar, message area and member panel.
- A file-backed SQLite cache at `~/.local/share/bloodycord/cache.db`.
- Versioned migrations for `servers`, `channels` and `messages`.
- Deterministic local seed data: 2 servers, 4 channels and 20 messages.
- Typed cache loading into the first UI state before any network work.
- Headless storage tests for seed/load and migration idempotency.
- Separate modules for app, UI, theme, gateway, API, models, storage, cache and performance.

The UI renderer is currently blocked on Linux because `wgpu-native v29` is not installed in the development environment. The code still checks, builds and runs its headless storage tests.

### Performance goals

These are targets, not claims:

| Goal | Target | Current measurement |
|---|---:|---|
| Idle RSS | `< 30 MB` | Not measured: `wgpu-native v29` absent |
| First visible content | `< 1 second` | Not measured: renderer absent |
| Idle CPU | `< 0.1%` | Not measured |

No benchmark number is invented. See [docs/BENCHMARKS.md](docs/BENCHMARKS.md).

### Quick start

Requirements: Linux x86-64, Clang, Blood 0.0.26 and, for an actual window, `wgpu-native v29` plus the native dependencies listed in Blood's [`pkg/ui` guide](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

```sh
git clone git@github.com:0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
blood build -o bloodycord
./bloodycord
```

The first run creates the local cache and seeds it when it is empty. The app does not contact Discord.

#### Linux GPU build

For a real native window, install `wgpu-native v29` and place its headers and library under `/usr/local` as described in [docs/INVESTIGACION.md](docs/INVESTIGACION.md). Then build with the repository wrapper:

```sh
BLOOD_CC="$PWD/wgpu-clang" blood build -o bloodycord
./bloodycord
```

### Development commands

```sh
blood check
blood test --show-output
blood build -o bloodycord
./scripts/bench.sh
```

### Security boundary

Bloodycord does not accept Discord user tokens and does not implement real authentication. Blood's cryptography and TLS components are pre-alpha and unaudited; they are not used for credentials here. A future real connection must use FFI to an audited TLS implementation such as OpenSSL or rustls.

Voice, video, screen sharing, noise suppression, echo cancellation, plugins and Rich Presence are also outside this phase and require native FFI work. Details live in [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

### Project map

| File | Purpose |
|---|---|
| `main.blood` | Native window and first-frame UI |
| `storage.blood` | SQLite path, migrations, seed and typed loading |
| `models.blood` | Cached rows and `AppState` |
| `storage_tests.blood` | Headless cache and migration tests |
| `docs/ARQUITECTURA.md` | Module boundaries and startup order |
| `docs/INVESTIGACION.md` | Blood/Yapfast research and verified APIs |
| `docs/LIMITACIONES.md` | Explicit non-goals and security limits |
| `docs/ROADMAP.md` | Work planned after this phase |

### Roadmap

1. Install and validate the Linux renderer; measure startup, RSS and idle CPU.
2. Expand the local UI with virtualized message rendering and navigation state.
3. Design a network boundary without using Blood TLS for credentials.
4. Evaluate audited FFI options before any gateway, auth or voice implementation.

## Español

### ¿Qué es?

Bloodycord es una carcasa experimental de escritorio inspirada en la densidad visual de las aplicaciones modernas de chat. Está escrita en [Blood](https://github.com/anomalyco/blood), usa su UI nativa y carga primero el estado local: abre SQLite y lee la caché antes de cualquier futura capa de red.

El proyecto es pre-alpha. No es un cliente completo de Discord y no afirma serlo.

### Estado actual

**La Fase 2 está cerrada.** El build actual incluye:

- Ventana nativa con rail de servidores, sidebar de canales, mensajes y miembros.
- Caché SQLite en `~/.local/share/bloodycord/cache.db`.
- Migraciones versionadas para `servers`, `channels` y `messages`.
- Seed local determinista: 2 servidores, 4 canales y 20 mensajes.
- Carga tipada de la caché en el primer estado de la UI, antes de la red.
- Tests headless de seed/load e idempotencia de migraciones.
- Módulos separados para app, UI, tema, gateway, API, modelos, storage, caché y rendimiento.

El renderer está bloqueado en Linux porque falta `wgpu-native v29` en este entorno. El código sí comprueba, compila y ejecuta los tests de storage sin ventana.

### Arranque rápido

```sh
git clone git@github.com:0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
blood build -o bloodycord
./bloodycord
```

La primera ejecución crea la caché local y la rellena si está vacía. La aplicación no contacta con Discord.

#### Build con GPU en Linux

Para abrir una ventana nativa, instala `wgpu-native v29` y coloca sus headers y librería en `/usr/local` siguiendo [docs/INVESTIGACION.md](docs/INVESTIGACION.md). Después compila con el wrapper del repositorio:

```sh
BLOOD_CC="$PWD/wgpu-clang" blood build -o bloodycord
./bloodycord
```

### Seguridad y límites

Bloodycord no acepta tokens de usuario de Discord ni implementa autenticación real. La criptografía y TLS de Blood son pre-alpha y no están auditados; no se usan para credenciales. Cualquier conexión futura deberá usar FFI a una implementación TLS auditada, como OpenSSL o rustls.

Voz, vídeo, compartir pantalla, supresión de ruido, cancelación de eco, plugins y Rich Presence quedan fuera de esta fase. Consulta [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

### Documentación

- [Arquitectura](docs/ARQUITECTURA.md)
- [Investigación](docs/INVESTIGACION.md)
- [Limitaciones](docs/LIMITACIONES.md)
- [Roadmap](docs/ROADMAP.md)
- [Benchmarks](docs/BENCHMARKS.md)
- [Progreso de sesiones](PROGRESO.md)

## License

No license has been selected for this pre-alpha repository yet. Do not copy or redistribute it as if a license had already been granted.
