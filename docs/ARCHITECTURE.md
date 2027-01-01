# Architecture and implementation boundaries

- The C ABI is the only supported cross-language boundary.
- The C++ library owns engine handles and exports C linkage.
- Rust is currently an independent safe parsing library; no Rust/C++ FFI is claimed.
- .NET consumes the C ABI through P/Invoke.
- No packet capture adapter exists yet.

## ABI rules
1. Public structures carry a size field.
2. ABI version mismatches return `ARGOS_STATUS_UNSUPPORTED`.
3. Handles are allocated and released by the native library.
4. No C++ standard-library types cross the ABI.
5. Exported functions use C linkage and an explicit calling convention.

## Planned increments
1. Windows and Linux capture adapters with privilege checks and deterministic shutdown.
2. Packet normalization and bounded buffer ownership.
3. Ethernet, IPv4/IPv6, TCP/UDP parsing and adversarial-length tests.
4. Flow table, TCP reassembly, timeout and memory-pressure policy.
5. Rust DNS, HTTP and TLS metadata parsers.
6. C# configuration, diagnostics and structured export.
7. Benchmarks, fuzzing, SBOM and release signing.

Each increment requires executable tests before it is described as implemented.
