# Hoja de ruta de desarrollo de ARGOS

**Base observada:** `main@923337f9428cdf5681f09e12aebcec66332ba2ca`.  
**Objetivo:** evolucionar desde una base de ingeniería a un producto de inspección de red verificable, sin exagerar su madurez.

## 1. Reglas de ejecución

1. `main` es canónica y protegida; trabajar en rama acotada y PR.
2. Preservar código funcional y extender módulos existentes.
3. Definir contratos, ownership, concurrencia, límites y errores antes de implementar.
4. Seguridad, privacidad, accesibilidad, observabilidad y recursos acotados son transversales.
5. La presencia de código o una compilación no implica aceptación.
6. No afirmar throughput, pérdida o latencia sin benchmark reproducible.
7. Cada fase actualiza código, pruebas, catálogo, arquitectura, flujo de datos, seguridad y documentación.
8. No implementar UI contra endpoints imaginarios.
9. Distinguir DEMO de LIVE y captura conectada de monitor/OTA.

## 2. Gates de fase

Una fase solo se completa cuando:
- contrato e invariantes documentados;
- ownership y shutdown definidos;
- límites finitos de memoria/tiempo/colas;
- pruebas unitarias, negativas, de frontera y regresión PASS;
- integración real con componentes adyacentes;
- fuzz/sanitizers aplicables ejecutados;
- evidencia vinculada a SHA y entorno;
- documentación y catálogo coinciden con implementación;
- riesgos residuales explícitos y aceptación del propietario.

## 3. Ruta base de ingeniería

| Fase | Alcance | Criterios de salida |
|---|---|---|
| 3A | Auditoría fuente y pruebas | Hallazgos por archivo/función, baseline y backlog |
| 3B | Endurecimiento de captura | Metadata malformada, errores syscalls, drops, stop/join y fault injection |
| 3C | Integración IP | Descriptor normalizado, adapter, expiración y release de leases |
| 3D | TCP y flujos | FlowKey bidireccional, generaciones, estado y reensamblado acotado |
| 3E | Protocolos sobre streams | HTTP framing, DNS RR/TCP, TLS fragmentado y fuzz |
| 4 | Control plane | Sesiones, API REST/WS, autenticación, loopback, cancelación y backpressure |
| 5 | Persistencia/exportación | SQLite, JSONL, PCAP/PCAPNG, cuotas y recuperación |
| 6 | Studio LIVE | API/WS reales, filtros, controles y E2E sin mocks |
| 7 | Endurecimiento/rendimiento | Fuzz, ASan/UBSan/TSan, pruebas de propiedad, carga y soak |
| 8 | Distribución | SBOM, licencias, empaquetado, hashes, firma, provenance y rollback |
| 9 | Aceptación de producto | Threat review, matriz de soporte, operación y GO aprobado |

## 4. Expansión multi-dominio: hitos propuestos

Estos hitos son **adicionales** y no están incluidos en el índice funcional provisional del 28 %. No cambian el porcentaje en esta PR. Se requiere una metodología de ponderación nueva antes de contabilizarlos.

| Hito | Alcance | Dependencias | Hardware mínimo | Aceptación futura |
|---|---|---|---|---|
| 7 — Wi-Fi Sniffer | Captura conectada IP y monitor 802.11 con Radiotap | Backend por SO, nl80211/libpcap o Npcap; driver compatible | NIC Wi-Fi; para monitor, radio que lo soporte realmente | Captura física autorizada, canales, tipos de trama, métricas de pérdida y matriz de compatibilidad |
| 8 — Bluetooth Sniffer | Host-side Windows/BlueZ y BLE OTA; Classic acotado | WinRT/HCI/btmon, parser BLE, backend externo | Integrado para host-side; nRF52840 u otro sniffer BLE para OTA | Eventos/advertising/GATT verificables, límites y trazas físicas |
| 9 — Web Sniffer | DNS, HTTP(S), TLS y QUIC mediante Npcap, proxy o CDP | TCP reassembly, parsers, instrumentación y política de certificados | OMEN actual; software y consentimiento | Metadatos cifrados separados de contenido descifrado autorizado; pruebas HTTP/3 |

### Hito 7 — Wi-Fi

Separar captura conectada de modo monitor. El modo monitor requiere radio, driver, firmware y SO compatibles; no asumir que un USB compatible en Linux lo será en Windows nativo. WSL2 exige USB passthrough y driver/kernel compatibles. Evaluar Npcap para tráfico conectado y nl80211/libpcap en Linux. No descifrar WPA2/WPA3 automáticamente.

### Hito 8 — Bluetooth

Host-side observa solo eventos expuestos por el SO del propio host. OTA requiere hardware externo. nRF52840 es candidato BLE; no cubre Classic. Ubertooth tiene capacidades parciales y requiere validar plataforma. HackRF es SDR, no sniffer plug-and-play.

### Hito 9 — Web

Npcap captura paquetes, no descifra TLS. mitmproxy/Fiddler requieren configuración autorizada y CA confiada por el cliente; CDP instrumenta el navegador. DNS Client Events no cubre necesariamente DoH. QUIC/HTTP/3 necesita soporte específico.

## 5. Secuencia de entrega recomendada

1. Ejecutar inventario real de hardware y drivers del HP OMEN.
2. Cerrar CAP-003/CAP-004 y aceptación física Linux.
3. Integrar reensamblado IP.
4. Implementar Flow Manager y TCP reassembly.
5. Integrar parsers L7 sobre streams.
6. Construir API/session host y WebSocket acotado.
7. Conectar Studio a datos reales.
8. Ejecutar fuzz, sanitizers, soak y benchmarks.
9. Implementar Web Sniffer con fuentes autorizadas.
10. Implementar Bluetooth host-side; después BLE OTA.
11. Implementar Wi-Fi conectado; después monitor mode con hardware validado.
12. Distribución y aceptación de producto.

El orden de 9–11 puede cambiar según la detección de hardware, la complejidad de integración y la prioridad del propietario.

## 6. Contrato TCP crítico

- 5-tuple bidireccional canónico + generación de conexión.
- Estado de secuencia por dirección; aritmética serial módulo 2^32 y ventana activa menor que 2^31.
- SYN/FIN consumen secuencia; RST cierra.
- Retransmisiones/overlaps deterministas; conflicto marca stream como tainted.
- Señalizar gaps; no fabricar bytes.
- Límites por dirección, flujo y global; colas acotadas.
- Expiración monotónica y motivo de eviction explícito.
- Métricas de bytes observados/únicos/entregados, retransmisiones, gaps, overlaps, drops y flujos activos.

## 7. Evidencia y aceptación

Cada PR debe declarar fase, alcance, riesgos, comandos, CI y deuda residual. Los checks requeridos provienen del Ruleset activo. El propietario decide ACCEPTED/GO. Hasta completar los gates, ARGOS sigue siendo base de ingeniería, no producto listo para producción.
