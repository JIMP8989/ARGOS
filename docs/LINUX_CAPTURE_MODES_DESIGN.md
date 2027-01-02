# Diseño de modos de captura Linux

## 1. Backend actual

ARGOS usa AF_PACKET/TPACKET_V3, PACKET_RX_RING, mmap y poll. La implementación soporta modos de dirección INCOMING, OUTGOING y BOTH. CAP-001 incorpora PACKET_IGNORE_OUTGOING con fallback cBPF cuando la opción no está disponible; el estado degradado debe ser observable.

CAP-002 prevalida metadata de bloque antes de entregar paquetes, contabiliza bloques malformados, limita warnings y devuelve el bloque al kernel. La implementación tiene pruebas CI; no se ha acreditado fault injection de ring físico.

## 2. Contrato operativo

- Interfaz y dirección explícitas.
- Permisos root o CAP_NET_RAW informados, nunca elevación silenciosa.
- Validar block descriptor, packet count, offsets, longitudes y alineación antes de acceder.
- Ante metadata inconsistente, rechazar bloque completo de forma segura, contabilizar y liberar.
- Contadores separados para paquetes recibidos/entregados, drops, freezes y bloques malformados.
- Stop/join antes de unmap y destrucción de recursos.

## 3. Modos y límites

INCOMING debe excluir tráfico saliente según mecanismo disponible. OUTGOING y BOTH deben probarse con tráfico controlado. La configuración de promiscuous mode y filtrado de protocolos debe exponerse de manera explícita si se incorpora; no inferirla del estado del socket.

## 4. Validación pendiente

Pruebas con NIC física: permisos, dirección real, ring wrap, bloque malformado, drops bajo carga, error de syscall, interfaz desconectada, stop concurrente, shutdown y soak. Medir kernel/ring drops y no prometer cero pérdidas.

## 5. Referencias

- [Linux packet_mmap](https://docs.kernel.org/networking/packet_mmap.html)
- [packet(7)](https://man7.org/linux/man-pages/man7/packet.7.html)
