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
| `storage` | contrato de persistencia | SQLite file-backed |
| `cache` | política de caché | eviction medible |
| `performance` | objetivos y estado de medición | benchmark reproducible |

Orden previsto: cargar SQLite local, construir estado mínimo, mostrar UI y solo después iniciar red. En esta fase no se inicia red.
