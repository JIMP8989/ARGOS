# Expansión de alcance: Wi-Fi, Bluetooth y Web Sniffer

**Estado:** PROPUESTO / DISEÑO. **Implementación:** NO IMPLEMENTADO. **Aceptación:** NO ACEPTADO.  
**Base documental:** `main@923337f9428cdf5681f09e12aebcec66332ba2ca`.  
**Regla de contabilidad:** esta expansión no modifica el índice funcional provisional del 28 %. Se incorporará a una nueva línea base ponderada únicamente después de aprobar pesos, entregables y criterios; no se sumarán puntos por documentos ni por diseños.

## 1. Objetivo

Ampliar ARGOS desde una base de inspección de paquetes de red hacia una estación local de observabilidad multi-dominio, con cuatro fuentes diferenciadas: Ethernet, Wi-Fi, Bluetooth y tráfico web. La ampliación debe conservar una arquitectura por adaptadores, un modelo común de eventos y límites estrictos de privacidad, memoria y privilegios.

La expansión no convierte ARGOS en una herramienta de interceptación universal ni garantiza descifrado. Cada fuente tiene requisitos de hardware, sistema operativo, driver y permisos distintos.

## 2. Estado de partida verificado

En la base examinada:
- Linux AF_PACKET/TPACKET_V3: código presente; CI vigente ejecutada; captura física y estrés de NIC no verificados.
- Windows NDISAPI: adaptador opcional; necesita SDK/biblioteca y driver WinpkFilter externos; no validado en el OMEN.
- macOS: stub sin captura en vivo.
- Wi-Fi monitor, captura Bluetooth host-side, Bluetooth OTA y Web Sniffer integrados en ARGOS: NO IMPLEMENTADOS.
- La biblioteca Rust tiene analizadores limitados de cabeceras HTTP/1, primera pregunta DNS y SNI de ClientHello; no reconstruye TCP ni descifra TLS.
- Studio sigue en modo DEMO/SIMULATED; no es una consola de captura en vivo.

## 3. Productos existentes y diferenciación prevista

| Herramienta | Capacidades conocidas | Papel posible en ARGOS |
|---|---|---|
| Wireshark + Npcap | Captura/decodificación de paquetes en plataformas compatibles | Referencia de interoperabilidad, filtros y exportación; no duplicar su catálogo completo sin justificación |
| Kismet | Descubrimiento y monitorización inalámbrica, según hardware/driver | Referencia para inventario, canales y metadatos 802.11 |
| bettercap | Framework de auditoría de red con backends que dependen de plataforma y adaptador | Evaluar como backend opcional; no asumir soporte uniforme ni integrar sin validar licencia, versión y API |
| mitmproxy | Proxy HTTP(S) con descifrado autorizado mediante CA de confianza | Backend opcional de inspección web; requiere configuración explícita del cliente |
| ARGOS | Motor C/C++/Rust/.NET y Studio propios | Unificar fuentes, sesiones, métricas, calidad de captura, procedencia y política de datos; valor diferencial aún por demostrar |

No se afirma superioridad funcional frente a estas herramientas. La diferenciación propuesta es integración local, contratos versionados, trazabilidad y presentación unificada.

## 4. Arquitectura objetivo

1. **Adaptadores de adquisición:** Ethernet, Wi-Fi conectado, Wi-Fi monitor, Bluetooth host-side, Bluetooth OTA, Npcap, proxy web y eventos DNS.
2. **Normalización:** fuente, interfaz/radio, timestamp UTC, reloj monotónico, dirección, protocolo, longitud, calidad y procedencia.
3. **Motor común:** decodificación, fragmentación IP, Flow Manager, reconstrucción TCP, analizadores L7 y límites de recursos.
4. **Política de privacidad:** redacción de secretos, captura de payload desactivada por defecto, retención limitada y autorización explícita.
5. **Control plane/API:** sesiones, permisos, capacidades detectadas, estado de backend, métricas y eventos versionados.
6. **ARGOS Studio:** modo DEMO separado de LIVE; nunca mostrar fixtures como telemetría real.

Los radios y proxies no deben forzarse a una abstracción que oculte diferencias. Cada evento debe declarar fuente y nivel de visibilidad.

## 5. Hitos propuestos

| Hito | Alcance | Dependencias | Hardware mínimo | Estado |
|---|---|---|---|---|
| 7 / W | Wi-Fi conectado y 802.11 monitor | Modelo de capacidades, backend Windows/Linux, radiotap y pruebas | NIC Wi-Fi para conectado; adaptador compatible con monitor para OTA | DISEÑO |
| 8 / B | Bluetooth host-side y BLE OTA; Classic solo con backend compatible | APIs del SO, HCI, captura y decodificación BLE | Integrado para host-side; nRF52840 u otro sniffer compatible para BLE OTA | DISEÑO |
| 9 / E | Web Sniffer HTTP/HTTPS/DNS/TLS/QUIC | Npcap, proxy o instrumentación navegador, parser de streams | OMEN actual; permisos de instalación/configuración | DISEÑO |

Orden recomendado de investigación: Web Sniffer, Bluetooth host-side, Wi-Fi conectado, Wi-Fi monitor, BLE OTA y Bluetooth Classic avanzado. La prioridad final depende de hardware real, coste, soporte y pruebas.

## 6. Recursos y riesgos

- Wi-Fi conectado: captura IP sobre la interfaz activa; no equivale a monitor mode ni expone necesariamente cabeceras 802.11.
- Wi-Fi monitor: requiere radio, firmware, driver y sistema operativo que permitan monitor mode. Un adaptador USB no garantiza compatibilidad en Windows nativo. Validar chipset/revisión exactos y kernel/driver.
- Bluetooth host-side: observa eventos y conexiones que el host propio expone; no equivale a escuchar comunicaciones ajenas por radio.
- Bluetooth OTA: necesita hardware y firmware de captura compatibles. Un dongle BLE no sustituye un sniffer Bluetooth Classic.
- Web: Npcap permite observar paquetes, pero no descifra TLS. El contenido HTTPS requiere instrumentación autorizada del navegador o proxy confiado por el cliente. QUIC/HTTP/3 necesita tratamiento propio.
- No instalar drivers, certificados raíz ni proxies de forma silenciosa. No capturar tráfico de terceros sin autorización.
- No almacenar cookies, tokens, credenciales, cuerpos HTTP o datos personales por defecto.
- Los precios de hardware varían por región, lote y disponibilidad; no son criterio técnico ni presupuesto aprobado.

## 7. Criterios de aceptación comunes

- Detección real de dispositivo, chipset, driver, versión, capacidades y permisos.
- Backend identifica explícitamente captura conectada, monitor, host-side u OTA.
- Pruebas unitarias, negativas, límites, integración y regresión; fuzz/sanitizers donde aplique.
- Validación física con dispositivo identificado, SO/build, driver/firmware y artefactos.
- Contadores de paquetes recibidos, descartados, truncados y eventos incompletos.
- Límites finitos de memoria, colas, tiempo y sesiones.
- Secretos redactados; payload desactivado por defecto; consentimiento y retención documentados.
- Studio muestra LIVE solo con flujo real verificado.
- Ningún estado ACCEPTED sin evidencia y aceptación del propietario.

## 8. Inventario de hardware del HP OMEN

La plataforma de referencia informada es HP OMEN 15-ce018dx, Intel Core i7-7700HQ, 16 GB RAM, NVIDIA GTX 1050 4 GB y Windows 11 x64. El modelo exacto de Wi-Fi/Bluetooth, driver, firmware y capacidades no está acreditado. La GPU no es un requisito para captura de paquetes convencional.

Ejecutar los comandos de `docs/LOCAL_BETA_VALIDATION_PLAN.md` y adjuntar la salida completa. No comprar hardware hasta identificar chipset/revisión y confirmar compatibilidad con el SO/backend previsto.

## 9. Referencias primarias

- IEEE 802.11: https://standards.ieee.org/standard/802_11-2024.html
- Linux nl80211: https://wireless.docs.kernel.org/en/latest/en/developers/documentation/nl80211.html
- Radiotap: https://www.radiotap.org/
- Bluetooth Core Specifications: https://www.bluetooth.com/specifications/specs/
- Windows Bluetooth LE: https://learn.microsoft.com/windows/uwp/devices-sensors/bluetooth-low-energy-overview
- Npcap: https://npcap.com/guide/
- mitmproxy: https://docs.mitmproxy.org/stable/
- Chrome DevTools Protocol: https://chromedevtools.github.io/devtools-protocol/
- RFC 9110 HTTP Semantics: https://www.rfc-editor.org/rfc/rfc9110
- RFC 8446 TLS 1.3: https://www.rfc-editor.org/rfc/rfc8446
- RFC 9000 QUIC: https://www.rfc-editor.org/rfc/rfc9000

**Decisión pendiente:** aprobar diseño detallado por hito después de identificar hardware y fijar matriz de plataformas.