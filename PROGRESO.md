# Progreso

## Completado

- Investigación inicial de Blood 0.0.26 y de la estructura de releases de Yapfast.
- Instalación del compilador Blood 0.0.26.
- Esqueleto de package con dependencias `ui`, `http`, `sql` y `sql.sqlite`.
- UI nativa mínima con rail, canales, mensajes y panel de miembros.
- Módulos separados y documentación de arquitectura, limitaciones y roadmap.
- Script inicial de benchmark sin números inventados.

## Pendiente

- Conectar SQLite file-backed y cargar datos antes de la UI/red.
- Obtener renderer Linux para abrir y medir la ventana.
- Implementar integraciones de red solo con FFI TLS auditado.

## Último build

- Comando: `blood check && blood build -o bloodycord`.
- Resultado: correcto; `ok: check` y `ok: built bloodycord.main -> bloodycord`.
- `blood lint`: correcto, 0 hallazgos.
- `blood test`: no había tests seleccionables en el esqueleto (`listed=0`); no se inventa cobertura.
- Ejecución: Blood informó que el renderer Linux está ausente (`wgpu-native v29`), por lo que no se mostró una ventana.

## Próximo paso

Conectar `storage` a `sql.sqlite.Open`, crear el directorio de datos y cargar la caché antes de construir la ventana.
