# Inventario y estructura de scripts de ARGOS

**Base:** `main@923337f9428cdf5681f09e12aebcec66332ba2ca`.  
**Método:** inventario del árbol Git; no se ejecutaron scripts en el equipo local durante esta revisión.

## 1. Archivos existentes confirmados

| Ruta | Estado | Función documentada |
|---|---|---|
| `argos.sh` | EXISTE | Orquestador Bash; comandos definidos por su ayuda |
| `argos.ps1` | EXISTE | Orquestador PowerShell; comandos definidos por su ayuda |
| `scripts/verify-local.sh` | EXISTE | Verificación local Unix/Bash |
| `scripts/verify-local.ps1` | EXISTE | Verificación local Windows/PowerShell |

No se encontró ningún otro archivo bajo `scripts/` en el árbol Git consultado. Los directorios `artifacts/verification/<marca-tiempo>/` son salidas de ejecución previstas, no scripts versionados confirmados.

## 2. Workflows existentes

| Ruta | Estado |
|---|---|
| `.github/workflows/ci.yml` | EXISTE |
| `.github/workflows/fuzz.yml` | EXISTE |
| `.github/workflows/sanitizers.yml` | EXISTE |

Los workflows no deben confundirse con scripts locales. Esta PR documental no los modifica.

## 3. Matriz de verificación local

Los comandos exactos y subcomandos deben confirmarse leyendo la ayuda y el código del script de la versión que se ejecuta. No inferir opciones como `--interface`, `--count` o `--json` si no aparecen en la implementación.

| Nivel propuesto | Objetivo | Estado |
|---|---|---|
| L0 | Inventario de SO, CPU, RAM, NIC, Wi-Fi, Bluetooth y drivers | PROPUESTO; script dedicado NO EXISTE |
| L1 | Inventario de toolchain (CMake, compilador, Rust, .NET, Node) | PROPUESTO; script dedicado NO EXISTE |
| L2 | Build y pruebas nativas/Rust/.NET/Studio | Parcialmente cubierto por verify-local; confirmar comportamiento en código |
| L3 | Diagnóstico ABI, interfaces y runtime | Parcialmente cubierto por argos.ps1/argos.sh; confirmar ayuda |
| L4 | Backend Windows NDISAPI físico | NO EXISTE script dedicado; bloqueado por SDK/driver/hardware |
| L5 | Captura física Linux | NO EXISTE script dedicado; requiere Linux y NIC compatible |
| L6 | Sanitizers/soak local | Workflows CI existen; verificación física local NOT RUN |
| L7 | Studio E2E contra API real | NO EXISTE validación E2E live confirmada |

## 4. Estructura futura, no implementada

```text
scripts/
  verify/
    inventario-l0.ps1
    toolchain-l1.ps1
    ndisapi-l4.ps1
    captura-linux-l5.sh
    sanitizers-l6.sh
    studio-l7.ps1
  detect/
    hardware.ps1
  lib/
    logging.ps1
    logging.sh
```

La estructura anterior es una propuesta, no un inventario de archivos existentes. Evitar wrappers duplicados: reutilizar `verify-local.*` y los orquestadores actuales cuando sus contratos lo permitan.

## 5. Próxima implementación autorizable

Primero implementar L0 y L1 con:
- `--help`, salida humana y `--json`;
- ejecución sin privilegios elevados siempre que sea posible;
- detección parcial tolerante a hardware ausente;
- códigos de salida documentados;
- pruebas con comandos simulados y casos de error;
- salida en directorio de artefactos creado de forma segura;
- cero instalación automática de drivers, certificados o software.

Los scripts de setup para Npcap, mitmproxy, WSL2, USBIP, nRF52840 o NDISAPI no deben instalar nada sin consentimiento explícito.