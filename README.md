# ARGOS v2

**Advanced Reassembly Guardian Of Streams** — a cross-language network inspection engine.

> **Engineering maturity:** active development foundation. Linux AF_PACKET/TPACKET_V3 capture, bounded L2–L4 decoding, packet-level Rust protocol parsers and a .NET P/Invoke CLI exist. The integrated IP-fragment pipeline, TCP stream reassembly, Flow Manager, production control-plane API, live Studio telemetry, Windows driver validation, release packaging and performance acceptance are not complete.

## Capability snapshot

| Subsystem | Current implementation | Acceptance boundary |
|---|---|---|
| Linux capture | C11 AF_PACKET/TPACKET_V3, INCOMING/OUTGOING/BOTH, PACKET_IGNORE_OUTGOING + cBPF fallback, malformed-block accounting | CAP-001/002 source and CI implemented; physical Linux NIC/ring fault injection and shutdown stress NOT VERIFIED |
| Windows capture | Optional C11 NDISAPI adapter | Requires external SDK/import library and separately installed WinpkFilter driver; not validated on a supported Windows host |
| macOS capture | Unsupported stub | Build/orchestration platform only |
| Decoder | C++20 Ethernet II, up to two VLAN tags, IPv4, bounded IPv6 extension chain, TCP/UDP metadata | No IP or TCP reassembly in the engine path |
| IP reassembly | Bounded IPv4/IPv6 fragment-payload module | Compiled and unit-test source exists; isolated from decoder/capture pipeline |
| TCP reassembly / Flow Manager | Design documents only | Not implemented |
| Protocols | Rust static library: bounded HTTP/1 request headers, first DNS question, TLS ClientHello SNI | Packet/payload-level only; no reconstructed streams, full DNS RR, TLS decryption or HTTP body parser |
| ABI | Versioned C ABI, opaque handles, size-tagged structs | Public ABI v2; managed layout smoke test exists |
| Control plane | .NET 8 P/Invoke CLI: self-test, doctor, interfaces, capture and counters | No REST, WebSocket, persistent sessions or Windows Service |
| Studio | React 18 / TypeScript visual shell | Demo fixtures drive the dashboard; API helper only probes a configurable `/health` endpoint |
| CI | GitHub Actions, eight required contexts | Run #246 is 8/8 success for its SHA; not hardware or product acceptance |

## Architecture

```text
NIC / packet socket / optional NDISAPI
  -> C11 capture adapter
  -> C++20 bounded packet decoder
  -> [planned] IP reassembly adapter
  -> [planned] TCP Flow Manager + stream reassembly
  -> Rust protocol registry over internal C ABI
  -> versioned public C ABI
  -> .NET control plane (planned API/session host)
  -> REST + bounded WebSocket events (planned)
  -> ARGOS Studio (currently demo mode)
```

The public C ABI is the only supported cross-language boundary for external consumers. The private Rust FFI is a separate internal contract. C++ STL types, Rust allocations/references, .NET objects and TypeScript objects must never cross the public ABI.

## Build and verify

Prerequisites: CMake 3.21+, C11/C++20 compiler, Cargo/Rust toolchain compatible with the lockfile, .NET 8 SDK, and Node/npm for Studio. Linux live capture additionally requires AF_PACKET support and suitable privileges (normally root or `CAP_NET_RAW`).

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

Control-plane CLI:

```sh
dotnet run --project dotnet/Argos.Control -- self-test
dotnet run --project dotnet/Argos.Control -- doctor
dotnet run --project dotnet/Argos.Control -- interfaces
dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --seconds 30
dotnet run --project dotnet/Argos.Control -- capture --interface eth0 --json
```

Capture runs until Ctrl+C when `--seconds` is omitted. JSON mode emits periodic counter snapshots. The CLI does not expose packet payloads or retain them.

Convenience orchestrators: PowerShell 7+ via `pwsh ./argos.ps1 <command>`; Bash via `./argos.sh <command>`. Supported commands are defined by each script's help output; the scripts are the canonical orchestration entry points.

## Optional Windows NDISAPI build

Only after obtaining and reviewing the NDISAPI SDK/library and separately installing a compatible WinpkFilter driver with administrator approval:

```powershell
$env:ARGOS_WITH_NDISAPI = "1"
$env:ARGOS_NDISAPI_INCLUDE_DIR = "C:\path\to\ndisapi\include"
$env:ARGOS_NDISAPI_LIBRARY = "C:\path\to\ndisapi.lib"
pwsh ./argos.ps1 build
```

This is an integration candidate, not a validated Windows capture product. Review driver licensing, signing, OS compatibility, installation and removal requirements before distribution. See [Microsoft NDIS filter driver installation](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation).

## Studio

`argos-studio/` contains a React 18 + TypeScript + Vite application. Run `npm ci && npm run dev` in that directory. The current dashboard uses deterministic demo fixtures from `src/lib/mock.ts`; `src/lib/api.ts` only checks a configurable `/health` endpoint. A successful health probe does not connect the dashboard to live capture telemetry. Demo/live states must remain explicit until a real control-plane API and event stream exist.

## Important limitations

- TCP stream reassembly, Flow Manager and protocol parsing over reconstructed streams are not implemented.
- HTTP parser handles request headers only; no body framing, chunked bodies, HTTP/2 or HTTP/3.
- DNS parser returns the first question; full response/resource-record parsing, EDNS, TCP DNS and DoH are pending.
- TLS parser extracts SNI only from a complete ClientHello in one TLS record and one TCP payload. TLS decryption and QUIC Initial parsing are not implemented.
- IP reassembly produces fragmentable payload bytes; it does not reconstruct IP headers and is not connected to the engine.
- Windows capture has not been built/tested against a pinned SDK, driver and Windows 11 host. macOS live capture is unsupported.
- PCAP/PCAPNG, JSONL, SQLite event storage, Prometheus, SIEM integrations and production REST/WebSocket hosting are not implemented.
- No 1 Gbps, zero-loss, p99-latency or fixed-RSS claim is made. Such claims require repeatable benchmarks on named hardware, drivers, OS builds and traffic profiles.

## Git workflow and protection

`main` is the canonical integration branch and is protected by Ruleset **Protect main** (ID `31068232`, verified 2027-01-02). Changes must use a topic branch and Pull Request; do not push directly to `main`, force-push it, delete it or bypass required review/checks. Required CI contexts are listed in [RECTIFICATION_STATUS.md](docs/RECTIFICATION_STATUS.md). A ruleset configuration check is not the same as a functional push-rejection test.

See [CONTRIBUTING.md](CONTRIBUTING.md), [architecture](docs/ARCHITECTURE.md), [data flow](docs/DATA_FLOW.md), [implementation catalog](docs/IMPLEMENTATION_CATALOG.md), [test strategy](docs/TEST_STRATEGY.md) and [roadmap](docs/DEVELOPMENT_ROADMAP.md).


## Current status — 2027-01-02

Current canonical evidence: [main commit](https://github.com/JIMP8989/ARGOS/commit/80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49), [post-merge CI run #275](https://github.com/JIMP8989/ARGOS/actions/runs/53251002281) completed 8/8 PASS. PR #19 CAP-001 and PR #21 CAP-002 are implemented in source/CI; physical Linux capture and ring fault injection remain NOT VERIFIED. This is CI evidence only, not product acceptance. Provisional weighted functional progress remains 28%; see [CURRENT_STATUS_AND_PROGRESS.md](docs/CURRENT_STATUS_AND_PROGRESS.md) and [current implementation addendum](docs/IMPLEMENTATION_CATALOG_CURRENT_ADDENDUM.md). ASan/UBSan/TSan CI and 1,000-iteration parser fuzz smoke passed in PR #23; local HP OMEN L6 remains NOT RUN. Beta is NOT READY.
