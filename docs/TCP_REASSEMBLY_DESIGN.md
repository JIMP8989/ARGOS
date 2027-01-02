# ARGOS TCP stream reassembly design (ARG-003)

**Status:** design only. **Implementation:** NOT IMPLEMENTED. **Integration:** NOT IMPLEMENTED.  
**Depends on:** Flow Manager contract and IP/transport pipeline.  
**Normative protocol reference:** [RFC 9293 — TCP](https://www.rfc-editor.org/rfc/rfc9293).

## 1. Scope and non-goals

Reconstruct bounded bidirectional TCP byte streams from observed segments, tolerate reordering and retransmission, detect overlaps/gaps, enforce memory/time limits and signal incomplete/ambiguous data to protocol parsers.

Not in scope: TCP endpoint behavior, active retransmission, connection termination, TLS decryption, application-specific normalization or persistent packet capture.

## 2. Flow identity

Use a canonical bidirectional 5-tuple: address family, two endpoints (16-byte address + port) and protocol. Preserve address family explicitly; do not collapse IPv4-mapped IPv6 into IPv4 without checking family. Sort endpoint pairs deterministically to obtain one connection key independent of packet direction.

Each connection has two independent directional states. Track a monotonically assigned generation so a reused 4-tuple is not mistaken for an old connection. Ambiguous direction or malformed tuple must not reach L7.

## 3. TCP state

Track SYN_SENT, SYN_RECEIVED, ESTABLISHED, MIDSTREAM, FIN_WAIT, CLOSING, CLOSED and EXPIRED (or an equivalent documented state machine). Handle:
- initial SYN and retransmitted SYN;
- reverse SYN+ACK and final ACK;
- capture beginning midstream;
- SYN/FIN consuming sequence space;
- FIN in each direction;
- RST immediate close;
- timeout and tuple reuse;
- handshake anomalies and capture loss.

Do not infer a fully established connection solely from observed payload. Mark incomplete handshake and capture quality.

## 4. Sequence arithmetic and insertion

Use TCP serial arithmetic modulo 2^32 as specified by RFC 9293. The active comparison window must remain below 2^31 to keep ordering unambiguous.

Represent payload as half-open sequence intervals. Validate sequence arithmetic and payload length before allocation. Advance the next contiguous sequence exactly once; never deliver duplicate bytes twice.

- Identical fully covered retransmission: deduplicate.
- Out-of-order non-overlapping segment: retain as bounded pending interval.
- Adjacent intervals: coalesce without copying unbounded data.
- Partial overlap with identical bytes: preserve unique-byte accounting and merge.
- Conflicting overlap: deterministic policy and explicit taint/close signal.
- Out-of-window or serially ambiguous segment: reject and count.
- Gaps: expose gap markers; do not fabricate bytes to make a stream contiguous.

Counters should distinguish observed bytes, unique bytes, delivered bytes, retransmissions, identical/conflicting overlaps, gaps, out-of-window segments and resource drops.

## 5. Overlap policy

Recommended first release: **strict conflict handling**. Exact retransmissions are deduplicated. Any conflicting overlap marks the direction/connection tainted and stops trusted L7 parsing for that direction (or closes it under an explicitly selected strict mode).

Do not silently choose LAST_WINS. FIRST_WINS can be deterministic but may diverge from the destination endpoint's interpretation; if selected, retain a tainted quality flag and document endpoint-differential risk. Parser consumers must never present tainted bytes as trustworthy content.

## 6. Resource and timeout policy

The following are proposed starting values only; they are not implemented or benchmark-validated:

| Resource | Initial proposal |
|---|---:|
| Active connections | 4,096 |
| Pending intervals per direction | 128 |
| Pending bytes per direction | 1 MiB |
| Pending bytes per connection | 2 MiB |
| Global TCP reassembly budget | 64 MiB |
| SYN_SENT/SYN_RECEIVED timeout | 30 s |
| ESTABLISHED idle timeout | 300 s |
| FIN_WAIT/CLOSING timeout | 30 s |
| MIDSTREAM timeout | 60 s |
| CLOSED retention | 2 s |

Revisit using measured workload and threat model. Enforce per-direction, per-flow and global limits. Expire with monotonic time. No unbounded map/vector growth and no capture-thread blocking.

## 7. Backpressure and eviction

When a cap is reached:
1. reject the new interval without blocking capture;
2. increment a specific counter and rate-limit diagnostics;
3. reclaim already CLOSED entries;
4. expire incomplete handshakes and stale MIDSTREAM entries according to documented policy;
5. never silently evict an established stream with no observable event;
6. mark any downstream consumer gap or truncation.

Define deterministic ordering for eviction and stable close reasons.

## 8. Ownership and concurrency

- Capture callback memory is borrowed only until callback return.
- Copy payload into bounded owned storage before asynchronous use.
- A flow has one serialized mutator or a proven synchronization strategy.
- Parser views must have callback-scoped lifetime or an explicit lease.
- Shutdown stops ingress, joins workers, drains/cancels parser consumers, releases all interval buffers and only then destroys pools.
- Flow table locks must not be held while calling external parsers, UI or event subscribers.

## 9. Tests before integration

Unit tests:
- ordered and out-of-order segments;
- identical retransmission;
- partial/adjacent overlaps;
- conflicting overlaps and taint;
- sequence wrap-around;
- SYN/FIN sequence consumption;
- RST;
- gap and capture begins midstream;
- invalid/out-of-window sequence;
- 4-tuple reuse and generation;
- per-direction/per-flow/global memory limits;
- timeout boundaries and monotonic clock regression;
- concurrent insert/expire/close and shutdown.

Integration tests:
- IPv4 and IPv6, with and without IP fragments;
- segmented HTTP request headers and TLS ClientHello across TCP segments;
- multiple messages per stream;
- parser cancellation and lease release;
- capture drop propagates stream quality flags;
- stress/soak with bounded RSS.

Fuzz target must exercise segment insertion, sequence arithmetic, overlap, interval merge and close transitions.

## 10. Implementation gate

Do not start Rust stream parser integration until the reassembler exposes a tested API for ordered contiguous bytes, gap notifications, end-of-stream, taint status, bounded lifetime and backpressure. Do not claim TCP reassembly from this design document.

## Current implementation state — 2027-01-02

This remains DESIGN ONLY. TCP reassembly and Flow Manager are not implemented in the current source tree. Numeric limits in this document are proposals, not approved or benchmarked runtime settings. CI #253 cannot establish PASS for absent functionality. Implement flow contract and resource bounds first, then unit/negative/integration/fuzz/sanitizer tests. Do not claim stream inspection before those gates pass. See [current status](CURRENT_STATUS_AND_PROGRESS.md).
