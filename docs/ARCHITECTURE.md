# ARGOS architecture and implementation boundaries

**Audited baseline:** `main@9b5f37abaca27f271d8e00cabd2d740710052e3a` (2027-01-02).

## 1. Product boundary

ARGOS is a staged network packet and protocol inspection engine. It is not currently an IDS/IPS, packet editor, MITM proxy, Wireshark replacement or production appliance. The current deliverable is a multi-language engineering foundation with a Linux capture backend, native packet decoder, bounded Rust protocol parsers, a versioned C ABI, a .NET CLI and a demo-oriented Studio shell.

## 2. Layered architecture

```text
Network interface
  ├─ Linux AF_PACKET / TPACKET_V3 (implemented)
  ├─ Windows NDISAPI adapter (optional, unvalidated)
  └─ macOS unsupported stub
       |
       v
C11 capture adapter / worker
       | borrowed packet bytes (callback lifetime only)
       v
C++20 decoder
  Ethernet -> VLAN -> IPv4 / IPv6 extensions -> TCP / UDP metadata
       |
       +-- current: counters + packet-level Rust parser calls
       |
       +-- planned: IP fragment adapter -> bounded IP reassembler
                         -> TCP Flow Manager -> TCP stream reassembler
                         -> Rust stream protocol registry
       |
       v
Public versioned C ABI
       |
       v
.NET 8 P/Invoke CLI (implemented)
       +-- planned session/service/API layer
             REST + bounded WebSocket events + storage/export
                    |
                    v
ARGOS Studio (currently mock/demo data)
```

## 3. Language responsibilities

| Language | Responsibility | Boundary |
|---|---|---|
| C11 | OS capture adapters and low-level packet-ring interaction | C ABI and private engine hooks |
| C++20 | decoder, counters, memory pool, checksum, ICMP and IP reassembly leaf module | public C ABI; private Rust FFI |
| Rust | bounded HTTP/1, DNS-question and TLS ClientHello/SNI parsing | fixed-layout private FFI result structs |
| C#/.NET 8 | CLI, diagnostics and native lifecycle orchestration | P/Invoke to public C ABI |
| TypeScript/React | human-facing observability UI | future HTTP/WebSocket API only |

C++ standard-library types, Rust allocations/references, .NET objects and TypeScript values must not cross the public C ABI.

## 4. Platform matrix

| Platform | Capture path | Current status |
|---|---|---|
| Linux | AF_PACKET, TPACKET_V3, PACKET_RX_RING, mmap, poll | Source implemented; hardware/drop/stress acceptance pending |
| Windows | Optional NDISAPI C adapter | Requires external Common.h, import library and installed WinpkFilter; not compiled/validated on target host |
| macOS | Unsupported C stub | Compile/orchestration only; no live capture |

Linux currently attempts to exclude outgoing packets with `PACKET_IGNORE_OUTGOING` when available; the source ignores the return value. Therefore incoming-only behavior is intended but not a universal guarantee. Promiscuous mode and direction selection are not part of the public capture config.

## 5. Native decoder

The C++ engine parses Ethernet II, up to two VLAN tags (802.1Q/802.1ad/0x9100), IPv4 header/length metadata, a bounded set of IPv6 extension headers, and TCP/UDP headers/ports. It rejects truncated, malformed or over-limit input with explicit statuses.

Fragment metadata is recognized. Non-initial fragments return protocol and payload metadata without pretending a transport header is present. However, the decoder does not call the standalone IP reassembler, reconstruct packets or assemble TCP streams. The checksum and ICMP components are also leaf modules, not connected to the live path.

## 6. IP and TCP reconstruction

### IP
`argos_ip_reassembly` holds a bounded pool of fragmentable payloads and interval metadata. It validates fragment alignment/length, final length, overlap, memory budget and expiry. Completion transfers a BufferPool handle to the caller. It does not reconstruct the original IP header. Integration must preserve IPv6 Fragment-header Next Header and identification fields and handle extension-header reconstruction.

IPv6 overlap handling must follow RFC 8200: abandon the datagram on overlap. RFC 8900 documents broader operational fragility of IP fragmentation. See [IP_REASSEMBLY.md](IP_REASSEMBLY.md).

### TCP
TCP stream reassembly and Flow Manager are design-only. Before implementation, define bidirectional canonical flow identity, connection generations, serial-number arithmetic, SYN/FIN consumption, retransmissions, overlap policy, gap signaling, memory/time bounds, timeout/eviction and quality flags. See [TCP_REASSEMBLY_DESIGN.md](TCP_REASSEMBLY_DESIGN.md) and [RFC 9293](https://www.rfc-editor.org/rfc/rfc9293).

## 7. Rust protocol layer

Rust is built as an rlib and static library by CMake. Current parsers:
- HTTP/1 request header block; borrowed slices, bounded header bytes/count, rejects obsolete folding and ambiguous Content-Length/Transfer-Encoding.
- DNS first question; bounded compression pointer traversal.
- TLS ClientHello SNI; requires complete ClientHello in one record and one TCP payload.

The engine invokes parsers from packet-level TCP/UDP payloads (TCP destination 80/443 and UDP destination 53). There is no TCP stream or TLS handshake reassembly, so segmented messages are not fully handled. No TLS decryption is provided.

## 8. Public ABI and lifetime

Public contract: `include/argos/argos_abi.h`, ABI `0x00020000`. Structures use `struct_size`; opaque handles are created/destroyed by native code. No C++ or Rust object crosses the boundary. Capture callback bytes are borrowed until callback return.

The engine tracks active engine-backed captures. `argos_engine_try_destroy` reports BUSY while capture references remain; callers must stop captures before final engine destruction and serialize start/destroy operations. This source-level contract is not a substitute for a stress/race test on all backends.

## 9. Control plane and Studio

.NET currently offers a P/Invoke CLI for self-test, doctor, interface listing and capture statistics. REST, WebSocket, persistent sessions, bounded event orchestration, storage, export and Windows Service hosting are not implemented.

Studio's `App.tsx` imports demo telemetry/flows/events from `src/lib/mock.ts`. `src/lib/api.ts` only checks a configured `/health` URL. Thus dashboard values are simulated even if the health endpoint is reachable. Studio must never label them as live capture metrics.

## 10. Integration principles

1. Capture callback does bounded synchronous work only; async work copies into owned bounded storage.
2. Every buffer/lease has one owner and one release path.
3. Monotonic clocks drive expiry; UTC timestamps are for presentation/events.
4. All resource dimensions have finite limits and observable drop/error counters.
5. Protocol parsers consume reconstructed streams only after TCP reassembly is accepted.
6. API binds loopback by default; remote access requires explicit authn/authz.
7. UI demo and live modes are separate and unmistakably labelled.
8. CI, hardware validation, benchmarks and release acceptance are independent gates.

## 11. Reference specifications

- [RFC 9293 — TCP](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8200 — IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 1071 — Internet checksum](https://www.rfc-editor.org/rfc/rfc1071)
- [Linux PACKET_MMAP](https://docs.kernel.org/networking/packet_mmap.html)
- [NDIS filter driver installation](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation)

## Current acceptance baseline — 2027-01-02

Current main SHA: `9b5f37abaca27f271d8e00cabd2d740710052e3a`; CI #253 passed 8/8 configured jobs. Linux capture source is not physical-hardware accepted; Windows NDISAPI remains opt-in/unverified; IP reassembly, checksum and ICMP are leaf modules; TCP/Flow Manager, API/WS and Studio live are not implemented. See [current status](CURRENT_STATUS_AND_PROGRESS.md) and [local/beta plan](LOCAL_BETA_VALIDATION_PLAN.md).
