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
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.27-7b61ff" alt="Blood 0.0.27"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/status-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="Build status"></a>
</p>

---

Bloodycord is an experimental native desktop chat client. It has an offline UI, a SQLite cache and, on Linux, read-only Discord sync through QR sign-in. The sign-in has been tested only against a local server. Voice, media and sending messages are not implemented yet.

Choose your language for the full README:

- [English](README.en.md)
- [Español](README.es.md)
- [简体中文](README.zh-CN.md)

## Project links

- [UI inventory](docs/UI.md)
- [Architecture](docs/ARQUITECTURA.md)
- [Limitations](docs/LIMITACIONES.md)
- [QR sign-in](docs/QR_LOGIN.md)
- [Roadmap](docs/ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Security notes](docs/SEGURIDAD.md)

## Current status

| Area | Status |
|---|---|
| Native offline UI | Working |
| SQLite cache and migrations | Working |
| Linux GPU build | Verified locally and in CI |
| Windows build/test | Passing in CI |
| macOS build/test | Manual GitHub Actions workflow |
| Discord QR sign-in, read-only sync (Linux) | Works against a local test server, not yet tested with Discord |
| Sending messages, voice and media | Not implemented |

Bloodycord is independent software and is not affiliated with Discord.
