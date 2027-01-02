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

> [!WARNING]
> **Bloodycord 是非官方客户端。** Discord 不允许用户账号使用此类客户端，并可能封禁账号。它向 Discord 表明的身份是 Firefox，但这并不能消除风险。请勿使用个人账号或任何你不想失去的账号登录；想试用时，请使用[无需账号的演示](#无需账号查看演示)。

## 截图

以下是 Bloodycord 在 Linux 上的真实窗口，连接的是本机上的模拟服务器。人物、对话和图画均为虚构。

<p align="center">
  <img src="docs/demo/server.png" alt="服务器频道，包含图片、反应、回复和成员列表">
</p>

<table>
  <tr>
    <td width="50%"><img src="docs/demo/profile.png" alt="对话上方的个人资料卡"><br><b>个人资料</b>：横幅、活动、简介和角色</td>
    <td width="50%"><img src="docs/demo/direct.png" alt="私信对话和个人资料面板"><br><b>私信</b>：图片、回复和反应</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/friends.png" alt="在线好友列表"><br><b>好友</b>：状态、活动和好友请求</td>
    <td width="50%"><img src="docs/demo/formatting.png" alt="包含标题、列表、代码、引用和剧透的频道"><br><b>文本格式</b>：标题、列表、代码、引用和剧透</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/emoji.png" alt="打开的表情选择器"><br>GIF、表情和贴纸<b>选择器</b></td>
    <td width="50%"><img src="docs/demo/switcher.png" alt="打开的快速切换器"><br><b>快速切换器</b>（Ctrl+K）</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/demo/themes.png" alt="外观设置中的主题"><br>浅色和深色<b>主题</b>，以及主题编辑器</td>
    <td width="50%"><img src="docs/demo/light.png" alt="使用浅色主题 Lavender 的同一频道"><br>浅色主题 <b>Lavender</b></td>
  </tr>
</table>

界面为英文，部分菜单已翻译成另外 11 种语言。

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

Linux 现已提供 QR 登录、系统密钥环存储、多账号、Gateway 同步，以及发送、编辑、删除消息和添加反应，同步内容包括服务器、分类、频道、私信、好友及每个频道最近 50 条消息。登录和聊天曾使用真实账号测试。其余功能仅在本地服务器上测试过。

## 为什么使用原生客户端？

Bloodycord 正在探索一种比浏览器桌面外壳更小、更容易检查的方案。SQLite 让应用可以立即显示上一次的本地工作区，而 UI 与存储之间的边界也为未来经过审计的网络层留下空间。

这是一项技术基础工程，还不是完整的 Discord 替代品。

## 平台支持

Blood 的 `ui` 包为 Linux、macOS 和 Windows 提供原生后端。

| 系统 | 构建并通过测试 | 窗口 | 登录 Discord |
|---|---|---|---|
| **Linux x86-64** | ✅ 每次改动都检查（CI） | ✅ 已在 Ubuntu 24.04 上测试 | ✅ 使用二维码 |
| **Windows 10/11 x86-64** | ✅ 每次改动都检查（CI） | ⚠️ 未测试 | ⚠️ 使用二维码，未测试 |
| **macOS** | ⚠️ 未检查：CI 任务需手动运行 | ⚠️ 未测试 | ⚠️ 使用二维码，未测试 |

Windows 和 macOS 上的登录和通话代码已经完成，但还没有人在这两个系统上打开过窗口。各系统已检查的内容见[语音通话](docs/VOZ.md#windows-y-macos)（西班牙语）。

**Linux 发行版**

| 发行版 | 结果 |
|---|---|
| Ubuntu 24.04 | 已在真实电脑上使用其显卡测试 |
| Ubuntu 26.04、Debian 13、Fedora 45、Arch 和 openSUSE Tumbleweed | 窗口可在使用软件渲染的容器中打开，未在真实桌面上测试 |
| Ubuntu 22.04 和 Alpine | 无法运行：需要 glibc 2.38 或更高版本 |

KDE 和 NVIDIA 显卡也未测试。[详情](docs/PAQUETES.md)。

macOS workflow 可以在 GitHub Actions → **Run workflow** 中手动运行。Linux 的 `wgpu-native` wrapper 不会在 macOS 或 Windows 上使用。

## 安装

### 要求

| 系统 | 构建所需 | 使用所需 |
|---|---|---|
| Linux x86-64 | Blood 0.0.28、clang 19 或更高版本、`wgpu-native v29`，以及[从源代码构建](#从源代码构建)中列出的库 | glibc 2.38 或更高版本，以及支持 Vulkan 的显卡驱动。若要保持登录，还需要 `secret-tool` 和密钥环（如 GNOME Keyring 或 KWallet） |
| Windows 10/11 x86-64 | Blood 0.0.28、Clang、lld-link、MSVC Build Tools、Windows SDK 和 [vcpkg](https://vcpkg.io) | 未检查 |
| macOS | Blood 0.0.28 、Xcode Command Line Tools 16.3+ 和 [Homebrew](https://brew.sh) | 未检查 |

### 无需账号查看演示

最简单的方法是打开 Bloodycord 并选择 **Continue offline**：它会显示示例聊天，不连接任何服务。

在 Linux 上还可以看到与截图相同的内容。以下命令使用本机上的模拟服务器和临时文件夹，不会连接 Discord，也不会读取你的会话：

```sh
./scripts/yapfast-reference.sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build bloodycord.session_check.main -o target/check
python3 tools/yapfast/readme_demo.py "$PWD/target/demo"
python3 tools/yapfast/window.py show --fake "--env $PWD/target/demo/env.json"
```

选择 **Show QR code** 并等待几秒：模拟服务器会自动接受。关闭窗口即可结束。

第一条命令会准备自带模拟服务器的 [Yapfast](https://github.com/yapfast/yapfast)，由于需要完整构建，会花一些时间。还需要 `cargo`、`ffmpeg`、`dbus`、`gnome-keyring`，以及 Python 包 `aiohttp`、`cryptography` 和 `Pillow`。

### 从源代码构建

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

首次运行时，两个脚本会用 vcpkg 编译缺少的库，并下载必须与程序放在一起的 `libdave.dll`。在 macOS 上先运行 `./scripts/native-deps.sh`，再运行 `./scripts/build.sh`，然后把 `native-deps/bin/libdave.dylib` 复制到程序旁边。

选择 **Continue offline** 打开本地演示，或选择 **Show QR code** 登录。在 Linux 上，登录需要 OpenSSL 3，保存会话还需要 `secret-tool` 和运行中的 Secret Service 密钥环。Windows 使用凭据管理器，macOS 使用钥匙串。没有密钥环时，会话仅持续到应用关闭。

首次构建会从 `anoma.ly` 下载 AWS-LC 并校验其 SHA-256。Linux 构建还需要 clang 19 或更高版本、`libssl-dev`、`libharfbuzz-dev`、`libpng-dev`、`libjpeg-dev`、`libwebp-dev`、`libavformat-dev`、`libopus-dev`、`libsodium-dev`、`libspeexdsp-dev`、`libpulse-dev` 和 `libavcodec-dev`。安装 `librlottie0-1` 后可播放 Lottie 贴纸。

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
