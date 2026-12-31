# Bloodycord

<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Bloodycord 图标">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>使用 Blood 编写的原生 Discord 风格聊天客户端外壳。</strong><br>
  不内置浏览器，优先使用本地数据，诚实标注 pre-alpha 状态。
</p>

<p align="center">
  <a href="README.md">README</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="https://github.com/0mar089/Bloodycord/actions">CI</a> ·
  <a href="docs/UI.md">UI 清单</a>
</p>

<p align="center">
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.28-7b61ff" alt="Blood 0.0.28"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/status-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="构建状态"></a>
</p>

## Bloodycord 是什么？

Bloodycord 是一个实验性的原生桌面客户端外壳，借鉴现代聊天应用的信息密度和布局。它使用 [Blood](https://github.com/anomalyco/blood) 编写，采用 Blood 的原生 UI，并在未来网络层启动前先加载本地状态。

项目目标是建立一个快速、透明的原生聊天客户端基础：不嵌入浏览器，不运行隐藏服务，也不会把尚未完成的功能说成已经可用。

## 当前已经可以做什么？

- 原生窗口布局：服务器栏、频道侧栏、消息时间线和成员面板。
- 位于 `~/.local/share/bloodycord/cache.db` 的 SQLite 文件缓存。
- 服务器、频道、消息、偏好设置和本地历史的版本化迁移。
- 在第一帧 UI 之前加载类型化缓存数据。
- 离线聊天、私信、搜索、草稿、个人资料、设置和本地模拟事件。
- 21 个内置主题，以及 12 种语言的导航目录。
- Headless storage/UI 测试和离屏 PNG smoke test。
- 已使用 `wgpu-native v29.0.1.1` 验证 Linux GPU 构建。

Linux 现已提供 QR 登录、系统密钥环存储、多账号、Gateway 同步，以及发送、编辑、删除消息和添加反应，同步内容包括服务器、分类、频道、私信、好友及每个频道最近 50 条消息。已通过本地测试服务器验证，尚未验证真实 Discord。

## 为什么使用原生客户端？

Bloodycord 正在探索一种比浏览器桌面外壳更小、更容易检查的方案。SQLite 让应用可以立即显示上一次的本地工作区，而 UI 与存储之间的边界也为未来经过审计的网络层留下空间。

这是一项技术基础工程，还不是完整的 Discord 替代品。

## 平台支持

Blood 的 `ui` 包为 Linux、macOS 和 Windows 提供原生后端。

| 平台 | 状态 | 要求 |
|---|---|---|
| Linux x86-64 | 已在本机和 CI 验证 | Blood 0.0.28、Clang、Vulkan、`wgpu-native v29` 以及 Blood 的 Linux UI 依赖 |
| Windows 10/11 x86-64 | CI 构建和测试通过 | Blood 0.0.28、Clang、lld-link、MSVC Build Tools 和 Windows SDK |
| macOS | 手动 CI 目标 | Blood 0.0.28 和 Xcode Command Line Tools 16.3+ |

macOS workflow 可以在 GitHub Actions → **Run workflow** 中手动运行。Linux 的 `wgpu-native` wrapper 不会在 macOS 或 Windows 上使用。

## 开始使用

请为你的系统安装 Blood 0.0.28。若要在 Linux 上打开真实窗口，还需要安装 `wgpu-native v29` 以及 Blood [`pkg/ui` 指南](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md)中列出的原生依赖。

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh
./bloodycord
```

Windows PowerShell：

```powershell
.\scripts\check.ps1
.\scripts\build.ps1
.\bloodycord.exe
```

选择 **Continue offline** 打开本地演示，或在 Linux 上选择 **Show QR code**。登录需要 OpenSSL 3 来处理 QR 会话密钥。保存会话还需要 `secret-tool` 和运行中的 Secret Service 密钥环；否则会话仅持续到应用关闭。

首次构建会从 `anoma.ly` 下载 AWS-LC 并校验其 SHA-256。Linux 构建还需要 clang 19 或更高版本、`libssl-dev`、`libharfbuzz-dev`、`libpng-dev`、`libjpeg-dev`、`libwebp-dev`、`libavformat-dev`、`libopus-dev`、`libsodium-dev`、`libpulse-dev` 和 `libavcodec-dev`。安装 `librlottie0-1` 后可播放 Lottie 贴纸。

### Debian 和 Ubuntu 软件包

`./scripts/package-deb.sh` 会在 `target/` 中生成 `.deb`，其中包含 `wgpu-native`，并声明包括 `secret-tool` 和 `zenity` 在内的所有依赖。使用 `sudo apt install ./FILE.deb` 安装。目前仅在 Ubuntu 24.04 上检查过。

### 适用于其他 Linux 系统的便携包

`./scripts/package-portable.sh` 会在 `target/` 中生成 `.AppImage` 和 `.tar.gz`，其中包含所有库、`secret-tool`，以及 `zenity` 和 `xdg-open` 的替代程序。可在 [Releases](https://github.com/0mar089/Bloodycord/releases) 下载现成文件。无需安装：直接打开 AppImage，或解压后运行 `./bloodycord`。

系统仍需提供 glibc 2.38 或更高版本、支持 Vulkan 的显卡驱动，以及用于保持登录的密钥环服务（如 GNOME Keyring 或 KWallet）。已在 Ubuntu 24.04 上检查，并在使用软件渲染的容器中检查了 Ubuntu 26.04、Debian 13、Fedora、Arch 和 openSUSE。不支持 Ubuntu 22.04 和 Alpine。[详情](docs/PAQUETES.md)。

### Linux GPU 构建

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

渲染器设置请查看 [docs/INVESTIGACION.md](docs/INVESTIGACION.md)，性能测量条件请查看 [docs/BENCHMARKS.md](docs/BENCHMARKS.md)。

## 开发

```sh
blood check
blood test --show-output
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
```

请保持改动范围清晰，保留 package namespace，并在提交 pull request 前运行检查。详见 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 安全与范围

网络连接使用 AWS-LC，它通过 Blood 的 `tls.awslc` 内置于程序中。QR 会话密钥使用系统 OpenSSL。令牌存储在系统密钥环中，不写入 SQLite。退出登录会删除本地凭据和 Discord 缓存，但不会撤销远程会话。Discord 可能封禁使用非官方客户端的账户。Blood 的 AWS-LC 适配层和 HTTP 包尚无外部审计。

语音频道和私人通话可在 Linux 上使用，目前仅在本地服务器上检查过（[详情](docs/VOZ.md)，西班牙语），需要由 `scripts/build-libdave.sh` 编译的 `libdave.so`。视频、屏幕共享、插件和 Rich Presence 尚不可用。参阅 [QR 登录](docs/QR_LOGIN.md)、[安全](docs/SEGURIDAD.md)和[限制](docs/LIMITACIONES.md)。

## 路线图

1. 改善离线 UI 和交互测试覆盖率。
2. 在所有支持的桌面平台上验证原生 renderer 构建。
3. 在真实 Discord 上验证 QR 登录、同步和消息发送。
4. 扩展同步并在真实的 Discord 上验证语音通话。

各版本内容请查看[更新日志](CHANGELOG.zh-CN.md)，待完成的工作请查看[详细路线图](docs/ROADMAP.md)。

## 许可证

Bloodycord 是自由软件，采用 [GNU 通用公共许可证](LICENSE)第 3 版或更高版本。部分界面移植自采用相同许可证的 [Yapfast](https://github.com/yapfast/yapfast)。具体部分和其他组件见[第三方声明](THIRD-PARTY-NOTICES.md)。

Bloodycord 是独立软件，与 Discord 没有关联。
