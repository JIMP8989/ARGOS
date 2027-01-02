# Estado de rectificación técnica de ARGOS

**Repositorio:** JIMP8989/ARGOS  
**Main observado:** `923337f9428cdf5681f09e12aebcec66332ba2ca`  
**CI vigente observado:** run #277 (ID 53251519130), completed/success, 8/8.  
**Alcance de esta actualización:** documentación; sin build local ni prueba física.

## 1. Dictamen ejecutivo

**Base de ingeniería: IMPLEMENTED/PARTIAL. Preparación de producción: NO-GO / NOT ACCEPTED.** El pipeline de datos está incompleto: IP reassembly aislado, TCP/Flow Manager ausentes, parsers packet-level, .NET CLI-only y Studio con fixtures.

## 2. Estado de gobierno y evidencia

| Elemento | Observación | Clasificación |
|---|---|---|
| main HEAD | `923337f9428cdf5681f09e12aebcec66332ba2ca` | VERIFIED |
| Ruleset | Protect main, ID 31068232 | CONFIGURATION OBSERVED |
| CI push | Run #277, 8/8 | PASS para jobs configurados |
| Captura física | No ejecutada en este corte | NOT VERIFIED |
| Windows NDISAPI | CI usa stub | NOT VERIFIED |
| L0-L7 HP OMEN | Sin evidencia local adjunta | NOT RUN |
| Studio live E2E | No existe backend real | NOT IMPLEMENTED |
| Aceptación de producto | No registrada | NOT ACCEPTED |

Contextos requeridos del CI principal: Rust; .NET control plane; Bash Ubuntu; Native Ubuntu; Bash macOS; Native Windows; ARGOS Studio React/TypeScript; PowerShell Windows.

## 3. Matriz funcional

| Subsistema | Estado | Pendiente |
|---|---|---|
| Linux capture | IMPLEMENTED / NOT ACCEPTED | NIC física, fault injection y stress |
| Windows capture | PARTIAL / NOT VERIFIED | SDK, driver y host real |
| macOS capture | UNSUPPORTED | Backend |
| Decoder | PARTIAL | Integración reassembly |
| BufferPool/checksum/ICMP | IMPLEMENTED leaf | Integración y soak |
| IP reassembly | IMPLEMENTED aislado | Adapter, expiración y handoff |
| TCP/Flow Manager | NOT IMPLEMENTED | Código y tests |
| Rust HTTP/DNS/TLS | PARTIAL | Streams y framing completo |
| .NET | PARTIAL | API, sesiones, auth y eventos |
| Studio | DEMO/SIMULATED | Live API/WS y E2E |
| Storage/export | NOT IMPLEMENTED | SQLite/JSONL/PCAPNG |
| Fuzz/sanitizers | PASS CI en smoke/workflows | Campaña sostenida/soak local |
| Benchmarks | NOT RUN | Suite reproducible |
| Release | NOT IMPLEMENTED | SBOM, firma, provenance, rollback |
| Wi-Fi/Bluetooth/Web | DESIGN ONLY | Hardware, código y pruebas |

## 4. Gate de aceptación

Captura: ring fault tests, lifecycle stress, drops y NIC física. IP: adapter E2E, overlap/expiry/caps. TCP: secuencia, gaps, overlap, FIN/RST y memoria. Protocolos: mensajes segmentados, fuzz y framing. Control plane: sesiones, cancelación, loopback, auth y WS bounded. Studio: sin mocks en LIVE y E2E. Seguridad: fuzz/sanitizers/secret redaction. Rendimiento: workload y métricas reproducibles. Release: instalación, SBOM, hashes, firma, provenance y rollback. Aceptación: propietario y versión definidos.

## 5. Alcance de expansión

Wi-Fi, Bluetooth y Web Sniffer se formalizan como hitos 7–9. Son DISEÑO / NOT IMPLEMENTED y no modifican el 28 % provisional. El hardware exacto del OMEN debe inventariarse antes de decidir monitor mode o captura OTA. Consultar los documentos de diseño específicos.

## 6. Fuentes

- [Repositorio ARGOS](https://github.com/JIMP8989/ARGOS)
- [CI #277](https://github.com/JIMP8989/ARGOS/actions/runs/53251519130)
- [Ruleset Protect main](https://github.com/JIMP8989/ARGOS/rules/31068232)
- [RFC 9293 TCP](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8200 IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [Linux PACKET_MMAP](https://docs.kernel.org/networking/packet_mmap.html)

**Conclusión:** no existe evidencia que permita declarar GO integral ni beta lista.
