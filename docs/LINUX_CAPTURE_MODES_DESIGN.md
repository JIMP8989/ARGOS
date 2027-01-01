# ARGOS — Diseño de modos de captura Linux (ARG-006)

**Estado:** DISEÑO PROPUESTO · **Código:** NOT IMPLEMENTED · **Tests:** NOT IMPLEMENTED / NOT RUN  
**Backend:** AF_PACKET / TPACKET_V3.  
**Default:** incoming only, sin modo promiscuo, preservado.

## 1. Estado actual observado en main

El backend crea un socket AF_PACKET/SOCK_RAW con ETH_P_ALL, configura TPACKET_V3 y enlaza a la interfaz. Después de bind intenta establecer PACKET_IGNORE_OUTGOING=1 bajo un ifdef, pero ignora el resultado de setsockopt. Por tanto, el comportamiento pretendido es excluir outgoing, pero la garantía real depende de que el macro exista en headers y de que el kernel acepte la opción. No debe describirse como garantía universal hasta corregir el manejo de errores/fallback.

No activa PACKET_MR_PROMISC. La configuración pública argos_capture_config no contiene actualmente selector de dirección ni promiscuous flag.

## 2. Contrato de API propuesto

Añadir al final de argos_capture_config un uint32_t capture_flags, preservando los campos existentes y su orden. Interpretar el nuevo campo únicamente cuando struct_size alcance el final del nuevo campo.

Flags:
- ARGOS_CAPTURE_FLAG_INCOMING = 0x00000001
- ARGOS_CAPTURE_FLAG_OUTGOING = 0x00000002
- ARGOS_CAPTURE_FLAG_PROMISCUOUS = 0x00000004
- ARGOS_CAPTURE_FLAG_DIRECTION_MASK = INCOMING | OUTGOING

Semántica:
- capture_flags == 0: default histórico incoming only, no promiscuous.
- INCOMING: solo incoming.
- OUTGOING: solo outgoing.
- INCOMING | OUTGOING: ambos sentidos.
- PROMISCUOUS puede combinarse con cualquiera de las direcciones.
- Bits desconocidos: INVALID_ARGUMENT.
- No añadir un modo ambiguo "default both".

Compatibilidad ABI:
- Mantener struct_size como mecanismo de versionado gradual.
- Aceptar estructuras antiguas cuyo tamaño llegue hasta el último campo anterior a capture_flags; tratarlas como flags=0.
- Leer capture_flags solo si struct_size >= offsetof(argos_capture_config, capture_flags) + sizeof(capture_flags).
- No leer memoria más allá de struct_size.
- No cambiar ARGOS_ABI_VERSION por añadir un campo final opcional, siempre que todas las funciones validen correctamente tamaños antiguos y nuevos.
- Tests deben comprobar tamaño antiguo, tamaño nuevo, tamaño intermedio inválido y bits desconocidos.
- No cambiar tamaños ni semántica de argos_engine_config.

Compatibilidad por plataforma:
- Linux implementará los flags.
- Windows NDISAPI actualmente configura LISTEN para ambos sentidos. Hasta implementar semántica equivalente, cualquier flag explícito distinto de default debe devolver UNSUPPORTED, no ignorarse.
- Stub mantiene UNSUPPORTED.
- No anunciar soporte cross-platform por compartir la estructura.

## 3. Implementación de dirección en AF_PACKET

### 3.1 Incoming only (default)

Preferir el filtro kernel que descarta PACKET_OUTGOING y conservar PACKET_IGNORE_OUTGOING=1 como optimización cuando esté disponible. La implementación debe comprobar cada setsockopt; no ignorar silenciosamente errores que cambien la semántica.

Fallback: socket filter classic BPF que carga el ancillary field SKF_AD_PKTTYPE y descarta PACKET_OUTGOING. Si el filtro no puede adjuntarse, la apertura debe fallar con estado explícito; nunca continuar afirmando incoming-only cuando en realidad recibe ambos sentidos.

### 3.2 Outgoing only

Usar un classic socket filter que acepte únicamente PACKET_OUTGOING, consultando el ancillary packet type SKF_AD_PKTTYPE. No inferir dirección mediante MAC origen/destino: eso falla con bridge, VLAN, virtual interfaces y direcciones localmente administradas.

No usar PACKET_IGNORE_OUTGOING=1 en este modo. La validez del filtro debe probarse en kernels soportados y con tráfico loopback y de interfaz física.

### 3.3 Both

No establecer PACKET_IGNORE_OUTGOING y no adjuntar filtro de dirección. Debe incluir incoming y outgoing observables por AF_PACKET en esa interfaz.

### 3.4 Promiscuous

Usar packet_mreq con mr_ifindex y mr_type=PACKET_MR_PROMISC mediante setsockopt(SOL_PACKET, PACKET_ADD_MEMBERSHIP). El socket debe mantener la membresía durante toda la captura; al cerrar el socket el kernel libera la membresía. Si la operación falla por permisos, devolver PERMISSION_DENIED; otros errores deben conservar errno para diagnóstico.

El modo promiscuo es opt-in y requiere privilegios de captura (CAP_NET_RAW en el contexto de usuario correspondiente). No modificar flags globales de interfaz mediante ioctl: la membresía por socket limita el alcance y simplifica la liberación.

## 4. Orden de configuración y rollback

Orden propuesto:
1. Validar config.struct_size y flags antes de abrir recursos.
2. Resolver ifindex y crear socket AF_PACKET.
3. Configurar PACKET_VERSION y RX_RING.
4. Bind a interfaz.
5. Aplicar selector de dirección (PACKET_IGNORE_OUTGOING y/o socket BPF).
6. Aplicar membresía promiscuous si se solicitó.
7. mmap del ring y crear worker solo después de completar opciones.
8. En cualquier error, liberar ring/socket/membresía en orden inverso; no publicar out_capture.
9. Al stop, señalizar, join worker, desmontar ring y cerrar socket.

El estado interno debe registrar qué opciones se aplicaron para poder revertirlas si una fase posterior falla. No crear el worker antes de que filtros y membership estén configurados.

## 5. Diseño de parseo y tests unitarios

Separar la validación pura de flags de syscalls. La función de parseo debe producir una estructura normalizada:
- direction = INCOMING / OUTGOING / BOTH;
- promiscuous = bool;
- valid = bool / status.

Casos obligatorios:
1. flags=0 → INCOMING, promiscuous=false.
2. INCOMING → INCOMING.
3. OUTGOING → OUTGOING.
4. INCOMING|OUTGOING → BOTH.
5. PROMISCUOUS → INCOMING + promiscuous=true.
6. OUTGOING|PROMISCUOUS → OUTGOING + promiscuous=true.
7. INCOMING|OUTGOING|PROMISCUOUS → BOTH + promiscuous=true.
8. unknown bit → INVALID_ARGUMENT.
9. struct_size antiguo → default incoming.
10. struct_size truncado antes del último campo antiguo → INVALID_ARGUMENT.
11. struct_size intermedio que no contiene entero completo de flags → INVALID_ARGUMENT o tratar como versión antigua solo si coincide exactamente con tamaño antiguo; fijar una sola regla y testearla.

Los tests no deben abrir sockets ni requerir CAP_NET_RAW. La prueba de syscalls/filtros se separa en integración Linux con namespace/interfaz de laboratorio.

## 6. Matriz de aceptación

| Configuración | Incoming esperado | Outgoing esperado | OTHERHOST | Promiscuous |
|---|---|---|---|---|
| Default/0 | Sí, según visibilidad normal de NIC | No | No | No |
| INCOMING | Sí | No | No | No |
| OUTGOING | No | Sí | No | No |
| BOTH | Sí | Sí | No | No |
| INCOMING + PROMISCUOUS | Sí | No | Sí | Sí |
| OUTGOING + PROMISCUOUS | No | Sí | Sí, si paquete recibido por interfaz | Sí |
| BOTH + PROMISCUOUS | Sí | Sí | Sí | Sí |

"Incoming" no significa todo el tráfico de la red: sin promiscuous, la NIC normalmente entrega tráfico dirigido a sí misma, broadcast y multicast suscrito. OTHERHOST requiere recepción promiscua y depende de NIC/driver/topología.

## 7. Validación física de Linux

La validación física debe realizarse en una máquina Linux nativa o VM con soporte AF_PACKET. WSL2 puede tener restricciones de interfaces/topología y no debe tratarse como equivalente a una NIC física sin verificar.

Matriz mínima:
- tráfico entrante dirigido al host;
- tráfico saliente generado por el host;
- loopback;
- tráfico OTHERHOST en segmento controlado con segunda máquina;
- cada combinación de dirección/promiscuous;
- permiso denegado y opción de kernel no soportada;
- stop bajo carga y liberación de PACKET_MR_PROMISC.

Registrar kernel, driver, interfaz, CAP_NET_RAW, comandos de generación, contadores de paquetes/drops y PCAP independiente de referencia. No ejecutar pruebas promiscuas en redes ajenas o sin autorización.

## 8. Criterios de aceptación de implementación

- [ ] Parser puro de flags pasa todos los casos de sección 5.
- [ ] Compatibilidad struct_size antiguo/nuevo probada sin lectura fuera de límites.
- [ ] BPF outgoing-only acepta PACKET_OUTGOING y descarta otros packet types.
- [ ] BPF incoming-only descarta PACKET_OUTGOING; fallback cuando PACKET_IGNORE_OUTGOING no existe.
- [ ] BOTH no descarta ninguno de los dos sentidos.
- [ ] PACKET_MR_PROMISC se aplica solo bajo opt-in y se libera al cerrar socket.
- [ ] Errores de setsockopt no se ignoran; errno y estado ABI son trazables.
- [ ] Tests no requieren privilegios; integración Linux documenta privilegios.
- [ ] Defaults permanecen incoming-only, no-promiscuous.
- [ ] Windows/stub no ignoran silenciosamente flags no soportados.

## 9. Referencias técnicas

- Linux packet(7): packet types PACKET_HOST/PACKET_OTHERHOST/PACKET_OUTGOING, PACKET_ADD_MEMBERSHIP, PACKET_DROP_MEMBERSHIP y PACKET_MR_PROMISC: https://man7.org/linux/man-pages/man7/packet.7.html
- Linux socket(7): SO_ATTACH_FILTER y SO_ATTACH_BPF para filtros de socket: https://man7.org/linux/man-pages/man7/socket.7.html
- Linux kernel UAPI linux/filter.h: SKF_AD_PKTTYPE ancillary field: https://github.com/torvalds/linux/blob/master/include/uapi/linux/filter.h
- Linux kernel net/core/filter.c: conversión/lectura del ancillary SKF_AD_PKTTYPE: https://github.com/torvalds/linux/blob/master/net/core/filter.c

## 10. Estado explícito

- Diseño: DOCUMENTADO.
- Flags API: NOT IMPLEMENTED.
- Parser unitario: NOT IMPLEMENTED / NOT RUN.
- BPF filters: NOT IMPLEMENTED / NOT RUN.
- Promiscuous membership: NOT IMPLEMENTED / NOT RUN.
- Captura física: NOT RUN.
- Default actual: intento de incoming-only mediante PACKET_IGNORE_OUTGOING=1, sin comprobar el retorno de setsockopt; no promiscuous.
