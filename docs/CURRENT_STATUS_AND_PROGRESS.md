# ARGOS — estado vigente, avance ponderado y veredicto beta

**Corte de repositorio observado:** main `923337f9428cdf5681f09e12aebcec66332ba2ca`.  
**CI:** [run #277](https://github.com/JIMP8989/ARGOS/actions/runs/53251519130), evento push, completed/success, 8/8 jobs sobre ese SHA.  
**Producto:** **NO-GO / NOT ACCEPTED**. **Beta:** **NOT READY**.

## 1. Evidencia vigente

- PR #19 CAP-001 y PR #21 CAP-002 están integrados. El código y CI cubren filtrado de dirección y validación previa de bloques TPACKET_V3.
- La captura física Linux/NIC, fault injection del ring real y estrés de apagado permanecen NOT VERIFIED.
- Windows CI compila el stub; no acredita NDISAPI, WinpkFilter ni el hardware Windows del propietario.
- PR #23 añadió workflows de sanitizers y fuzz smoke. ASan/UBSan/TSan y los tres fuzz smoke tienen evidencia PASS en GitHub; la campaña sostenida y la prueba local HP OMEN siguen NOT RUN.
- Studio continúa DEMO/SIMULATED: fixtures locales y comprobación de `/health`, sin telemetría real.
- Wi-Fi, Bluetooth y Web Sniffer no están implementados; esta rama añade diseño y alcance únicamente.

## 2. Matriz funcional

| Capacidad | Estado | Pendiente |
|---|---|---|
| Linux AF_PACKET/TPACKET_V3 | IMPLEMENTED en fuente/CI; NOT ACCEPTED físicamente | NIC real, fault injection y stress |
| Windows NDISAPI | PARTIAL / NOT VERIFIED | SDK, biblioteca, driver y Windows 11 real |
| macOS capture | UNSUPPORTED | Backend real |
| Decoder L2–L4 | PARTIAL | Integración de fragmentación y cobertura negativa |
| BufferPool/checksum/ICMP | IMPLEMENTED como módulos aislados | Integración y validación adicional |
| IP reassembly | IMPLEMENTED aislado | Adapter decoder, expiración y handoff |
| TCP reassembly / Flow Manager | NOT IMPLEMENTED | Código y pruebas |
| Rust HTTP/DNS/TLS | PARTIAL | Streams reconstruidos, framing completo y más protocolos |
| .NET | PARTIAL | Sesiones, API REST/WS, autenticación |
| Studio | DEMO / SIMULATED | API/eventos reales y E2E |
| Storage/export | NOT IMPLEMENTED | SQLite/JSONL/PCAPNG/Prometheus |
| Fuzz smoke | PASS CI | Campaña sostenida, corpus y triage |
| Sanitizers | PASS CI en jobs dedicados | Soak y ejecución local |
| Benchmarks/soak | NOT RUN | Suite reproducible |
| Release | NOT IMPLEMENTED | SBOM, hashes, firma, provenance, instalación/rollback |
| Wi-Fi / Bluetooth / Web | DESIGN ONLY | Hardware, backend, código, pruebas y aceptación |

## 3. Índice funcional provisional: 28 %

Se conserva el índice provisional de la línea base. No se recalcula en esta PR y no se asignan puntos a los tres subsistemas nuevos por añadir documentos.

| Dominio | Peso | Puntos |
|---|---:|---:|
| Build/toolchains/CI | 15 | 15 |
| Captura/lifecycle | 15 | 3 |
| Decoder/pipeline L2–L4 | 10 | 4 |
| IP reassembly | 10 | 1 |
| TCP/Flow Manager | 15 | 0 |
| Protocolos sobre streams | 10 | 2 |
| Control plane/API/sesiones | 8 | 2 |
| Studio live | 5 | 1 |
| Persistencia/exportación | 4 | 0 |
| Seguridad/fuzz/sanitizers/performance | 5 | 0 |
| Distribución/release | 3 | 0 |
| **Total** | **100** | **28** |

El 28 % es un índice provisional de gestión, no porcentaje de código ni certificación. Los workflows PASS no convierten el producto en funcionalmente completo. La expansión W/B/E queda fuera del denominador vigente hasta aprobar una metodología revisada.

## 4. Hallazgos arquitectónicos principales

1. El engine no entrega fragmentos al reassembler IP.
2. El reassembler IP devuelve payload; no reconstruye cabeceras IP ni está conectado al engine.
3. TCP reassembly y Flow Manager no están implementados.
4. Los analizadores HTTP/DNS/TLS reciben payloads de paquetes individuales.
5. .NET es una CLI P/Invoke; no existe API/session host.
6. Studio importa fixtures DEMO; el health probe no valida captura.
7. Windows NDISAPI no está validado con SDK/driver/host.
8. La aceptación física, rendimiento sostenido y release siguen pendientes.

## 5. Backlog prioritario

| ID | Prioridad | Trabajo | Criterio de salida |
|---|---|---|---|
| QA-001 | P0 | Baseline local HP OMEN | Inventario, SHA, toolchains y logs |
| CAP-003 | P0 | Lifecycle/stop/join/destroy | Pruebas concurrentes + sanitizer |
| CAP-004 | P0 | Contadores de drops | Kernel/ring/callback/decoder separados |
| IP-001 | P0 | Decoder→IP adapter | IPv4/IPv6 fragment E2E |
| IP-002 | P0 | Expiry/leases | Liberación en éxito/error/cancelación |
| TCP-001 | P0 | Flow Manager | 5-tuple, generación, estado y límites |
| TCP-002 | P0 | TCP reassembly | Reorder/retransmit/overlap/gap/wrap/SYN/FIN/RST |
| L7-001 | P1 | Parsers sobre streams | HTTP/DNS/TLS segmentados y límites |
| API-001/002 | P1 | API/sesiones/WS | Loopback, auth, secuencia y backpressure |
| UI-001 | P1 | Studio LIVE | Sin fixtures; E2E real |
| SEC-001/002 | P1 | Fuzz/sanitizers | Corpus, triage y ejecuciones repetibles |
| PERF-001 | P2 | Benchmarks/soak | pps, throughput, drops, CPU, RSS y p99 |
| STORE-001 | P2 | Persistencia/export | Cuotas, recuperación y parse-back |
| REL-001 | P2 | Release | SBOM, hashes, firma, provenance y rollback |
| W-001 | P3 | Wi-Fi | Diseño en esta PR; implementación futura |
| B-001 | P3 | Bluetooth | Diseño en esta PR; implementación futura |
| E-001 | P2 | Web Sniffer | Diseño en esta PR; implementación futura |
| BETA-001 | Final | Beta privada | Gates PASS + aceptación del propietario |

## 6. Validación local HP OMEN

Hardware base informado: HP OMEN 15-ce018dx, i7-7700HQ, 16 GB RAM, GTX 1050 4 GB, Windows 11 x64. El modelo exacto de Wi-Fi/Bluetooth no está identificado. Ejecutar los comandos de inventario descritos en [plan local/beta](LOCAL_BETA_VALIDATION_PLAN.md); no inferir chipset por modelo de laptop.

## 7. Gates de beta

- **Alpha técnica:** L0–L3 locales PASS y al menos un backend físico validado.
- **Beta privada:** pipeline captura→decoder→IP→TCP→L7→eventos→API→Studio, límites finitos, pruebas negativas/cancelación, fuzz/sanitizers iniciales, soak, backend físico y aceptación.
- **Beta pública:** además instalador, SBOM, hashes, firma/provenance, soporte publicado, privacidad/retención, uninstall y rollback.

**Veredicto:** 28 % provisional; CI 8/8 PASS; hardware local NOT RUN; producto NO-GO; beta NOT READY.
