# Catálogo de implementación de ARGOS

**Versión del catálogo:** 1.2  
**Base de auditoría histórica:** `main@9b5f37abaca27f271d8e00cabd2d740710052e3a`.  
**Estado vigente complementario:** consultar [complemento actual](IMPLEMENTATION_CATALOG_CURRENT_ADDENDUM.md) y [estado/avance](CURRENT_STATUS_AND_PROGRESS.md).

## 1. Vocabulario de estados

- **PLANNED:** no existe implementación utilizable.
- **IMPLEMENTED:** existe código; no implica integración ni pruebas.
- **PARTIAL:** existe solo una parte del contrato previsto.
- **PASS / FAIL:** una prueba identificada se ejecutó y pasó/falló.
- **NOT RUN:** no hay evidencia de ejecución para esa prueba en el entorno indicado.
- **BLOCKED:** un requisito externo impide la ejecución.
- **SIMULATED:** fixture/mock/doble de prueba; no es captura ni hardware real.
- **VERIFIED:** se inspeccionó la evidencia y se vinculó al artefacto.
- **ACCEPTED:** el propietario aprobó criterios funcionales, de integración, seguridad y operación.

Los estados describen capacidades, no nombres de archivo. La existencia de un archivo fuente no demuestra que la función esté conectada al runtime.

## 2. Matriz de capacidades de runtime

| Capacidad | Evidencia canónica | Estado | Trabajo de aceptación pendiente |
|---|---|---|---|
| Captura Linux | `src/capture/argos_capture_linux.c` | IMPLEMENTED / NOT ACCEPTED | Fault tests del ring, contabilidad de pérdidas, estrés NIC físico y carreras stop |
| Captura Windows | `src/capture/argos_capture_windows.c` | PARTIAL / NOT VERIFIED | SDK NDISAPI fijado, biblioteca, driver, build y runtime Windows |
| Captura macOS | `src/core/argos_capture_stub.c` | UNSUPPORTED | No hay backend en vivo |
| Decodificación Ethernet/VLAN/IP | `src/core/argos_engine.cpp` | PARTIAL | Integración de fragmentos y más casos malformados |
| Metadata TCP/UDP | `src/core/argos_engine.cpp` | PARTIAL | Falta capa de streams/flows |
| BufferPool | `src/core/argos_buffer_pool.*` | IMPLEMENTED | Evidencia sanitizer/soak e integración con engine |
| Checksum Internet | `src/core/argos_checksum.*` | IMPLEMENTED como módulo hoja | Integrar con datagrama completo/contexto offload |
| Clasificador ICMP | `src/core/argos_icmp.*` | IMPLEMENTED como módulo hoja | Conectar decoder y ruta de eventos |
| Reensamblado IP | `src/core/argos_ip_reassembly.*` | IMPLEMENTED aislado | Adapter, integración decoder, expiración programada y pruebas de lease |
| Reensamblado TCP | `docs/TCP_REASSEMBLY_DESIGN.md` | PLANNED | No existe implementación ni harness |
| Flow Manager | Ninguna | PLANNED | Implementación ausente |
| HTTP/1 Rust | `rust/src/lib.rs` | PARTIAL | Stream reconstruido, política de cuerpo/framing y fuzz |
| DNS Rust | `rust/src/lib.rs` | PARTIAL | RR/respuesta completa, DNS TCP, EDNS y más vectores |
| TLS Rust | `rust/src/lib.rs` | PARTIAL | Fragmentación de handshake/múltiples registros; descifrado fuera de alcance |
| FFI interna Rust | `src/core/argos_rust_ffi.h`, `rust/src/lib.rs` | IMPLEMENTED | Ampliar negativos ABI y fuzz |
| ABI C pública | `include/argos/argos_abi.h` | IMPLEMENTED v2 | Pruebas de compatibilidad de versión/tamaño en cambios futuros |
| CLI .NET | `dotnet/Argos.Control/Program.cs` | PARTIAL | API host, gestor de sesiones, lifecycle de servicio y más pruebas |
| REST / WebSocket | Ninguna | PLANNED | No implementados |
| Storage/export | Ninguna | PLANNED | SQLite, JSONL, PCAP/PCAPNG y Prometheus ausentes |
| Studio visual | `argos-studio/src/App.tsx` | IMPLEMENTED | Estados operativos y regresión de accesibilidad |
| Telemetría Studio LIVE | `argos-studio/src/lib/mock.ts` | SIMULATED | Sustituir por clientes backend probados cuando exista API |
| CI | `.github/workflows/ci.yml` | IMPLEMENTED | Consultar evidencia de cada ejecución; hardware/release no cubiertos |
| Fuzzing | Sin harness rastreado | PLANNED | Corpus/harness/CI ausentes |
| Sanitizers | Opciones CMake | PARTIAL | Ejecutar en runners compatibles y conservar evidencia |
| Benchmarks | Sin suite rastreada | PLANNED | Corpus, runner y métricas reproducibles ausentes |
| Release/SBOM/firma | Sin pipeline rastreado | PLANNED | Pipeline de paquetes y provenance ausentes |

## 3. Inventario estable de módulos

| ID | Ruta / componente | Lenguaje | Estado |
|---|---|---|---|
| CAP-01 | `src/capture/argos_capture_linux.c` | C11 | IMPLEMENTED; deuda de validación |
| CAP-02 | `src/capture/argos_capture_windows.c` | C11 | PARTIAL / NOT VERIFIED |
| CAP-03 | `src/core/argos_capture_stub.c` | C | Stub UNSUPPORTED |
| DEC-01 | `src/core/argos_engine.cpp` | C++20 | Decoder y contadores PARTIAL |
| MEM-01 | `src/core/argos_buffer_pool.*` | C++20 | IMPLEMENTED aislado |
| INT-01 | `src/core/argos_checksum.*` | C++20 | IMPLEMENTED aislado |
| ICMP-01 | `src/core/argos_icmp.*` | C++20 | IMPLEMENTED aislado |
| IP-01 | `src/core/argos_ip_reassembly.*` | C++20 | IMPLEMENTED aislado |
| TCP-01 | Futuro `src/core/argos_tcp_reassembly.*` | C++20 | PLANNED |
| FLOW-01 | Futuro `src/core/argos_flow_manager.*` | C++20 | PLANNED |
| PIPE-01 | Integración en `argos_engine.cpp` | C++20 | PLANNED |
| PRO-01 | Parser HTTP/1 en `rust/src/lib.rs` | Rust | PARTIAL |
| PRO-02 | Parser pregunta DNS en `rust/src/lib.rs` | Rust | PARTIAL |
| PRO-03 | Parser TLS ClientHello/SNI en `rust/src/lib.rs` | Rust | PARTIAL |
| ABI-01 | `include/argos/argos_abi.h` | C | IMPLEMENTED v2 |
| DOT-01 | CLI y P/Invoke en `dotnet/Argos.Control` | C# | PARTIAL |
| API-01 | Futuro host REST | C# | PLANNED |
| API-02 | Futuro host WebSocket/eventos | C# | PLANNED |
| UI-01 | `argos-studio/src` | TypeScript | Shell DEMO |
| QA-01 | `tests/native/test_engine.cpp` | C++ | Pruebas IMPLEMENTED |
| QA-02 | `tests/native/test_ip_reassembly.cpp` | C++ | Fuente de test IMPLEMENTED; evidencia de ejecución separada |
| QA-03 | Tests unitarios Rust en `rust/src/lib.rs` | Rust | Fuente de test IMPLEMENTED |
| QA-04 | `dotnet/Argos.Control.Tests/Program.cs` | C# | Test mínimo de contrato JSON/banner |
| QA-05 | Targets/corpus fuzz | Mixto | PLANNED |
| QA-06 | Benchmarks | Mixto | PLANNED |
| OPS-01 | `scripts/verify-local.ps1/.sh` | PowerShell/Bash | Orquestadores IMPLEMENTED |
| OPS-02 | Scripts SBOM/release | Mixto | PLANNED |

## 4. Nuevos IDs de expansión: fuera del alcance implementado

| ID | Capacidad | Estado | Dependencia/hardware | Evidencia requerida |
|---|---|---|---|---|
| WIFI-001 | Captura IP de interfaz Wi-Fi conectada | NOT IMPLEMENTED | NIC Wi-Fi y backend compatible | Captura física, dirección y drops |
| WIFI-002 | Monitor 802.11/Radiotap | DESIGN PHASE | Radio/driver con monitor validado; USB candidato | Tramas management/control/data y canal |
| WIFI-003 | Bandas/canales y channel hopping | NOT IMPLEMENTED | Radio compatible y dominio regulatorio | Canal/frecuencia y pérdida documentados |
| BT-001 | Bluetooth host-side | NOT IMPLEMENTED | Adaptador integrado y API del SO | Eventos host-side reproducibles |
| BT-002 | BLE over-the-air | DESIGN PHASE | nRF52840 u otro sniffer BLE compatible | Captura física BLE |
| BT-003 | Bluetooth Classic OTA | NOT IMPLEMENTED | Hardware dedicado compatible; soporte parcial según dispositivo | Matriz de capacidades verificada |
| WEB-001 | Captura de paquetes web | NOT IMPLEMENTED | Npcap/backend compatible | Paquetes, DNS y procedencia |
| WEB-002 | HTTP(S) descifrado autorizado | DESIGN PHASE | Proxy autorizado o CDP instrumentado | Consentimiento, redacción y retención |
| WEB-003 | TLS metadata y QUIC/HTTP3 | NOT IMPLEMENTED | TCP reassembly y parser específico | Pruebas TLS/QUIC y límites |
| OMEN-001 | Inventario hardware local | NOT IMPLEMENTED como script ARGOS | PowerShell | Reporte parseable NIC/BT/driver |
| OMEN-002 | Validación física de adaptadores | NOT RUN | Hardware/driver identificados | Logs físicos ligados a SO/driver |

Los estados DESIGN PHASE no significan que exista código. No sumar puntos funcionales por documentos, diseños ni scripts propuestos.

## 5. Bloqueos de integración e invariantes

1. La memoria de captura se presta solo durante callback; async requiere memoria propia acotada.
2. BufferPool usa handles generacionales; liberar una vez, no por puntero bruto.
3. IP reassembler es single-owner y no thread-safe internamente; serializar add/expire/stats/release.
4. IP reassembly devuelve solo payload fragmentable; reconstrucción de cabecera es responsabilidad del adapter.
5. Fragmentos IPv6 solapados obligan a descartar datagrama (RFC 8200).
6. Comparaciones de secuencia TCP usan aritmética serial; ventana activa menor que 2^31.
7. Overlaps TCP conflictivos deben ser deterministas/observables; streams tainted no se presentan como confiables.
8. Contextos, intervalos, bytes, colas, clientes y timeouts son acotados.
9. ABI pública contiene solo tipos C de layout fijo.
10. UTC para timestamps de evento; reloj monotónico para expiración.
11. Fixtures Studio son DEMO, no telemetría de producción.
12. Sin exposición remota de API sin autenticación/autorización explícitas.

## 6. Evidencia CI y vigencia

El snapshot histórico del catálogo citaba main `9b5f37ab...` y CI #253. Esa referencia es histórica. En la reconciliación actual, main observado es `923337f9428cdf5681f09e12aebcec66332ba2ca` y CI push #277 completó 8/8. La evidencia solo acredita jobs/logs ejecutados; no implica captura física, TCP reassembly, Studio live, fuzz sostenido, benchmarks ni release.

## 7. Política de actualización documental

Cuando cambie un módulo, actualizar su ID/estado, flujo de datos, implicaciones de seguridad, matriz de pruebas, gate de roadmap y resumen README en el mismo PR. Preservar fechas de auditoría histórica y no retrofechar verificaciones nuevas.

**Avance funcional provisional:** 28/100, sin recalcular en esta PR. Ver [estado actual](CURRENT_STATUS_AND_PROGRESS.md).
