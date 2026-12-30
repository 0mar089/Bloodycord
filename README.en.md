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
- Linux GPU build verified with `wgpu-native v29.0.1.1`.

The current startup screen explains that Discord QR linking is not active and offers a local preview. See the [UI inventory](docs/UI.md) for the implemented surface and [limitations](docs/LIMITACIONES.md) for the remaining work.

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

The window opens on the account-linking screen. Choose **Continue offline** to open the local workspace. QR account linking is not available yet.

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

Bloodycord does not accept Discord user tokens and does not implement real authentication. The current QR screen is a UI boundary only; it does not connect to Discord or receive credentials. Blood's TLS and cryptography layers are not used for credentials. Any future network/auth work must use an audited implementation through a carefully reviewed boundary.

Voice, video, screen sharing, plugins, Rich Presence and live Discord synchronization are outside the current phase. Read [docs/SEGURIDAD.md](docs/SEGURIDAD.md), [docs/QR_LOGIN.md](docs/QR_LOGIN.md) and [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

## Roadmap

1. Improve the offline UI and interaction coverage.
2. Verify native renderer builds on every supported desktop platform.
3. Design an audited network boundary before implementing live account/session work.
4. Add synchronization, voice and media only after their security and native dependencies are reviewed.

## License

No license has been selected for this pre-alpha repository yet. Do not copy or redistribute it as if a license had already been granted.

Bloodycord is independent software and is not affiliated with Discord.
