# Estrategia de pruebas ARGOS y política de evidencia

## 1. Vocabulario de resultados

- **PLANNED:** no implementado.
- **IMPLEMENTED:** existe código; puede que no haya pruebas.
- **PARTIAL:** solo parte del contrato existe.
- **PASS:** prueba ejecutada con comando, commit, entorno y exit status.
- **FAIL:** prueba ejecutada y detectó defecto.
- **NOT RUN:** no ejecutada en el entorno indicado.
- **BLOCKED:** infraestructura, permiso o dependencia impidió ejecución.
- **SIMULATED:** fixture, mock o test double; no hardware/captura real.
- **VERIFIED:** evidencia inspeccionada y ligada a artefacto.
- **ACCEPTED:** gates funcionales, integración, seguridad y operación cumplidos y aceptados por propietario.

Nunca inferir PASS por inspección de fuente, configuración exitosa, CI no relacionado o test mock.

## 2. Capas de prueba

| Capa | Casos requeridos |
|---|---|
| Captura | metadata TPACKET malformada, ring wrap, timeout, syscall failures, drops/freeze, lifetime callback, stop concurrente, permisos y rollback |
| Decoder | truncamiento en cada cabecera, longitudes, VLAN, IPv4 options/fragments, límites IPv6, offsets, fuzz |
| BufferPool | bounds, alignment, exhaustion, stale/foreign/interior/double release, accounting y destroy-after-join |
| IP reassembly | reorder, duplicate, overlap, final length, expiry, caps, IPv6 overlap, release lease |
| TCP reassembly | secuencia/wrap, retransmit, overlap, gap, SYN/FIN/RST, midstream, tuple reuse, timeout y caps |
| Flow Manager | clave bidireccional, generación, concurrencia, eviction y filtros |
| Rust parsers | válido/incompleto/malformado, límites, loops, framing ambiguo, streams segmentados y FFI |
| ABI/.NET | ABI version, tamaños, handles inválidos, lifecycle, cancelación, load failure y contrato JSON |
| REST/WS futuro | loopback, auth, validación, rate limits, reconnect, orden, slow clients y queues |
| Storage/export futuro | recovery, migración, rotación, disk full, quotas y parse-back |
| Studio | DEMO/LIVE, loading/empty/error/offline/stale, reconnect, teclado y cancelación export |
| Release | instalación limpia, upgrade, uninstall, rollback, manifest/hash, SBOM y provenance |

## 3. Inventario de tests

Fuentes nativas: engine, BufferPool, checksum, ICMP, capture config, TPACKET_V3 e IP reassembly. Rust tiene unit tests en `rust/src/lib.rs`. .NET tiene un test ligero de contrato JSON/texto. Ubuntu ejecuta seis CTest comunes y añade TPACKET_V3 (siete); Windows/macOS ejecutan seis comunes según configuración.

## 4. Sanitizers y fuzz

ASan+UBSan y TSan son builds separados. TSan solo en Linux CI. Fuzz Rust usa cargo-fuzz/libFuzzer en targets HTTP/1, DNS y TLS ClientHello. El smoke de 1.000 iteraciones no sustituye campaña sostenida/corpus/triage.

## 5. Evidencia CI actual

Main observado `923337f9428cdf5681f09e12aebcec66332ba2ca`; run #277 completed/success, ocho jobs: Rust, .NET, Bash Ubuntu, Native Ubuntu, Bash macOS, Native Windows, Studio y PowerShell Windows.

Esto acredita esos jobs, no captura NIC física, NDISAPI/WinpkFilter, pérdida bajo carga, TCP reassembly/Flow Manager, fuzz sostenido, soak local, 1 Gbps/p99/RSS, instalación release ni aceptación.

## 6. Registro por resultado

Registrar repositorio/SHA, timestamp UTC, SO/build, arquitectura, CPU/NIC/driver, compilador/runtime/dependencias, comando exacto, flags, fixture/corpus hash, exit code, conteos, artefactos/logs y limitaciones.

## 7. Verificación local

```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

```sh
bash scripts/verify-local.sh
```

Un runner GitHub no es el HP OMEN físico. No declarar validación de hardware sin ejecutar en ese hardware.

## 8. Aceptación

Una fase no se acepta hasta probar productor y consumidor real, fallos/rollback, límites y seguridad. El propietario acepta versión y alcance explícitos. CI verde es necesario, no suficiente para GO.
