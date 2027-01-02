# ARGOS — complemento vigente del catálogo de implementación

**Corte de evidencia:** 2027-01-02 UTC, según metadatos de GitHub.  
**Main:** `923337f9428cdf5681f09e12aebcec66332ba2ca`.  
**CI vigente:** [run #277](https://github.com/JIMP8989/ARGOS/actions/runs/53251519130), completed/success, 8/8.

Este complemento actualiza el estado de captura y de la expansión. El catálogo histórico `IMPLEMENTATION_CATALOG.md` se conserva sin reescribir en esta PR; este archivo es el complemento operativo.

## 1. Captura actual

| Capacidad | Implementación | Evidencia | Aceptación |
|---|---|---|---|
| Linux dirección CAP-001 | INCOMING/OUTGOING/BOTH; PACKET_IGNORE_OUTGOING y fallback cBPF; estado degradado | PR #19, CI #266, post-merge #267 | Código/CI implementados; NIC física NOT VERIFIED |
| TPACKET_V3 CAP-002 | Prevalidación de bloque, contador malformado, warning limitado y release TP_STATUS_KERNEL | PR #21, CI #270, post-merge #271 | Código/CI implementados; fault injection física NOT VERIFIED |
| Windows NDISAPI | Adaptador opcional; CI por defecto compila stub | CI Native Windows | NOT VERIFIED; requiere SDK/driver/hardware |
| macOS | Stub | Build macOS | Captura en vivo UNSUPPORTED |

## 2. Pruebas y evidencia

- Seis ejecutables CTest comunes; Ubuntu añade `argos_tpacket3_tests` (7 en Linux).
- Pruebas sintéticas cubren política de dirección/ABI, fallback de opción no soportada, metadata TPACKET malformada, overflow de offsets, contador y release.
- Run #277 sobre main actual completó 8/8 jobs.
- ASan+UBSan y TSan: CTest 7/7 cada uno en runner Ubuntu, según run 53250783441.
- Fuzz smoke HTTP/1, DNS y TLS ClientHello: 1.000 iteraciones cada uno, según run 53250783473.
- Lo anterior no acredita captura física, stress de ring, fuzz sostenido ni aceptación local.

## 3. Subsistemas fuera del alcance implementado

| ID | Capacidad | Estado | Hardware/dependencia mínima | Gate futuro |
|---|---|---|---|---|
| WIFI-001 | Captura IP de interfaz Wi-Fi conectada | NOT IMPLEMENTED | NIC Wi-Fi + backend de SO | Captura real, dirección, drops, permisos |
| WIFI-002 | Monitor 802.11/Radiotap | DESIGN PHASE | Radio/driver con monitor probado; USB candidato | Tramas management/control/data y canal verificados |
| WIFI-003 | Channel hopping y bandas 2.4/5/6 GHz | NOT IMPLEMENTED | Radio compatible y dominio regulatorio | Canal/frecuencia y pérdida documentados |
| BT-001 | Inspección Bluetooth host-side | NOT IMPLEMENTED | Adaptador Bluetooth integrado + APIs OS | Descubrimiento/eventos expuestos y permisos |
| BT-002 | BLE OTA | DESIGN PHASE | nRF52840 u otro sniffer BLE compatible | Captura física advertising/conexión |
| BT-003 | Bluetooth Classic OTA | NOT IMPLEMENTED | Hardware dedicado compatible; Ubertooth parcial | Matriz de perfiles/limitaciones probada |
| WEB-001 | Captura de paquetes web | NOT IMPLEMENTED | Npcap o backend compatible | Paquetes, DNS y procedencia |
| WEB-002 | HTTP(S) descifrado autorizado | DESIGN PHASE | Proxy autorizado o CDP instrumentado | CA/consentimiento, redacción y retención |
| WEB-003 | TLS metadata y QUIC/HTTP3 | NOT IMPLEMENTED | Parser de streams/TLS/QUIC | Segmentación, ECH y QUIC documentados |
| OMEN-001 | Inventario real de hardware | NOT IMPLEMENTED como script ARGOS | PowerShell integrado | Reporte parseable de NIC/BT/driver |
| OMEN-002 | Validación física de adaptadores | NOT RUN | Hardware y drivers identificados | Logs físicos ligados a SO/driver |

Los estados DESIGN PHASE no significan que exista código. No sumar puntos a avance funcional por documentación.

## 4. Gates de producto no modificados

- Índice funcional ponderado: 28 % provisional, sin recálculo en esta PR.
- HP OMEN L0–L7: NOT RUN.
- CAP-001/002: fuente y CI implementadas; aceptación física pendiente.
- CAP-003 lifecycle, CAP-004 drop counters, TCP reassembly, Flow Manager, API/WS y Studio LIVE: pendientes.
- Windows CI usa stub, no NDISAPI.
- Wi-Fi, Bluetooth y Web Sniffer: diseño/alcance solamente.
- Producto NO-GO / NOT ACCEPTED; beta NOT READY.

## 5. Seguridad

Captura inalámbrica solo en redes/dispositivos propios o con autorización. No descifrar WPA2/WPA3 automáticamente. TLS solo se intercepta con consentimiento explícito y configuración deliberada del cliente. No instalar CA raíz, proxy, driver o firmware silenciosamente. Payloads, cookies, tokens, credenciales e identificadores personales deben estar desactivados o redactados por defecto.
