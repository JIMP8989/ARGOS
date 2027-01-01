# Native memory pool and checksum modules

## Scope and integration status

This document defines two C++20 facilities:
- \`argos::memory::BufferPool\`: bounded fixed-size storage.
- \`argos::checksum\`: Internet checksum calculation and validation.

These leaf modules are compiled into the native library, but the packet decoder does not yet call them. Integration requires capture offload metadata and complete IP/TCP datagrams; checking an individual TCP packet before stream reassembly would produce misleading results.

## BufferPool

### Memory layout and construction

The constructor validates non-zero dimensions, rounds each slot stride to \`alignof(std::max_align_t)\`, checks multiplication/alignment overflow, and allocates:
1. One contiguous byte arena.
2. A vector of free slot indices with full capacity reserved.
3. One allocation-state byte and one 64-bit generation counter per slot.

The requested block size is the usable byte count. Padding belongs to the internal stride and is not exposed as extra capacity.

### Acquire/release and ownership

\`acquire()\` locks the pool, removes one free index, advances that slot's generation and returns \`BufferHandle{data,index,generation}\`. Exhaustion returns an empty handle. \`release()\` validates index, exact address, allocated state and generation before returning the index.

The generation token matters: a raw pointer alone cannot distinguish an old duplicate release arriving after the same address has already been reallocated. The stale token is rejected even after reuse. A slot is retired rather than allowing its 64-bit generation to wrap.

All free-list storage is reserved at construction, so successful acquire/release operations do not grow a container or allocate memory. The owner must stop/join users before destroying the pool.

### Why mutex instead of the submitted lock-free stack?

The original design stored next pointers inside the blocks. A concurrent pop could read that link while a release overwrote it; a tagged head alone does not establish safe node access/reclamation. A proven lock-free implementation would need a separate reclamation protocol and platform assumptions. ARGOS currently has no such abstraction. This implementation chooses an auditable O(1) critical section, eliminates ABA and reports honestly: thread-safe, not lock-free, and not wait-free.

## Checksum module

\`internet_checksum\` implements RFC 1071 one's-complement arithmetic over network-order octets. Its accumulator preserves word alignment across spans and pads a final odd octet on the right. \`transport_checksum\` combines the pseudo-header and transport bytes while treating the checksum field as zero.

Validation checks pseudo-header family, protocol number, reserved bytes and length. TCP also validates its data offset; UDP validates its own length field. Incomplete or inconsistent context is not accepted as valid.

### Offload and protocol policy

\`OffloadState::Offloaded\` is returned only when the capture backend explicitly reports offload. Unknown metadata is not evidence of offload, so software validation proceeds. A backend must never infer offload solely from a zero field.

- UDP checksum zero means \`NotPresent\` for IPv4 (RFC 768).
- UDP/IPv6 requires a checksum by default (RFC 8200); zero is rejected unless the caller explicitly enables the narrowly scoped tunnel exception defined by RFC 6935/6936.
- TCP checksum is mandatory (RFC 9293).

### Boundaries

- IPv4 header validation receives exactly the IHL-sized header, not the full IP packet.
- TCP/UDP validation receives the complete upper-layer segment/datagram and its matching pseudo-header.
- IPv6 extension-header parsing and jumbogram policy belong to the caller.
- A checksum is an error-detection mechanism, not cryptographic authentication.

## Tests and local commands

The independent native suites cover pool bounds, alignment, exhaustion, foreign/interior and stale handles, exact accounting, concurrent reuse, RFC 1071 vector, IPv4 header validation, TCP validation and UDP IPv4/IPv6 zero-checksum policy.

\`\`\`sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
\`\`\`

ASan/TSan should be run separately on supported environments. A normal test pass is not sanitizer evidence.
