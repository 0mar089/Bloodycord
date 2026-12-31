<p align="center">
  <img src="assets/bloodycord-icon.svg" width="128" height="128" alt="Bloodycord icon">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>Native chat UI, written in Blood.</strong><br>
  A lightweight Discord-style desktop client shell with an honest pre-alpha scope.
</p>

<p align="center">
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.zh-CN.md">简体中文</a>
</p>

<p align="center">
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.28-7b61ff" alt="Blood 0.0.28"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/status-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="Build status"></a>
</p>

---

Bloodycord is an experimental native desktop client with an offline UI, SQLite cache and headless tests. Linux includes QR sign-in, synchronization, messages, pictures, stickers and profiles. Voice calls work on Linux against a local server and are not yet verified on real Discord. Video remains unavailable.

> [!WARNING]
> **Unofficial client.** Discord does not allow them with user accounts and may close the account. Do not sign in with an account you would mind losing.

<p align="center">
  <img src="docs/demo/server.png" alt="A server channel with a picture, reactions, replies and the member list">
</p>

<p align="center">
  <img src="docs/demo/direct.png" width="49%" alt="Direct conversation with the profile panel">
  <img src="docs/demo/light.png" width="49%" alt="The same channel with a light theme">
</p>

<p align="center"><sub>Bloodycord's real window with made-up people, on a fake local server.</sub></p>

Choose your language for the full README, with more screenshots, supported systems and installation:

- [English](README.en.md)
- [Español](README.es.md)
- [简体中文](README.zh-CN.md)

## Project links

- [UI inventory](docs/UI.md)
- [Discord measurements](docs/UI_PARITY.md)
- [Architecture](docs/ARQUITECTURA.md)
- [Limitations](docs/LIMITACIONES.md)
- [Changelog](CHANGELOG.md)
- [Roadmap](docs/ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Security notes](docs/SEGURIDAD.md)

## Current status

| Area | Status |
|---|---|
| Native offline UI | Working |
| SQLite cache and migrations | Working |
| Linux GPU build | Verified locally and in CI |
| Windows build/test | Passing in CI; the window has not been tested, and there is no Discord sign-in |
| macOS build/test | Not checked: manual GitHub Actions workflow, and there is no Discord sign-in |
| Discord QR login, sync and messages | Linux only. Used with a real account; the rest only against a local server |

Bloodycord is independent software and is not affiliated with Discord.
