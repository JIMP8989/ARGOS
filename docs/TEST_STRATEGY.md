# ARGOS — Estrategia de pruebas y evidencia

## Clasificación obligatoria

- **PASS:** ejecución real con comando, commit, entorno y resultado.
- **FAIL:** prueba ejecutada que detectó un defecto.
- **NOT RUN:** no ejecutada.
- **BLOCKED:** no pudo ejecutarse por infraestructura/dependencia.
- **SIMULATED:** doble de prueba o fixture; no equivale a hardware real.
- **VERIFIED:** evidencia revisada y vinculada al artefacto.
- **ACCEPTED:** criterios de aceptación completos aprobados.

## Matriz mínima por capa

| Capa | Pruebas requeridas |
|---|---|
| Capture | ring wrap, packet loss counters, malformed block metadata, callback lifetime, concurrent stop, permission failure |
| Decoder | truncation en cada offset, longitudes inconsistentes, VLAN depth, IPv4 options, IPv6 extension limit, fuzz |
| IP reassembly | out-of-order, exact duplicate, partial overlap, conflicting final length, expiry, context/memory cap |
| TCP reassembly | ordered, out-of-order, retransmit, duplicate, overlap, gap, wrap-around, SYN/FIN, RST, idle expiry, per-flow/global cap |
| Flow manager | bidirectional canonical key, ID stability, concurrent insert/remove, global limit, stale eviction, pagination/filter consistency |
| Rust parsers | valid/incomplete/malformed, limits, compression loops, fragmented records, ABI offset validation |
| ABI/.NET | version/struct size, invalid handles, lifecycle, cancellation, native load failures |
| REST/WS | loopback default, validation, status codes, reconnect, event ordering, slow clients, bounded queues |
| Storage/export | transaction recovery, rotation, disk full, schema migration, PCAP/PCAPNG parse-back |
| Studio | loading/empty/error, stale data, disconnect/reconnect, pause display without stopping capture, export cancellation |
| Release | clean install, manifest/hash, SBOM, dependency/license audit, uninstall/rollback |

## Reproducibilidad

Toda evidencia de pruebas debe incluir:
1. commit SHA exacto;
2. OS y versión;
3. compilador/runtime y versión;
4. configuración CMake/Cargo/.NET/npm;
5. comando literal;
6. código de salida;
7. resumen de tests ejecutados/pasados/fallidos;
8. logs o artefactos sin secretos;
9. limitaciones (por ejemplo, SIMULATED vs hardware).

## Sanitizadores

ASan+UBSan y TSan se ejecutan en configuraciones separadas. No afirmar TSan disponible en Windows ni mezclar TSan con ASan. El soporte real depende del compilador, runtime y host; un configure exitoso no es una ejecución de pruebas.

## Estado de ejecución al corte

La última ejecución CI consultada para `main` (#199, commit `3ccabe0612c7ad1fe723c3a1f1f4cb9701a8fc14`) finalizó en failure con ocho jobs y cero pasos registrados. Las ejecuciones de PR #200–#202 reproducen el mismo patrón; la descarga de logs devuelve HTTP 404 `BlobNotFound`. Eso se clasifica como **BLOCKED / infraestructura sin ejecución observable**, no como PASS ni como evidencia de un defecto concreto del código. Las pruebas locales completas están **NOT RUN** en esta sesión. Los estados de check no se atribuyen a fallos de código porque no hay pasos ni logs disponibles para diagnosticar la causa.
