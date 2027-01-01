# ARGOS — Hoja de ruta ejecutable

La hoja de ruta es dependiente de contratos. Ninguna fase se declara terminada por crear archivos o por compilar aisladamente.

## Puertas de salida

Una fase solo avanza cuando:
1. API interna estable y documentada.
2. Límites de memoria/CPU y comportamiento bajo presión definidos.
3. Pruebas unitarias deterministas y casos negativos.
4. Compilación con warnings-as-errors en los toolchains soportados.
5. Pruebas de integración con el consumidor real.
6. Sanitizadores/fuzzing aplicables sin defectos abiertos.
7. Evidencia vinculada a commit, entorno y resultado.
8. Documentación y catálogo actualizados.

## Orden de ejecución

| Fase | Entregables | Dependencias | Gate de aceptación |
|---|---|---|---|
| 0. Contratos | catálogo, flujo de datos, ownership, estados, DTO y política de privacidad | base actual | documentos coherentes con código; no duplicados |
| 1. Motor TCP/flows | descriptor de segmento, TCP reassembly, FlowManager, adapter IP, pipeline | MEM-01, IP-01, DEC-01 | pruebas de secuencia, overlap, FIN/RST, timeout, límites; integración con decoder |
| 2. Protocolos | HTTP framing, DNS RR y TCP DNS, TLS handshake multi-record, UDP registry | fase 1 | vectores RFC, fuzzing, entradas incompletas/malformadas |
| 3. Control plane | options, engine service, session manager, interfaces, events, REST, WS, health | ABI estable y motor | API integration tests; loopback por defecto; backpressure |
| 4. Persistencia/exportación | SQLite, retención, JSONL, Prometheus, PCAP/PCAPNG | DTO/event schema | round-trip, corrupción, rotación, límites de disco |
| 5. Studio real | HTTP client, stream client, stores, paneles, filtros, settings, export | API/WS | E2E sin mock en flujo de captura; estados de error/reconexión |
| 6. Calidad | sanitizers, fuzz, benchmarks, pruebas integración/E2E | fases 1–5 | resultados reproducibles; sin claims de rendimiento sin medición |
| 7. Distribución | verificación entorno, SBOM, auditoría dependencias, packaging, hashes, notas | artefactos oficiales | instalación limpia, manifiesto, rollback y verificación |

## Primer incremento técnico

La primera entrega funcional debe resolver TCP reassembly con un contrato que no presuponga punteros prestados ni memoria ilimitada. Antes de conectar a Rust, debe existir:
- Segment descriptor con tupla dual-stack, dirección, secuencia, flags y payload prestado.
- Copia de payload a almacenamiento acotado bajo propiedad explícita.
- Reglas de serial arithmetic (RFC 9293) y ventana menor a 2^31.
- Política de overlaps (preferencia conservadora: conflicto invalida dirección/flujo).
- Señalización de gaps y retransmisiones.
- Límites por dirección, flujo y globales.
- Expiración por reloj monotónico.
- FIN/RST y cierre parcial definidos.
- Pruebas que cubran wrap-around y SYN/FIN sequence consumption.

## Integración y orden de cambios

- Modificar módulos existentes en lugar de duplicarlos.
- Añadir targets de prueba a CMake/Cargo/.NET/npm solo después de verificar el contrato del proyecto.
- Mantener `main` como rama canónica; no crear branches ni PR.
- No cambiar simultáneamente ABI pública y múltiples consumidores sin pruebas de compatibilidad.
- Los scripts de distribución deben consumir artefactos del orquestador oficial; no mantener un segundo proceso de compilación divergente.

## Estado al corte

Fase 0: **IMPLEMENTED** mediante este catálogo y documentos de flujo/contrato.  
Fase 1: **NOT IMPLEMENTED**; IP reassembly existe aislado, TCP/FlowManager e integración siguen pendientes.  
Fases 2–7: **PLANNED/PARTIAL** según catálogo.  
Build/CTest integral: **NOT RUN** en este entorno de edición remota.
