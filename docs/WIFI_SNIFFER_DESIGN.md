# Diseño del subsistema Wi-Fi Sniffer

**Estado:** DISEÑO. **Implementación:** NOT IMPLEMENTED. **Prueba física:** NOT RUN.  
**Dependencia:** hito 7 de `DEVELOPMENT_ROADMAP.md`.

## 1. Modos de operación

### 1.1 Captura conectada (managed mode)
Captura paquetes IP que el sistema operativo entrega desde la interfaz Wi-Fi asociada. Es el camino inicial recomendado en Windows. No garantiza visibilidad de todas las tramas 802.11, retransmisiones de radio, beacons de redes cercanas ni tráfico que el driver filtre antes de entregarlo.

### 1.2 Modo monitor 802.11
La radio recibe tramas 802.11 en el canal sintonizado, sin requerir asociación como cliente. La fuente debe entregar metadatos de cabecera de radio, preferentemente Radiotap cuando el backend lo soporte. El decodificador debe distinguir tramas management, control y data, y tratar tramas protegidas como contenido cifrado.

Tipos iniciales de interés: beacon, probe request/response, authentication, association/reassociation, disassociation/deauthentication y data. La disponibilidad de campos depende del tipo de trama, driver, cifrado y captura.

## 2. Bandas, canales y channel hopping

Diseñar catálogo de bandas/canales 2.4 GHz, 5 GHz y 6 GHz condicionado a dominio regulatorio, hardware y driver. No asumir que todo adaptador soporta 6 GHz, DFS, ancho de canal o todos los canales.

El channel hopping debe ser configurable y registrar canal, tiempo de permanencia, hora y pérdida potencial entre saltos. No prometer captura continua de varios canales con una sola radio. El planificador debe evitar cambios de canal mientras existan sesiones incompatibles.

## 3. Hardware y compatibilidad

| Familia/modelo | Expectativa de diseño | Estado que debe verificarse |
|---|---|---|
| Intel Wireless-AC 9560 | Captura conectada; monitor mode condicionado por SO/driver | No asumir monitor mode utilizable en Windows |
| Realtek RTL8822BE | Captura conectada; monitor condicionado por driver/kernel | No asumir soporte estable |
| Intel AX200/AX210 | Captura conectada; monitor depende de Linux/firmware/kernel | Verificar versión y capacidades reales |
| Alfa AWUS036ACH (RTL8812AU) | Opción USB candidata para Linux | Revisar revisión, driver, kernel y modo monitor |
| Alfa AWUS036ACM (MT7612U) | Alternativa USB candidata | Validar soporte real y dominio regulatorio |
| Panda PAU09 | No fijar chipset por nombre comercial | Identificar lote/revisión antes de compra |

El soporte de monitor mode en Windows nativo no se debe inferir del soporte Linux. WSL2 requiere además passthrough USB y kernel/driver compatibles; no se considera equivalente a Linux nativo hasta validar el flujo completo. bettercap u otro backend userland puede evaluarse como adaptador separado, no como garantía de compatibilidad.

## 4. Backends y arquitectura

- Windows conectado: evaluar Npcap sobre interfaz Wi-Fi y registrar limitaciones del driver.
- Windows monitor: solo si backend y dispositivo demuestran recepción 802.11 real; no declarar capacidad por enumeración.
- Linux: libpcap/AF_PACKET para tráfico IP; nl80211/captura monitor mediante interfaz/driver compatible.
- Normalizar metadatos Radiotap sin eliminar campos desconocidos; conservar versión y longitud.
- Separar radio/interface ID, canal, frecuencia, RSSI/señal (si está disponible), BSSID, SA/DA y tipo/subtipo.
- Decodificar SSID solo cuando el campo esté presente y visible; no inferir SSID ocultos.

## 5. Seguridad y límites

ARGOS no debe descifrar WPA2/WPA3 automáticamente. No intentar recuperar claves ni eludir autenticación. La captura pasiva no autoriza inspeccionar redes ajenas. Proteger identificadores, direcciones MAC y metadatos de ubicación; no almacenar payloads por defecto.

## 6. Criterios de aceptación

1. Detectar chipset, revisión, driver, firmware, SO, capacidades reportadas y permisos.
2. Diferenciar captura conectada de monitor mode en UI y API.
3. Validar beacon/probe/management/data con PCAP de prueba y captura física autorizada.
4. Verificar radiotap, canal/frecuencia, RSSI si el backend lo expone y timestamps.
5. Probar hopping, cambio de canal, cancelación, pérdida de radio y recuperación.
6. Medir drops, CPU, RSS y memoria bajo carga; imponer límites.
7. Documentar restricciones por plataforma y modelo exacto.
8. CI PASS no sustituye prueba física; estado final requiere evidencia ligada a hardware.

## 7. Referencias

- IEEE 802.11: https://standards.ieee.org/standard/802_11-2024.html
- Radiotap: https://www.radiotap.org/
- Linux nl80211: https://wireless.docs.kernel.org/en/latest/en/developers/documentation/nl80211.html
- Linux wireless: https://wireless.wiki.kernel.org/
- Npcap: https://npcap.com/guide/
