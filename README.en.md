# Bloodycord

<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Bloodycord icon">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>A lightweight, native Discord-style client shell written in Blood.</strong><br>
  No browser engine. Local-first startup. Honest pre-alpha scope.
</p>

<p align="center">
  <a href="README.md">README</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="https://github.com/0mar089/Bloodycord/actions">CI</a> ·
  <a href="docs/UI.md">UI inventory</a>
</p>

<p align="center">
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.27-7b61ff" alt="Blood 0.0.27"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/status-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="Build status"></a>
</p>

## What is Bloodycord?

Bloodycord is an experimental native desktop client shell inspired by the information density and familiar layout of modern chat apps. It is written in [Blood](https://github.com/anomalyco/blood), uses Blood's native UI package and opens local state before any future network layer.

The goal is a fast, transparent foundation for a native chat client: no embedded browser, no hidden service and no claim that the unfinished parts are already working.

## What works today?

- Native window layout with a server rail, channel sidebar, message timeline and member panel.
- File-backed SQLite cache at `~/.local/share/bloodycord/cache.db`.
- Versioned migrations for servers, channels, messages, preferences and local history.
- Typed cache loading before the first UI frame.
- Offline chat, DMs, search, drafts, profiles, settings and local simulated events.
- 21 built-in palettes and navigation catalogs for 12 languages.
- Headless storage/UI tests and an offscreen PNG smoke test.
- QR sign-in with the Discord mobile app and read-only sync of servers, channels, DMs, friends and recent messages (Linux only).
- Linux GPU build verified with `wgpu-native v29.0.1.1`.

The startup screen offers QR sign-in and a local preview. Sign-in has been tested only against a local server, not against Discord. See the [UI inventory](docs/UI.md) and [limitations](docs/LIMITACIONES.md).

## Why a native client?

Bloodycord is exploring a smaller, more inspectable alternative to a browser-based desktop shell. SQLite keeps the last local workspace available immediately, while the UI and storage boundaries leave room for a future audited network layer.

This is a technical foundation, not a finished Discord replacement.

## Platform support

Blood's `ui` package provides native backends for Linux, macOS and Windows.

| Platform | Status | Requirements |
|---|---|---|
| Linux x86-64 | Verified locally and in CI | Blood 0.0.27, Clang, Vulkan, `wgpu-native v29` and Blood's Linux UI dependencies |
| Windows 10/11 x86-64 | Build and tests passing in CI | Blood 0.0.27, Clang, lld-link, MSVC Build Tools and Windows SDK |
| macOS | Manual GitHub Actions target | Blood 0.0.27 and Xcode Command Line Tools 16.3+ |

The macOS workflow is available through GitHub Actions → **Run workflow**. Linux's `wgpu-native` wrapper is not used on macOS or Windows.

## Get started

Install Blood 0.0.27 for your operating system. For a real Linux window, install `wgpu-native v29` and the native packages listed in Blood's [`pkg/ui` guide](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh
./bloodycord
```

On Windows PowerShell:

```powershell
.\scripts\check.ps1
.\scripts\build.ps1
.\bloodycord.exe
```

The window opens on the sign-in screen. Choose **Continue offline** for the local workspace, or **Show QR code** to sign in on Linux. Discord may suspend accounts that use unofficial clients, so use a secondary account. See [QR sign-in](docs/QR_LOGIN.md).

The Linux build also needs `libssl-dev` and `libharfbuzz-dev`. Saving the session needs `libsecret-tools`.

### Linux GPU build

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

See [docs/INVESTIGACION.md](docs/INVESTIGACION.md) for the renderer setup and [docs/BENCHMARKS.md](docs/BENCHMARKS.md) for measured conditions.

## Development

```sh
blood check
blood test --show-output
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
```

Keep changes focused, preserve the package namespaces and run the checks before opening a pull request. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Security and scope

QR sign-in uses the system OpenSSL for TLS 1.3 and RSA, and keeps the session token in the desktop keyring. Bloodycord never asks you to paste a token. Blood's own cryptography is unaudited and is not used for credentials. Synchronized messages are stored unencrypted in the local cache.

Voice, video, screen sharing, plugins, Rich Presence and sending messages are not implemented. Read [docs/SEGURIDAD.md](docs/SEGURIDAD.md), [docs/QR_LOGIN.md](docs/QR_LOGIN.md) and [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

## Roadmap

1. Test QR sign-in with a real secondary account.
2. Verify native renderer builds on every supported desktop platform.
3. Load older messages, threads, avatars and presence.
4. Add sending, voice and media after reviewing their security and native dependencies.

## License

No license has been selected for this pre-alpha repository yet. Do not copy or redistribute it as if a license had already been granted.

Bloodycord is independent software and is not affiliated with Discord.
