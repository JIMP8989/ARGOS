# ARGOS — Diseño de TCP stream reassembly (ARG-003)

**Estado:** DISEÑO PROPUESTO · **Implementación:** NOT IMPLEMENTED · **Integración:** NOT IMPLEMENTED  
**Dependencia arquitectónica:** ARG-004 Flow Manager.  
**Alcance:** diseño normativo para una implementación posterior. Este documento no declara código funcional ni pruebas ejecutadas.

## 1. Objetivos y no objetivos

Reconstruir, de forma acotada y determinista, los flujos TCP de ambas direcciones. Tolerar reordenamiento y retransmisiones; detectar solapamientos; imponer límites de memoria y tiempo; descartar datos ambiguos de forma conservadora.

Fuera de alcance: captura, decodificación IP, IP reassembly, negociación TCP completa, retransmisión activa, terminación de conexiones, descifrado TLS, normalización específica de aplicaciones y persistencia.

## 2. FlowKey y dirección

### 2.1 Clave canónica

Identidad de conexión: 5-tupla formada por familia IP (4/6), dirección origen y destino (16 bytes), puerto origen/destino y protocolo TCP.

La clave de conexión es bidireccional y canónica: comparar endpoints como pares (address[16], port), ordenarlos lexicográficamente y almacenar endpoint_low y endpoint_high. No crear dos conexiones para el tráfico inverso.

Cada conexión contiene dos DirectionState independientes: LOW_TO_HIGH y HIGH_TO_LOW. La dirección de cada segmento se determina comparando su endpoint emisor con los dos endpoints de la clave. Esto evita duplicar el estado de conexión y conserva el sentido necesario para parsers L7.

IPv4 se representa internamente como IPv4-mapped IPv6 en los últimos cuatro bytes, pero la familia se conserva como parte explícita de la clave para evitar colisiones accidentales con IPv6. No comparar direcciones en formato textual ni resolver DNS para formar claves.

### 2.2 Casos borde

- IPv4 e IPv6 no colisionan.
- Mismos hosts con puertos invertidos producen la misma clave.
- Mismo host y mismo puerto en ambos extremos: admitir solo con dirección resoluble; si es ambiguo, no entregar el segmento a L7.
- IPv4-mapped IPv6 no se normaliza a IPv4 sin comprobar familia.
- Protocolo distinto no comparte clave.

## 3. Máquina de estados TCP

| Estado | Evento | Siguiente estado | Acción |
|---|---|---|---|
| NONE | SYN inicial | SYN_SENT | Guardar ISN, iniciador y timestamp monotónico |
| SYN_SENT | SYN+ACK válido inverso | SYN_RECEIVED | Guardar ISN del responder y ACK esperado |
| SYN_RECEIVED | ACK válido del iniciador | ESTABLISHED | Inicializar next_seq por dirección |
| SYN_SENT/SYN_RECEIVED | Datos sin handshake observado | MIDSTREAM | Marcar handshake incompleto; no asumir contexto confiable |
| ESTABLISHED | Payload válido | ESTABLISHED | Insertar bytes en reassembly direccional |
| ESTABLISHED | FIN en un sentido | FIN_WAIT | FIN consume un número de secuencia |
| FIN_WAIT | FIN opuesto y ACKs correspondientes | CLOSING | Ambos sentidos cerrados localmente |
| CLOSING | ACK final o timeout corto | CLOSED | Drenar consumidores y liberar buffers |
| Cualquier estado activo | RST | CLOSED | Marcar reset y descartar intervalos pendientes |
| Cualquier estado | Timeout o violación fatal | EXPIRED | Cerrar, liberar y registrar motivo |

SYN retransmitido no crea otra conexión. SYN con ISN distinto para la misma clave se trata como nueva generación solo después de cerrar/expirar la anterior. Un 4-tuple reutilizado no debe confundirse con la misma conexión: cada entrada conserva generación interna y timestamps.

### 3.1 Datos mínimos

Por dirección: ISN, next_seq, acknowledged_seq, ventana anunciada, fin de secuencia, FIN visto/confirmado, RST, intervalos pendientes, bytes contiguos y presupuesto consumido.

Por conexión: estado, generación, timestamps monotónicos de actividad/progreso, handshake observado/incompleto, calidad de captura, estado tainted y motivo de cierre.

Comparar secuencias con serial arithmetic módulo 2^32. La ventana efectiva debe ser menor que 2^31. SYN y FIN consumen espacio de secuencia aunque no aporten payload.

## 4. Retransmisiones, reordenamiento y solapamientos

Convertir cada segmento en intervalo semiabierto [seq_payload_start, seq_payload_end), descontando SYN y validando overflow antes de reservar memoria.

- Retransmisión idéntica totalmente cubierta por bytes almacenados: deduplicar; no duplicar entrega ni bytes únicos.
- Segmento fuera de orden sin solapamiento: guardar como intervalo pendiente acotado.
- Extensión parcial con bytes coincidentes: fusionar intervalos y entregar únicamente el prefijo contiguo.
- Solapamiento con bytes diferentes: aplicar la política de la sección 5.
- Segmento fuera de ventana o ambiguo en serial arithmetic: descartar y contar.
- Entregar al consumidor solo el prefijo contiguo desde next_seq; avanzar next_seq una sola vez.

Contadores internos mínimos: bytes_observed, bytes_unique, bytes_delivered, retransmissions, overlap_identical, overlap_conflict, out_of_window y resource_drops. La retransmisión se determina por espacio de secuencia, no solo por igualdad de payload.

## 5. Política de solapamiento conflictivo

**Recomendación: FIRST_WINS por conexión/dirección, con cierre conservador opcional ante conflicto.**

FIRST_WINS es determinista y evita que segmentos posteriores reescriban bytes ya entregados a L7. LAST_WINS puede hacer que observadores distintos reconstruyan contenidos distintos según el orden de llegada y facilitar evasión entre sensores. FIRST_WINS tampoco garantiza coincidir con el endpoint destino; por ello todo conflicto debe registrarse.

Reglas:
1. Bytes ya entregados son inmutables.
2. Para bytes almacenados aún no entregados, conservar el primer byte observado.
3. Si el conflicto toca bytes ya entregados, incrementar contador y marcar stream_tainted.
4. Modo estricto: cerrar el flujo L7 ante cualquier conflicto; recomendado para inspección de alta integridad.
5. No soportar LAST_WINS en la primera versión.
6. El parser L7 recibe el indicador tainted y no debe emitir conclusión de contenido íntegro.

## 6. Expiración y límites

Los valores siguientes son propuesta inicial, no límites ya implementados ni validados. Deben confirmarse con benchmarks.

| Recurso | Propuesta inicial | Motivo |
|---|---:|---|
| Conexiones activas | 4,096 | Límite global inicial |
| Intervalos por dirección | 128 | Evitar fragmentación adversaria |
| Bytes pendientes por dirección | 1 MiB | Limitar retención |
| Bytes pendientes por conexión | 2 MiB | Límite agregado |
| Presupuesto TCP global | 64 MiB | Referencia al presupuesto IP reassembly |
| SYN_SENT/SYN_RECEIVED | 30 s | Handshake incompleto |
| ESTABLISHED inactivo | 300 s | Sesiones silenciosas |
| FIN_WAIT/CLOSING | 30 s | Cierre incompleto |
| MIDSTREAM | 60 s | Flujo sin handshake observado |
| CLOSED retenido | 2 s | Drenar eventos y evitar recreación inmediata |

El IP reassembly existente sirve de referencia: 256 contextos, 128 fragmentos, 60 s y 64 MiB. No trasladar esos valores ciegamente: TCP requiere límites por conexión, dirección y presupuesto global.

Usar reloj monotónico para expiración, nunca UTC wall-clock. Validar overflow en toda suma de tamaños y secuencias.

## 7. Backpressure

Al alcanzar cualquier límite:
1. Rechazar el nuevo intervalo sin bloquear el hilo de captura.
2. Incrementar contador específico y emitir diagnóstico agregado rate-limited.
3. Expirar primero conexiones CLOSED retenidas.
4. Después expirar SYN incompletos y MIDSTREAM más antiguos.
5. No expulsar silenciosamente conexiones ESTABLISHED con datos ya entregados.
6. Si no hay capacidad, descartar el nuevo flujo/segmento y marcar pérdida de visibilidad.
7. La cola hacia L7 también debe ser bounded; consumidor lento nunca bloquea indefinidamente la captura.

No asignar memoria usando longitudes declaradas sin validar presupuesto restante.

## 8. Interacción con ARG-004 Flow Manager

**Flow Manager posee la conexión y su ciclo de vida. TCP Reassembler posee solo estado de secuencia e intervalos de bytes por dirección.**

Contrato:
- Flow Manager calcula/busca FlowKey, aplica límite de conexiones y crea TcpReassemblySession.
- Reassembler recibe segmentos validados, dirección, flags, seq/ack, ventana y timestamp monotónico.
- Reassembler devuelve eventos tipados: StreamBytes, HandshakeObserved, Retransmission, OverlapConflict, Gap, DirectionClosed, Reset, Expired y ResourceDrop.
- Flow Manager arbitra expiración, contadores globales, presupuesto agregado y destrucción.
- L7 consume bytes contiguos por cola acotada; nunca accede a buffers internos.
- Ningún puntero prestado del ring AF_PACKET sobrevive al callback. Los bytes retenidos se copian a buffers propios acotados o handles generacionales BufferPool.
- No cruzar STL ni tipos C++ por ABI pública. La ABI futura expone DTO versionados y handles opacos.

## 9. Concurrencia y ownership

Primera implementación: propiedad por hilo/worker o sharding por FlowKey. No compartir estado mutable entre workers sin sincronización explícita. No mantener locks mientras se llama a parsers o callbacks externos.

El teardown debe esperar a que cesen productores y consumidores antes de liberar buffers. El orden de cierre entre capture, engine, Flow Manager y TCP Reassembler debe estar contractualizado. ARG-010 (lifetime engine/capture) es prerrequisito para integrar con seguridad.

## 10. Plan incremental

1. FlowKey y canonicalización, sin buffers.
2. Máquina de estados sin payload reassembly.
3. Secuencia serial y ventana.
4. Intervalos y deduplicación.
5. FIRST_WINS, conflictos y tainted.
6. Límites, expiración y backpressure.
7. Adaptador Flow Manager y eventos.
8. Integración L7 después de pruebas unitarias e integración.

Cada etapa debe ser un PR acotado. No introducir simultáneamente Flow Manager, TCP reassembly e incompatibilidades ABI.

## 11. Criterios de aceptación

- [ ] FlowKey: IPv4, IPv6, IPv4-mapped, puertos invertidos, mismo host/puerto, protocolo distinto y colisiones.
- [ ] Máquina de estados: SYN → SYN-ACK → ACK → data → FIN en ambos sentidos → CLOSED.
- [ ] SYN retransmitido no duplica conexión; ISN distinto y reutilización de 4-tupla se manejan por generación.
- [ ] RST cierra y libera buffers de forma segura.
- [ ] Retransmisión idéntica deduplicada; bytes únicos entregados una sola vez.
- [ ] Segmentos fuera de orden se reordenan; solo se entrega prefijo contiguo.
- [ ] Solapamiento idéntico se fusiona; conflicto aplica FIRST_WINS y marca tainted.
- [ ] Comparación de secuencia cruza 0xffffffff → 0x00000000.
- [ ] Timeout por estado usa reloj monotónico.
- [ ] Backpressure en límite de conexiones, intervalos, bytes por flujo y presupuesto global.
- [ ] Fuzzing y sanitizers sin crash, overflow, UAF ni crecimiento ilimitado.
- [ ] Prueba de concurrencia/teardown demuestra que no se libera estado en uso.
- [ ] Benchmarks documentan throughput, latencia, memoria máxima y pérdidas.

## 12. Estado explícito

- FlowKey: PLANNED.
- TCP state machine: PLANNED.
- TCP payload reassembly: PLANNED.
- Flow Manager: PLANNED.
- Tests: NOT IMPLEMENTED / NOT RUN.
- Integración motor/L7: NOT IMPLEMENTED.
- Límites numéricos de la sección 6: propuestas pendientes de benchmark y revisión de seguridad.
