# IP fragment reassembly

**Implementation:** `src/core/argos_ip_reassembly.h/.cpp`  
**Runtime integration:** NOT IMPLEMENTED at audited baseline.  
**Test source:** `tests/native/test_ip_reassembly.cpp`; execution evidence must be recorded per CI run.

## 1. Scope

The component reassembles the fragmentable payload of IPv4 and IPv6 datagrams into a bounded BufferPool lease. It does **not** reconstruct the original IPv4/IPv6 header, repair IPv4 header checksum, rewrite IPv6 extension headers or connect itself to the live decoder.

The engine currently identifies fragment metadata but does not pass fragments to this module. Non-initial fragments must not be treated as if they contain a TCP/UDP header.

## 2. API and ownership

- One active datagram owns one BufferPool lease.
- `add()` copies fragment bytes before returning; the capture-ring buffer can then be reused.
- Pending, Duplicate, Invalid, Rejected and ResourceLimit return no completed handle.
- Complete transfers the BufferHandle to the caller; caller must call `release_completed()` exactly once.
- Destruction releases incomplete contexts. All completed leases must be released before the reassembler is destroyed.
- The class is single-owner and not internally thread-safe. Serialize `add()`, `expire()`, `stats()` and `release_completed()`.
- Expiration uses caller-supplied monotonic milliseconds.

## 3. Fragment identity

`FragmentKey` contains IP version, 16-byte source/destination, identification and upper-layer protocol/Next Header.

IPv4:
- final four bytes hold addresses; first twelve bytes must be zero;
- identification must fit 16 bits;
- protocol field is the IPv4 Protocol value.

IPv6:
- all 16 address bytes are significant;
- identification is 32 bits;
- key Next Header must come from the IPv6 Fragment header, not blindly from the base IPv6 header.

The integration adapter must derive the key from the actual packet and must not conflate IPv4-mapped IPv6 with IPv4.

## 4. Input validation and overlap

- Fragment offset is supplied in bytes and must be divisible by eight.
- Non-final fragment payload length must be divisible by eight.
- Empty payloads, arithmetic overflow and datagrams above configured maximum are rejected.
- First final fragment establishes final length; conflicting final lengths or fragments beyond it discard the context.
- Partial or conflicting overlaps discard the context.
- Exact byte-identical IPv4 retransmission is ignored as Duplicate.
- All IPv6 overlaps, including exact duplicates, discard the context.

IPv6 overlap behavior is intentionally conservative and aligns with [RFC 8200](https://www.rfc-editor.org/rfc/rfc8200): discard the entire reassembly context when fragments overlap. IPv4 duplicate behavior is an implementation policy and must be covered by tests. [RFC 8900](https://www.rfc-editor.org/rfc/rfc8900) documents operational risks of IP fragmentation and reassembly.

## 5. Resource/time bounds

Default configuration in `ReassemblyConfig`:
- 256 contexts;
- 65,535-byte maximum datagram payload;
- 128 fragments per datagram;
- 60,000 ms timeout;
- 64 MiB memory budget.

Construction validates budget before BufferPool allocation and includes payload arena, interval metadata and pool bookkeeping in its estimate. Interval vectors reserve capacity at construction; `add()` is intended not to allocate. Capacity exhaustion returns ResourceLimit; active contexts are not silently evicted.

Expiry is measured from first fragment, not refreshed by each fragment. A timestamp earlier than first-seen invalidates the context. Caller must supply a monotonic clock.

## 6. Integration contract

Required engine adapter:
1. Extend/define an internal fragment descriptor with family, source/destination, ID, protocol/Next Header, byte offset, MF flag, payload offset/length and monotonic timestamp.
2. Ensure captured length and IP total/payload length are validated before constructing a span.
3. IPv4: derive offset from 13-bit field multiplied by eight; preserve identification and Protocol.
4. IPv6: retain Fragment header's Next Header and 32-bit ID; correctly handle extension headers before/after Fragment header.
5. Never feed a non-initial fragment into TCP/UDP parsing before completion.
6. Own one reassembler per engine/capture context and serialize access.
7. Call `expire()` periodically using monotonic time.
8. On Complete, pass the payload to the correct upper-layer adapter and release handle on every success/error/cancel path.
9. Reconstruct/normalize required network metadata separately; this module returns payload only.
10. Track pending, duplicate, rejected, expired and resource-drop counters.

## 7. Tests

Authored test source covers:
- out-of-order completion and handle ownership;
- IPv4 exact duplicate and IPv6 overlap rejection;
- invalid offset and non-final length alignment;
- context exhaustion and expiry;
- fragment-count limit;
- final-length conflict;
- IPv6 completion;
- memory-budget rejection.

Additional integration tests required:
- malformed/truncated IPv4 and IPv6 fragment headers;
- IPv4 reserved/DF/MF combinations and maximum datagram boundary;
- IPv6 extension chain and Fragment-header ordering;
- identical and conflicting fragment data;
- timeout boundary and monotonic clock regression;
- context reuse, release exactly once, shutdown with pending/completed contexts;
- engine integration with TCP/UDP parser proving no partial fragment leaks upward;
- fuzz target for descriptor and interval insertion.

## 8. Verification status

Source implementation and test source are present. This documentation audit did not execute CMake/CTest or run the test binary. Therefore test execution is NOT RUN in this audit; use CI logs tied to a specific SHA for PASS evidence.

## Current integration state — 2027-01-02

CI #253 passed configured native tests including the isolated IP reassembly target. This is PASS for the leaf test suite only. Decoder→reassembler adapter, expiry scheduling, transport handoff and release on all success/error/cancel paths remain NOT IMPLEMENTED. Status: IMPLEMENTED isolated / CI PASS for existing tests / integration NOT IMPLEMENTED / owner acceptance NOT ACCEPTED. See [current status](CURRENT_STATUS_AND_PROGRESS.md).
