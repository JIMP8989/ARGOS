# ARGOS — Estado de rectificación técnica

**Corte:** 2027-01-01 20:52 UTC  
**Main actual:** `7338d7e50ddf418d8d3267e7dbfcc827c393d2f1`  
**Cambios fusionados por el propietario:** PR #2, #3, #4, #5 y #6.  
**Política:** ramas cortas y PRs; no modificar main directamente.  
**Fuente de verdad de capacidades:** `docs/IMPLEMENTATION_CATALOG.md`.

## Resumen ejecutivo

La CI continúa **NO IDENTIFICABLE CON EVIDENCIA DISPONIBLE**. Los runs #199–#218 consultados terminan FAILURE en los ocho jobs. En #206–#218 los jobs reportan cero steps, runner_id 0 y runner_name vacío, usando labels estándar ubuntu-latest/windows-latest/macos-latest. La descarga de logs observada en runs previos devuelve HTTP 404 BlobNotFound. No hay evidencia para atribuir la causa a código, billing, permisos o configuración organizacional. La UI autenticada y Billing/Settings no están disponibles en esta conexión.

El propietario fusionó PR #2–#6 mientras los checks seguían sin ejecución observable. Esas fusiones integran cambios en main, pero **no convierten pruebas NOT RUN en PASS**. No se ha ejecutado CMake/CTest, Cargo, .NET, Studio build ni captura física en el HP OMEN desde esta sesión.

## Estado de hallazgos

| ID | Estado al corte | Evidencia y límite |
|---|---|---|
| ARG-001 | NO IDENTIFICABLE | CI #199–#221: 8 jobs FAILURE; cero steps en jobs recientes; runner_id 0; logs 404 en runs inspeccionados. PR #7 añade verificadores locales, pero ejecución en HP OMEN NOT RUN. |
| ARG-002 | MITIGADO — PR #5 MERGED | Job summary declara NDISAPI NOT VERIFIED y default stub. Captura Windows real, SDK/driver y UI summary: NOT VERIFIED. |
| ARG-003 | DISEÑO DOCUMENTADO — PR #8 OPEN | docs/TCP_REASSEMBLY_DESIGN.md especifica arquitectura. TCP reassembly y tests siguen PLANNED / NOT IMPLEMENTED. |
| ARG-004 | NO ABORDADO | Flow Manager sigue PLANNED. |
| ARG-005 | PARCIAL | Studio sigue demo/mock, sin conexión a API real. |
| ARG-006 | DISEÑO DOCUMENTADO — PR #9 OPEN | docs/LINUX_CAPTURE_MODES_DESIGN.md. Flags, BPF, parser unitario y captura física NOT IMPLEMENTED / NOT RUN. Default no cambiado. |
| ARG-007 | NO ABORDADO | IP reassembly existe aislado; falta integración al pipeline. |
| ARG-008 | NO ABORDADO | Checksum e ICMP existen aislados; falta integración al pipeline. |
| ARG-009 | MERGED — NO VERIFICADO | PR #2 merge commit bf0b41f38dc77e16582b1890635f40044d39c279. Regresiones IPv4/IPv6 añadidas; CI #214 sin steps; CTest NOT RUN. |
| ARG-010 | IMPLEMENTACIÓN EN PR #11 — NO VERIFICADA | Contador de referencias, try_destroy BUSY, backends Linux/Windows y test sintético añadidos. CMake/CTest NOT RUN; no declarar IMPLEMENTED/PASS/ACCEPTED hasta ejecución verde. |
| ARG-011 | NO ABORDADO | No existe Flow Manager ni deduplicación L7 por flujo. |
| ARG-012 | MERGED — NO VERIFICADO | PR #4 merge commit 45543d8029350f6e4395c68825f9170e0525207a. Test de contrato .NET añadido; dotnet build/run y jq E2E NOT RUN. |
| ARG-013 | MERGED — DOCUMENTACIÓN INTEGRADA | PR #6 merge commit 7338d7e50ddf418d8d3267e7dbfcc827c393d2f1. Grep automatizado y CI verde NOT VERIFIED. |
| ARG-014 | NO ABORDADO — LIMITADO POR SANDBOX | npm offline falló ENOTCACHED por metadata ausente en caché del sandbox. No demuestra defecto del proyecto; no se fabricó package-lock.json. |
| ARG-015 | NO ABORDADO | SBOM, firma y provenance pendientes. |
| ARG-016 | MERGED — NO VERIFICADO | PR #3 merge commit 47f1d50788ca39fe8840e59d28f62446486c81ea. git check-ignore NOT RUN. |
| ARG-017 | NO ABORDADO | Benchmark reproducible pendiente. |
| ARG-018 | NO ABORDADO | Fuzzing integrado en CI pendiente. |

## PRs y decisiones

### Fusionados por el propietario
- [#2 — ARG-009](https://github.com/JIMP8989/ARGOS/pull/2) — MERGED; tests NOT VERIFIED.
- [#3 — ARG-016](https://github.com/JIMP8989/ARGOS/pull/3) — MERGED; git check-ignore NOT RUN.
- [#4 — ARG-012](https://github.com/JIMP8989/ARGOS/pull/4) — MERGED; tests .NET NOT RUN.
- [#5 — ARG-002](https://github.com/JIMP8989/ARGOS/pull/5) — MERGED; NDISAPI NOT VERIFIED.
- [#6 — ARG-013](https://github.com/JIMP8989/ARGOS/pull/6) — MERGED; grep runner NOT RUN.

### Abiertos
- [#7 — ARG-001: verificadores locales](https://github.com/JIMP8989/ARGOS/pull/7) — scripts añadidos; ejecución HP OMEN NOT RUN.
- [#8 — ARG-003: diseño TCP reassembly](https://github.com/JIMP8989/ARGOS/pull/8) — diseño solamente.
- [#9 — ARG-006: diseño de modos de captura Linux](https://github.com/JIMP8989/ARGOS/pull/9) — diseño solamente.
- [#11 — ARG-010: lifetime engine/capture](https://github.com/JIMP8989/ARGOS/pull/11) — código y test añadidos; NOT RUN.
- [#12 — actualización del estado post-merge](https://github.com/JIMP8989/ARGOS/pull/12) — este documento; tests NOT RUN.

### Cerrado como supersedido
- [#10 — ARG-010](https://github.com/JIMP8989/ARGOS/pull/10) — cerrado sin merge; reemplazado por PR #11, reconstruido sobre el main actual.

## Evidencia CI

| Run | Referencia | Resultado observado |
|---|---|---|
| #199–#206 | main y PR #2–#6 | 8 jobs FAILURE por run; 0 steps |
| #207 | PR #7 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #208, #211 | PR #8 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #209, #210, #213 | PR #6 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #212 | PR #9 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #214 | main después de merge PR #2 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #215 | main después de merge PR #3 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #216 | main después de merge PR #4 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #217 | PR #10 (supersedido) | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #218 | main después de merge PR #5 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #219 | main tras merge PR #6 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #220 | PR #11 (ARG-010 sobre main actual) | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #221 | PR #12 (estado documental) | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #222 | PR #12 (estado documental actualizado) | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #223 | PR #7 (scripts locales actualizados) | 8 jobs FAILURE; 0 steps; runner_id 0 |

La causa raíz de CI sigue sin identificar. No se reintenta en bucle. No se etiqueta como defecto del repositorio ni como bloqueo externo confirmado.

## Entorno y límites de ejecución

- En el sandbox se observó Node.js 22.16.0, npm 10.9.2, CMake 3.31.6 y g++ 14.2.0.
- .NET SDK y Cargo no estaban disponibles en ese entorno de herramientas.
- HP OMEN Windows 11 del propietario: NO accesible para ejecución remota desde esta sesión.
- Captura física Linux/Windows: NOT RUN.
- No hay logs locales del host adjuntos a los PRs.
- No se declara ningún test PASS sin comando, SHA, entorno, salida y código de salida.

## Cómo verificar cada hallazgo

Los comandos son criterios de aceptación; no indican que se hayan ejecutado. Ejecutar desde la raíz del checkout. Cuando la capacidad no existe, el estado es NOT IMPLEMENTED y no se debe inventar un PASS.

| Hallazgo | Comando / verificación | Estado actual |
|---|---|---|
| ARG-001 | Windows: `pwsh -NoProfile -File scripts/verify-local.ps1`; Unix: `bash scripts/verify-local.sh`. Adjuntar logs completos y summary. | PR #7; HP OMEN NOT RUN |
| ARG-002 | Revisar job summary Native Windows en run con steps; validación NDISAPI exige SDK, driver y host preparados. | Transparencia merged; captura real NOT VERIFIED |
| ARG-003 | Revisar `docs/TCP_REASSEMBLY_DESIGN.md`; implementación futura: CMake build + CTest y pruebas de secuencia/overlap/timeout/backpressure. | Diseño PR #8; código NOT IMPLEMENTED |
| ARG-004 | Futuro: tests FlowKey, límite global, concurrencia, expiración y backpressure. | NOT IMPLEMENTED |
| ARG-005 | `cd argos-studio && npm install --no-audit --no-fund && npm run build`; añadir test graceful de checkApi. | NOT VERIFIED |
| ARG-006 | Revisar `docs/LINUX_CAPTURE_MODES_DESIGN.md`; tras implementar: CTest parser de flags y captura física en interfaz de laboratorio. | Diseño PR #9; código NOT IMPLEMENTED |
| ARG-007 | CTest más integración IP fragmentado → decoder de transporte. | NOT IMPLEMENTED |
| ARG-008 | CTest con checksum/ICMP integrado al pipeline y fixtures válidos/malformados. | NOT IMPLEMENTED |
| ARG-009 | `cmake -S . -B build -DARGOS_BUILD_TESTS=ON && cmake --build build --config Release --parallel && ctest --test-dir build -C Release --output-on-failure`. | MERGED; NOT RUN |
| ARG-010 | `cmake -S . -B build -DARGOS_BUILD_TESTS=ON && cmake --build build --config Release --parallel && ctest --test-dir build -C Release --output-on-failure`. El test comprueba BUSY, no liberación legacy y destroy tras release. | PR #11; NOT RUN |
| ARG-011 | Futuro: test retransmisión idéntica/deduplicación por FlowKey. | NOT IMPLEMENTED |
| ARG-012 | `dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release` y `dotnet run --project dotnet/Argos.Control.Tests/Argos.Control.Tests.csproj -c Release`; E2E adicional con jq. | MERGED; NOT RUN |
| ARG-013 | Ejecutar el grep de aceptación descrito en PR #6 y revisar README, argos.sh, Program.cs y ARCHITECTURE. | MERGED; grep NOT RUN |
| ARG-014 | Cuando el registry sea accesible: `npm install --package-lock-only --ignore-scripts`, revisar diff y luego `npm ci`. | NO ABORDADO; sandbox ENOTCACHED |
| ARG-015 | Generar SBOM desde manifests y verificar firma/provenance del artefacto. | NOT IMPLEMENTED |
| ARG-016 | `git check-ignore -v dist/ argos-studio/dist/`. | MERGED; NOT RUN |
| ARG-017 | Ejecutar benchmark reproducible con corpus fijo; registrar throughput, latencia y memoria. | NOT IMPLEMENTED |
| ARG-018 | Ejecutar targets fuzz con corpus/seed reproducibles y límites de tiempo. | NOT IMPLEMENTED |

## Siguiente paso

1. Obtener el mensaje textual de un job desde la UI de Actions y revisar Billing/Settings para identificar la causa raíz.
2. Ejecutar PR #7 en el HP OMEN y adjuntar logs completos.
3. Ejecutar CMake/CTest sobre main actual y PR #11 antes de recomendar su fusión.
4. Mantener PR #8 y #9 como diseños; no etiquetar TCP reassembly ni modos de captura como implementados.
