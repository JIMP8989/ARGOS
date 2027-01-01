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

Runs #199–#223 terminan FAILURE en los ocho jobs consultados. En los runs #206–#223 los jobs reportan cero steps, runner_id 0 y runner_name vacío; los labels son runners estándar. La API de logs devolvió HTTP 404 BlobNotFound en los runs inspeccionados. Billing, permisos, Settings y la UI autenticada no están disponibles desde esta conexión; la causa raíz de CI es NO IDENTIFICABLE, no un defecto del código ni un bloqueo externo confirmado.

El propietario fusionó PR #2–#6. Esas fusiones integran cambios, pero no transforman pruebas NOT RUN en PASS. Los scripts locales se añadieron en PR #7; ejecución en HP OMEN NOT RUN. PR #11 añade protección engine/capture y test sintético; CMake/CTest NOT RUN.

## Verificación local integral

Los scripts `scripts/verify-local.ps1` (Windows PowerShell 7+) y `scripts/verify-local.sh` (Linux/macOS) ejecutan configure/build CMake, CTest, Cargo, .NET, el contrato .NET cuando el proyecto existe y build de Studio. Registran logs por paso, exit code, tiempos y resumen. Usar PowerShell:

```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

o Unix:

```sh
bash scripts/verify-local.sh
```

La salida de un script no es evidencia hasta que se adjunten el log completo, SHA del checkout, OS y versiones de herramientas. No ejecutar ni etiquetar como PASS en ausencia de log. Los scripts no prueban captura física, NDISAPI ni rendimiento 1 Gbps.

## Estado de verificación tras merges

- Main actual: 7338d7e50ddf418d8d3267e7dbfcc827c393d2f1.
- PR #2 (ARG-009), #3 (ARG-016), #4 (ARG-012), #5 (ARG-002) y #6 (ARG-013): MERGED por el propietario.
- No existe evidencia de tests PASS para esos merges; los runs de main #214–#219 siguen con ocho jobs FAILURE y cero steps.
- PR #7: scripts locales; ejecución host NOT RUN.
- PR #8 y #9: documentos de diseño; sin implementación.
- PR #11: ARG-010 code + regression test; NOT RUN.
- PR #10: cerrado sin merge, supersedido por PR #11.

