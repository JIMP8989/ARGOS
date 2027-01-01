# ARGOS v2

Cross-language network-inspection foundation: versioned C ABI, C/C++ native engine, Rust protocol primitives, and .NET 8 control plane.

> **Maturity:** foundational implementation. Live packet capture, TCP reassembly, flow tracking, TLS decryption, DNS parsing, and production monitoring are not implemented.

| Layer | Technology | Current state |
|---|---|---|
| Capture boundary | C | Explicit unsupported stub |
| Native engine | C++20 | ABI and lifecycle implemented |
| Protocol primitives | Rust | Bounded HTTP/1 request-header parser and unit tests |
| Control plane | .NET 8 | P/Invoke ABI smoke-test CLI |
| CI | GitHub Actions | Workflow configured; run results pending |

## Build
Native:
```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Rust: `cargo test --manifest-path rust/Cargo.toml`
.NET 8: `dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release`

For the .NET native smoke test, put `argos_engine.dll`, `libargos_engine.so`, or `libargos_engine.dylib` on the native library search path, then run `dotnet run --project dotnet/Argos.Control -- self-test`.

## ABI
Public contract: `include/argos/argos_abi.h`. ABI version: `0x00020000`. Public structs begin with `struct_size`; ABI mismatches fail closed. Opaque handles are allocated and released by the native library.

See [architecture](docs/ARCHITECTURE.md) and [security policy](SECURITY.md).

## Cross-platform orchestrators

The repository includes two convenience orchestrators aligned to the current source tree:

- Windows: `pwsh ./argos.ps1 <command>` (PowerShell 7+).
- Linux/macOS: `./argos.sh <command>` (Bash).

Supported commands: `setup`, `doctor`, `build`, `test`, `run self-test`, `dev`, `release`, `clean`, and `help`. The test command builds and runs CTest, Rust unit tests, and the .NET-to-native ABI smoke test. Release stages an unsigned candidate containing the .NET single-file app and native shared library.

These scripts do not install operating-system packages or drivers. Live capture, a general capture CLI, and benchmarks are not implemented; the scripts intentionally reject or omit those operations rather than report simulated success.
