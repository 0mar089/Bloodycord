# Arquitectura

`main.blood` contiene el entrypoint y la vista mínima. El resto de módulos mantiene límites claros para que la futura integración de red no contamine la UI.

| Módulo | Responsabilidad actual | Próximo límite |
|---|---|---|
| `app` | identidad y orden de arranque | ciclo de vida |
| `ui` | contrato de layout y virtualización | componentes interactivos |
| `theme` | catálogo de temas | carga de paquetes |
| `discord_api` | stub de API y requisito TLS | FFI TLS auditado |
| `gateway` | stub de gateway/voz | WebSocket y FFI multimedia |
| `models` | entidades mínimas | permisos, roles, threads |
| `storage` | SQLite file-backed, migraciones v1/v2, seed y carga tipada | eviction y compaction |
| `cache` | política de caché | eviction medible |
| `performance` | objetivos y estado de medición | benchmark reproducible |

Orden efectivo: crear el directorio, abrir SQLite local, aplicar migraciones, sembrar solo si está vacío, cargar las tres tablas, construir el estado mínimo y mostrar la UI. La red no se inicia en esta fase.
