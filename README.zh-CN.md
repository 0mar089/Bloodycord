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
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.27-7b61ff" alt="Blood 0.0.27"></a>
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
- 使用 Discord 手机应用扫码登录，并以只读方式同步服务器、频道、私信、好友和最近消息（仅限 Linux）。
- 已使用 `wgpu-native v29.0.1.1` 验证 Linux GPU 构建。

启动页面提供扫码登录和本地预览。扫码登录目前只在本地测试服务器上验证过，尚未在 Discord 上测试。更多内容请查看 [UI 清单](docs/UI.md) 和[限制](docs/LIMITACIONES.md)。

## 为什么使用原生客户端？

Bloodycord 正在探索一种比浏览器桌面外壳更小、更容易检查的方案。SQLite 让应用可以立即显示上一次的本地工作区，而 UI 与存储之间的边界也为未来经过审计的网络层留下空间。

这是一项技术基础工程，还不是完整的 Discord 替代品。

## 平台支持

Blood 的 `ui` 包为 Linux、macOS 和 Windows 提供原生后端。

| 平台 | 状态 | 要求 |
|---|---|---|
| Linux x86-64 | 已在本机和 CI 验证 | Blood 0.0.27、Clang、Vulkan、`wgpu-native v29` 以及 Blood 的 Linux UI 依赖 |
| Windows 10/11 x86-64 | CI 构建和测试通过 | Blood 0.0.27、Clang、lld-link、MSVC Build Tools 和 Windows SDK |
| macOS | 手动 CI 目标 | Blood 0.0.27 和 Xcode Command Line Tools 16.3+ |

macOS workflow 可以在 GitHub Actions → **Run workflow** 中手动运行。Linux 的 `wgpu-native` wrapper 不会在 macOS 或 Windows 上使用。

## 开始使用

请为你的系统安装 Blood 0.0.27。若要在 Linux 上打开真实窗口，还需要安装 `wgpu-native v29` 以及 Blood [`pkg/ui` 指南](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md)中列出的原生依赖。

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

窗口会首先显示登录页面。选择 **Continue offline** 可打开本地工作区；在 Linux 上选择 **Show QR code** 可扫码登录。Discord 可能会封禁使用非官方客户端的账户，请使用备用账户。详见[扫码登录](docs/QR_LOGIN.md)。

Linux 构建还需要 `libssl-dev` 和 `libharfbuzz-dev`。保存会话需要 `libsecret-tools`。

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

扫码登录使用系统 OpenSSL 处理 TLS 1.3 和 RSA，并把会话 token 保存在桌面密钥环中。Bloodycord 不会要求你粘贴 token。Blood 自带的加密代码未经审计，不会用于凭据。已同步的消息以未加密形式保存在本地缓存中。

语音、视频、屏幕共享、插件、Rich Presence 和发送消息尚未实现。请阅读 [docs/SEGURIDAD.md](docs/SEGURIDAD.md)、[docs/QR_LOGIN.md](docs/QR_LOGIN.md) 和 [docs/LIMITACIONES.md](docs/LIMITACIONES.md)。

## 路线图

1. 使用真实的备用账户测试扫码登录。
2. 在所有支持的桌面平台上验证原生 renderer 构建。
3. 加载更早的消息、子区、头像和在线状态。
4. 在审查安全性和原生依赖后加入发送消息、语音和媒体功能。

## 许可证

这个 pre-alpha 仓库尚未选择许可证。请不要把它当作已经授权的软件复制或再分发。

Bloodycord 是独立软件，与 Discord 没有关联。
