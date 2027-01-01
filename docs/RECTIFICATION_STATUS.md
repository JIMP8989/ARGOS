# ARGOS — Estado de rectificación técnica

**Corte:** 2027-01-01  
**Base inspeccionada:** `main` en `3ccabe0612c7ad1fe723c3a1f1f4cb9701a8fc14`  
**Política:** cambios en ramas cortas y PRs; no modificar `main` directamente.  
**Fuente de verdad de capacidades:** `docs/IMPLEMENTATION_CATALOG.md`.

## Resumen ejecutivo

La CI está **NO IDENTIFICABLE CON EVIDENCIA DISPONIBLE**. En runs #199–#206 se observaron ocho jobs FAILURE por ejecución; en #206 todos registran cero pasos, runner_id 0 y runner_name vacío. Los labels son runners estándar (ubuntu-latest, windows-latest, macos-latest). La descarga de logs devuelve HTTP 404 `BlobNotFound`. Esto es compatible con fallo pre-runner, pero no identifica causa raíz. Billing, permisos de Actions y restricciones de organización no son accesibles desde esta conexión; la UI autenticada tampoco se ha podido inspeccionar. No atribuirlo al código ni afirmar bloqueo externo confirmado.

No se ejecutó compilación local integral: este entorno no dispone de .NET SDK ni Cargo, y el registro npm necesario para generar un lockfile no está disponible en caché/offline. No se declara ningún test como PASS.

## Hallazgos

| ID | Estado | Evidencia / criterio |
|---|---|---|
| ARG-001 | NO IDENTIFICABLE | Runs #199–#206: 8 jobs FAILURE; #206 tiene 0 steps, runner_id 0 y runner_name vacío; logs 404. YAML usa labels estándar. Billing/permisos/UI no accesibles; causa raíz no identificada. PR #7 añade verificación local; ejecución HP OMEN NOT RUN. |
| ARG-002 | MITIGADO — transparencia añadida | PR #5 añade resumen explícito **NDISAPI NOT VERIFIED** y aclara que el build por defecto usa stub. La captura Windows continúa NOT VERIFIED; summary visible en UI aún no observado por CI sin steps. |
| ARG-003 | DISEÑO DOCUMENTADO | PR #8 añade docs/TCP_REASSEMBLY_DESIGN.md. Implementación y tests siguen PLANNED / NOT IMPLEMENTED. |
| ARG-004 | NO ABORDADO | Flow Manager sigue PLANNED; `max_flows` no debe anunciarse como límite operativo de flujos. |
| ARG-005 | PARCIAL | README ya declara Studio DEMO/SIMULATED y ausencia de API real. Test graceful de `checkApi()` pendiente. |
| ARG-006 | NO ABORDADO | Captura Linux continúa excluyendo outgoing donde aplica PACKET_IGNORE_OUTGOING. Flags incoming/outgoing/both/promiscuous no implementados. |
| ARG-007 | NO ABORDADO | IP reassembly existe como módulo aislado; falta integración al decoder. |
| ARG-008 | NO ABORDADO | Checksum e ICMP existen como módulos aislados; falta integración al pipeline. |
| ARG-009 | IMPLEMENTACIÓN EN PR — NO VERIFICADA | PR #2 asigna el protocolo antes de los retornos anticipados IPv4/IPv6 y añade pruebas de regresión. CI sin pasos/logs; tests NOT RUN aquí. |
| ARG-010 | NO ABORDADO | Contrato de vida engine/capture y protección runtime pendientes; no se modificó sin revisar el ciclo de vida completo ni ejecutar test negativo. |
| ARG-011 | NO ABORDADO | No existe Flow Manager ni deduplicación de retransmisiones por flujo. |
| ARG-012 | IMPLEMENTACIÓN EN PR — NO VERIFICADA | PR #4 limpia stdout JSON, usa Stopwatch para duración y añade test de contrato. CI sin evidencia ejecutable; captura física NO VERIFICADA. |
| ARG-013 | ABORDADO — pendiente revisión/fusión | PR #6 alinea ayuda, arquitectura, estrategia de pruebas, README y estado. No fusionado; CI sin ejecución observable. |
| ARG-014 | NO ABORDADO — limitado por entorno del sandbox | No hay package-lock.json. El intento offline falló ENOTCACHED por metadata npm ausente en caché del sandbox; no demuestra defecto del proyecto y no se fabricó lockfile. |
| ARG-015 | NO ABORDADO | SBOM, firma y provenance pendientes. |
| ARG-016 | IMPLEMENTACIÓN EN PR — NO VERIFICADA | PR #3 añade `/dist/` a .gitignore; prueba `git check-ignore` y CI pendientes. |
| ARG-017 | NO ABORDADO | Benchmark reproducible pendiente. |
| ARG-018 | NO ABORDADO | Fuzzing integrado en CI pendiente. |

## PRs abiertos

- [#2 — ARG-009: protocolo en fragmentos IP](https://github.com/JIMP8989/ARGOS/pull/2)
- [#3 — ARG-016: ignorar dist raíz](https://github.com/JIMP8989/ARGOS/pull/3)
- [#4 — ARG-012: stdout JSON y reloj monotónico](https://github.com/JIMP8989/ARGOS/pull/4)
- [#5 — ARG-002: Windows NDISAPI no verificado](https://github.com/JIMP8989/ARGOS/pull/5)
- [#6 — ARG-013: documentación y estado de rectificación](https://github.com/JIMP8989/ARGOS/pull/6)
- [#7 — ARG-001: verificadores locales Windows/Unix](https://github.com/JIMP8989/ARGOS/pull/7) — scripts añadidos; ejecución en HP OMEN NOT RUN.
- [#8 — ARG-003: diseño TCP reassembly](https://github.com/JIMP8989/ARGOS/pull/8) — diseño únicamente; no implementa reassembly.
- [#9 — ARG-006: diseño de modos de captura Linux](https://github.com/JIMP8989/ARGOS/pull/9) — diseño únicamente; no implementa flags ni captura física.

## Evidencia CI consultada

| Run | Commit/PR | Resultado |
|---|---|---|
| #199 | main / `3ccabe0` | 8 jobs FAILURE; 0 pasos |
| #200 | PR #2 | 8 jobs FAILURE; 0 pasos |
| #201 | PR #3 | 8 jobs FAILURE; 0 pasos |
| #202 | PR #4 | 8 jobs FAILURE; 0 pasos |
| #203 | PR #5 | 8 jobs FAILURE; 0 pasos |
| #204–#205 | PR #6 | 8 jobs FAILURE; 0 pasos |
| #206 | PR #6 | 8 jobs FAILURE; 0 steps; runner_id 0; runner_name vacío; logs 404 |

Descarga de logs: HTTP 404 `BlobNotFound`. No se dispone de salida de comandos, códigos de salida por step ni artefactos de test.

## Entorno de esta sesión

- Node.js 22.16.0.
- npm 10.9.2.
- CMake 3.31.6.
- g++ 14.2.0.
- .NET SDK: NOT AVAILABLE.
- Cargo: NOT AVAILABLE.
- Acceso al registro npm offline: BLOCKED (`ENOTCACHED`).
- Captura física / NDISAPI / HP OMEN: NOT AVAILABLE.

## Cómo verificar cada hallazgo

Los comandos siguientes son criterios de aceptación; no implican que se hayan ejecutado. Ejecutarlos desde la raíz del repositorio. Cuando un componente aún no existe, el estado correcto es NOT IMPLEMENTED y no se debe inventar un comando que reporte PASS.

| Hallazgo | Comando / verificación | Estado de evidencia |
|---|---|---|
| ARG-001 | `pwsh -NoProfile -File scripts/verify-local.ps1` o `bash scripts/verify-local.sh`; revisar todos los logs y summary. | PR #7; ejecución host NOT RUN; CI causa no identificada |
| ARG-002 | Revisar el job summary Native Windows en un run con steps; para NDISAPI real se requiere SDK, driver y host Windows preparado. | Transparencia añadida; captura real NOT VERIFIED |
| ARG-003 | Diseño: revisar `docs/TCP_REASSEMBLY_DESIGN.md`; implementación futura: `cmake --build build --config Release --parallel && ctest --test-dir build --output-on-failure`. | Diseño en PR #8; tests NOT IMPLEMENTED |
| ARG-004 | Sin implementación; criterio futuro: tests de FlowKey, límites, concurrencia, expiración y backpressure. | NOT IMPLEMENTED |
| ARG-005 | `cd argos-studio && npm install --no-audit --no-fund && npm run build`; test de checkApi pendiente. | Demo/mock; build NOT VERIFIED |
| ARG-006 | Tras implementar flags: test unitario de parseo en CTest; captura física Linux con interfaz de laboratorio y privilegios. | NOT IMPLEMENTED; no usar interfaz productiva para pruebas |
| ARG-007 | Futuro: `ctest --test-dir build --output-on-failure` más test de integración IP fragmentado→transport. | Módulo aislado; integración NOT IMPLEMENTED |
| ARG-008 | Futuro: CTest con checksum/ICMP integrado al pipeline y fixtures válidos/malformados. | Módulos aislados; integración NOT IMPLEMENTED |
| ARG-009 | `cmake -S . -B build -DARGOS_BUILD_TESTS=ON && cmake --build build --config Release --parallel && ctest --test-dir build -C Release --output-on-failure`. | PR #2; rojo→verde NOT RUN |
| ARG-010 | Test negativo engine/capture destroy-order en CTest; verificar error definido al destruir engine con capture activo. | NOT IMPLEMENTED |
| ARG-011 | Futuro: test de retransmisión y deduplicación por flujo; hoy no existe Flow Manager/TCP reassembly. | NOT IMPLEMENTED |
| ARG-012 | `dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release` y `dotnet run --project dotnet/Argos.Control.Tests/Argos.Control.Tests.csproj -c Release`; después E2E con `jq -e`. | PR #4; NOT RUN |
| ARG-013 | Ejecutar grep de aceptación del PR #6 y revisar diffs de README, argos.sh, Program.cs y docs/ARCHITECTURE.md. | Cambios presentes en PR; grep runner NOT RUN |
| ARG-014 | Cuando registry esté disponible: `npm install --package-lock-only --ignore-scripts`, inspeccionar diff y luego `npm ci`. | No abordado; sandbox ENOTCACHED |
| ARG-015 | Futuro: generar SBOM desde manifests y verificar firma/provenance de artefacto. | NOT IMPLEMENTED |
| ARG-016 | `git check-ignore -v dist/ argos-studio/dist/`. | PR #3; comando NOT RUN |
| ARG-017 | Futuro: ejecutar benchmark reproducible con corpus fijo y registrar throughput/latencia/memoria. | NOT IMPLEMENTED |
| ARG-018 | Futuro: ejecutar targets fuzz con corpus/seed reproducibles y límites de tiempo. | NOT IMPLEMENTED |

## Siguiente paso recomendado

Resolver primero la disponibilidad/visibilidad de logs de GitHub Actions y recuperar una ejecución que registre steps. En paralelo, revisar los PRs #2–#5 sin mergearlos mientras los checks permanezcan fallidos. Después abordar ARG-006 con diseño de flags compatible con el ABI, seguido de ARG-010 y los diseños TCP/Flow.
