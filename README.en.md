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

> [!WARNING]
> **Bloodycord is an unofficial client.** Discord does not allow them with user accounts and may close the account. To Discord it presents itself as Firefox, which does not remove the risk. Do not sign in with your personal account, or with any you would mind losing: to try it, use the [demo without an account](#see-the-demo-without-an-account).

## Screenshots

This is Bloodycord's real window on Linux, connected to a fake server on the same computer. The people, conversations and drawings are made up.

<p align="center">
  <img src="docs/demo/server.png" alt="A server channel with a picture, reactions, replies and the member list">
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/demo/profile.png" alt="Profile card over the conversation"><br><b>Profiles</b>: banner, activity, bio and roles</td>
    <td width="50%"><img src="docs/demo/direct.png" alt="Direct conversation with the profile panel"><br><b>Direct messages</b>: pictures, replies and reactions</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/friends.png" alt="List of friends online"><br><b>Friends</b>: statuses, activity and requests</td>
    <td width="50%"><img src="docs/demo/formatting.png" alt="Channel with titles, lists, code, quotes and a spoiler"><br><b>Formatting</b>: titles, lists, code, quotes and spoilers</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/emoji.png" alt="Emoji picker open"><br><b>Picker</b> for GIFs, emoji and stickers</td>
    <td width="50%"><img src="docs/demo/switcher.png" alt="Quick switcher open"><br><b>Quick switcher</b> with Ctrl+K</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/themes.png" alt="Appearance settings with the themes"><br>Light and dark <b>themes</b>, and a theme editor</td>
    <td width="50%"><img src="docs/demo/light.png" alt="The same channel with the light theme Lavender"><br>The light theme <b>Lavender</b></td>
  </tr>
</table>

The interface is in English. Some of its menus are translated into 11 other languages.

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

Linux includes QR sign-in, system-keyring storage, several accounts, Gateway synchronization, and sending, editing, deleting and reacting to messages for servers, categories, channels, DMs, friends and the latest 50 messages per channel. Sign-in and chat have been used with a real account. Everything else has only been tested against a local server.

## Why a native client?

Bloodycord is exploring a smaller, more inspectable alternative to a browser-based desktop shell. SQLite keeps the last local workspace available immediately, while the UI and storage boundaries leave room for a future audited network layer.

This is a technical foundation, not a finished Discord replacement.

## Platform support

Blood's `ui` package provides native backends for Linux, macOS and Windows.

| System | Builds and passes the tests | Window | Sign in to Discord |
|---|---|---|---|
| **Linux x86-64** | ✅ On every change (CI) | ✅ Tested on Ubuntu 24.04 | ✅ With a QR code |
| **Windows 10/11 x86-64** | ✅ On every change (CI) | ⚠️ Not tested | ⚠️ With a QR code, not tested |
| **macOS** | ⚠️ Not checked: its CI job is manual | ⚠️ Not tested | ⚠️ With a QR code, not tested |

On Windows and macOS the code to sign in and to call is there, but nobody has opened the window on them yet. What was checked on each system is in [Voice calls](docs/VOZ.md#windows-y-macos) (Spanish).

**Linux distributions**

| Distribution | Result |
|---|---|
| Ubuntu 24.04 | Tested on a real computer, with its graphics card |
| Ubuntu 26.04, Debian 13, Fedora 45, Arch and openSUSE Tumbleweed | The window opens in containers, with software graphics. Not tested on a real desktop |
| Ubuntu 22.04 and Alpine | Do not work: glibc 2.38 or later is needed |

KDE and NVIDIA cards have not been tested either. [Details](docs/PAQUETES.md).

The macOS workflow is available through GitHub Actions → **Run workflow**. Linux's `wgpu-native` wrapper is not used on macOS or Windows.

## Installation

### Requirements

| System | To build | To use |
|---|---|---|
| Linux x86-64 | Blood 0.0.28, clang 19 or newer, `wgpu-native v29` and the libraries in [Build from source](#build-from-source) | glibc 2.38 or later and a graphics driver with Vulkan. To stay signed in, `secret-tool` and a keyring such as GNOME Keyring or KWallet |
| Windows 10/11 x86-64 | Blood 0.0.28, Clang, lld-link, MSVC Build Tools, Windows SDK and [vcpkg](https://vcpkg.io) | Not checked |
| macOS | Blood 0.0.28 and Xcode Command Line Tools 16.3+, with [Homebrew](https://brew.sh) | Not checked |

### See the demo without an account

The simplest way is to open Bloodycord and choose **Continue offline**: it shows a sample chat without connecting to anything.

On Linux you can also see what the screenshots show. These commands use a fake server on your computer and a temporary folder; they do not connect to Discord or read your session:

```sh
./scripts/yapfast-reference.sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build bloodycord.session_check.main -o target/check
python3 tools/yapfast/readme_demo.py "$PWD/target/demo"
python3 tools/yapfast/window.py show --fake "--env $PWD/target/demo/env.json"
```

Choose **Show QR code** and wait a few seconds: the fake server accepts by itself. Close the window to end.

The first command prepares [Yapfast](https://github.com/yapfast/yapfast), which brings the fake server, and takes a while because it builds all of it. You need `cargo`, `ffmpeg`, `dbus`, `gnome-keyring` and the Python packages `aiohttp`, `cryptography` and `Pillow`.

### Build from source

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

The first time, both scripts build the missing libraries with vcpkg and download `libdave.dll`, which has to stay beside the program. On macOS `./scripts/native-deps.sh` does it, before `./scripts/build.sh`; then copy `native-deps/bin/libdave.dylib` beside the program.

Choose **Continue offline** for the demo, or **Show QR code** to sign in. On Linux, sign-in requires OpenSSL 3, and persistent sessions need `secret-tool` and a Secret Service keyring. Windows uses its Credential Manager and macOS its Keychain. Without a keyring the session lasts until the app closes.

The first build downloads AWS-LC from `anoma.ly` and checks its SHA-256. The Linux build also needs clang 19 or newer, `libssl-dev`, `libharfbuzz-dev`, `libpng-dev`, `libjpeg-dev`, `libwebp-dev`, `libavformat-dev`, `libopus-dev`, `libsodium-dev`, `libspeexdsp-dev`, `libpulse-dev` and `libavcodec-dev`. Lottie stickers move when `librlottie0-1` is installed.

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
