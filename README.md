# ARGOS v2

**Advanced Reassembly Guardian Of Streams** es un motor de inspección de paquetes y protocolos, desarrollado con C, C++, Rust, .NET y TypeScript.

> **Madurez:** base de ingeniería en desarrollo. Existen captura Linux AF_PACKET/TPACKET_V3, decodificación acotada L2–L4, analizadores Rust de payloads y una CLI .NET con P/Invoke. La integración de reensamblado IP, TCP, Flow Manager, API de producción, telemetría Studio en vivo, validación del driver Windows, empaquetado y aceptación de rendimiento siguen incompletos.

## Resumen de capacidades

| Subsistema | Implementación observada | Límite de aceptación |
|---|---|---|
| Captura Linux | C11 AF_PACKET/TPACKET_V3; INCOMING/OUTGOING/BOTH; PACKET_IGNORE_OUTGOING con fallback cBPF; contabilidad de bloques malformados | Código y CI implementados; NIC física, fault injection del ring y estrés de apagado NOT VERIFIED |
| Captura Windows | Adaptador C11 NDISAPI opcional | Requiere SDK/biblioteca externa y driver WinpkFilter instalado por separado; no validado en el OMEN |
| Captura macOS | Stub no compatible | Solo compilación/orquestación |
| Decodificador | C++20 Ethernet II, hasta dos VLAN, IPv4, cadena IPv6 acotada y metadatos TCP/UDP | Sin reensamblado IP/TCP en la ruta principal |
| Reensamblado IP | Módulo acotado de payload de fragmentos IPv4/IPv6 | Compila y tiene pruebas fuente; aislado del pipeline |
| Reensamblado TCP / Flow Manager | Diseño documental | NO IMPLEMENTADO |
| Protocolos | Biblioteca Rust: cabeceras de petición HTTP/1 acotadas, primera pregunta DNS y SNI de TLS ClientHello | Procesamiento de payload por paquete; sin streams reconstruidos, DNS RR completo, descifrado TLS ni parser de cuerpos |
| ABI | ABI C versionada, handles opacos y estructuras con tamaño | ABI pública v2; prueba de layout administrado |
| Control plane | CLI .NET 8 P/Invoke: self-test, doctor, interfaces, captura y contadores | Sin REST, WebSocket, sesiones persistentes ni Windows Service |
| Studio | Interfaz React 18 / TypeScript | Dashboard usa fixtures de demostración; API solo consulta `/health` |
| CI | GitHub Actions, ocho contextos requeridos | Run #277 sobre main actual: 8/8 PASS; no acredita hardware ni aceptación del producto |

## Arquitectura

```text
NIC / socket de paquetes / NDISAPI opcional
  -> adaptador de captura C11
  -> decodificador C++20 acotado
  -> [planificado] adaptador de reensamblado IP
  -> [planificado] Flow Manager TCP + reensamblado de streams
  -> registro de protocolos Rust mediante FFI interno
  -> ABI C pública versionada
  -> CLI .NET (API/sesiones aún planificadas)
  -> REST + eventos WebSocket acotados (planificados)
  -> ARGOS Studio (modo DEMO actual)
```

La ABI C pública es la única frontera soportada para consumidores externos. La FFI privada de Rust es un contrato interno independiente. No cruzar la ABI pública con tipos STL, asignaciones/referencias Rust, objetos .NET ni objetos TypeScript.

## Compilar y verificar

Requisitos: CMake 3.21+, compilador C11/C++20, Rust/Cargo compatible con el lockfile, .NET 8 SDK y Node/npm para Studio. La captura Linux requiere AF_PACKET y privilegios adecuados (normalmente root o `CAP_NET_RAW`).

```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cargo test --manifest-path rust/Cargo.toml --locked
dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release
```

Studio:

```sh
cd argos-studio
npm ci
npm run typecheck
npm run build
```

CLI:

```sh
dotnet run --project dotnet/Argos.Control -- self-test
dotnet run --project dotnet/Argos.Control -- doctor
dotnet run --project dotnet/Argos.Control -- interfaces
dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --seconds 30
dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --json
```

Si se omite `--seconds`, la captura continúa hasta Ctrl+C. El modo JSON emite snapshots periódicos de contadores. La CLI no expone ni conserva payloads.

Orquestadores: PowerShell 7+ mediante `pwsh ./argos.ps1 <comando>`; Bash mediante `./argos.sh <comando>`. La ayuda de cada script es la fuente canónica de sus subcomandos.

## Compilación opcional NDISAPI en Windows

Solo después de obtener y revisar el SDK/biblioteca NDISAPI y de instalar por separado un driver WinpkFilter compatible con aprobación administrativa:

```powershell
$env:ARGOS_WITH_NDISAPI = "1"
$env:ARGOS_NDISAPI_INCLUDE_DIR = "C:\path\to\ndisapi\include"
$env:ARGOS_NDISAPI_LIBRARY = "C:\path\to\ndisapi.lib"
pwsh ./argos.ps1 build
```

Esto es un candidato de integración, no un producto de captura Windows validado. Revisar licencia, firma, compatibilidad del SO, instalación y desinstalación del driver antes de distribuirlo. [Documentación Microsoft NDIS](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation).

## Studio

`argos-studio/` contiene React 18 + TypeScript + Vite. Ejecutar `npm ci && npm run dev` en ese directorio. El dashboard usa fixtures deterministas de `src/lib/mock.ts`; `src/lib/api.ts` solo comprueba un endpoint `/health` configurable. Un health check exitoso no conecta el dashboard con telemetría de captura real. Los estados DEMO y LIVE deben permanecer separados.

## Limitaciones importantes

- Reensamblado TCP, Flow Manager y análisis de protocolos sobre streams reconstruidos no están implementados.
- HTTP procesa cabeceras de petición; no framing de cuerpos, chunked, HTTP/2 ni HTTP/3.
- DNS devuelve la primera pregunta; faltan RR completos, EDNS, DNS sobre TCP y DoH.
- TLS extrae SNI solo de un ClientHello completo dentro de un registro TLS y un payload TCP. No hay descifrado TLS ni parser QUIC Initial.
- Reensamblado IP produce bytes de payload fragmentable; no reconstruye cabeceras IP ni está conectado al engine.
- Captura Windows no se ha compilado/probado con SDK, driver y host Windows 11 fijados. Captura macOS no soportada.
- PCAP/PCAPNG, JSONL, almacenamiento SQLite, Prometheus, integraciones SIEM y REST/WebSocket productivos no implementados.
- No se afirma 1 Gbps, pérdida cero, latencia p99 ni RSS fijo sin benchmarks repetibles en hardware, drivers, SO y perfiles de tráfico identificados.

## Flujo Git y protección

`main` es la rama canónica. Las modificaciones se realizan en una rama de trabajo y Pull Request; no hacer push directo, force-push, borrado ni bypass de protección sobre `main`. La configuración observada del Ruleset Protect main es ID `31068232`; la política vigente debe volver a leerse antes de cada merge. Ocho contextos de CI se ejecutan en el workflow principal. Consultar [CONTRIBUTING](CONTRIBUTING.md) y [estado de rectificación](docs/RECTIFICATION_STATUS.md).

## Estado vigente de la base

- Main observado: `923337f9428cdf5681f09e12aebcec66332ba2ca`.
- CI push #277 (ID 53251519130) sobre ese SHA: completed/success, 8/8.
- PR #19 CAP-001 y PR #21 CAP-002: integrados; validación física Linux y fault injection del ring real siguen NOT VERIFIED.
- PR #23: workflows ASan/UBSan/TSan y fuzz smoke documentados; no equivalen a campaña sostenida ni prueba local.
- Índice funcional provisional: 28 %, sin recalcular por esta expansión documental.
- Wi-Fi, Bluetooth y Web Sniffer: DISEÑO / NOT IMPLEMENTED.
- Studio: DEMO / SIMULATED.
- Beta: NOT READY. Producto: NO-GO / NOT ACCEPTED.

Consulta [estado y avance](docs/CURRENT_STATUS_AND_PROGRESS.md), [roadmap](docs/DEVELOPMENT_ROADMAP.md), [catálogo addendum](docs/IMPLEMENTATION_CATALOG_CURRENT_ADDENDUM.md) y [expansión de alcance](docs/EXPANSION_ALCANCE_WIFI_BLUETOOTH_WEB.md).
