# ARGOS — Estado de rectificación técnica

**Corte:** 2027-01-01  
**Base inspeccionada:** `main` en `3ccabe0612c7ad1fe723c3a1f1f4cb9701a8fc14`  
**Política:** cambios en ramas cortas y PRs; no modificar `main` directamente.  
**Fuente de verdad de capacidades:** `docs/IMPLEMENTATION_CATALOG.md`.

## Resumen ejecutivo

La CI está **BLOCKED**: CI #199 y PR checks #200–#205 reportan FAILURE en todos los jobs consultados, pero cada job aparece con cero pasos. La descarga de logs de jobs devuelve HTTP 404 `BlobNotFound`. No hay evidencia suficiente para clasificar esos resultados como fallos de toolchain, CMake, tests, permisos o runner.

No se ejecutó compilación local integral: este entorno no dispone de .NET SDK ni Cargo, y el registro npm necesario para generar un lockfile no está disponible en caché/offline. No se declara ningún test como PASS.

## Hallazgos

| ID | Estado | Evidencia / criterio |
|---|---|---|
| ARG-001 | BLOCKED | CI #199 y PR checks #200–#202: ocho jobs, cero pasos; logs 404. Reanudar diagnóstico cuando Actions exponga logs/check annotations. |
| ARG-002 | PARCIAL | PR #5 añade resumen explícito **NDISAPI NOT VERIFIED** al job Windows. Espera CI y no sustituye validación con SDK/driver/host reales. |
| ARG-003 | NO ABORDADO | TCP reassembly sigue PLANNED en catálogo. Requiere diseño y pruebas específicas antes de integración. |
| ARG-004 | NO ABORDADO | Flow Manager sigue PLANNED; `max_flows` no debe anunciarse como límite operativo de flujos. |
| ARG-005 | PARCIAL | README ya declara Studio DEMO/SIMULATED y ausencia de API real. Test graceful de `checkApi()` pendiente. |
| ARG-006 | NO ABORDADO | Linux mantiene exclusión de tráfico saliente donde `PACKET_IGNORE_OUTGOING` está disponible; selector configurable incoming/outgoing/both no implementado. |
| ARG-007 | NO ABORDADO | IP reassembly existe como módulo aislado; falta integración al decoder. |
| ARG-008 | NO ABORDADO | Checksum e ICMP existen como módulos aislados; falta integración al pipeline. |
| ARG-009 | PARCIAL | PR #2 asigna el protocolo antes de los retornos anticipados IPv4/IPv6 y añade pruebas de regresión. CI sin pasos/logs; tests NOT RUN aquí. |
| ARG-010 | NO ABORDADO | Contrato de vida engine/capture y protección runtime pendientes. |
| ARG-011 | NO ABORDADO | No existe Flow Manager ni deduplicación de retransmisiones por flujo. |
| ARG-012 | PARCIAL | PR #4 limpia stdout JSON, usa Stopwatch para duración y añade test de contrato. CI sin evidencia ejecutable; captura física NO VERIFICADA. |
| ARG-013 | PARCIAL | PR documental alinea ayuda Bash, arquitectura, estrategia de pruebas y flujo de contribución. Requiere revisión/CI. |
| ARG-014 | BLOQUEADO | No hay package-lock.json. npm 10.9.2 está disponible, pero `npm install --package-lock-only --offline` falla ENOTCACHED por ausencia de metadata en caché; no se inventó lockfile. |
| ARG-015 | NO ABORDADO | SBOM, firma y provenance pendientes. |
| ARG-016 | PARCIAL | PR #3 añade `/dist/` a .gitignore; prueba `git check-ignore` y CI pendientes. |
| ARG-017 | NO ABORDADO | Benchmark reproducible pendiente. |
| ARG-018 | NO ABORDADO | Fuzzing integrado en CI pendiente. |

## PRs abiertos

- [#2 — ARG-009: protocolo en fragmentos IP](https://github.com/JIMP8989/ARGOS/pull/2)
- [#3 — ARG-016: ignorar dist raíz](https://github.com/JIMP8989/ARGOS/pull/3)
- [#4 — ARG-012: stdout JSON y reloj monotónico](https://github.com/JIMP8989/ARGOS/pull/4)
- [#5 — ARG-002: Windows NDISAPI no verificado](https://github.com/JIMP8989/ARGOS/pull/5)
- [#6 — ARG-013: documentación y estado de rectificación](https://github.com/JIMP8989/ARGOS/pull/6)

## Evidencia CI consultada

| Run | Commit/PR | Resultado |
|---|---|---|
| #199 | main / `3ccabe0` | 8 jobs FAILURE; 0 pasos |
| #200 | PR #2 | 8 jobs FAILURE; 0 pasos |
| #201 | PR #3 | 8 jobs FAILURE; 0 pasos |
| #202 | PR #4 | 8 jobs FAILURE; 0 pasos |
| #203 | PR #5 | 8 jobs FAILURE; 0 pasos |
| #204–#205 | PR #6 | 8 jobs FAILURE; 0 pasos |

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

## Siguiente paso recomendado

Resolver primero la disponibilidad/visibilidad de logs de GitHub Actions y recuperar una ejecución que registre steps. En paralelo, revisar los PRs #2–#5 sin mergearlos mientras los checks permanezcan fallidos. Después abordar ARG-006 con diseño de flags compatible con el ABI, seguido de ARG-010 y los diseños TCP/Flow.
