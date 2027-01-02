# ARGOS — Hito 1 / Fase 3A: auditoría del motor nativo y reconciliación documental

**Repositorio:** JIMP8989/ARGOS  
**Rama de auditoría:** docs/audit-phase-3a-native-engine  
**Base auditada:** main@46ee3329dbaddca42f82856953c2afed36640238  
**Fecha de auditoría:** 2027-01-02 (UTC; fecha de la evidencia consultada en GitHub)  
**Método:** inspección de código y metadatos del repositorio mediante GitHub; solo lectura para el código fuente.  
**Cambio de esta fase:** exclusivamente este documento.  
**Límite:** no se ejecutaron compilaciones locales, CTest local, pruebas físicas de NIC/driver, sanitizers, fuzzing ni benchmarks.

---

## 1. Reconciliación documental

### 1.1 Estado canónico y trazabilidad

PR #13 está MERGED. GitHub informa merged_at=2027-01-02T03:28:52Z y merge commit 46ee3329dbaddca42f82856953c2afed36640238. La rama main apunta a ese mismo SHA. El merge no se infiere de que el PR esté cerrado: se comprobó explícitamente merged=true, merged_at y el SHA de main.

- PR #13: https://github.com/JIMP8989/ARGOS/pull/13
- Merge commit: https://github.com/JIMP8989/ARGOS/commit/46ee3329dbaddca42f82856953c2afed36640238
- CI de PR #13, run #250: https://github.com/JIMP8989/ARGOS/actions/runs/53242002977
- CI del push a main, run #251: https://github.com/JIMP8989/ARGOS/actions/runs/53242158140

### 1.2 Reconciliación de documentos previos

Los documentos de estado existentes fueron escritos contra main@687d875b741e99b80d5cc1094752ac64a9a61a78. Sus observaciones de arquitectura siguen siendo útiles, pero sus metadatos de SHA, estado de PR, rama remota, reglas y CI son una fotografía histórica y no deben presentarse como el estado actual.

Esta auditoría toma como referencia el árbol posterior al merge de PR #13. Las afirmaciones sobre componentes se contrastaron con los archivos fuente listados en la sección 2. La documentación no convierte elementos PLANNED o NOT IMPLEMENTED en capacidades implementadas.

### 1.3 Evidencia CI actual

Run #251, evento push para el merge commit de main: 8/8 jobs completed/success. Run #250, validación del HEAD de PR #13: 8/8 jobs completed/success. La evidencia acredita únicamente los comandos y targets configurados en esos workflows; no acredita captura física, NDISAPI, cobertura de escenarios no incluidos, fuzzing, sanitizers, rendimiento sostenido ni aceptación del propietario.

### 1.4 Gobernanza

La configuración del Ruleset Protect main fue consultada previamente y el número requerido de aprobaciones se cambió a cero manteniendo PR requerido y ocho checks requeridos. Esta auditoría no modifica ni vuelve a configurar reglas. La lectura de configuración no es una prueba funcional de rechazo de push directo o force-push.

**Resultado:** reconciliación documental de la base actualizada: IMPLEMENTED en este archivo. Aceptación integral del producto: NOT ACCEPTED.

---

## 2. Inventario de código y pruebas por componente

| Componente | Implementación localizada | Pruebas localizadas | Estado de evidencia |
|---|---|---|---|
| ABI C | include/argos/argos_abi.h: ABI 2.0, estructuras versionadas, engine/capture API y contrato de lifecycle | tests/native/test_engine.cpp; smoke ABI desde orquestadores | IMPLEMENTED; CI PASS para los jobs configurados; compatibilidad externa/ABI histórica no probada |
| Decoder Ethernet/IP/TCP/UDP | src/core/argos_engine.cpp: Ethernet, hasta dos etiquetas VLAN, IPv4, IPv6 con límite de extensiones, metadatos TCP/UDP | tests/native/test_engine.cpp | IMPLEMENTED parcial; faltan integración de fragmentación y validación exhaustiva |
| Linux capture | src/capture/argos_capture_linux.c: AF_PACKET, TPACKET_V3, direction filter, mmap ring, worker y estadísticas | tests/native/test_tpacket3.cpp (Linux) y test_capture_config.cpp (cross-platform) | IMPLEMENTED; ejecución física NOT VERIFIED |
| Windows capture | src/capture/argos_capture_windows.c, habilitación opcional ARGOS_WITH_NDISAPI | No hay test dedicado del driver/adaptador | PARTIAL / NOT VERIFIED; CI Windows usa stub por configuración por defecto |
| macOS capture | src/core/argos_capture_stub.c | Sin test de backend real | UNSUPPORTED |
| BufferPool | src/core/argos_buffer_pool.cpp/.h: arena acotada, alineación, handles con generación, mutex | tests/native/test_buffer_pool.cpp | IMPLEMENTED como componente aislado; integración y sanitizers NOT RUN en esta auditoría |
| Checksum | src/core/argos_checksum.cpp/.h: checksum Internet, IPv4 y TCP/UDP | tests/native/test_checksum.cpp | IMPLEMENTED como componente aislado; pipeline no integrado |
| ICMP | src/core/argos_icmp.cpp/.h: parser y clasificación ICMPv4/v6 | tests/native/test_icmp.cpp | IMPLEMENTED como componente aislado; pipeline/eventos no integrados |
| IP reassembly | src/core/argos_ip_reassembly.cpp/.h: contextos acotados, rangos, expiración, solapamientos y lease | tests/native/test_ip_reassembly.cpp | IMPLEMENTED aislado; no invocado por decoder/engine |
| TCP reassembly / Flow Manager | No se encontró módulo de implementación en el árbol auditado; existe diseño documental | No hay tests de implementación | NOT IMPLEMENTED |
| Rust HTTP/1, DNS, TLS ClientHello | rust/src/lib.rs, FFI C en el mismo módulo | Tests Rust unitarios/FFI; integración sintética desde test del engine | IMPLEMENTED como parsers de payload; no reconstruyen TCP streams |
| .NET control plane | dotnet/Argos.Control/Program.cs: CLI, P/Invoke, doctor, interfaces, self-test y captura | dotnet/Argos.Control.Tests/Program.cs: contrato de stdout JSON/banner | PARTIAL; no host REST/WS, sesiones o autorización |
| ARGOS Studio | argos-studio/src/App.tsx, src/lib/api.ts, src/lib/mock.ts | Build/type-check en CI; no E2E conectado al motor | DEMO / SIMULATED |
| CI | .github/workflows/ci.yml: 8 jobs | Runs #250 y #251 | PASS 8/8 en ambos runs |
| Fuzzing / benchmarks / release | No se localizó harness/corpus de fuzz, suite reproducible de benchmarks ni empaquetado final con SBOM/firma/provenance | No hay evidencia de ejecución | NOT IMPLEMENTED / NOT RUN |

**Inventario CTest actualizado:** seis ejecutables comunes: argos_native_tests, argos_buffer_pool_tests, argos_checksum_tests, argos_ip_reassembly_tests, argos_icmp_tests y argos_capture_config_tests; Linux añade argos_tpacket3_tests (siete total). El job Native configura, compila y ejecuta CTest en Ubuntu y Windows; el job Windows compila el backend stub, no NDISAPI. Los orquestadores Bash ejecutan su propia suite y self-test; PowerShell ejecuta su suite y comando interfaces.

---

## 3. Matriz de requisitos vs implementación vs CI

Convenciones: IMPLEMENTED = existe código; VERIFIED = evidencia revisada y ligada a un SHA; PASS = prueba realmente ejecutada y exitosa; NOT VERIFIED = falta evidencia suficiente; ACCEPTED = aceptación explícita del propietario. No son estados intercambiables.

| Requisito/capacidad | Código | CI / evidencia | Veredicto |
|---|---|---|---|
| Build C/C++ y CTest nativo | IMPLEMENTED | Native Ubuntu/Windows PASS en run #251 | PASS en runners CI; no equivale a prueba local |
| Rust parsers y FFI | IMPLEMENTED | Rust job PASS en run #251 | PASS para tests existentes; cobertura de streams no demostrada |
| .NET CLI y layout ABI | IMPLEMENTED | .NET job y orquestadores PASS | PASS para contratos ejecutados; no existe API host |
| Studio producción bundle/type-check | IMPLEMENTED | Studio job PASS | PASS de build; no es integración E2E |
| Linux TPACKET_V3 | IMPLEMENTED | Build Linux PASS | NOT VERIFIED en NIC real, permisos, pérdidas y carga |
| Windows NDISAPI | PARTIAL / opt-in | CI Windows construye stub con ARGOS_WITH_NDISAPI=OFF | NOT VERIFIED |
| macOS packet capture | UNSUPPORTED | No backend real | NOT IMPLEMENTED |
| Decoder con IP fragment reassembly | NOT IMPLEMENTED en ruta principal | No test end-to-end | NOT VERIFIED |
| TCP reassembly / Flow Manager | NOT IMPLEMENTED | Sin tests | NOT VERIFIED |
| Parsers HTTP/DNS/TLS sobre streams reconstruidos | NOT IMPLEMENTED | Solo payload por paquete y fixtures | NOT VERIFIED |
| Integración checksum/ICMP en pipeline | NOT IMPLEMENTED | Tests unitarios aislados | NOT VERIFIED |
| REST/WS, sesiones y backpressure | NOT IMPLEMENTED | Sin job de integración | NOT VERIFIED |
| Studio live con datos reales | NOT IMPLEMENTED | Build UI únicamente | NOT VERIFIED |
| Sanitizers ASan/UBSan/TSan | Opciones CMake presentes | No forman parte de los 8 jobs actuales | NOT RUN |
| Fuzzing | No harness/corpus localizado | Sin job | NOT IMPLEMENTED |
| Benchmarks y soak | No suite localizada | Sin job | NOT RUN |
| Instalación, SBOM, firma y provenance | No release pipeline completo localizado | Sin job de aceptación | NOT IMPLEMENTED |
| Aceptación funcional integral | No existe evidencia de aprobación de producto | CI no sustituye aceptación | NOT ACCEPTED |

---

## 4. Casos negativos ausentes o insuficientemente demostrados por módulo

La lista distingue ausencia de test localizado de defecto demostrado. Los casos son requisitos para completar la evidencia, no afirmaciones de que el código necesariamente falla.

### Captura Linux / TPACKET_V3
- Bloque con descriptor truncado, offsets fuera de rango, tp_mac/tp_snaplen incoherentes, tp_next_offset inválido, num_pkts inconsistente y bloque que no puede recuperarse.
- Errores de poll, mmap, bind, setsockopt, getsockopt, cierre concurrente y rollback parcial.
- Pérdidas/freeze bajo carga real, rotación de bloques, timestamps y contabilidad exacta de drops.
- Stop concurrente con callback lento, consulta de estadísticas y destrucción del engine.

### Captura Windows / NDISAPI
- Driver ausente/incompatible, versión inesperada, interfaz que desaparece, ReadPackets falla, evento inválido y batch con conteo fuera de rango.
- Fallos en cada etapa de adquisición y rollback, restauración del modo del adaptador, cierre de handles y join de worker.
- Prueba en Windows real con SDK/import library/driver concretos. El CI actual no compila este adapter.

### Decoder
- Truncamiento en cada frontera de Ethernet/VLAN/IPv4/IPv6/extensiones/TCP/UDP.
- IPv4 IHL/total length inválidos, reserved flag, fragment offset/MF/ID, fragmentos solapados y non-initial fragment.
- IPv6 extension chains límite, orden/duplicados, fragment header, atomic fragments, payload length cero/jumbogram policy y opciones desconocidas.
- Validación de checksum y offload conectada a paquetes reales; UDP length menor/mayor que el payload IP.

### BufferPool
- Cero/tamaño máximo, overflow, agotamiento, handle nulo, índice fuera de rango, puntero interior, handle de otro pool, double release, stale generation y wrap de generación.
- Destrucción mientras hay leases activas: el contrato de lifecycle del consumidor debe impedir use-after-free.
- Stress prolongado con ASan/UBSan/TSan donde el toolchain lo soporte.

### IP reassembly
- Fragmentos idénticos y no idénticos, overlap parcial/total, final length contradictorio, offset overflow, timeout límite y reloj regresivo.
- IPv4 e IPv6 según política de solapamiento, contexto agotado, fragment limit, memory budget, lease no liberada y destrucción con contextos activos.
- Integración real con decoder: reconstruir datagrama, volver a decodificarlo y liberar el handle en todas las rutas de éxito/error/cancelación.

### TCP / Flow Manager
No existe implementación a la que asignar PASS. Antes de integrar: secuencia fuera de orden, retransmisión, overlap idéntico/conflictivo, gap, wrap-around, SYN/FIN/RST, midstream, reutilización 4-tuple, dirección bidireccional, expiración, límites por flujo/globales y cierre concurrente.

### Rust parsers / FFI
- HTTP: CRLF parcial, línea de petición inválida, headers duplicados, Content-Length contradictorio, Transfer-Encoding + Content-Length, valores no ASCII/control, límite exacto de bytes/headers y cuerpo separado.
- DNS: punteros circulares/adelantados/fuera de rango, label inválido, nombre >253, QDCOUNT 0/excesivo, respuesta truncada y múltiples preguntas.
- TLS: record/handshake fragmentado entre TCP segments o TLS records, longitudes inconsistentes, extensiones duplicadas/malformadas, SNI ausente y límites.
- FFI: punteros nulos, output struct_size corto, input length cero/máximo/mayor, buffers no válidos (responsabilidad del caller), offsets y lifetime del resultado.

### .NET / Studio
- .NET: native library ausente, entrypoint incompatible, ABI size/version incorrecta, captura sin permisos, cancelación Ctrl+C, stop repetido, error de driver y salida JSON sin texto incidental.
- Studio: modo offline/stale, health check que responde pero motor detenido, live API con schema incorrecto, reconexión, eventos perdidos/duplicados, empty/loading/error/permission-denied y teclado/lector de pantalla.
- No debe existir fallback silencioso de live a fixtures demo.

---

## 5. Memoria, concurrencia, lifecycle y ABI

### 5.1 Ownership y buffers
- BufferPool entrega handles con índice, dirección y generación; el código valida los tres antes de liberar. El mutex serializa acquire/release: es thread-safe según el diseño, no lock-free.
- IP reassembler reserva contextos/rangos y pool durante construcción; al completar transfiere el handle al caller, que debe llamar release_completed. El caller es dueño de esa obligación.
- Los parsers Rust devuelven vistas/slices asociadas al input en las funciones de parsing; la FFI HTTP devuelve offsets al buffer de entrada y el caller no debe conservar esos offsets como punteros persistentes sin mantener el buffer.

### 5.2 Concurrencia y ciclo de vida
- ABI exige detener cada captura asociada al engine antes de destruirlo. argos_engine_try_destroy retorna BUSY con referencias de captura activas; argos_engine_destroy legado ignora ese estado y hace no-op seguro mientras haya capturas activas.
- Linux captura mantiene worker, ring mmap, socket y referencia opcional al engine; Windows mantiene worker/handles/driver y referencia opcional.
- La protección documentada no resuelve por sí sola carreras entre una llamada API arbitraria y destrucción simultánea del engine. El header prohíbe esa carrera; se requiere un contrato de exclusión externo y pruebas negativas de concurrencia.
- No se encontró Flow Manager, ownership por flujo, cola acotada hacia L7 ni estrategia de backpressure implementada.

### 5.3 ABI
- ABI pública usa tipos C de tamaño fijo, handles opacos y ARGOS_ABI_VERSION=0x00020000; structs incluyen struct_size.
- .NET valida tamaños administrados esperados y versión ABI en self-test.
- No se inspeccionó ni ejecutó una matriz de compatibilidad binaria entre versiones/compiladores/arquitecturas. No afirmar ABI estable entre releases sin esa matriz.

### 5.4 Hallazgo de integración
El engine procesa un paquete individual, decodifica y pasa el payload de ese paquete a Rust. La función de reassembly IP no aparece conectada a esta ruta. Los parsers TLS documentan explícitamente que la reconstrucción TCP y ensamblado multi-record corresponden al caller. Esto impide declarar inspección L7 completa sobre tráfico segmentado.

---

## 6. Defectos reproducibles DEF-XXX y riesgos de fuente

### 6.1 Defectos confirmados reproducibles

No se asigna ningún DEF-XXX como defecto runtime reproducible en esta fase. La auditoría fue source-only; no ejecutó reproducción en un entorno afectado. Etiquetar un riesgo de lectura como defecto reproducido violaría la política de evidencia del proyecto.

### 6.2 Riesgos candidatos para reproducción

| ID de investigación | Severidad preliminar | Archivo / ubicación | Evidencia de fuente | Reproducción requerida |
|---|---|---|---|---|
| INV-3A-001 | P2 | src/capture/argos_capture_linux.c, configuración PACKET_IGNORE_OUTGOING | El retorno de setsockopt(PACKET_IGNORE_OUTGOING) se descarta. No se reporta si el kernel no aplica la opción. | Ejecutar en kernel/interfaz soportados, forzar fallo de opción y comprobar si paquetes salientes se entregan; decidir si debe ser requisito o capacidad opcional con diagnóstico. |
| INV-3A-002 | P1 | src/capture/argos_capture_linux.c, process_block | El código valida varias fronteras de bloque y tp_next_offset; requiere prueba adversarial de metadatos TPACKET y aritmética de offsets antes de confiar en el ring. | Harness de parser de bloques con offsets/snaplen/count/next offset malformados, ASan/UBSan y prueba en kernel; no se declara explotación ni crash observado. |
| INV-3A-003 | P1 | src/core/argos_engine.cpp, ruta argos_engine_process_packet | Paquetes fragmentados no iniciales retornan metadatos de payload; IP reassembler no se invoca y L7 se ejecuta sobre payload individual cuando las flags de transporte lo permiten. | Fixtures IPv4/IPv6 fragmentados y TCP segmentado; demostrar pérdida/incompletitud L7 y después validar adaptador de reassembly. La brecha arquitectónica sí está confirmada; el impacto concreto requiere test E2E. |
| INV-3A-004 | P1 | src/capture/argos_capture_windows.c y CMake | Adapter NDISAPI es opt-in y CI usa stub; no hay evidencia de compilación/driver físico. | Compilar con SDK/import library fijados, instalar driver en host de laboratorio y probar cada rollback/stop/error path. Es riesgo de validación, no defecto probado. |

No se inventan líneas de reproducción, stack traces, crashes ni severidades definitivas. Los INV solo se convierten en DEF después de ejecutar una prueba reproducible, conservar logs y asociar el resultado al SHA/entorno exactos.

---

## 7. Plan priorizado de corrección

| Prioridad | Trabajo | Dependencia | Evidencia de salida exigida |
|---|---|---|---|
| P0 | Formalizar contrato de lifecycle/ownership de engine, capture, callback y buffers; agregar pruebas negativas de start/stop/destroy concurrente | ABI actual | tests deterministas + TSan/ASan donde proceda; no UAF/deadlock |
| P0 | Robustecer parser de bloques TPACKET_V3 y validar todas las sumas/rangos/offsets antes de dereferenciar; definir política de PACKET_IGNORE_OUTGOING | Linux capture | harness malformado, sanitizers, prueba Linux real y logs |
| P0 | Implementar FlowKey + Flow Manager y TCP reassembly como componentes aislados, acotados y testeables | contrato ownership y BufferPool | unit tests exhaustivos, límites, expiración, backpressure y fuzz |
| P0 | Integrar IP reassembly en el decoder/engine con ownership/lease y expiración explícitos | IP reassembler existente | pruebas E2E IPv4/IPv6 fragmentado, éxito/error/timeout y liberación |
| P1 | Entregar a Rust bytes TCP contiguos con gap/taint/EOF; soportar mensajes/records divididos | TCP reassembly | HTTP/TLS segmentados, TLS multi-record, regresión y fuzz |
| P1 | Conectar checksum/ICMP al pipeline con semántica explícita de offload y métricas | decoder | tests de paquetes reales/sintéticos, estados valid/invalid/unverifiable |
| P1 | Definir y construir API local .NET: health/readiness, interfaces, sesiones, flows, events, stop/cancel y DTO versionados | Flow Manager/engine | contract tests, loopback por defecto, auth para exposición remota y WS backpressure |
| P1 | Separar Demo/Live en Studio; no usar mocks en Live y manejar stale/offline/gaps | API/WS implementados | E2E contra instancia real, pruebas de desconexión/reconexión y accesibilidad |
| P2 | Implementar harness/corpus fuzz para decoder, reassembly, Rust parsers y FFI | interfaces estables | smoke mínimo por PR y corpus de regresión retenido |
| P2 | Ejecutar ASan+UBSan y TSan en configuraciones separadas, en runners compatibles | P0/P1 | logs, SHA, toolchain, plataforma y resultados por job |
| P2 | Benchmark/soak reproducible de captura y pipeline | pipeline integrado | pps, throughput, drops, CPU, RSS, latencia p50/p95/p99, duración y entorno |
| P2 | Release engineering: SBOM, licencias, hashes, firma/provenance, instalación/upgrade/uninstall/rollback | artefactos estables | paquete limpio verificable y pruebas de recuperación |

No iniciar simultáneamente Flow Manager, TCP reassembly y cambios ABI amplios. Cada bloque debe ser un PR acotado con contrato, tests negativos y CI. No convertir propuestas de límites de memoria/timeout en defaults de producción hasta medirlas y revisarlas contra threat model.

---

## 8. Criterios de aceptación del Hito 1

El Hito 1 no se considera aceptado por tener ocho jobs verdes. Los siguientes gates son obligatorios y acumulativos:

1. **Decoder:** límites de lectura demostrados para Ethernet/VLAN/IPv4/IPv6/extensiones/TCP/UDP; casos truncados y malformados; política explícita para jumbograms y fragmentos.
2. **Captura Linux:** parser TPACKET validado con casos adversariales; rollback completo; contabilidad de kernel drops/freezes; stop/callback/engine lifecycle sin carreras; prueba en NIC física.
3. **Captura Windows:** build del adapter NDISAPI con SDK/import library identificados, driver compatible instalado y prueba en host Windows físico. CI stub no satisface este gate.
4. **IP reassembly:** integración en ruta principal, límites y ownership, expiración, overlap policy IPv4/IPv6, liberación de memoria en todas las rutas.
5. **TCP/Flow:** FlowKey, state machine, reassembly, retransmisión, overlap, gaps, wrap-around, FIN/RST, tuple reuse, expiración y backpressure.
6. **L7:** HTTP/1, DNS y TLS probados sobre payloads segmentados/reconstruidos, incluyendo TLS ClientHello multi-record y entradas ambiguas.
7. **ABI/.NET:** tamaños/versiones, handles inválidos, errores de carga, lifecycle, cancelación y contratos JSON; no crashes ante argumentos inválidos.
8. **Concurrencia/memoria:** ASan+UBSan y TSan por separado en plataformas compatibles; stress de acquire/release, captura/stop y teardown. Fuzz smoke de al menos 1,000 iteraciones por target crítico como gate inicial propuesto, ampliable según cobertura; conservar corpus y seeds.
9. **Rendimiento:** benchmark reproducible con NIC/driver/OS/compiler/config exactos; pps/throughput, pérdida, CPU, RSS y latencias p50/p95/p99; carga sostenida y soak. No fijar metas numéricas no aprobadas antes de medir baseline.
10. **Producto/aceptación:** Studio Live conectado a API real; Demo no confundible con Live; manejo de errores, stale, permisos y desconexión; documentación y matriz de soporte actualizadas; aceptación explícita del propietario para versión/alcance concretos.

**Estado actual de estos gates:** CI configurada PASS 8/8; gates funcionales/físicos de captura, reassembly, streams, seguridad, rendimiento y release: NOT VERIFIED / NOT RUN; aceptación del propietario: NOT ACCEPTED.

---

## 9. Backlog Hito 5 / Fase 3B — Studio y distribución

Este backlog es deliberadamente de planificación; no forma parte de la implementación de Fase 3A.

### Studio
- Implementar API tipada con validación de schema, timeout, cancelación y DTO versionados.
- Implementar sesiones de captura, selección de interfaz, permisos, estado, start/stop idempotente y métricas.
- Implementar flows con paginación por cursor del servidor; virtualización UI no sustituye paginación backend.
- Implementar event stream versionado con sequence numbers, gaps, reconnect, backpressure y slow-client policy.
- Crear separación inviolable Demo/Live. Live no debe mostrar fixtures aunque la API falle.
- Añadir estados loading/empty/error/offline/stale/permission denied y E2E contra backend real.
- Validar teclado, foco, lectores de pantalla, reduced motion, responsive y rendimiento en dataset declarado.

### Bundle y dependencias
- La documentación previa cita un chunk Vite de 919.10 kB (268.21 kB gzip) como observación histórica. No se recalculó en esta auditoría; no tratarlo como medición actual.
- Obtener bundle analyzer actualizado en CI, separar rutas mediante lazy loading solo donde la medición lo justifique y verificar regresiones.
- Revisar Recharts, dependencias, esbuild postinstall y lockfile con evidencia de compatibilidad/seguridad antes de cambiar versiones o scripts.
- Añadir budgets de bundle con baseline medido y criterio de excepción explícito.

### Distribución y operaciones
- Paquetes por SO/arquitectura, dependencias nativas y driver documentados.
- SBOM, licencia de dependencias, hashes, firma, provenance y canal de actualización.
- Instalación limpia, upgrade, uninstall, rollback y recuperación ante interrupción.
- Logs estructurados, redacción de datos sensibles, diagnósticos exportables y política de retención.
- Matriz de compatibilidad real para Windows/Linux/macOS; no anunciar soporte macOS de captura mientras exista solo stub.

---

## 10. Contabilidad y veredicto

### 10.1 Alcance realizado

- [x] Confirmado PR #13 merged y SHA canónico nuevo.
- [x] Confirmado CI push a main, run #251, 8/8 PASS.
- [x] Inspeccionado árbol recursivo del merge commit.
- [x] Inspeccionados CMake, workflow CI, ABI, decoder/engine, adapters de captura, BufferPool, checksum, ICMP, IP reassembly, Rust FFI/parsers, .NET, Studio, tests y documentación de estado.
- [x] Reconciliadas las afirmaciones contra el SHA actual.
- [x] Separados gaps confirmados, riesgos por reproducir y defectos reproducibles.
- [x] Creada rama de auditoría desde el SHA exacto de main.
- [x] Este entregable es documental; no se modificó código fuente ni workflow.

### 10.2 No ejecutado / no demostrado

- [ ] Build local en host del propietario.
- [ ] CTest local y pruebas físicas de NIC.
- [ ] Captura Linux con permisos/capacidades reales bajo carga.
- [ ] NDISAPI/WinpkFilter en Windows con driver instalado.
- [ ] TCP reassembly / Flow Manager.
- [ ] Integración IP reassembly en decoder.
- [ ] HTTP/TLS sobre streams reconstruidos.
- [ ] ASan/UBSan/TSan.
- [ ] Fuzzing/corpus.
- [ ] Benchmarks/soak.
- [ ] API/WS y Studio Live E2E.
- [ ] Paquetización, SBOM, firma/provenance y rollback.
- [ ] Aceptación explícita del propietario.

### 10.3 Veredicto

**FUNDACIÓN DE INGENIERÍA: PARCIALMENTE VERIFICADA.** El repositorio tiene ABI C, engine/decoder, leaf components, parsers Rust, CLI .NET, UI Studio y CI multi-plataforma configurada. Los runs #250 y #251 acreditan 8/8 jobs PASS en GitHub Actions.

**MOTOR NATIVO COMO PIPELINE DE INSPECCIÓN: NO ACEPTADO.** IP reassembly está aislado; TCP reassembly y Flow Manager no están implementados; los parsers L7 reciben payload por paquete; captura física Linux/Windows no está validada; checksum e ICMP no están integrados en el pipeline.

**PRODUCTO INTEGRAL: NO-GO / NOT ACCEPTED.** No hay evidencia suficiente para declarar preparación de producción, seguridad, rendimiento, soporte físico multiplataforma ni aceptación del propietario.

**Criterio de cierre de Fase 3A:** este documento puede someterse a revisión como artefacto documental. No autoriza merge automático ni aceptación técnica del Hito 1. PR de esta fase debe permanecer abierto y no mergearse; esperar CI y revisión/aprobación humana conforme al proceso vigente.


## Addendum — CAP-001 direction filtering (2027-01-02)

This PR implements the direction-filter configuration and Linux behavior separately from TPACKET_V3 metadata validation.

- The public capture config appends an optional direction field; the legacy struct size preserves the incoming-only default.
- Linux incoming-only prefers PACKET_IGNORE_OUTGOING; ENOPROTOOPT is non-fatal, logged, and triggers cBPF fallback. If fallback also fails, capture stats expose ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED.
- Other PACKET_IGNORE_OUTGOING errors fail setup. Outgoing-only uses a cBPF packet-type filter; BOTH installs no direction filter.
- Windows rejects explicit direction flags as UNSUPPORTED until equivalent behavior exists.
- Unit tests cover INCOMING/OUTGOING/BOTH parsing, legacy/intermediate struct sizes, unsupported-option fallback policy and fatal non-ENOPROTOOPT errors. CMake adds the cross-platform `argos_capture_config_tests` target.

**Merge and CI evidence:** PR #19 is MERGED; PR #21 is MERGED. CAP-001 PR run #266/post-merge #267 and CAP-002 PR run #270/post-merge #271 completed 8/8 PASS. CTest totals remain 6/6 on Windows/macOS and 7/7 on Ubuntu. CAP-002 now validates all packet metadata before delivery, counts malformed blocks, rate-limits warnings and returns TP_STATUS_KERNEL. **Evidence boundary:** source/build/unit evidence only, not physical Linux capture or live ring fault injection. CAP-001/002 remain NOT ACCEPTED until Linux host/NIC validation. CAP-003 lifecycle remains open.


## Addendum — CAP-002 TPACKET_V3 malformed-block accounting (2027-01-02)

This change validates every packet descriptor in a user-owned block before delivering any packet from that block. If block or packet metadata is malformed, the entire block is rejected, the malformed-block counter is incremented, a rate-limited warning is emitted, and TP_STATUS_KERNEL is restored before the processing path returns.

The C ABI appends `malformed_blocks` to `argos_capture_stats`. The exact legacy struct size remains accepted; intermediate sizes are rejected; the appended counter is written only when the caller supplies the full new size. Windows reports zero for this Linux-specific counter while preserving legacy stats callers.

Tests cover malformed block metadata, packet offset overflow, counter increment and return of the block to the kernel. This is synthetic metadata evidence only; physical AF_PACKET ring fault injection and NIC validation remain NOT VERIFIED.


## Addendum — CAP-002 merge evidence (2027-01-02)

PR #21 is MERGED. PR run #270 (ID 53249647480) and post-merge main run #271 (ID 53249799096) completed 8/8 PASS. Ubuntu CTest passed 7/7, including malformed-block rejection, offset overflow, counter increment and block release; Windows/macOS passed 6/6, including ABI layout assertions. Physical ring fault injection remains NOT VERIFIED.


## Addendum — ARG-018 sanitizer and fuzz CI (2027-01-02)

PR #23 is MERGED. Required CI PR run #274 (ID 53250783380) and post-merge main run #275 (ID 53251002281) completed 8/8 PASS. ASan+UBSan and TSan jobs in run 53250783441 both passed 7/7 CTest without sanitizer reports in reviewed logs. Fuzz run 53250783473 completed 1,000 iterations each for HTTP/1, DNS and TLS ClientHello with no crash. These workflows are non-blocking; local HP OMEN L6 and sustained fuzzing remain NOT RUN.
