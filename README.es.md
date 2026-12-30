# Bloodycord

<p align="center">
  <img src="assets/bloodycord-icon.svg" width="112" height="112" alt="Icono de Bloodycord">
</p>

<h1 align="center">Bloodycord</h1>

<p align="center">
  <strong>Una carcasa nativa de cliente estilo Discord escrita en Blood.</strong><br>
  Sin navegador integrado. Arranque local. Alcance pre-alpha honesto.
</p>

<p align="center">
  <a href="README.md">README</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="https://github.com/0mar089/Bloodycord/actions">CI</a> ·
  <a href="docs/UI.md">Inventario de UI</a>
</p>

<p align="center">
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.27-7b61ff" alt="Blood 0.0.27"></a>
  <a href="docs/LIMITACIONES.md"><img src="https://img.shields.io/badge/estado-pre--alpha-f0b232" alt="Pre-alpha"></a>
  <a href="https://github.com/0mar089/Bloodycord/actions"><img src="https://github.com/0mar089/Bloodycord/actions/workflows/ci.yml/badge.svg" alt="Estado de CI"></a>
</p>

## ¿Qué es Bloodycord?

Bloodycord es una carcasa experimental de escritorio nativa inspirada en la densidad de información y la distribución de las aplicaciones modernas de chat. Está escrita en [Blood](https://github.com/anomalyco/blood), utiliza su paquete de UI nativa y carga el estado local antes de cualquier futura capa de red.

El objetivo es construir una base rápida y transparente para un cliente de chat nativo: sin navegador embebido, sin servicios ocultos y sin fingir que las partes inacabadas ya funcionan.

## ¿Qué funciona ahora?

- Ventana nativa con rail de servidores, sidebar de canales, timeline de mensajes y panel de miembros.
- Caché SQLite en `~/.local/share/bloodycord/cache.db`.
- Migraciones versionadas para servidores, canales, mensajes, preferencias e historial local.
- Carga tipada de la caché antes del primer frame de la UI.
- Chat offline, DMs, búsqueda, borradores, perfiles, ajustes y eventos locales simulados.
- 21 paletas integradas y catálogos de navegación para 12 idiomas.
- Tests headless de storage/UI y smoke test que genera un PNG offscreen.
- Build GPU de Linux verificado con `wgpu-native v29.0.1.1`.

La pantalla inicial informa de que el enlace QR de Discord todavía no está activo y ofrece una vista local. Consulta el [inventario de UI](docs/UI.md) y las [limitaciones](docs/LIMITACIONES.md).

## ¿Por qué una aplicación nativa?

Bloodycord explora una alternativa más pequeña e inspeccionable a una aplicación de escritorio basada en navegador. SQLite permite mostrar el último espacio local inmediatamente, mientras que los límites entre UI y almacenamiento dejan sitio para una futura capa de red auditada.

Esto es una base técnica, no un reemplazo terminado de Discord.

## Compatibilidad

El paquete `ui` de Blood ofrece backends nativos para Linux, macOS y Windows.

| Plataforma | Estado | Requisitos |
|---|---|---|
| Linux x86-64 | Verificado localmente y en CI | Blood 0.0.27, Clang, Vulkan, `wgpu-native v29` y dependencias Linux de Blood |
| Windows 10/11 x86-64 | Build y tests correctos en CI | Blood 0.0.27, Clang, lld-link, MSVC Build Tools y Windows SDK |
| macOS | Objetivo CI manual | Blood 0.0.27 y Xcode Command Line Tools 16.3+ |

El workflow de macOS se puede lanzar desde GitHub Actions → **Run workflow**. El wrapper `wgpu-native` de Linux no se utiliza en macOS ni Windows.

## Empezar

Instala Blood 0.0.27 para tu sistema. Para abrir una ventana real en Linux, instala también `wgpu-native v29` y los paquetes nativos indicados en la [guía de `pkg/ui` de Blood](https://github.com/anomalyco/blood/blob/dev/pkg/ui/README.md).

```sh
git clone https://github.com/0mar089/Bloodycord.git
cd Bloodycord

export PATH="$HOME/.blood/bin:$PATH"
blood check
blood test --show-output
./scripts/build.sh
./bloodycord
```

En Windows PowerShell:

```powershell
.\scripts\check.ps1
.\scripts\build.ps1
.\bloodycord.exe
```

La ventana abre en la pantalla de enlace. Pulsa **Entrar sin conexión** para abrir el espacio local. El enlace por QR todavía no está disponible.

### Build GPU en Linux

```sh
BLOOD_CC="$PWD/scripts/wgpu-clang" blood build -o bloodycord
./bloodycord
```

Consulta [docs/INVESTIGACION.md](docs/INVESTIGACION.md) para el renderer y [docs/BENCHMARKS.md](docs/BENCHMARKS.md) para las condiciones medidas.

## Desarrollo

```sh
blood check
blood test --show-output
./scripts/build.sh
./bloodycord --headless-render out.png --frames 2
```

Mantén los cambios acotados, conserva los namespaces del paquete y ejecuta las comprobaciones antes de abrir un pull request. Consulta [CONTRIBUTING.md](CONTRIBUTING.md).

## Seguridad y alcance

Bloodycord no acepta tokens de usuario de Discord ni implementa autenticación real. La pantalla QR actual es solo una frontera visual: no conecta con Discord ni recibe credenciales. TLS y criptografía de Blood no se usan para credenciales. Cualquier futuro trabajo de red/autenticación deberá usar una implementación auditada mediante una frontera revisada cuidadosamente.

Voz, vídeo, compartir pantalla, plugins, Rich Presence y sincronización real con Discord quedan fuera de la fase actual. Lee [docs/SEGURIDAD.md](docs/SEGURIDAD.md), [docs/QR_LOGIN.md](docs/QR_LOGIN.md) y [docs/LIMITACIONES.md](docs/LIMITACIONES.md).

## Roadmap

1. Mejorar la UI offline y la cobertura de interacciones.
2. Verificar los builds nativos en todas las plataformas de escritorio.
3. Diseñar una frontera de red auditada antes de implementar sesiones reales.
4. Añadir sincronización, voz y multimedia después de revisar su seguridad y dependencias nativas.

## Licencia

Este repositorio pre-alpha todavía no tiene una licencia seleccionada. No lo copies ni redistribuyas como si tuviera una licencia concedida.

Bloodycord es software independiente y no está afiliado con Discord.
