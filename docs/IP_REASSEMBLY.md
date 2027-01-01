# IP fragment reassembly

## State

The new component implements bounded payload reassembly for IPv4 and IPv6. It is not yet wired into the packet engine. The current engine continues to parse individual frames and does not feed fragments to this component.

## Ownership contract

- One active datagram owns one BufferPool lease.
- add() copies fragment bytes before returning; the capture-ring buffer may then be reused.
- Pending, Duplicate, Invalid, Rejected and ResourceLimit return no handle.
- Complete transfers the BufferHandle to the caller. The caller must call release_completed() exactly once.
- Destruction releases incomplete contexts. A completed lease must be released before the reassembler is destroyed.
- The class is single-owner and not internally thread-safe. Serialize add(), expire(), stats() and release_completed().

## Key normalization

The key contains IP version, 16-byte source/destination, identification and upper-layer protocol/Next Header. IPv4 uses the final four bytes of each address and requires the first twelve bytes to be zero; its ID must fit 16 bits. IPv6 uses all 16 address bytes and a 32-bit fragment identification. For IPv6, the adapter must use the Fragment header's Next Header field and ID, not blindly the base header's Next Header.

## Validation and overlap policy

Offsets are byte offsets and must be divisible by eight. A non-final fragment must have a payload length divisible by eight. Empty fragments, arithmetic overflow and datagrams above max_datagram_size are rejected. The first final fragment establishes a unique final length. Conflicting final lengths, fragments extending beyond the final length, and partial/conflicting overlaps discard the whole context. An exact byte-identical IPv4 retransmission is ignored. All IPv6 overlaps, including exact duplicates, discard the context.

The output is the reassembled fragmentable payload, not a reconstructed IP packet. Header reconstruction, IPv6 extension-header surgery and IPv4 header checksum are integration responsibilities.

## Resource and time bounds

At construction the configured memory budget is checked before the BufferPool allocates its arena. The estimate includes aligned payload blocks, context and interval metadata, and BufferPool per-slot ownership arrays. Each interval vector is reserved up front; add() does not allocate. Capacity exhaustion returns ResourceLimit; active contexts are not silently evicted. Expiration is measured from the first fragment and requires a monotonic millisecond timestamp supplied by the caller. The default timeout is 60 seconds.

## Integration gates

Before engine integration, the decoder must emit a normalized fragment descriptor, preserve IPv6 Fragment-header metadata, and avoid passing non-initial fragments to TCP/UDP parsers. The engine must own one reassembler per capture/engine instance, call expire() periodically, and release completed handles on every success and error path. TCP reassembly and FlowManager remain separate future increments.

## Verification

The dedicated test executable covers out-of-order assembly, BufferHandle ownership, IPv4 exact duplicates, IPv6 overlap rejection, alignment, capacity, expiry, fragment-count limits, final-length conflicts and memory-budget rejection. These tests are authored but must execute in CI before the module is marked PASS.
