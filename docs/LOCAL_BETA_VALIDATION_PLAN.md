# Plan de validación local y beta de ARGOS

## 1. Objetivo

Obtener evidencia reproducible en el HP OMEN y distinguir build local, pruebas sintéticas, captura física y aceptación de beta. La ejecución local no se presume a partir de CI.

## 2. Hardware de referencia informado

HP OMEN 15-ce018dx; Intel Core i7-7700HQ; 16 GB RAM; NVIDIA GTX 1050 4 GB; Windows 11 x64. El modelo exacto de NIC Wi-Fi y Bluetooth no está confirmado.

## 3. Inventario PowerShell

Ejecutar en PowerShell:

```powershell
Get-NetAdapter -Physical | Format-List Name, InterfaceDescription, Status, LinkSpeed, DriverVersion, DriverProvider, PhysicalMediaType
Get-PnpDevice -Class Bluetooth | Format-Table Status, FriendlyName, Class, InstanceId -AutoSize
Get-NetAdapter | Format-Table Name, InterfaceDescription, Status, LinkSpeed -AutoSize
Get-CimInstance Win32_ComputerSystem | Select-Object Manufacturer, Model
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors
Get-CimInstance Win32_PhysicalMemory | Measure-Object -Property Capacity -Sum
Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, AdapterRAM
```

Guardar salida completa:

```powershell
New-Item -Path C:\Temp -ItemType Directory -Force | Out-Null
Start-Transcript -Path C:\Temp\argos-omen-hardware.txt
# Ejecutar los comandos de inventario
Stop-Transcript
```

El inventario de adaptadores no demuestra monitor mode ni capacidad OTA. Deben identificarse chipset/revisión, driver, firmware y compatibilidad real.

## 4. Verificación local del repositorio

Desde la raíz del clon, en PowerShell 7:

```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

En Bash:

```bash
bash scripts/verify-local.sh
```

Guardar logs, SHA, versión SO, toolchain, exit code y artefactos. No editar resultados para aparentar PASS. Si un paso está bloqueado, registrar BLOCKED y causa.

## 5. Validación de captura

Linux: validar AF_PACKET/TPACKET_V3 con NIC física, permisos, modos de dirección, drops, metadata malformada y shutdown. Windows: NDISAPI requiere SDK/import library y WinpkFilter compatible; el CI actual compila stub, no driver real.

## 6. Expansión Wi-Fi/Bluetooth/Web

Primero identificar hardware real. Wi-Fi conectado puede ser viable con backend compatible; monitor mode exige radio/driver/SO que lo soporten. Bluetooth integrado sirve para host-side según APIs expuestas; OTA requiere sniffer externo. Web Sniffer no requiere radio extra, pero Npcap no descifra TLS; HTTPS content necesita proxy autorizado o instrumentación CDP. HTTP/3/QUIC requiere soporte específico.

No comprar hardware basándose solo en el nombre del modelo de laptop. Ver diseños específicos y matriz de aceptación.

## 7. Gates

- L0 inventario y L1 toolchain: PASS con evidencia.
- L2 build/tests: PASS en el host.
- L3 runtime/ABI/interfaces: PASS.
- L4 Windows driver o L5 Linux físico: solo PASS tras captura real.
- L6 sanitizers/soak local: no inferir desde CI.
- L7 Studio live E2E: requiere API real y datos reales.

## 8. Criterios beta

Alpha técnica requiere L0–L3 y un backend físico validado. Beta privada requiere pipeline E2E, límites, negativos, seguridad, fuzz/sanitizers iniciales, soak, rollback y aceptación. Beta pública requiere además empaquetado, SBOM, firma/provenance, matriz de soporte y documentación operativa.
