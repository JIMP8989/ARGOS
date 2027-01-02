# ARGOS — Hito 1 / Fase 3A: auditoría del motor nativo y reconciliación documental

**Repositorio:** JIMP8989/ARGOS  
**Base vigente consultada:** `main@923337f9428cdf5681f09e12aebcec66332ba2ca`  
**Fecha de metadatos GitHub:** 2027-01-02 UTC  
**Método:** inspección de árbol, archivos, PR y ejecuciones GitHub. No se ejecutó build local ni captura física en esta revisión documental.

## 1. Resultado ejecutivo

La auditoría de fuente identifica una base multi-lenguaje funcional para build/CI, pero no un producto integral aceptado. La captura Linux y CAP-001/002 tienen código y pruebas CI; la validación física sigue pendiente. IP reassembly está aislado; TCP reassembly y Flow Manager no implementados; parsers Rust packet-level; .NET CLI-only; Studio DEMO/SIMULATED.

## 2. Inventario técnico observado

| Componente | Estado de fuente | Evidencia / límite |
|---|---|---|
| ABI C | ABI 2.0, structs versionadas y handles opacos | Pruebas nativas/contrato; no demuestra compatibilidad externa histórica completa |
| Decoder | Ethernet, VLAN, IPv4, IPv6 acotado, TCP/UDP metadata | No integra IP/TCP reassembly |
| Linux capture | AF_PACKET/TPACKET_V3, ring mmap, dirección y metadata | CI; NIC real/fault injection NOT VERIFIED |
| Windows capture | Adaptador NDISAPI opcional | CI Windows usa stub; driver/SDK real NOT VERIFIED |
| macOS capture | Stub | Sin backend en vivo |
| BufferPool | Arena acotada, handles generacionales, mutex | Módulo aislado |
| Checksum / ICMP | Parsers/utilidades nativos | Módulos aislados |
| IP reassembly | Pool/rangos/expiración/overlap | Implementado aislado; sin integración decoder |
| TCP / Flow Manager | Diseño documental | NOT IMPLEMENTED |
| Rust HTTP/DNS/TLS | Parsers de payload acotados | No reconstruyen streams |
| .NET | CLI P/Invoke, doctor, interfaces, captura | Sin API/sesiones/WS |
| Studio | React/TS, fixtures y health probe | DEMO/SIMULATED |
| Fuzz/sanitizers | Workflows separados | Smoke PASS en CI; no campaña sostenida ni soak local |
| Release | Sin pipeline completo de SBOM/firma/provenance | NOT IMPLEMENTED |

## 3. CI y gobernanza vigentes

Main observado `923337f9428cdf5681f09e12aebcec66332ba2ca`. Run #277, ID 53251519130, push CI completed/success 8/8. PR abiertos: cero en el momento de consulta. Ruleset Protect main ID 31068232 observado; la lectura de configuración no prueba funcionalmente el rechazo de push directo o force-push.

La rama `docs/argos-documentacion-espanol-expansion-wifi-bluetooth-web` es la única rama creada para esta rectificación y parte del SHA de main indicado. No se modifica main directamente.

## 4. Riesgos de fuente vs defectos confirmados

La inspección de fuente puede identificar brechas de arquitectura, pero un riesgo no se debe declarar defecto runtime sin reproducción. Las pruebas pendientes incluyen metadata TPACKET malformada en ring real, errores syscalls, stop/join concurrente, drops físicos, integración decoder→IP, overlaps/expiración, lifecycle BufferPool, NDISAPI real, parsers segmentados, API auth/backpressure y Studio E2E.

## 5. Casos negativos prioritarios

- Captura: offsets/longitudes inválidos, packet count inconsistente, ring wrap, fallos mmap/poll/setsockopt, desconexión NIC, stop concurrente.
- Decoder: truncamiento en cada frontera, VLAN excesivo, IPv4 IHL/length/fragment flags, extensiones IPv6 excesivas, UDP length inválido.
- BufferPool: agotamiento, handle nulo/foreign/stale, double release, pointer interior y destroy-after-join.
- IP: reorder, duplicates, overlaps, longitud final contradictoria, timeout, caps y lease release.
- TCP: sequence wrap, reorder, retransmit, overlap conflictivo, gaps, SYN/FIN/RST, tuple reuse y caps.
- Rust: framing ambiguo HTTP, punteros DNS circulares/fuera de rango, TLS ClientHello segmentado y FFI inválida.
- .NET/Studio: native library ausente, ABI incompatible, cancelación, offline/stale, reconexión y DEMO/LIVE.

## 6. Dictamen

CI PASS 8/8 en el runner para el SHA señalado. No es prueba local, física, de rendimiento ni aceptación. El producto permanece NO-GO / NOT ACCEPTED; beta NOT READY. Consultar [estado vigente](CURRENT_STATUS_AND_PROGRESS.md), [roadmap](DEVELOPMENT_ROADMAP.md) y [plan local](LOCAL_BETA_VALIDATION_PLAN.md).
