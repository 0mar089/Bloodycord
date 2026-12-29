# Progreso

## Completado

- Investigación inicial de Blood 0.0.26 y de la estructura de releases de Yapfast.
- Instalación del compilador Blood 0.0.26.
- Esqueleto de package con dependencias `ui`, `http`, `sql` y `sql.sqlite`.
- UI nativa mínima con rail, canales, mensajes y panel de miembros.
- SQLite file-backed en `~/.local/share/bloodycord/cache.db`, migraciones v1/v2, seed de 2 servidores, 4 canales y 20 mensajes, y carga antes de la UI.
- Tests headless de seed/load e idempotencia de migraciones: 2 pasados.
- Renderer Linux `wgpu-native v29.0.1.1` instalado y binario GPU generado en `/home/omar/Documentos/bloodycord`.
- Módulos separados y documentación de arquitectura, limitaciones y roadmap.
- Script inicial de benchmark sin números inventados.

## Pendiente

- Confirmar visualmente la ventana en la sesión del usuario y medir RSS/CPU con renderer activo.
- Implementar integraciones de red solo con FFI TLS auditado.

## Último build

- Comando: `blood check && blood build -o bloodycord`.
- Resultado: correcto; `ok: check` y binario generado. `blood test --show-output`: `executed=2 passed=2 failed=0`.
- `blood lint`: correcto, 0 hallazgos.
- `blood test`: no había tests seleccionables en el esqueleto (`listed=0`); no se inventa cobertura.
- Ejecución: Blood informó que el renderer Linux está ausente (`wgpu-native v29`), por lo que no se mostró una ventana.

## Próximo paso

Instalar `wgpu-native v29` y repetir el benchmark de RSS/CPU/arranque; después comenzar Fase 3 solo con una nueva decisión explícita de alcance.
