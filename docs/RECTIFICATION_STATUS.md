# ARGOS — Estado de rectificación técnica

**Corte:** 2027-01-01 21:05 UTC  
**Main verificado antes de esta actualización:** `3d3e6f06f3a6d845a30de3eaf89f8c2dcec0665c`  
**Fuente de verdad de capacidades:** `docs/IMPLEMENTATION_CATALOG.md`.  
**Política del propietario:** trabajar e integrar únicamente en `main`.

## Resumen ejecutivo

La consolidación de contenido está realizada: PR #2–#9, #11 y #12 están MERGED en `main`; PR #10 fue cerrado como supersedido. No se declara ningún test PASS por el mero hecho de haber fusionado código.

**CI continúa bloqueada antes de ejecutar los jobs.** Los runs #226–#231 observados terminan FAILURE en los ocho jobs; en #226–#231 los jobs reportan `runner_id: 0`, `runner_name: ""` y `steps: []`. En el run #231 los ocho jobs terminaron sin ejecutar pasos. El workflow `.github/workflows/ci.yml` figura activo y usa labels estándar. La API de logs no proporciona contenido utilizable (en consultas previas devolvió 404 `BlobNotFound`).

El repositorio es personal, no pertenece a una organización. Por tanto, una política de runners de organización no explica directamente este caso. La evidencia disponible no distingue cuota/billing de restricciones de Actions a nivel de cuenta o repositorio. **Causa raíz: NO IDENTIFICADA.** No atribuir el fallo al código ni afirmar que la cuota está agotada.

## Estado de hallazgos

| ID | Estado | Evidencia y límite |
|---|---|---|
| ARG-001 | CI PRE-RUNNER, CAUSA NO IDENTIFICADA | Runs #226–#231: ocho jobs FAILURE, cero steps, runner_id 0. Verificadores locales integrados; ejecución en HP OMEN NOT RUN. |
| ARG-002 | MITIGADO — NOT VERIFIED | Transparencia NDISAPI integrada. Captura Windows real, SDK, driver y hardware NOT VERIFIED. |
| ARG-003 | DISEÑO DOCUMENTADO | `docs/TCP_REASSEMBLY_DESIGN.md` integrado. TCP reassembly, FlowKey y tests siguen PLANNED / NOT IMPLEMENTED. |
| ARG-004 | NOT IMPLEMENTED | Flow Manager sigue PLANNED. |
| ARG-005 | PARCIAL / DEMO | Studio continúa en modo demo/mock, sin API real. |
| ARG-006 | DISEÑO DOCUMENTADO | `docs/LINUX_CAPTURE_MODES_DESIGN.md` integrado. Flags, BPF y parser siguen NOT IMPLEMENTED; captura física NOT RUN. |
| ARG-007 | PARCIAL | IP reassembly existe aislado; integración al decoder NOT IMPLEMENTED. |
| ARG-008 | PARCIAL | Checksum e ICMP existen aislados; integración al pipeline NOT IMPLEMENTED. |
| ARG-009 | MERGED — NOT RUN | Regresión de fragmentos IPv4/IPv6 integrada; CMake/CTest NOT RUN. |
| ARG-010 | CÓDIGO INTEGRADO — NOT RUN | Reference guard, `argos_engine_try_destroy`, hooks de captura y test sintético integrados. CMake/CTest NOT RUN; no declarar VERIFIED/ACCEPTED. |
| ARG-011 | NOT IMPLEMENTED | No existe Flow Manager ni deduplicación por flujo. |
| ARG-012 | MERGED — NOT RUN | Contrato JSON/.NET integrado; build y pruebas .NET NOT RUN. |
| ARG-013 | DOCUMENTACIÓN MERGED | Documentación y estrategia integradas; grep de aceptación NOT RUN. |
| ARG-014 | BLOCKED EN SANDBOX | npm offline devolvió ENOTCACHED; no demuestra defecto del proyecto. No se fabricó lockfile. |
| ARG-015 | NOT IMPLEMENTED | SBOM, firma y provenance pendientes. |
| ARG-016 | MERGED — NOT RUN | `/dist/` ignorado en Git; `git check-ignore` NOT RUN. |
| ARG-017 | NOT IMPLEMENTED | Benchmark reproducible pendiente. |
| ARG-018 | NOT IMPLEMENTED | Fuzzing integrado en CI pendiente. |

## PRs consolidadas

- PR #2–#6: MERGED previamente por el propietario.
- PR #7 (verificadores locales), #8 (diseño TCP), #9 (diseño de captura Linux), #11 (ARG-010) y #12 (actualización documental): MERGED por el propietario.
- PR #10: CLOSED sin merge; supersedida por PR #11.

La fusión de PRs integra el contenido en `main`, pero no equivale a pruebas ejecutadas ni a aceptación técnica.

## Evidencia CI reciente

| Run | Evento / referencia | Resultado |
|---|---|---|
| #226 | PR #12 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #227 | push main tras PR #7 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #228 | push main tras PR #8 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #229 | push main tras PR #9 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #230 | push main tras PR #11 | 8 jobs FAILURE; 0 steps; runner_id 0 |
| #231 | push main tras PR #12 | 8 jobs FAILURE; 0 steps; runner_id 0 |

No reintentar en bucle: los jobs no alcanzan un runner. La siguiente evidencia decisiva es el mensaje literal de GitHub en la UI autenticada o la comprobación de Settings → Actions → General y Billing.

## Verificación pendiente

Los comandos siguientes son criterios de ejecución, no resultados:

```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

```sh
bash scripts/verify-local.sh
```

La suite cubre CMake configure/build, CTest, Cargo, .NET, el contrato .NET y Studio. No valida captura física, NDISAPI, pérdidas de paquetes ni rendimiento 1 Gbps. Los scripts registran logs y resumen; deben ejecutarse sobre el SHA exacto de `main`.

## Entorno y límites

- El HP OMEN del propietario no es accesible desde esta sesión.
- No se han ejecutado CMake/CTest, Cargo, .NET, npm build ni captura física en el host.
- No se declara ningún PASS sin comando literal, SHA, entorno, salida y código de salida.
