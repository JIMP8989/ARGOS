# ARGOS data flow, ownership and event contracts

**Baseline:** `main@9b5f37abaca27f271d8e00cabd2d740710052e3a`.

## 1. Implemented path

```text
NIC
 -> Linux AF_PACKET socket
 -> TPACKET_V3 mmap RX ring
 -> C capture worker
 -> C++ argos_engine_process_packet()
 -> Ethernet / VLAN / IPv4 or IPv6 extension decode
 -> TCP/UDP header metadata
 -> Rust packet-payload parser calls (HTTP / DNS / TLS SNI)
 -> native atomic counters
 -> .NET CLI polls capture + engine statistics
```

Windows has an optional, unvalidated NDISAPI adapter; macOS uses an unsupported stub. The capture callback receives borrowed ring bytes only for callback duration.

## 2. Target pipeline (not implemented end-to-end)

```text
NIC
 -> capture adapter
 -> bounded ingress / owned packet buffer
 -> link decoder
 -> IPv4/IPv6 fragment descriptor
 -> IP reassembler (payload output)
 -> transport decoder
     ├─ TCP -> FlowManager -> TCP reassembler -> ordered byte stream -> Rust registry
     ├─ UDP -> datagram parser / DNS
     └─ ICMP/ICMPv6 classifier
 -> normalized bounded events + counters
 -> public ABI / .NET session host
 -> REST (query/control) + bounded WebSocket (events)
 -> SQLite / JSONL / PCAPNG / Prometheus (future)
 -> ARGOS Studio
```

## 3. State of each edge

| Edge/component | State | Evidence boundary |
|---|---|---|
| NIC → Linux capture | IMPLEMENTED | Source exists; physical capture, loss and stress tests NOT ACCEPTED |
| Capture → decoder | IMPLEMENTED | Engine-backed capture calls packet processing synchronously |
| Decoder L2–L4 | PARTIAL | Bounded frame parsing; no reassembly integration |
| IP fragment descriptor → IP reassembler | NOT IMPLEMENTED | Standalone reassembler exists, adapter absent |
| IP reassembly | IMPLEMENTED isolated | Unit test source exists; execution depends on CI run and environment |
| TCP Flow Manager/reassembly | NOT IMPLEMENTED | Design only |
| Rust protocol parsing | PARTIAL | Packet-level parser calls; no reconstructed stream |
| Public ABI | IMPLEMENTED | ABI v2; no flow/event/session DTO surface |
| .NET control plane | PARTIAL | CLI/PInvoke; no REST/WS/session manager |
| Storage/export | NOT IMPLEMENTED | No SQLite/JSONL/PCAPNG/Prometheus writer |
| Studio live data | NOT IMPLEMENTED | UI uses demo fixtures |
 
## 4. Ownership and lifetimes

- Linux TPACKET_V3 packet bytes are borrowed from the mmap ring. The engine parses synchronously before the block is returned to the kernel.
- User callbacks must not retain packet pointers after callback return.
- Any asynchronous consumer must copy into a bounded owned buffer or hold an explicitly defined lease whose lifetime outlives consumption.
- BufferPool consumers own a generational `BufferHandle`; release exactly once. A raw pointer is not an ownership token.
- IP reassembly copies fragment payload bytes before returning. Completion transfers a handle to the caller; release on every success and error path.
- TCP stream chunks must have explicit lifetime (callback-scoped immutable view or ref-counted/leased bounded storage); never expose a pointer into a reusable capture ring.
- Shutdown order: stop ingress, signal worker, join worker, drain/cancel consumers, release flow/reassembly leases, unmap/close capture resources, then destroy engine/pool.

## 5. Time, ordering and counters

- Use monotonic time for fragment/flow expiry, timeout and latency intervals.
- Use UTC ISO-8601 for event timestamps.
- Preserve capture timestamp and source clock semantics separately; do not assume all backends use identical clock domains.
- Distinguish packets observed, accepted by kernel/ring, delivered to callback, parsed, dropped due to ring pressure, rejected as malformed and discarded by resource caps.
- Counter names must specify unit, scope, reset behavior and whether kernel/interface drops are included.

## 6. Event envelope (proposed)

Do not treat this as an implemented ABI. The first producer/consumer PR must define and contract-test the exact DTO.

Required envelope candidates:
- `schema_version`: integer schema version.
- `event_id`: monotonic session-local sequence or documented UUID.
- `observed_at`: UTC timestamp.
- `session_id`: opaque capture-session identifier.
- `event_type`: versioned enum.
- `data`: typed event payload with explicit maximum lengths.

Avoid unbounded arbitrary maps and packet payloads. Include provenance and quality indicators (e.g. capture loss, truncated, reassembly gap, overlap-tainted) where they materially affect interpretation.

## 7. Backpressure and privacy

- Every queue, event fanout, flow table, reassembly buffer and client subscription is bounded.
- Slow consumers are dropped/disconnected or receive explicit gap markers; they must not block capture indefinitely.
- API binds to loopback by default; remote access requires explicit authentication and authorization.
- Do not persist HTTP bodies, cookies, credentials, TLS secrets or arbitrary payloads by default.
- Export and retention require explicit opt-in, quotas and cleanup semantics.

## Current end-to-end evidence boundary — 2027-01-02

CI #253 passed 8/8 configured jobs. This is not a test of NIC→IP→TCP→L7→API→Studio. IP adapter, TCP/Flow, event DTO, REST/WS and Studio live edges remain unimplemented. HP OMEN local execution is NOT RUN. See [local/beta validation plan](LOCAL_BETA_VALIDATION_PLAN.md).
