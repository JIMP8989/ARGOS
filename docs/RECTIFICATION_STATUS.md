# ARGOS — Estado de rectificación técnica

**Corte:** 2027-01-02 00:45 UTC  
**Commit de CI más reciente verificado:** `b4f1965f0138431774a35498994e30e9efdd9fd5`  
**Rama canónica:** `main`  
**Visibilidad del repositorio:** pública  
**Fuente de verdad de capacidades:** `docs/IMPLEMENTATION_CATALOG.md`.

## Resumen ejecutivo

La consolidación está realizada: PR #2–#9, #11 y #12 están MERGED en `main`; PR #10 fue cerrada como supersedida. No hay PRs abiertas.

**CI: PASS — 8/8 jobs** en [run #245](https://github.com/JIMP8989/ARGOS/actions/runs/53224457152), ejecutado sobre `b4f1965f0138431774a35498994e30e9efdd9fd5`. Los ocho jobs terminaron `success`. El run #245 valida la instalación reproducible de ARGOS Studio y las versiones Node.js 24 de las acciones; #240 permanece como antecedente 8/8 PASS.

El bloqueo anterior ocurrió antes de asignar runners: jobs con `runner_id=0` y `steps=[]`. Tras cambiar el repositorio a público y reintentar, GitHub asignó runners y ejecutó los pasos. Esto confirma que el bloqueo de ejecución dejó de reproducirse en el repositorio público; no demuestra el saldo exacto de facturación/minutos de la cuenta.

## Estado de hallazgos

| ID | Estado | Evidencia y límite |
|---|---|---|
| ARG-001 | PASS — CI OPERATIVA | Run #240: 8/8 jobs PASS sobre `fe89da1a054c2585606f81b89b0e93f2ed175f76`. |
| ARG-002 | MITIGADO — NDISAPI NOT VERIFIED | Transparencia integrada. Captura Windows real, SDK, driver WinpkFilter y hardware NOT VERIFIED. |
| ARG-003 | DISEÑO DOCUMENTADO | `docs/TCP_REASSEMBLY_DESIGN.md` integrado. TCP reassembly y Flow Manager siguen NOT IMPLEMENTED. |
| ARG-004 | NOT IMPLEMENTED | Flow Manager sigue PLANNED. |
| ARG-005 | PARCIAL / DEMO | Studio continúa en modo demo/mock, sin API real. |
| ARG-006 | DISEÑO DOCUMENTADO | `docs/LINUX_CAPTURE_MODES_DESIGN.md` integrado. Modos configurables y BPF siguen NOT IMPLEMENTED. |
| ARG-007 | PARCIAL | IP reassembly existe aislado; integración completa al decoder NOT IMPLEMENTED. |
| ARG-008 | PARCIAL | Checksum e ICMP existen aislados; integración completa al pipeline NOT IMPLEMENTED. |
| ARG-009 | MERGED — TESTED | CMake/build y CTest PASS en Ubuntu y Windows; 5/5 pruebas en cada plataforma. |
| ARG-010 | IMPLEMENTADO — TEST SINTÉTICO PASS | Guard de ciclo de vida, `argos_engine_try_destroy` y hooks de captura integrados. Suite nativa PASS en Ubuntu y Windows; la prueba sintética no sustituye validación de captura física/concurrencia de hardware. |
| ARG-011 | NOT IMPLEMENTED | No existe Flow Manager ni deduplicación por flujo. |
| ARG-012 | MERGED — TESTED | .NET build y contrato JSON PASS; smoke test ABI .NET–nativa PASS en orquestadores. |
| ARG-013 | DOCUMENTACIÓN MERGED | Documentación integrada; grep automatizado de aceptación NOT RUN. |
| ARG-014 | PASS — INSTALACIÓN REPRODUCIBLE | `argos-studio/package-lock.json` integrado; run #245 ejecuta `npm ci`, TypeScript y Vite, y comprueba que el lockfile no cambia antes ni después del build. Recharts 2.15.4 aún emite advertencia de dependencia obsoleta. |
| ARG-015 | NOT IMPLEMENTED | SBOM, firma y provenance pendientes. |
| ARG-016 | MERGED — NOT VERIFIED | `/dist/` añadido a Git ignore; `git check-ignore` NOT RUN. |
| ARG-017 | NOT IMPLEMENTED | Benchmark reproducible pendiente. |
| ARG-018 | NOT IMPLEMENTED | Fuzzing integrado en CI pendiente. |

## PRs consolidadas

- PR #2–#6: MERGED previamente por el propietario.
- PR #7 (verificadores locales), #8 (diseño TCP), #9 (diseño de captura Linux), #11 (ARG-010) y #12 (actualización documental): MERGED por el propietario.
- PR #10: CLOSED sin merge; supersedida por PR #11.
- PRs abiertas: ninguna.

La fusión integra contenido en `main`; la aceptación de cada capacidad se determina por sus pruebas y límites, no por el estado de la PR.

## Rectificación CI/CD — ejecuciones recientes

| Run | Commit | Resultado | Observación |
|---|---|---|---|
| [#237](https://github.com/JIMP8989/ARGOS/actions/runs/53201490346) | `2e6834478651c858798afda42f8e4eb18790f883` | FAILURE | Windows linker: `argos_protocol.lib` dejó sin resolver `WakeByAddressSingle`, `WakeByAddressAll` y `WaitOnAddress`. |
| [#238](https://github.com/JIMP8989/ARGOS/actions/runs/53201671379) | `ae7fc8ec2fbe89c673efeb542b6c03ab271a4472` | 8/8 PASS | La corrección CMake enlaza `synchronization` para `argos_engine`; valida el cierre del fallo de enlace de #237. |
| [#239](https://github.com/JIMP8989/ARGOS/actions/runs/53208963148) | `8579fa08aa4e34aa7f1f6535b49622cc3ec5629d` | 8/8 PASS | La primera tentativa tuvo un job macOS cancelado; la segunda tentativa completó 8/8. La causa exacta de la cancelación inicial no quedó disponible en los logs recuperables. |
| [#240](https://github.com/JIMP8989/ARGOS/actions/runs/53222717117) | `fe89da1a054c2585606f81b89b0e93f2ed175f76` | 8/8 PASS | Valida la política de concurrencia ajustada en `main`: los pushes no cancelan una ejecución ya iniciada; los PR sí permiten cancelar ejecuciones supersedidas. |

El cambio de concurrencia se encuentra en [`fe89da1`](https://github.com/JIMP8989/ARGOS/commit/fe89da1a054c2585606f81b89b0e93f2ed175f76). La causa de #237 y la validación posterior #238 están diferenciadas de la incidencia de cancelación observada en #239; no se atribuye a esta última una causa no demostrada.

## Evidencia CI histórica — run #238

| Job | Resultado | Alcance comprobado |
|---|---|---|
| Rust | PASS | `cargo test --manifest-path rust/Cargo.toml --locked` |
| Bash orchestrator (Ubuntu) | PASS | Build C/C++/Rust/.NET, CTest 5/5, Rust 13 tests y smoke test ABI |
| ARGOS Studio | PASS | `npm install`, TypeScript check y Vite production build |
| .NET control plane | PASS | .NET 8 build y contrato JSON |
| Bash orchestrator (macOS) | PASS | Build, CTest 5/5, Rust 13 tests y smoke test ABI |
| PowerShell orchestrator (Windows) | PASS | Sintaxis, build, CTest 5/5, Rust 13 tests, .NET/ABI y comando `interfaces` |
| Native (Windows) | PASS | CMake configure/build y CTest 5/5 |
| Native (Ubuntu) | PASS | CMake configure/build y CTest 5/5 |

El smoke test informó ABI `0x00020000` y layouts: EngineConfig=16, CaptureConfig=20, PacketInfo=68, EngineStats=112, CaptureStats=48.

## Fase 2 — reproducibilidad de Studio y endurecimiento CI/CD

**Commit de implementación:** [`b4f1965`](https://github.com/JIMP8989/ARGOS/commit/b4f1965f0138431774a35498994e30e9efdd9fd5)  
**CI final:** [run #245](https://github.com/JIMP8989/ARGOS/actions/runs/53224457152) — 8/8 jobs PASS.

### Reproducibilidad ARGOS Studio

- Lockfile versionado: `argos-studio/package-lock.json`, lockfileVersion 3, incorporado en [`963ad61`](https://github.com/JIMP8989/ARGOS/commit/963ad61f0c07f3255f3fbbcdc805ddc90de05bc9).
- Generación en runner GitHub: Node.js 24.24.0 / npm 11.21.3.
- Instalación limpia: `npm ci --no-audit --no-fund` — PASS, 208 paquetes instalados.
- TypeScript `tsc --noEmit` y Vite production build — PASS.
- Verificación del lockfile antes y después del build — PASS; sin cambios en `package-lock.json`.
- El job de Studio no usa caché automática de npm.

### GitHub Actions

- `actions/checkout@v7`, `actions/setup-node@v7` y `actions/setup-dotnet@v6`.
- Node.js 24 configurado explícitamente en Studio.
- Permiso global del workflow: `contents: read`; no se conceden permisos de escritura en el CI ordinario.
- Se conservó la concurrencia: los pushes a `main` no cancelan una ejecución iniciada y los PR supersedidos sí pueden cancelarse.
- Se inspeccionaron los logs de los ocho jobs de #245: no aparece la advertencia de deprecación Node.js 20 de las acciones que existía con checkout/setup-node/setup-dotnet v4.

### Advertencias técnicas que permanecen

- npm informa que `recharts@2.15.4` pertenece a la rama 2.x inactiva; migración a Recharts 3 NOT RUN.
- npm informa que el script de instalación de `esbuild@0.25.12` no tiene aún una aprobación explícita en `allowScripts`; el build pasa, pero la política de scripts requiere revisión y aprobación versionada.
- Vite informa un chunk JavaScript de 919.10 kB sin comprimir (268.21 kB gzip), superior al umbral de 500 kB. Code splitting y optimización de bundle NOT IMPLEMENTED; no se silenció ni elevó el umbral.

### Protección de main

- La API de ramas informa `protected=false` para `main`.
- La consulta de rulesets devuelve una lista vacía.
- Resultado: **BLOCKED / NOT CONFIGURED**. La conexión GitHub disponible no expone una operación de escritura para configurar branch protection/rulesets. No se afirma que exista protección efectiva ni se modificaron controles para eludirla.

### Alcance de aceptación

Fase 1 (lockfile, npm ci, instalación limpia y build reproducible): **PASS**.  
Fase 2 (acciones Node 24, permisos de solo lectura y caché npm desactivada): **PASS**, con las advertencias de dependencias indicadas arriba.  
Fase 3 (protección efectiva de main): **BLOCKED**.  
Las fases de ampliación de pruebas, seguridad y distribución siguen pendientes; CI 8/8 no acredita por sí solo captura física, empaquetado instalable ni rendimiento de producción.

## Verificación pendiente / límites

Los siguientes puntos siguen fuera de lo que demuestra el run #240:

- Ejecución de los verificadores en el HP OMEN del propietario: NOT RUN.
- NDISAPI/WinpkFilter, driver instalado y captura Windows física: NOT VERIFIED.
- Captura física Linux con permisos/capacidades reales: NOT RUN.
- Rendimiento sostenido 1 Gbps, latencia p99 y consumo RSS: NOT MEASURED.
- TCP stream reassembly, Flow Manager, fuzzing y benchmarks: NOT IMPLEMENTED.
- `git check-ignore` para `/dist/` y grep de aceptación ARG-013: NOT RUN.

La suite CTest valida las pruebas nativas existentes; no certifica captura física, compatibilidad de drivers ni rendimiento de producción.

## Limpieza de ramas

Las siete refs remotas restantes fueron auditadas frente al árbol actual de `main` y están listas para eliminarse sin perder contenido vigente. La eliminación física no se ha ejecutado desde esta conexión porque la integración GitHub disponible no expone la operación de borrar ramas. La lista exacta está en `docs/MAIN_CONSOLIDATION.md`.
