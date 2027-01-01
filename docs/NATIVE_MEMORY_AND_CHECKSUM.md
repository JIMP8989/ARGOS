# Native memory pool and checksum modules

## Scope and integration status

This document defines two leaf-level C++20 facilities:
- \`argos::memory::BufferPool\`: bounded fixed-size storage.
- \`argos::checksum\`: Internet checksum calculation and validation.

They are not yet called by \`argos_engine.cpp\`. This is intentional: a library module is not integrated into packet processing merely because it compiles. The packet decoder must later supply trustworthy capture offload metadata and fully reassembled transport datagrams before using transport checksum validation.

## BufferPool: contract and algorithm

The constructor reserves one arena, a free-index vector, and one ownership byte per block. The requested block size is rounded up to \`alignof(std::max_align_t)\`; the caller may use only \`block_size()\` bytes, while the internal stride prevents misalignment of subsequent blocks.

\`acquire()\` locks the pool, pops one index, marks it allocated, increments exact in-use accounting, and returns the slot. Exhaustion returns \`nullptr\`; it never grows the pool. \`release()\` first checks the numeric address range and exact slot boundary, then locks and checks ownership. A foreign pointer, interior pointer, or duplicate release cannot be inserted into the free list.

### Why a mutex rather than the submitted lock-free stack?

The submitted stack stores its next link inside user-visible blocks. A concurrent pop may read that link while a release overwrites it; a tagged head alone does not automatically solve safe node access or reclamation. A correct lock-free design needs a proven reclamation/ownership protocol and platform assumptions. ARGOS currently has no such abstraction. This implementation chooses a bounded, auditable O(1) critical section, avoids ABA entirely, and makes the no-allocation-after-construction property testable. It is thread-safe, but it is **not lock-free** and makes no wait-free latency claim.

### Resource and lifecycle rules

- Total arena bytes are checked for multiplication and alignment overflow.
- All free-list capacity and ownership metadata are allocated during construction.
- \`acquire()\` and \`release()\` do not grow containers.
- The owner must stop/join users before destruction.
- A block must be released exactly once by its owning pool.
- The pool does not validate writes performed by the caller within an acquired block.

## Checksum module: contract

\`internet_checksum\` implements RFC 1071 one's-complement arithmetic over network-order octets. \`transport_checksum\` composes a pseudo-header and segment while replacing the checksum field with zero; spans are joined with correct odd-byte alignment.

Transport validation checks pseudo-header family, protocol number, reserved bytes and length. TCP additionally checks its data offset. UDP checks its own length field. Malformed or truncated context is reported as \`Unverifiable\` or \`Invalid\`, rather than silently accepted.

### Offload semantics

\`OffloadState::Offloaded\` is returned only when the capture backend explicitly supplies that fact. Unknown metadata is not treated as evidence of offload: software validation proceeds. Backends must not set this flag based on a zero checksum alone.

UDP checksum zero means \`NotPresent\` for IPv4 (RFC 768). UDP/IPv6 requires a checksum by default (RFC 8200); the zero-checksum tunnel exception is opt-in and must only be enabled for a deployment satisfying RFC 6935/6936. TCP checksum is mandatory (RFC 9293).

### Important limits

- IPv4 header validation expects exactly the IHL-sized header span, not the whole IP packet.
- TCP/UDP validation expects the complete upper-layer segment/datagram and its matching pseudo-header. Do not pass one captured TCP packet if the logical TCP stream has not been reassembled.
- IPv6 jumbograms and extension-header parsing belong to the caller; this API validates the already-derived upper-layer pseudo-header.
- Checksum validity is not cryptographic integrity and does not authenticate a sender.

## Tests

CMake builds independent native test executables:
- Buffer pool: invalid construction, alignment, exhaustion, foreign/interior pointers, duplicate release, exact accounting, and concurrent reuse.
- Checksums: RFC 1071 vector, IPv4 header valid/corrupt/truncated/offloaded cases, TCP checksum valid/corrupt/zero/offloaded cases, and UDP IPv4/IPv6 zero-checksum policy.

Run:
\`\`\`sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
\`\`\`

ThreadSanitizer/AddressSanitizer runs should be performed on supported runners separately; a passing ordinary test run is not a substitute for sanitizer evidence.
