# ARGOS — Catálogo canónico de implementación

**Rama:** `main` · **Versión del catálogo:** 1.0 · **Corte:** 2027-01-01  
**Propósito:** convertir la auditoría en un inventario trazable. Este documento no convierte una capacidad planificada en implementada.

## Reglas de estado

- **IMPLEMENTED:** el código existe en `main`; no implica pruebas.
- **PARTIAL:** existe una porción, pero falta una parte funcional del contrato.
- **PLANNED:** no existe una implementación utilizable.
- **PASS:** una prueba identificada se ejecutó y pasó en un entorno y revisión concretos.
- **NOT RUN:** no hay evidencia de ejecución.
- **BLOCKED:** una dependencia externa impide ejecutar la validación.
- **ACCEPTED:** criterios funcionales, de integración, seguridad y pruebas aprobados; requiere evidencia explícita.

Los estados se asignan por capacidad, no por nombre de archivo. Los módulos existentes que necesitan ampliación no se duplican.

## Estado de la base inspeccionada

| Área | Evidencia en main | Estado funcional |
|---|---|---|
| Captura Linux | `src/capture/argos_capture_linux.c` | PARTIAL: backend presente; faltan pruebas de pérdida, saturación y cierre bajo carga |
| Captura Windows | `src/capture/argos_capture_windows.c` | PARTIAL: adaptador opcional; SDK, import library y driver reales no validados |
| Captura macOS | `src/core/argos_capture_stub.c` | PLANNED |
| Decoder L2-L4 | `src/core/argos_engine.cpp` | PARTIAL: Ethernet/VLAN/IP/TCP/UDP; sin pipeline de reassembly |
| Engine/capture lifetime | `src/core/argos_engine.cpp`, `src/core/argos_engine_internal.h`, capture backends | PARTIAL: reference guard + try_destroy + regression test integrated in main; test execution NOT RUN |
| BufferPool | `src/core/argos_buffer_pool.h/.cpp` | IMPLEMENTED: pool acotado y handles generacionales; NOT RUN integral |
| Checksum | `src/core/argos_checksum.h/.cpp` | IMPLEMENTED como primitiva; integración al camino de paquetes pendiente |
| ICMP | `src/core/argos_icmp.h/.cpp` | IMPLEMENTED como parser/clasificador; conexión al motor pendiente |
| IP reassembly | `src/core/argos_ip_reassembly.h/.cpp` | IMPLEMENTED como módulo aislado; integración al decoder pendiente |
| TCP reassembly | `docs/TCP_REASSEMBLY_DESIGN.md` (design only) | PLANNED; design documented, no implementation or tests |
| Flow manager | — | PLANNED |
| Rust HTTP/DNS/TLS | `rust/src/lib.rs` | PARTIAL: parsers acotados; HTTP framing, DNS RR y TLS multi-record pendientes |
| .NET control plane | `dotnet/Argos.Control/Program.cs` | PARTIAL: CLI/PInvoke smoke path; API y sesiones no existen |
| REST/WebSocket | — | PLANNED |
| Studio | `argos-studio/src` | PARTIAL: UI presente y mock data; sin telemetría real |
| Persistencia/exportación | — | PLANNED |
| CI | `.github/workflows/ci.yml` | IMPLEMENTED; ejecución reciente BLOCKED/FAILURE sin pasos registrados, no es veredicto de código |

## Catálogo de módulos

Cada identificador es estable y debe conservarse aunque cambie la ruta de un archivo.

| ID | Módulo / ruta canónica | Lenguaje | Depende de | Consumidores | Estado |
|---|---|---|---|---|---|
| CAP-01 | `src/capture/argos_capture_linux.c` | C11 | Linux AF_PACKET/TPACKET_V3 | Engine | PARTIAL |
| CAP-02 | `src/capture/argos_capture_windows.c` | C11 | NDISAPI/WinpkFilter externo | Engine | PARTIAL |
| CAP-03 | `src/core/argos_capture_stub.c` | C | ABI | Builds sin backend | IMPLEMENTED (stub) |
| DEC-01 | `src/core/argos_engine.cpp` | C++20 | ABI, capture | Reassembly, counters | PARTIAL |
| MEM-01 | `src/core/argos_buffer_pool.h/.cpp` | C++20 | STL | IP/TCP reassembly | IMPLEMENTED |
| INT-01 | `src/core/argos_checksum.h/.cpp` | C++20 | bytes de paquete | Decoder | IMPLEMENTED; integrar |
| IP-01 | `src/core/argos_ip_reassembly.h/.cpp` | C++20 | MEM-01 | Transport decoder | IMPLEMENTED aislado |
| ICMP-01 | `src/core/argos_icmp.h/.cpp` | C++20 | decoder | Events/flows | IMPLEMENTED aislado |
| TCP-01 | `src/core/argos_tcp_reassembly.h/.cpp` (future implementation); design: `docs/TCP_REASSEMBLY_DESIGN.md` | C++20 | MEM-01, transport descriptor | PRO-*, FLOW-01 | PLANNED; design only |
| FLOW-01 | `src/core/argos_flow_manager.h/.cpp` | C++20 | DEC-01, TCP-01 | ABI, .NET | PLANNED |
| PIPE-01 | integración en `argos_engine.cpp` | C++20 | IP-01, TCP-01, FLOW-01, ICMP-01 | Rust | PLANNED |
| PRO-01 | `rust/src/http.rs` (extraer desde lib.rs) | Rust | TCP-01 | Events/API | PARTIAL |
| PRO-02 | `rust/src/dns.rs` (extraer desde lib.rs) | Rust | UDP + TCP framing | Events/API | PARTIAL |
| PRO-03 | `rust/src/tls.rs` (extraer desde lib.rs) | Rust | TCP-01 | Events/API | PARTIAL |
| PRO-04 | `rust/src/udp.rs` | Rust | UDP descriptor | Registry | PLANNED |
| PRO-05 | `rust/src/registry.rs` | Rust | PRO-01..04 | Engine FFI | PLANNED |
| ABI-01 | `include/argos/argos_abi.h` | C ABI | DTO/version policy | .NET | IMPLEMENTED; ampliar con versionado |
| DOT-01 | `dotnet/Argos.Control/Configuration/ArgosOptions.cs` | C# 12 | .NET options | API/services | PLANNED |
| DOT-02 | `dotnet/Argos.Control/Services/ArgosEngineService.cs` | C# 12 | ABI-01 | Sessions/API | PLANNED |
| DOT-03 | `dotnet/Argos.Control/Services/CaptureSessionManager.cs` | C# 12 | DOT-02, DOT-04 | API | PLANNED |
| DOT-04 | `dotnet/Argos.Control/Services/NetworkInterfaceService.cs` | C# 12 | OS APIs | Studio/API | PLANNED |
| DOT-05 | `dotnet/Argos.Control/Services/EventService.cs` | C# 12 | bounded channel, DTO | WS/store | PLANNED |
| API-01 | `dotnet/Argos.Control/Api/ArgosApiHost.cs` | C# 12 | DOT-01..05 | Studio | PLANNED |
| API-02 | `dotnet/Argos.Control/Api/StreamEndpoint.cs` | C# 12 | DOT-05 | Studio | PLANNED |
| API-03 | `dotnet/Argos.Control/Services/HealthService.cs` | C# 12 | DOT-02..04 | API | PLANNED |
| EXP-01 | `src/core/argos_pcap_writer.cpp` | C++20 | capture record | Export API | PLANNED |
| EXP-02 | `src/core/argos_pcapng_writer.cpp` | C++20 | capture record/interface metadata | Export API | PLANNED |
| EXP-03 | `dotnet/Argos.Control/Export/JsonlExporter.cs` | C# 12 | event DTO | Storage/API | PLANNED |
| EXP-04 | `dotnet/Argos.Control/Export/PrometheusExporter.cs` | C# 12 | measured counters | Monitoring | PLANNED |
| STO-01 | `dotnet/Argos.Control/Storage/EventStore.cs` | C# 12 | SQLite | API/export | PLANNED |
| STO-02 | `dotnet/Argos.Control/Storage/StorageManager.cs` | C# 12 | filesystem policy | STO-01/EXP-* | PLANNED |
| UI-01 | `argos-studio/src/lib/http-client.ts` | TypeScript | API-01 | UI | PLANNED |
| UI-02 | `argos-studio/src/lib/stream-client.ts` | TypeScript | API-02 | Stores | PLANNED |
| UI-03 | `argos-studio/src/stores/capture-store.ts` | TypeScript | UI-01/02 | Capture UI | PLANNED |
| UI-04 | `argos-studio/src/stores/flow-store.ts` | TypeScript | UI-01/02 | Flow UI | PLANNED |
| UI-05 | `argos-studio/src/components/capture/CapturePanel.tsx` | TSX | UI-03 | User | PLANNED |
| UI-06 | `argos-studio/src/components/events/EventFeed.tsx` | TSX | UI-02 | User | PLANNED |
| UI-07 | `argos-studio/src/components/dashboard/LiveTelemetry.tsx` | TSX | UI-03/04 | User | PLANNED |
| UI-08 | `argos-studio/src/pages/SettingsPage.tsx` | TSX | UI-01 | User | PLANNED |
| UI-09 | `argos-studio/src/lib/export-client.ts` | TypeScript | EXP-* | User | PLANNED |
| UI-10 | `argos-studio/src/lib/flow-query.ts` | TypeScript | API flow DTO | UI-04 | PLANNED |
| QA-01 | `tests/native/test_tcp_reassembly.cpp` | C++20 | TCP-01 | CI | PLANNED |
| QA-02 | `tests/native/test_ip_reassembly.cpp` | C++20 | IP-01 | CI | IMPLEMENTED; NOT RUN |
| QA-03 | `rust/tests/*` | Rust | PRO-* | Cargo | PARTIAL |
| QA-04 | `tests/integration/test_abi_integration.cpp` | C++20 | ABI-01 | CI | PLANNED |
| QA-05 | `dotnet/Argos.Control.Tests/Api/ArgosApiTests.cs` | C# | API-01 | CI | PLANNED |
| QA-06 | `dotnet/Argos.Control.Tests/Api/StreamTests.cs` | C# | API-02 | CI | PLANNED |
| QA-07 | `argos-studio/e2e/` | TypeScript | API + Studio | CI | PLANNED |
| QA-08 | `tests/fuzz/` | C++/Rust | parsers | Fuzz runner | PLANNED |
| QA-09 | sanitizer configurations and runner scripts | CMake/Bash | native targets | CI/local | PARTIAL |
| QA-10 | `benchmarks/` | C++/Python | stable test corpus | CI/manual | PLANNED |
| OPS-01 | `scripts/verify_environment.ps1/.sh` | PowerShell/Bash | toolchain probes | Release | PLANNED |
| OPS-02 | `scripts/collect_diagnostics.ps1/.sh` | PowerShell/Bash | OS tools | Support | PLANNED |
| OPS-03 | `scripts/generate_sbom.py` | Python | manifests | Release | PLANNED |
| OPS-04 | `scripts/audit_dependencies.py` | Python | ecosystem audit tools | Security | PLANNED |
| OPS-05 | `scripts/package_release.ps1/.sh` | PowerShell/Bash | official build artifacts | Release | PLANNED |
| OPS-06 | `scripts/verify_release.py` | Python | manifest/hashes | Release | PLANNED |
| OPS-07 | `scripts/generate_release_notes.py` | Python | Git history/tags | Release | PLANNED |

## Contratos que bloquean integración

1. **Ownership:** el callback de captura presta memoria solo durante el callback. Todo consumidor asíncrono debe copiar a memoria acotada.
2. **BufferPool:** los consumidores conservan y devuelven `BufferHandle`; nunca liberan por puntero.
3. **Tiempo:** expiraciones usan reloj monotónico; timestamps de presentación/eventos usan UTC por separado.
4. **Dual stack:** claves de flujo conservan 16 bytes por dirección y normalización IPv4 documentada.
5. **TCP:** comparación de secuencia serial módulo 2^32; la ventana aceptada debe ser menor que 2^31. SYN y FIN consumen espacio de secuencia.
6. **Overlaps:** política determinista, documentada y testeada; nunca elegir bytes arbitrariamente.
7. **Backpressure:** colas y buffers tienen límites; consumidores lentos no bloquean captura.
8. **ABI:** ningún tipo STL, Rust, .NET o TypeScript cruza la ABI pública.
9. **Privacidad:** payloads/cuerpos HTTP no se persisten ni exponen por defecto; metadatos mínimos.
10. **Observabilidad:** cada contador debe provenir de una medición real y declarar unidad/semántica.

## Política de comentarios y documentación del código

Cada archivo nuevo debe incluir cabecera con propósito, versión del lenguaje, dependencias, consumidores, entradas/salidas, errores, límites, seguridad y pruebas. Documentar APIs, invariantes, ownership, concurrencia, decisiones no obvias y rutas de error. No añadir comentarios tautológicos a cada llave o asignación trivial: la documentación debe aclarar el comportamiento, no ocultarlo.
