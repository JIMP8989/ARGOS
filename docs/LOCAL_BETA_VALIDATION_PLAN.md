# ARGOS — plan local y beta para HP OMEN

**Corte:** 2027-01-02 · **SHA main:** `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`  
**CI post-merge:** [run #275](https://github.com/JIMP8989/ARGOS/actions/runs/53251002281) — SUCCESS, 8/8 jobs sobre el SHA indicado. CAP-001/002 están implementados en source/CI; validación física de captura/ring sigue NOT RUN.
**Equipo:** HP OMEN 15-ce018dx, i7-7700HQ AVX2, 16 GB RAM, GTX 1050 4 GB, Windows 11 x64.  
**Ejecución:** NOT RUN. Este documento no afirma que el equipo ya haya sido probado.

## 1. Límites de plataforma
ARGOS es CPU/IO; la GTX 1050 no acelera la captura/decoder actual. Windows 11 compila por defecto el stub. Linux AF_PACKET exige Linux real, NIC y permisos. WSL2/VM sirve para build/unit tests, pero no demuestra captura física del host. NDISAPI requiere SDK e instalación externa de WinpkFilter. No instalar drivers/filtros ni cambiar interfaces automáticamente.

## 2. Prerrequisitos
PowerShell 7+, MSVC x64 C++ + Windows SDK, CMake 3.21+, Rust stable, .NET SDK 8, Node 24, npm y Git. Registrar versiones antes de instalar/actualizar. Recomendación operativa 15–20 GB libres, no requisito técnico. Portátil conectado a corriente y térmicamente estable.

## 3. L0 — inventario PowerShell
Desde la raíz del repo:

```powershell
$Out = Join-Path $PWD 'artifacts\local-baseline'
New-Item -ItemType Directory -Force $Out | Out-Null
Get-ComputerInfo | Select-Object WindowsProductName,WindowsVersion,OsBuildNumber,OsArchitecture | Format-List | Out-File "$Out\windows.txt"
Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors,MaxClockSpeed | Format-List | Out-File "$Out\cpu.txt"
Get-CimInstance Win32_PhysicalMemory | Select-Object Manufacturer,Capacity,Speed | Format-Table -AutoSize | Out-File "$Out\ram.txt"
Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,AdapterRAM | Format-List | Out-File "$Out\gpu.txt"
Get-NetAdapter -IncludeHidden | Select-Object Name,InterfaceDescription,Status,LinkSpeed | Format-Table -AutoSize | Out-File "$Out\network-adapters.txt"
Get-Volume | Select-Object DriveLetter,FileSystem,Size,SizeRemaining | Format-Table -AutoSize | Out-File "$Out\volumes.txt"
Get-Date -Format o | Out-File "$Out\timestamp.txt"
git status --short --branch | Out-File "$Out\git-status.txt"
git rev-parse HEAD | Out-File "$Out\commit.txt"
```

No publicar MAC/IP privadas. PASS = inventario legible + SHA.

## 4. L1 — toolchains
```powershell
pwsh --version
git --version
cmake --version
ctest --version
rustc --version
cargo --version
dotnet --info
dotnet --list-sdks
node --version
npm --version
pwsh -NoProfile -File .\argos.ps1 doctor
```
PASS = herramientas presentes, MSVC x64 y .NET 8. Ausencia de herramienta = BLOCKED, no defecto del código.

## 5. L2 — build y suites
```powershell
pwsh -NoProfile -File .\scripts\verify-local.ps1
pwsh -NoProfile -File .\argos.ps1 test
```
El primer script genera logs y `summary.json` en `artifacts/verification/<timestamp>/`. Ejecutar también el segundo: verify-local no ejecuta por sí solo toda la suite del orquestador PowerShell ni sustituye el smoke ABI de `argos.ps1 test`.

Esperado (por comprobar): CMake configure/build, seis targets CTest comunes y un target TPACKET_V3 adicional en Linux, Cargo tests, .NET build/contract, .NET native self-test, Studio npm ci/build y PowerShell orchestrator tests. Revisar cada paso, no solo el exit code global.

## 6. L3 — runtime/ABI
```powershell
pwsh -NoProfile -File .\argos.ps1 doctor
pwsh -NoProfile -File .\argos.ps1 run -- self-test
pwsh -NoProfile -File .\argos.ps1 run -- interfaces
```
Registrar ruta DLL, ABI/version/struct sizes reportados, interfaces/capacidades, errores, stdout/stderr y exit code. Listar interfaces no equivale a capturar paquetes.

## 7. L4 — Windows NDISAPI
Default build usa stub: no captura. NDISAPI requiere SDK compatible, `Common.h`, .lib x64, WinpkFilter, revisión de licencia/firma/uninstall y autorización expresa.

Solo después de autorización:
```powershell
$env:ARGOS_WITH_NDISAPI = '1'
$env:ARGOS_NDISAPI_INCLUDE_DIR = 'C:\SDK\NDISAPI\include'
$env:ARGOS_NDISAPI_LIBRARY = 'C:\SDK\NDISAPI\lib\x64\ndisapi.lib'
pwsh -NoProfile -File .\argos.ps1 build
```
Rutas ilustrativas. No instalar driver desde ARGOS. Probar driver ausente, interfaz desconectada, init failure, stop repetido, Ctrl+C, cierre bajo tráfico, counters y recuperación. Sin SDK/driver/host: BLOCKED / NOT VERIFIED.

## 8. L5 — Linux TPACKET_V3
Requiere Linux real y NIC autorizada; WSL/VM no es aceptación física.
```bash
uname -a
ip -br link
./argos.sh doctor
./argos.sh test
sudo ./argos.sh run capture --interface <LAB_INTERFACE> --seconds 30
```
Confirmar CLI help e interfaz antes. Probar interfaz válida/inválida, permisos, tráfico benigno, tamaños, ráfagas, carga sostenida, stop bajo tráfico, drops/freeze/counters y comparación con captura de referencia.

## 9. L6 — sanitizers/estabilidad
CMake ofrece ASan+UBSan `ARGOS_SANITIZERS=ON` y TSan `ARGOS_THREAD_SANITIZER=ON`, separados, con GCC/Clang. TSan no está configurado para Windows.

```bash
cmake -S . -B build-asan -DARGOS_BUILD_TESTS=ON -DARGOS_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan --parallel 4
ctest --test-dir build-asan --output-on-failure
cmake -S . -B build-tsan -DARGOS_BUILD_TESTS=ON -DARGOS_THREAD_SANITIZER=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tsan --parallel 4
ctest --test-dir build-tsan --output-on-failure
```
No declarar PASS sin ejecución/logs. Stress propuesto: 100 ciclos start/stop, 30 min captura controlada, desconexión/reconexión, stop bajo carga, CPU/RSS/drops.

## 10. L7 — Studio
```powershell
Set-Location .\argos-studio
npm ci --no-audit --no-fund
npm run typecheck
npm run build
npm run dev
```
Studio usa fixtures. Verificar DEMO label, no presentar KPIs como live y no confundir health probe con captura. Live bloqueado hasta API/WS y E2E real.

## 11. Evidencia
Guardar SHA/branch, UTC, OS build/kernel, CPU/RAM/NIC/driver (sin MAC), toolchain, flags CMake, comando, exit code, conteo, logs, duración, CPU/RSS/drops y NOT RUN/BLOCKED. Usar `artifacts/verification/<timestamp>/`. No subir PCAP/payloads, tokens, credenciales ni datos privados.

## 12. Matriz inicial
| Gate | Evidencia | Estado |
|---|---|---|
| L0 inventario | OS/hardware/toolchains/volúmenes | NOT RUN |
| L1 doctor | tools/MSVC/.NET 8 | NOT RUN |
| L2 build/CTest | logs + 6 targets comunes + 1 Linux-only | NOT RUN |
| L2 Rust | cargo test | NOT RUN |
| L2 .NET | build/contract/native self-test | NOT RUN |
| L2 Studio | npm ci/typecheck/build | NOT RUN |
| L2 orchestrator | argos.ps1 test | NOT RUN |
| L3 runtime | DLL/ABI/interfaces | NOT RUN |
| L4 NDISAPI | SDK+driver+NIC real | BLOCKED / NOT VERIFIED |
| L5 Linux capture | Linux+NIC real+stress | NOT RUN |
| L6 sanitizers | ASan/UBSan/TSan | NOT RUN |
| L6 soak | 30 min + métricas | NOT RUN |
| L7 Studio live | API/WS/E2E | BLOCKED: API no implementada |

## 13. Beta gates
**Alpha privada:** L0–L3 PASS y al menos un backend físico validado; sin captura física, denominarlo build de integración.  
**Beta privada:** pipeline capture→decoder→IP→TCP→L7→events→API→Studio, límites, negativos/cancelación, fuzz/sanitizers iniciales, soak, backend físico, rollback y aceptación owner.  
**Beta pública:** soporte publicado, instalador, SBOM, hashes, firma/provenance, privacidad/retención, uninstall/rollback y soporte.

**Decisión actual: NOT READY.**


## L6 — estado CI frente a validación local

ASan+UBSan y TSan pasaron en runners Ubuntu de GitHub (7/7 CTest cada configuración); fuzz smoke pasó 1,000 iteraciones por parser. Esto NO marca L6 como PASS: la prueba local/soak de 30 minutos en HP OMEN sigue NOT RUN.
