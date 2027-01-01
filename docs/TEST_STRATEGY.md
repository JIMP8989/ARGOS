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

Runs #199–#206 terminaron FAILURE en los ocho jobs. En el run #206 los ocho jobs registran cero steps, runner_id 0 y runner_name vacío; sus labels son runners estándar. La descarga de logs devuelve HTTP 404 BlobNotFound. La evidencia es compatible con un fallo anterior a la asignación de runner, pero no identifica causa raíz. Billing, permisos de Actions y Settings no están disponibles desde esta conexión; no se atribuye el fallo al código ni se confirma una causa externa. Las pruebas en HP OMEN siguen NOT RUN. Se añadieron scripts/verify-local.ps1 y scripts/verify-local.sh en PR #7; su ejecución y logs del host son NOT RUN hasta ejecutarlos localmente.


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
