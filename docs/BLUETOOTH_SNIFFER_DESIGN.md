# Diseño del subsistema Bluetooth Sniffer

**Estado:** DISEÑO. **Implementación:** NOT IMPLEMENTED. **Prueba física:** NOT RUN.  
**Dependencia:** hito 8 de `DEVELOPMENT_ROADMAP.md`.

## 1. Modos de observación

### 1.1 Host-side
Inspecciona dispositivos, servicios, características, conexiones y eventos que el sistema operativo propio expone. En Windows se evaluarán Windows Runtime (WinRT) y las APIs Bluetooth LE; el acceso real depende de permisos, versión de Windows y soporte del adaptador. No equivale a capturar el aire ni garantiza acceso a todos los eventos HCI.

En Linux se evaluará BlueZ y herramientas de diagnóstico como `btmon`, que observan tráfico/control HCI disponible en el host.

### 1.2 Over-the-air (OTA)
Captura emisiones de radio mediante hardware externo y firmware compatible. La radio Bluetooth integrada del portátil no debe considerarse un sniffer OTA genérico. BLE y Bluetooth Classic requieren capacidades y técnicas distintas.

## 2. BLE

Modelo de datos:
- Advertising y scan response; dirección, tipo, canal, RSSI y payload cuando sean visibles.
- Servicios y características GATT observados durante descubrimiento/lectura/escritura autorizado.
- Conexiones, parámetros y eventos disponibles en host-side o sniffer.
- Separar datos de advertising públicos de datos de conexión cifrados.

El nRF52840 Dongle con firmware Nordic Sniffer es candidato para BLE OTA con Wireshark. Deben verificarse versión de firmware, plugin, compatibilidad de Wireshark, canales y limitaciones de seguimiento de conexiones. No asumir que puede reconstruir toda sesión cifrada.

## 3. Bluetooth Classic (BR/EDR)

Host-side puede mostrar discovery, dispositivos emparejados, servicios SDP, perfiles y eventos expuestos por el SO. RFCOMM y tráfico de perfiles requieren permisos y visibilidad del host.

Ubertooth One puede capturar parte de tráfico Bluetooth y BLE, pero sus capacidades son parciales y el soporte oficial se orienta a Linux. No prometer decodificación general de Classic. HackRF One es un SDR de propósito general, no un sniffer Bluetooth plug-and-play; FHSS y sincronización hacen que no sea sustituto directo de un sniffer dedicado.

## 4. Hardware candidato

| Dispositivo | Uso previsto | Restricción |
|---|---|---|
| Adaptador Bluetooth integrado | Host-side | No asumir OTA |
| Nordic nRF52840 Dongle (PCA10059) | BLE OTA con firmware compatible | BLE; no sustituye Classic |
| Ubertooth One | Investigación BLE y algunas capturas BR/EDR | Capacidades parciales; plataforma/driver deben validarse |
| HackRF One | Investigación RF avanzada | No recomendado como primera compra para Bluetooth |

No se fijan precios: cambian por región, lote, disponibilidad e impuestos.

## 5. Dependencias de software

- Windows: WinRT Bluetooth APIs; evaluar APIs HCI disponibles sin asumir acceso raw universal.
- Linux: BlueZ, HCI y `btmon`; permisos elevados pueden ser necesarios.
- Captura OTA BLE: firmware Nordic Sniffer, herramienta/plugin compatible y Wireshark.
- Ubertooth: herramientas oficiales y dependencias USB del proyecto.
- No instalar firmware, drivers ni servicios sin confirmación explícita del propietario.

## 6. Privacidad y seguridad

Limitar la observación a dispositivos propios o entornos con autorización. MAC, UUID, nombres de dispositivos y patrones de presencia pueden ser datos personales. Redactar identificadores por defecto y evitar guardar payloads GATT, claves, pairing material o datos sensibles.

## 7. Criterios de aceptación

1. Detectar adaptador, fabricante, chipset, driver/firmware y APIs disponibles.
2. Declarar host-side u OTA de forma inequívoca.
3. BLE: validar advertising, scan response, servicios/características y conexión con trazas controladas.
4. Classic: limitar la matriz a funciones realmente soportadas y verificadas.
5. Probar desconexión, pérdida de radio, permisos denegados, payload truncado y límites.
6. Medir drops, uso de memoria/CPU y comportamiento bajo carga.
7. No etiquetar como PASS una captura simulada; registrar modelo y firmware del hardware.
8. Mantener datos sensibles desactivados/redactados por defecto.

## 8. Referencias

- Bluetooth Core Specifications: https://www.bluetooth.com/specifications/specs/
- Bluetooth HCI: https://www.bluetooth.com/specifications/specs/core-specification/
- Windows BLE: https://learn.microsoft.com/windows/uwp/devices-sensors/bluetooth-low-energy-overview
- BlueZ: https://www.bluez.org/
- Nordic nRF Sniffer: https://www.nordicsemi.com/Products/Development-tools/nRF-Sniffer-for-Bluetooth-LE
- Ubertooth: https://github.com/greatscottgadgets/ubertooth
- HackRF: https://greatscottgadgets.com/hackrf/one/
