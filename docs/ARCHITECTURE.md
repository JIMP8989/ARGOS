# Arquitectura de ARGOS y límites de implementación

**Base observada:** `main@923337f9428cdf5681f09e12aebcec66332ba2ca`.

## 1. Límite del producto

ARGOS es un motor escalonado de inspección de paquetes y protocolos. Actualmente no es IDS/IPS, editor de paquetes, proxy MITM, reemplazo de Wireshark ni appliance de producción. El entregable vigente es una base multi-lenguaje con backend Linux, decodificador nativo, parsers Rust acotados, ABI C versionada, CLI .NET y Studio de demostración.

## 2. Arquitectura actual y objetivo

```text
Interfaz de red
  ├─ Linux AF_PACKET / TPACKET_V3 (implementado)
  ├─ Windows NDISAPI (opcional, no validado)
  └─ macOS stub no compatible
       |
       v
Adaptador de captura C11
       | bytes prestados durante callback
       v
Decodificador C++20
  Ethernet -> VLAN -> IPv4 / extensiones IPv6 -> metadatos TCP/UDP
       |
       +-- actual: contadores + parsers Rust packet-level
       |
       +-- planificado: adapter IP -> reassembler IP
                         -> Flow Manager TCP -> reensamblado TCP
                         -> registro Rust de protocolos sobre streams
       |
       v
ABI C pública versionada
       |
       v
CLI .NET 8 (implementada)
       +-- servicio/sesiones/API planificados
             REST + WebSocket acotado + almacenamiento/exportación
                    |
                    v
ARGOS Studio (fixtures DEMO/SIMULATED)
```

## 3. Responsabilidades por lenguaje

| Lenguaje | Responsabilidad | Frontera |
|---|---|---|
| C11 | Adaptadores de captura OS y ring de paquetes | ABI C y hooks privados |
| C++20 | Decodificador, contadores, pool, checksum, ICMP y módulo IP reassembly | ABI pública y FFI Rust privada |
| Rust | Parsers HTTP/1, primera pregunta DNS y TLS ClientHello/SNI | Estructuras FFI internas |
| C#/.NET 8 | CLI, diagnóstico y orquestación de lifecycle nativo | P/Invoke a ABI C |
| TypeScript/React | Interfaz de observabilidad | API HTTP/WebSocket futura |

No cruzar la ABI pública con tipos STL, asignaciones Rust, objetos .NET o valores TypeScript.

## 4. Matriz de plataforma

| Plataforma | Ruta de captura | Estado |
|---|---|---|
| Linux | AF_PACKET, TPACKET_V3, PACKET_RX_RING, mmap, poll | Fuente implementada; hardware/drop/stress pendientes |
| Windows | Adaptador C NDISAPI opcional | Requiere Common.h, import library y WinpkFilter instalado; no validado |
| macOS | Stub C | Compilación/orquestación; sin captura en vivo |

## 5. Decodificador nativo

El engine C++20 procesa Ethernet II, hasta dos etiquetas VLAN (802.1Q/802.1ad/0x9100), metadatos IPv4, un conjunto acotado de extensiones IPv6 y cabeceras/puertos TCP/UDP. Rechaza entradas truncadas, malformadas o que exceden límites con estados explícitos.

Reconoce metadata de fragmentos. Los fragmentos no iniciales no se presentan falsamente como cabeceras de transporte. El decoder no invoca el reassembler IP aislado ni reconstruye streams TCP. Checksum e ICMP también son módulos hoja, no conectados a la ruta en vivo.

## 6. Reensamblado IP y TCP

El módulo `argos_ip_reassembly` mantiene un pool acotado de payloads fragmentables y rangos. Valida alineación/longitud, longitud final, overlaps, presupuesto y expiración. Al completar transfiere un handle BufferPool; no reconstruye cabecera IP. IPv6 debe descartar datagramas con overlap según RFC 8200.

TCP reassembly y Flow Manager son solo diseño. Antes de codificar: identidad de flujo bidireccional, generaciones, aritmética serial, SYN/FIN, retransmisiones, overlap, gaps, límites y eviction. Ver [diseño TCP](TCP_REASSEMBLY_DESIGN.md).

## 7. Capa de protocolos Rust

Rust se construye como rlib y biblioteca estática. Parsers actuales:
- HTTP/1: bloque de cabeceras de petición, slices prestados y límites de bytes/cabeceras.
- DNS: primera pregunta, recorrido acotado de punteros de compresión.
- TLS ClientHello: SNI cuando el mensaje completo está en un registro y payload TCP.

El engine invoca parsers desde payloads TCP/UDP packet-level. No hay reensamblado de streams ni descifrado TLS; mensajes segmentados no se procesan íntegramente.

## 8. ABI pública y ciclo de vida

Contrato público: `include/argos/argos_abi.h`, ABI `0x00020000`. Las estructuras usan `struct_size`; los handles opacos se crean/destruyen en nativo. Los bytes del callback se prestan hasta que este retorna.

El engine mantiene referencias de capturas activas. `argos_engine_try_destroy` informa BUSY mientras existan referencias; detener capturas antes de destruir el engine. El contrato inspeccionado no sustituye pruebas de carreras en todos los backends.

## 9. Control plane y Studio

.NET ofrece CLI P/Invoke para self-test, doctor, interfaces y estadísticas de captura. REST, WebSocket, sesiones persistentes, colas acotadas, almacenamiento, exportación y Windows Service no están implementados.

Studio importa telemetría/flows/events desde `src/lib/mock.ts`. `src/lib/api.ts` solo consulta una URL `/health`. Por tanto, los valores del dashboard son simulados aunque el endpoint responda. Nunca etiquetarlos como métricas LIVE.

## 10. Extensión futura: fuentes multi-dominio

La expansión Wi-Fi/Bluetooth/Web se modela como adaptadores independientes, no como capacidades actuales. Cada evento debe indicar fuente, backend, modo (conectado/monitor/host-side/OTA/proxy/CDP), nivel de cifrado, permisos y calidad. Ver [alcance](EXPANSION_ALCANCE_WIFI_BLUETOOTH_WEB.md) y diseños Wi-Fi, Bluetooth y Web.

## 11. Principios de integración

1. El callback de captura realiza trabajo síncrono acotado; el trabajo async copia a memoria propia acotada.
2. Cada buffer/lease tiene propietario y ruta de liberación únicos.
3. Reloj monotónico para expiración; UTC para presentación/eventos.
4. Todos los recursos tienen límites finitos y contadores observables.
5. Parsers consumen streams reconstruidos solo después de aceptar TCP reassembly.
6. API ligada a loopback por defecto; acceso remoto requiere authn/authz.
7. DEMO y LIVE son modos separados.
8. CI, hardware, benchmarks y release son gates independientes.
9. No instalar drivers, certificados o proxies sin consentimiento explícito.

## 12. Referencias

- [RFC 9293 — TCP](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8200 — IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 1071 — checksum Internet](https://www.rfc-editor.org/rfc/rfc1071)
- [Linux PACKET_MMAP](https://docs.kernel.org/networking/packet_mmap.html)
- [Instalación de drivers NDIS](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation)

## Estado de aceptación

Main observado `923337f9428cdf5681f09e12aebcec66332ba2ca`; CI #277 8/8 PASS. Captura Linux física no aceptada; Windows NDISAPI no verificado; reensamblado IP aislado; TCP/Flow Manager, API/WS y Studio LIVE no implementados.
