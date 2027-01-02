# Flujo de datos de ARGOS

## 1. Flujo actual

```text
NIC
 -> backend de captura (Linux AF_PACKET/TPACKET_V3; Windows NDISAPI opcional)
 -> callback con bytes prestados
 -> decoder C++20 (Ethernet/VLAN/IPv4/IPv6/TCP/UDP)
 -> contadores y parsers Rust packet-level
 -> ABI C pública versionada
 -> CLI .NET P/Invoke
```

El flujo real no incluye actualmente reensamblado IP integrado, TCP reassembly, Flow Manager, API REST/WS, almacenamiento persistente ni telemetría Studio LIVE.

## 2. Lifetime y ownership

Los bytes entregados al callback son prestados hasta que el callback retorna. Un consumidor asíncrono debe copiar a memoria propia acotada. Cada buffer/lease tiene un propietario y ruta de liberación explícitos. Detener y unir workers antes de desmontar rings o destruir pools/engine.

## 3. Flujo objetivo

```text
Fuentes/adaptadores
 -> normalización y procedencia
 -> decoder L2-L4
 -> reensamblado IP
 -> Flow Manager + TCP reassembly
 -> parsers L7 sobre streams
 -> eventos versionados
 -> API/sesiones + WebSocket acotado
 -> Studio LIVE
 -> persistencia/exportación opcional
```

La ruta objetivo no está implementada integralmente. Cada etapa debe propagar truncamiento, gaps, drops, taint, backend y confianza de los datos.

## 4. Fuentes futuras

Wi-Fi conectado y monitor, Bluetooth host-side y OTA, Npcap, DNS Client Events, proxy HTTP(S) autorizado y Chrome DevTools Protocol se incorporan como adaptadores separados. No mezclar visibilidad de paquetes cifrados con contenido descifrado ni captura host-side con OTA. Ver diseños Wi-Fi/Bluetooth/Web.

## 5. Controles

- Límites finitos por paquete, flujo, sesión, cola y almacenamiento.
- Contadores diferenciados de kernel/ring/callback/decoder/parser/UI.
- UTC para timestamps y reloj monotónico para timeout.
- Redacción de secretos y payloads desactivados por defecto.
- Loopback por defecto para API.
- Sin fallback silencioso de DEMO a LIVE ni de backend real a simulación.
