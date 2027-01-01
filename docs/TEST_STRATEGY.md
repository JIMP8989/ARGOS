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

Toda evidencia debe incluir commit SHA exacto, OS y versión, compilador/runtime, configuración, comando literal, código de salida, resumen, logs y limitaciones. Distinguir SIMULATED de hardware real.

## Sanitizadores

ASan+UBSan y TSan se ejecutan en configuraciones separadas. No afirmar TSan disponible en Windows ni mezclar TSan con ASan. El soporte real depende del compilador, runtime y host.

## Estado de ejecución

Los runs #226–#231 terminaron FAILURE en los ocho jobs. En todos los jobs inspeccionados: `runner_id=0`, `runner_name=""`, `steps=[]`. El workflow está activo y usa labels estándar. La causa raíz no está identificada; no hay evidencia que permita atribuirlo a billing, permisos o código. La API de logs no proporcionó contenido utilizable.

PR #2–#9, #11 y #12 están MERGED en main; PR #10 está cerrada como supersedida. Ninguna de esas fusiones convierte NOT RUN en PASS.

## Verificación local integral

Los scripts `scripts/verify-local.ps1` (PowerShell 7+) y `scripts/verify-local.sh` (Linux/macOS) ejecutan CMake configure/build, CTest, Cargo, .NET, contrato .NET y build de Studio. Guardan logs por paso y un resumen con estado/código de salida.

Windows:

```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

Linux/macOS:

```sh
bash scripts/verify-local.sh
```

Los scripts no prueban captura física, NDISAPI ni rendimiento 1 Gbps. CTest y Studio deben quedar BLOCKED si falla su prerrequisito; no deben ejecutarse sobre artefactos obsoletos. La ejecución en HP OMEN continúa NOT RUN.
