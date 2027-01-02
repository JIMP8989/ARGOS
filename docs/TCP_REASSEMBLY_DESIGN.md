# Diseño de reensamblado de streams TCP (ARG-003)

**Estado:** solo diseño. **Implementación:** NOT IMPLEMENTED. **Integración:** NOT IMPLEMENTED.  
**Dependencia:** contrato Flow Manager y pipeline IP/transporte.  
**Referencia:** [RFC 9293 — TCP](https://www.rfc-editor.org/rfc/rfc9293).

## 1. Alcance y exclusiones

Reconstruir streams TCP bidireccionales acotados a partir de segmentos observados; tolerar reordenamiento/retransmisión; detectar overlaps/gaps; imponer límites de memoria/tiempo y señalar datos incompletos/ambiguos a parsers.

Fuera de alcance: comportamiento endpoint TCP, retransmisión activa, terminación de conexión, descifrado TLS, normalización específica de aplicación y captura persistente.

## 2. Identidad de flujo

5-tuple bidireccional canónico: familia, dos endpoints (dirección 16 bytes + puerto) y protocolo. Preservar familia; no colapsar IPv4-mapped IPv6 sin comprobarla. Ordenar endpoints determinísticamente. Cada conexión tiene dos estados direccionales y generación monotónica para evitar confundir reutilización de 4-tuple.

## 3. Estado TCP

Estados propuestos: SYN_SENT, SYN_RECEIVED, ESTABLISHED, MIDSTREAM, FIN_WAIT, CLOSING, CLOSED y EXPIRED. Manejar SYN inicial/retransmitido, SYN+ACK, ACK final, inicio midstream, consumo de secuencia SYN/FIN, FIN por dirección, RST, timeout, reutilización de tuple, anomalías y pérdida de captura.

No inferir handshake completo solo por payload. Marcar handshake incompleto y calidad de captura.

## 4. Secuencia e inserción

Aritmética serial TCP módulo 2^32; ventana activa menor que 2^31. Representar payload como intervalos semiabiertos. Validar aritmética y longitud antes de reservar. Avanzar siguiente secuencia contigua una sola vez; nunca entregar bytes duplicados.

- Retransmisión idéntica totalmente cubierta: deduplicar.
- Segmento fuera de orden no solapado: conservar intervalo pendiente acotado.
- Intervalos adyacentes: fusionar.
- Overlap parcial idéntico: preservar conteo de bytes únicos.
- Overlap conflictivo: marcar taint/cerrar; no ocultar conflicto.
- Segmento fuera de ventana/ambiguo: rechazar y contar.
- Gaps: emitir marcadores; no inventar bytes.

## 5. Política de overlap

Primera versión recomendada: manejo estricto de conflictos. Retransmisiones exactas se deduplican. Cualquier overlap conflictivo marca dirección/conexión tainted y detiene parsing L7 confiable (o cierra en modo estricto). FIRST_WINS/LAST_WINS pueden diferir del endpoint; no presentarlos como contenido confiable sin bandera tainted.

## 6. Recursos

Valores de diseño inicial, no implementados ni benchmark validados:

| Recurso | Propuesta inicial |
|---|---:|
| Conexiones activas | 4.096 |
| Intervalos pendientes/dirección | 128 |
| Bytes pendientes/dirección | 1 MiB |
| Bytes pendientes/conexión | 2 MiB |
| Presupuesto global TCP | 64 MiB |
| Timeout SYN | 30 s |
| Idle ESTABLISHED | 300 s |
| FIN_WAIT/CLOSING | 30 s |
| MIDSTREAM | 60 s |
| Retención CLOSED | 2 s |

Aplicar caps por dirección/flujo/global. Expirar con reloj monotónico. No crecimiento ilimitado ni bloqueo del thread de captura.

## 7. Backpressure y eviction

Al alcanzar cap: rechazar nuevo intervalo sin bloquear; incrementar contador; limitar logs; recuperar CLOSED; expirar handshakes incompletos y MIDSTREAM obsoletos según política; nunca desalojar silenciosamente un stream establecido; propagar gap/truncamiento. Definir orden y motivo de cierre deterministas.

## 8. Ownership y concurrencia

Callback de captura presta memoria hasta retornar. Copiar payload a storage propio acotado antes de async. Un mutador serial por flujo o sincronización probada. Views parser con lifetime de callback o lease explícita. Shutdown: detener ingress, unir workers, drenar/cancelar parsers, liberar intervalos y destruir pools. No mantener locks al llamar parsers/UI/suscriptores.

## 9. Pruebas antes de integrar

Unitarias: orden, reorder, retransmisión, overlaps idénticos/conflictivos, wrap, SYN/FIN/RST, gaps, midstream, invalid/out-of-window, tuple reuse/generation, caps, timeout, reloj, concurrencia y shutdown.

Integración: IPv4/IPv6 con/sin fragmentos; HTTP headers y TLS ClientHello segmentados; mensajes múltiples; cancelación/lease; drops propagados a calidad; stress/soak RSS acotado.

Fuzz: inserción de segmentos, aritmética, overlap, merge y transiciones de cierre.

## 10. Gate

No integrar parsers Rust sobre streams hasta que reassembler exponga bytes contiguos probados, notificación de gaps, fin de stream, taint, lifetime acotado y backpressure. Este documento no demuestra TCP reassembly implementado.
