# ARGOS — estado vigente, avance ponderado y veredicto beta

**Corte:** 2027-01-02 UTC. **main:** `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`. **CI post-merge:** [run #275](https://github.com/JIMP8989/ARGOS/actions/runs/53251002281), completed/success, 8/8 jobs sobre ese SHA. PR #19 CAP-001 y PR #21 CAP-002 integrados; source/CI implementados, captura física/ring fault injection NOT VERIFIED.

> **FUNDACIÓN DE INGENIERÍA PARCIALMENTE VERIFICADA. PRODUCTO INTEGRAL: NO-GO. BETA: NOT READY / NOT ACCEPTED.**

## 1. Qué está realmente verificado

- PR #13–#19 integrados en main.
- PR #17, #18 y #20 documentales fusionados; PR #20 actualizó el estado operativo tras CAP-001/002.
- CI post-merge #267: ocho jobs PASS sobre `ec2e90b5add3fc5b2f930657bfe818f800a92bfd`.
- PR #16 fue fusionado; run #256 completó 8/8 PASS. Añadió validadores sintéticos TPACKET_V3 y un flag de diagnóstico para el filtro saliente.
- PR #19 implementa INCOMING/OUTGOING/BOTH y política ENOPROTOOPT con fallback cBPF; otros errores del option syscall fallan setup. CAP-001 está implementado en source/CI, pero NOT ACCEPTED hasta prueba física Linux/NIC.
- CAP-002 TPACKET_V3: validación completa de metadatos antes de entregar paquetes; contador/log rate-limited y devolución del bloque implementados. Falta fault injection sobre ring real y validación física Linux.
- Native Ubuntu/Windows build + CTest; Windows usa backend stub, no NDISAPI.
- Rust tests, .NET build/contract test, Bash/PowerShell orchestrators, Studio dependency install/typecheck/build.
- CMake contiene seis ejecutables CTest comunes y `argos_tpacket3_tests` adicional solo en Linux (7 en Linux, 6 en Windows/macOS).
- Build CI no acredita NIC real, driver, captura física, throughput ni pérdida cero.

## 2. Qué no está implementado o no está probado

| Capacidad | Estado | Pendiente principal |
|---|---|---|
| Linux AF_PACKET/TPACKET_V3 | IMPLEMENTED (dirección + validación metadata + contador malformados) / NOT ACCEPTED | Captura física Linux, fault injection de ring real, stop/join y stress |
| Windows NDISAPI | PARTIAL / NOT VERIFIED | SDK, Common.h, .lib, WinpkFilter, Windows 11 real |
| macOS capture | UNSUPPORTED | Backend no existe |
| Decoder L2–L4 | PARTIAL | Más negativos; no llama IP reassembler |
| BufferPool/checksum/ICMP | IMPLEMENTED aislados | Integración en pipeline y sanitizer/soak |
| IP reassembly | IMPLEMENTED aislado | Decoder adapter, expiry scheduling, transport handoff, lease release |
| TCP reassembly | NOT IMPLEMENTED | Código y tests inexistentes |
| Flow Manager | NOT IMPLEMENTED | Código y tests inexistentes |
| Rust HTTP/DNS/TLS | PARTIAL | Parsers de payload, no streams reconstruidos |
| .NET | PARTIAL | CLI/PInvoke; falta session manager/API/REST/WS |
| Studio | DEMO / SIMULATED | Mock fixtures; health probe no equivale a live |
| Storage/export | NOT IMPLEMENTED | SQLite/JSONL/PCAPNG/Prometheus |
| Fuzzing | NOT IMPLEMENTED | Harness/corpus/CI |
| ASan/UBSan/TSan | NOT RUN | CMake options existen, sin ejecución acreditada |
| Benchmarks/soak | NOT RUN | Suite y métricas reproducibles |
| Release | NOT IMPLEMENTED | SBOM, hashes, firma, provenance, install/rollback |
| Owner acceptance | NOT ACCEPTED | Acta explícita de versión y alcance |

## 3. Porcentaje de avance

No existe un backlog de producto formal con ponderaciones aprobadas. Se fija un índice provisional de avance funcional ponderado; concede puntos por capacidad ejecutable demostrada e integrada, no por líneas, documentos ni diseño.

| Dominio | Peso | Puntos | Base |
|---|---:|---:|---|
| Build/toolchains/CI | 15 | 15 | 8 jobs CI PASS |
| Captura/lifecycle | 15 | 3 | Backend fuente; sin aceptación física |
| Decoder/pipeline L2–L4 | 10 | 4 | Decoder parcial |
| IP reassembly | 10 | 1 | Módulo aislado |
| TCP/Flow Manager | 15 | 0 | No implementados |
| Protocolos sobre streams | 10 | 2 | Parsers packet-level |
| Control plane/API/sesiones | 8 | 2 | CLI, no API |
| Studio live | 5 | 1 | Demo shell |
| Persistencia/exportación | 4 | 0 | No implementadas |
| Seguridad/fuzz/sanitizers/performance | 5 | 0 | Sin campaña ejecutada |
| Distribución/release | 3 | 0 | Sin release aceptado |
| **Total** | **100** | **28** | **Índice provisional** |

**Avance funcional ponderado: 28%.** Es estimación de gestión, no certificación ni porcentaje de código. CI está 8/8 (100% de jobs configurados), pero eso no convierte el producto en 100% funcional. HP OMEN local: NOT RUN. Captura física: 0% acreditada. Beta E2E: 0% aceptada.

## 4. Hallazgos críticos de arquitectura

1. El engine no pasa fragmentos IPv4/IPv6 al reassembler IP.
2. IP reassembler devuelve payload fragmentable, no cabecera IP reconstruida; adapter debe completar metadatos.
3. No existe TCP stream reassembly ni Flow Manager.
4. HTTP/DNS/TLS reciben payloads de paquetes individuales; segmentos partidos no se reconstruyen.
5. PR #19 implementa INCOMING/OUTGOING/BOTH; ENOPROTOOPT activa fallback cBPF y, si falla, estado degradado observable. Otros errores del option syscall fallan setup.
6. PR #21 valida todos los paquetes del bloque antes de entregar, incrementa malformed_blocks y devuelve TP_STATUS_KERNEL en rechazo; siguen pendientes fault injection de ring real, rollback de syscalls y stress de shutdown.
7. Windows NDISAPI no se compila en CI actual; el job Windows usa stub.
8. .NET no tiene API/session host; Studio importa mock fixtures y solo consulta /health.
9. No hay persistencia/exportación productiva, fuzz harness, benchmark suite ni release firmado.

Estos puntos separan brechas arquitectónicas verificadas por inspección de riesgos que aún requieren reproducción. No etiquetar un riesgo como defecto confirmado sin test reproducible.

## 5. Pendientes priorizados

| ID | Prio | Trabajo | Exit criteria |
|---|---|---|---|
| QA-001 | P0 | Baseline local HP OMEN | Inventario, SHA, logs por paso |
| CAP-001 | P0 | Dirección de captura y exclusión outgoing | Modos INCOMING/OUTGOING/BOTH, fallback, estado observable y prueba física |
| CAP-002 | P0 | Validación TPACKET_V3 | Source/CI implementado; fault injection de ring real y aceptación física pendientes |
| CAP-003 | P0 | Lifecycle/stop/join/destroy | Stress concurrente + sanitizer |
| CAP-004 | P0 | Drop counters | Kernel/ring/callback/decoder separados |
| IP-001 | P0 | Decoder→IP adapter | IPv4/IPv6 fragment E2E |
| IP-002 | P0 | Expiry/leases | Release en éxito/error/cancelación/shutdown |
| TCP-001 | P0 | Flow Manager | 5-tuple, generación, estado, límites |
| TCP-002 | P0 | TCP reassembly | Reorder/retransmit/overlap/gap/wrap/SYN/FIN/RST |
| L7-001 | P1 | Stream parsers | HTTP/DNS/TLS segmentados y límites |
| API-001 | P1 | Session/API host | Loopback, DTO versionado, start/stop, auth |
| API-002 | P1 | WebSocket | Sequence/gaps/backpressure/reconnect |
| UI-001 | P1 | Studio live | Sin mock en live; E2E real |
| SEC-001 | P1 | Fuzz/corpus | Targets, corpus, CI |
| SEC-002 | P1 | Sanitizers | ASan/UBSan/TSan logs |
| PERF-001 | P2 | Benchmarks/soak | pps, throughput, drops, CPU, RSS, p50/p95/p99 |
| STORE-001 | P2 | Persistencia/export | SQLite/JSONL/PCAPNG, cuotas, disk-full |
| REL-001 | P2 | Release | SBOM, hashes, firma, provenance, rollback |
| BETA-001 | final | Beta privada | Gates PASS + owner acceptance |

## 6. Ruta de acción

1. Ejecutar baseline local Windows en HP OMEN.
2. Corregir captura, lifecycle y contadores; validar físicamente al menos un backend.
3. Integrar IP reassembly.
4. Implementar Flow Manager y TCP reassembly acotados.
5. Integrar parsers L7 sobre streams y propagar gaps/taint.
6. Crear API/session host loopback y DTOs versionados.
7. WebSocket bounded/backpressure y Studio live E2E.
8. Fuzz, sanitizers, resource exhaustion, soak y benchmarks.
9. Persistencia/exportación según alcance.
10. Instalador, SBOM, hashes, firma/provenance, rollback.
11. Aceptación expresa del propietario.

## 7. Criterios de beta

Alpha técnica: L0–L3 locales PASS y al menos un backend físico validado. Sin captura física, llamarlo build de integración.

Beta privada: pipeline captura→decoder→IP→TCP→L7→eventos→API→Studio, límites finitos, negativos/cancelación, fuzz/sanitizers iniciales, soak, backend físico, rollback y aceptación.

Beta pública: además soporte publicado, instalador, SBOM, firma/provenance, privacidad/retención, uninstall/rollback y soporte.

## 8. Evidencia y documentos
- [main commit](https://github.com/JIMP8989/ARGOS/commit/2764c81d2503c924750b7007c904cf7f410b42ef)
- [CI post-merge #271](https://github.com/JIMP8989/ARGOS/actions/runs/53249799096)
- [PR #19 CAP-001 / CI #266](https://github.com/JIMP8989/ARGOS/pull/19) — MERGED; physical capture NOT VERIFIED
- [PR #21 CAP-002 / CI #270](https://github.com/JIMP8989/ARGOS/pull/21) — MERGED; physical ring fault injection NOT VERIFIED
- [Implementation current addendum](IMPLEMENTATION_CATALOG_CURRENT_ADDENDUM.md)
- [PR #13](https://github.com/JIMP8989/ARGOS/pull/13), [PR #14](https://github.com/JIMP8989/ARGOS/pull/14)
- [Ruleset Protect main](https://github.com/JIMP8989/ARGOS/rules/31068232)
- [Plan local/beta](LOCAL_BETA_VALIDATION_PLAN.md)

**Cierre:** 28% avance funcional ponderado; CI 8/8 PASS; pruebas locales/hardware NOT RUN; beta NOT READY; producto NO-GO / NOT ACCEPTED.


## ARG-018 — sanitizer and fuzz smoke evidence (2027-01-02)

- PR #23 is MERGED; required CI PR run #274 (ID 53250783380) completed 8/8 PASS.
- Post-merge main CI run #275 (ID 53251002281) completed 8/8 PASS on main SHA `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`.
- Native Ubuntu ASan+UBSan run (ID 53250783441): PASS; CTest 7/7, no sanitizer report in reviewed logs.
- Native Ubuntu TSan in the same run (ID 53250783441): PASS; CTest 7/7, no TSan report in reviewed logs.
- Rust parser fuzz smoke run (ID 53250783473): HTTP/1, DNS and TLS ClientHello each reached `#1000 DONE`, with no crash.
- These workflows remain non-blocking and are not Ruleset-required. HP OMEN sanitizer/soak L6 remains NOT RUN. Sustained fuzzing, corpus retention, crash triage and regression corpus remain pending.

| Official metric | Updated state |
|---|---|
| Weighted progress | 28% provisional — unchanged |
| L0-L7 PASS | 0/8 — NOT RUN locally |
| Reproduced DEF | 0 |
| Investigation risks | 4+ per v2 baseline; exact recount pending |
| Isolated modules | 4 per v2 baseline |
| Negative tests | ~20% baseline estimate; no coverage report yet |
| Sanitizers CI | 3/3 instrumentation PASS (ASan, UBSan, TSan); local soak NOT RUN |
| Fuzzing CI | 3/3 parser smoke PASS, 1,000 iterations each; sustained campaign NOT DONE |
| Benchmarks | 0 |
