# Architecture and implementation boundaries

ARGOS is a staged network inspection pipeline. The versioned C ABI is the only supported cross-language boundary.

## Data path

```text
NIC / NDIS or Linux packet socket
  -> C11 capture adapter
  -> C11 capture worker / TPACKET_V3 ring
  -> C++20 bounded L2-L4 decoder and atomic counters
  -> Rust static library via narrow internal C ABI (HTTP/1 / DNS / TLS SNI)
  -> C# control plane polls counters and controls capture
  -> flow table and TCP reassembly (planned)
```

## Current platform matrix

| Platform | Capture implementation | Status |
|---|---|---|
| Linux | AF_PACKET + TPACKET_V3 + PACKET_RX_RING + mmap + poll | Implemented; requires CAP_NET_RAW or equivalent privilege |
| Windows | Optional C11 adapter calling NDISAPI C exports | Source added behind ARGOS_WITH_NDISAPI; requires external Common.h, NDISAPI import library and installed WinpkFilter driver; not yet compiled/verified |
| macOS | Native capture adapter | Not implemented; current C stub returns UNSUPPORTED |

The Linux adapter uses a bounded block ring and a dedicated pthread. Packet bytes passed to the callback are borrowed from the mmap ring and are valid only until that callback returns. Any asynchronous consumer must copy into an owned bounded buffer before returning. Shutdown signals the worker, joins it, unmaps the ring and closes the socket. Engine-backed captures hold an internal engine reference until stop has joined the worker; argos_engine_try_destroy returns BUSY while such a capture exists. The legacy void destroy call is a no-op in that case. Callers must serialize capture start and engine destruction and stop every capture before final destruction.

The Linux backend currently configures PACKET_IGNORE_OUTGOING where supported, so outgoing packets are excluded. It does not currently expose an incoming/outgoing/both capture selector or enable promiscuous mode; it also does not configure fanout, request hardware timestamps or guarantee line-rate operation. PACKET_STATISTICS exposes kernel packet/drop/freeze counters. A successful socket/ring initialization is not evidence of zero packet loss.

## Native packet decoder

The C++20 engine currently validates and extracts metadata from:
- Ethernet II.
- Up to two 802.1Q/802.1ad VLAN tags.
- IPv4 header length, total length and fragment metadata.
- IPv6 base header and a bounded chain of selected extension headers.
- TCP data offset and source/destination ports.
- UDP length and source/destination ports.

Offsets returned in argos_packet_info are relative to the beginning of the captured Ethernet frame. The decoder does not yet assemble IP fragments, integrate the standalone IP reassembler, validate checksums in the packet path, integrate the standalone ICMP parser, or assemble TCP streams. The BufferPool, IP reassembly, checksum and ICMP modules exist as isolated native components; their existence does not mean they are connected to the capture/decoder pipeline. Truncated and malformed frames fail with explicit status codes.

## Rust protocol layer

The Rust crate is built as both an rlib and static library. CMake invokes Cargo and links the static library into the native engine. The internal FFI uses fixed-layout caller-owned result structures, bounded input lengths and offsets into caller-owned input buffers; it does not return Rust-owned allocations or references.

- HTTP/1 request headers are parsed from byte slices without copying field data. Header bytes and count are bounded. Obsolete line folding and conflicting Content-Length/Transfer-Encoding framing are rejected.
- DNS parser resolves a bounded first question, including compression pointers with loop/jump limits.
- TLS parser extracts SNI from a complete ClientHello contained in one TLS record.
- C++ invokes HTTP parsing for TCP destination port 80, DNS parsing for UDP port 53 and ClientHello SNI parsing for TCP destination port 443.

The parser algorithms use safe Rust. Unsafe code is confined to the documented pointer/slice conversion at the C ABI boundary, with explicit input/output pointer contracts. No parser currently receives reassembled TCP streams; segmented HTTP requests and fragmented TLS ClientHello messages remain incomplete until TCP/handshake reassembly is implemented.

## Control plane

.NET 8 currently provides a P/Invoke CLI for ABI self-test, diagnostics, interface listing and capture control/counters. It does not yet provide REST, WebSocket, persistent sessions, bounded event orchestration, output sinks, Windows Service hosting or SIEM integrations.

## ABI rules

1. Public structures carry a size field.
2. ABI version mismatches return ARGOS_STATUS_UNSUPPORTED.
3. Handles are allocated and released by the native library.
4. No C++ standard-library types cross the ABI.
5. Exported functions use C linkage and an explicit calling convention.
6. Callback packet memory is borrowed and valid only for the callback duration.
7. Any cross-thread retention requires an owned copy and explicit queue bounds.

## Next engineering increments

1. Complete and test Linux capture statistics, packet-ring overflow visibility, shutdown races and malformed ring metadata handling; validate counter semantics against controlled packet injection.
2. Compile and test the optional Windows NDISAPI adapter against a pinned SDK/import library and a supported WinpkFilter driver on Windows 11; never silently install its driver.
3. Add C++ IP fragment handling and a bounded TCP flow table/reassembler with explicit overlap, retransmission, gap, timeout and eviction policies.
4. Expand the Rust L7 integration to reassembled TCP streams, full DNS responses/resource records, HTTP body framing and TLS handshake fragmentation.
5. Complete DNS response/resource-record decoding, TLS handshake fragmentation and HTTP message/body framing.
6. Add C# configuration, diagnostics, bounded orchestration, PCAPNG/JSONL and Prometheus output.
7. Add fuzzing, sanitizer builds, property tests, packet replay tests, performance benchmarks, SBOM and signed release packaging.

Each increment requires executable tests before it is described as implemented.
