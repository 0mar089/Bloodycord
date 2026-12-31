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
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.28-7b61ff" alt="Blood 0.0.28"></a>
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

Linux includes QR sign-in, system-keyring storage, several accounts, Gateway synchronization, and sending, editing, deleting and reacting to messages for servers, categories, channels, DMs, friends and the latest 50 messages per channel. Verified against a local test server; real Discord validation is pending.

## Why a native client?

Bloodycord is exploring a smaller, more inspectable alternative to a browser-based desktop shell. SQLite keeps the last local workspace available immediately, while the UI and storage boundaries leave room for a future audited network layer.

This is a technical foundation, not a finished Discord replacement.

## Platform support

Blood's `ui` package provides native backends for Linux, macOS and Windows.

| Platform | Status | Requirements |
|---|---|---|
| Linux x86-64 | Verified locally and in CI | Blood 0.0.28, Clang, Vulkan, `wgpu-native v29` and Blood's Linux UI dependencies |
| Windows 10/11 x86-64 | Build and tests passing in CI | Blood 0.0.28, Clang, lld-link, MSVC Build Tools and Windows SDK |
| macOS | Manual GitHub Actions target | Blood 0.0.28 and Xcode Command Line Tools 16.3+ |

The macOS workflow is available through GitHub Actions → **Run workflow**. Linux's `wgpu-native` wrapper is not used on macOS or Windows.

## Get started

Install Blood 0.0.28 for your operating system. For a real Linux window, install `wgpu-native v29` and the native packages listed in Blood's [`pkg/ui` guide](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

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

Choose **Continue offline** for the demo, or **Show QR code** on Linux. Sign-in requires OpenSSL 3 for the QR session key. Persistent sessions need `secret-tool` and a Secret Service keyring; otherwise the session lasts until the app closes.

The first build downloads AWS-LC from `anoma.ly` and checks its SHA-256. The Linux build also needs clang 19 or newer, `libssl-dev`, `libharfbuzz-dev`, `libpng-dev`, `libjpeg-dev`, `libwebp-dev`, `libavformat-dev`, `libopus-dev`, `libsodium-dev`, `libpulse-dev` and `libavcodec-dev`. Lottie stickers move when `librlottie0-1` is installed.

### Debian and Ubuntu package

`./scripts/package-deb.sh` creates a `.deb` in `target/` that includes `wgpu-native` and declares every dependency, `secret-tool` and `zenity` among them. Install it with `sudo apt install ./FILE.deb`. It has been checked on Ubuntu 24.04 only.

### Portable package for other Linux systems

`./scripts/package-portable.sh` creates an `.AppImage` and a `.tar.gz` in `target/` with every library inside, plus `secret-tool` and replacements for `zenity` and `xdg-open`. Ready-made copies are in [Releases](https://github.com/0mar089/Bloodycord/releases). Nothing has to be installed: open the AppImage, or unpack the folder and run `./bloodycord`.

The system still has to provide glibc 2.38 or later, a graphics driver with Vulkan and, to stay signed in, a keyring service such as GNOME Keyring or KWallet. Checked on Ubuntu 24.04, and in containers with software graphics on Ubuntu 26.04, Debian 13, Fedora, Arch and openSUSE. Ubuntu 22.04 and Alpine are too old or incompatible. [Details](docs/PAQUETES.md).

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

Connections use AWS-LC, built into the program through Blood's `tls.awslc`. The QR session key uses system OpenSSL. Tokens go to the OS keyring, never SQLite. Signing out clears local credentials and Discord cache but does not revoke the remote session. Discord may suspend accounts using unofficial clients. The Blood AWS-LC adapter and HTTP package have no external audit.

Voice channels and private calls work on Linux, checked only against a local server ([details](docs/VOZ.md), in Spanish). They need `libdave.so`, built by `scripts/build-libdave.sh`. Video, screen sharing, plugins and Rich Presence remain unavailable. See [QR login](docs/QR_LOGIN.md), [security](docs/SEGURIDAD.md) and [limitations](docs/LIMITACIONES.md).

## Roadmap

1. Improve the offline UI and interaction coverage.
2. Verify native renderer builds on every supported desktop platform.
3. Validate QR sign-in and synchronization and sending against real Discord.
4. Expand synchronization and verify voice calls on real Discord.

What each version contains: [changelog](CHANGELOG.en.md). Pending work: [detailed roadmap](docs/ROADMAP.md).

## License

Bloodycord is free software under the [GNU General Public License](LICENSE), version 3 or later. Parts of the interface are ported from [Yapfast](https://github.com/yapfast/yapfast), under the same license. [Third-party notices](THIRD-PARTY-NOTICES.md) say which parts and list the other components.

Bloodycord is independent software and is not affiliated with Discord.
