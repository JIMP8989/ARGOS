# ARGOS v2

**Advanced Reassembly Guardian Of Streams** — cross-language network inspection engine.

> **Maturity:** active engineering foundation. Linux live capture and bounded packet/protocol parsing are implemented and being validated. Windows capture, TCP stream reassembly, TLS decryption, PCAPNG/JSONL export, production service and the 1 Gbps lossless target are not yet accepted capabilities.

## Architecture

| Layer | Technology | Implemented state |
|---|---|---|
| Linux capture | C11, AF_PACKET, TPACKET_V3, mmap RX ring | Implemented; requires Linux privileges/CAP_NET_RAW; hardware line-rate not yet benchmarked |
| Windows capture | C11 + NDISAPI C exports | Optional backend source added; requires explicit SDK/import-library configuration and WinpkFilter driver; not yet compiled/verified in CI |
| Link/network/transport decode | C++20 | Ethernet, up to two VLAN tags, IPv4, IPv6 extension headers, TCP/UDP metadata; bounds checked |
| TCP reassembly | C++20 | Not implemented |
| L7 parsing | Rust 1.75+ static library | Linked into native engine through a narrow C ABI; packet-level HTTP/1, DNS question and TLS ClientHello SNI parsing |
| Control plane | .NET 8 | P/Invoke CLI: self-test, doctor, interface listing, live capture and JSON/text counters; service/config/export still pending |
| Cross-language contract | Versioned C ABI | Opaque engine/capture handles, size-tagged structs, callback-based capture API |
| CI | GitHub Actions | Windows/Linux native builds; Ubuntu/macOS Bash orchestration; Rust and .NET tests |

## What exists now

- Linux capture uses AF_PACKET with TPACKET_V3, PACKET_RX_RING, an mmap-mapped block ring, poll, bounded ring geometry, a dedicated capture worker and callback delivery.
- C++ parses Ethernet II, up to two 802.1Q/802.1ad VLAN tags, IPv4, IPv6 and a bounded set of IPv6 extension headers, then extracts TCP/UDP ports and payload offsets.
- CMake builds the Rust static library and links it into the C++ engine. The native hot path invokes Rust parsers for TCP destination port 80, UDP port 53 and TCP destination port 443. HTTP fields are borrowed zero-copy slices; DNS name and TLS SNI outputs use bounded inline buffers.
- Native integration tests construct synthetic IPv4/TCP HTTP and IPv4/UDP DNS frames and assert the Rust L7 counters. Rust tests cover valid and adversarial HTTP, DNS, TLS and C ABI inputs.
- The native capture worker can feed packet bytes directly into the C++ decoder without a per-packet managed transition. The .NET CLI polls native atomic counters once per second. The optional external callback receives borrowed packet memory valid only during its callback invocation.

## Build

    cmake -S . -B build -DARGOS_BUILD_TESTS=ON
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release --output-on-failure
    cargo test --manifest-path rust/Cargo.toml --locked
    dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release

Control-plane commands:

    dotnet run --project dotnet/Argos.Control -- self-test
    dotnet run --project dotnet/Argos.Control -- interfaces
    dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --seconds 30
    dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --json

Capture runs until Ctrl+C when --seconds is omitted. JSON mode emits one counter snapshot per second. Packet decoding and counters remain in native code; the control plane polls statistics and does not copy or retain packet payloads.

Convenience orchestrators:
- Windows: pwsh ./argos.ps1 <command> (PowerShell 7+).
- Linux/macOS: ./argos.sh <command> (Bash).

Supported orchestrator commands: setup, doctor, build, test, run self-test/doctor/interfaces/capture, dev, release, clean, and help.


### Optional Windows NDISAPI build

With the NDISAPI SDK/library already obtained and the WinpkFilter driver separately installed by an administrator:

    $env:ARGOS_WITH_NDISAPI = "1"
    $env:ARGOS_NDISAPI_INCLUDE_DIR = "C:\\path\\to\\ndisapi\\include"
    $env:ARGOS_NDISAPI_LIBRARY = "C:\\path\\to\\ndisapi.lib"
    pwsh ./argos.ps1 build
    pwsh ./argos.ps1 run interfaces
    pwsh ./argos.ps1 run capture --interface "{ADAPTER-GUID}" --seconds 30

The Windows adapter source has not yet been compiled or exercised against a pinned NDISAPI SDK, installed driver and Windows 11 machine. Treat this as an integration candidate until that hardware/driver validation is completed.

## Linux capture permissions

Live capture requires a Linux kernel with AF_PACKET/TPACKET_V3 support and sufficient privileges (normally root or CAP_NET_RAW). ARGOS does not automatically elevate privileges or install capabilities. Grant only the minimum required permission in a controlled environment. The current implementation captures on a named interface. Kernel PACKET_STATISTICS counters (packets, drops and queue freezes) are exposed on Linux; promiscuous mode, hardware timestamping, fanout/worker scaling and RSS-aware multi-queue capture are not yet implemented.

## Important limitations

- Windows capture has an optional C11 adapter that calls the NDISAPI C exports. It is disabled by default and has not yet been compiled or exercised against a Windows 11 host/driver. Enable with CMake ARGOS_WITH_NDISAPI=ON and provide ARGOS_NDISAPI_INCLUDE_DIR (containing Common.h) and ARGOS_NDISAPI_LIBRARY (NDISAPI .lib library). WinpkFilter driver installation is separate; the NDISAPI project explicitly documents that its user-mode library requires the driver to be installed separately. Review the driver's own licensing/distribution terms before shipping.
- macOS builds use the explicit unsupported capture adapter; macOS is currently a compile/orchestration validation platform, not a supported live-capture target.
- TCP reassembly (out-of-order segments, retransmissions, overlaps, gaps, timeouts and flow eviction) is not implemented.
- HTTP parser handles request headers only. It does not parse bodies, HTTP/2, HTTP/3, chunked bodies or reassemble TCP streams.
- Rust TLS parser extracts SNI only when a complete ClientHello is available in one TLS record and one TCP payload. TCP reassembly, fragmented TLS handshake assembly and QUIC Initial parsing are not implemented.
- DNS parser currently returns the first question; full response/resource-record decoding, EDNS, TCP DNS and DNS-over-HTTPS are pending.
- TLS decryption via SSLKEYLOGFILE, PCAP/PCAPNG writing, JSONL, Prometheus metrics, SIEM integrations and Windows Service hosting are not implemented.
- No 1 Gbps line-rate/no-loss claim is made. It requires reproducible packet-rate, loss-counter, CPU, memory and duration benchmarks on specified NICs/drivers/OS builds.

## ABI

Public contract: include/argos/argos_abi.h. ABI version: 0x00020000. Public structures begin with struct_size; C++ types do not cross the ABI. Opaque handles are allocated and released by the native library. A separate internal Rust FFI contract uses bounded input lengths and caller-owned result structs; it does not transfer Rust allocations or references across the boundary. The optional capture callback's packet pointer is borrowed and valid only for the callback duration.

See docs/ARCHITECTURE.md and SECURITY.md.


## ARGOS Studio — visual observability

ARGOS Studio is the React 18 + TypeScript frontend in `argos-studio/`. It uses Vite, Tailwind CSS, Recharts, Lucide and a custom accessible component layer.

### Run locally

```bash
cd argos-studio
npm install
cp .env.example .env.local
npm run dev
```

Open the Vite URL printed by the dev server (normally `http://localhost:5173`). Build with `npm run build`.

### Integration truth

Studio currently runs in explicitly labelled **demo/simulation mode**. The .NET control plane is still a CLI and does not expose REST, WebSocket or Prometheus endpoints. No packets are captured by this UI and no live engine telemetry is displayed. The Settings page documents a proposed API contract; those endpoints are not implemented.

The current visual shell includes an operational overview, traffic charts, protocol distribution, flow filtering and inspection, HTTP/TLS/DNS landing pages, responsive navigation, command search and connection settings. The sample flow table is not virtualized; server-side cursor pagination and virtualization are required before claiming support for 10k live flows.


## Canonical repository workflow

- **`main` is the only canonical development and integration branch.**
- **All canonical changes are integrated directly into `main`.** Do not create parallel development branches or pull requests for routine work.
- Before importing historical work, compare it against `main` and preserve only demonstrably unique, relevant content.
- Run the local verification suite before declaring a change PASS. A CI failure before runner assignment is not a build/test failure.
- Current consolidation audit: `docs/MAIN_CONSOLIDATION.md`.
