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

## Estado verificado — run #238

**Commit:** `ae7fc8ec2fbe89c673efeb542b6c03ab271a4472`  
**Resultado global:** PASS, 8/8 jobs. [Ejecución](https://github.com/JIMP8989/ARGOS/actions/runs/53201671379)

- Native Ubuntu: configure/build y CTest 5/5 PASS.
- Native Windows: configure/build y CTest 5/5 PASS.
- Rust: Cargo tests PASS.
- Bash orchestrator Ubuntu y macOS: build C/C++/Rust/.NET, CTest 5/5, 13 tests Rust y ABI smoke test PASS en ambos.
- PowerShell orchestrator Windows: parser, build, CTest 5/5, 13 tests Rust, ABI smoke test y comando `interfaces` PASS.
- .NET control plane: build y contrato JSON PASS.
- ARGOS Studio: instalación, TypeScript check y build de producción PASS.

Los runs anteriores con `runner_id=0` y `steps=[]` no alcanzaban un runner. Tras hacer público el repositorio y reintentar, GitHub asignó runners; el run #238 ejecutó todos los jobs. No se afirma un saldo concreto de minutos ni una causa de billing confirmada.

## Límites de aceptación

El run #238 no demuestra:
- NDISAPI/WinpkFilter ni captura Windows física.
- Captura Linux con permisos/capacidades reales.
- Rendimiento sostenido 1 Gbps, latencia p99 o RSS bajo carga.
- TCP reassembly, Flow Manager, fuzzing o benchmarks.
- Ejecución de los scripts locales en el HP OMEN.

La prueba sintética de lifecycle y CTest PASS no sustituyen pruebas de integración de captura física, estrés y concurrencia con dispositivos reales.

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

La ejecución en HP OMEN continúa NOT RUN. No confundir CI en runners GitHub con validación en el equipo físico del propietario.
