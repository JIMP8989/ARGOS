# Native BufferPool and checksum modules

**Sources:** `src/core/argos_buffer_pool.*`, `argos_checksum.*`, `argos_icmp.*`.  
**Integration state:** leaf modules; not all are connected to the live packet pipeline.

## 1. BufferPool

### Purpose and layout

`argos::memory::BufferPool` provides bounded fixed-size storage for packet/reassembly workloads. Construction validates non-zero dimensions, alignment and multiplication overflow, then allocates:
1. one contiguous byte arena;
2. a free-slot index vector reserved to full capacity;
3. allocation-state bytes;
4. 64-bit generation counters.

The configured block size is usable payload capacity; alignment padding is internal.

### Acquire/release contract

- `acquire()` locks the pool, removes a free slot, increments its generation and returns `BufferHandle{data,index,generation}`.
- Exhaustion returns an empty handle; it must not allocate an unbounded fallback.
- `release()` validates slot index, exact pointer, allocated state and generation.
- Stale/double/foreign/interior releases are rejected.
- A slot is retired rather than allowing generation wrap.
- Owner must stop/join all users before destroying the pool.

### Concurrency choice

The implementation uses a mutex-protected O(1) free list. It is thread-safe for its documented operations but is **not lock-free or wait-free**. A lock-free stack would require a sound reclamation protocol; a tagged head alone does not make concurrent node-link access safe.

## 2. Checksum

`argos::checksum` implements Internet one's-complement checksum arithmetic over network-order octets, following [RFC 1071](https://www.rfc-editor.org/rfc/rfc1071). It preserves word alignment across spans and pads a final odd octet on the right.

Transport checksum validation combines pseudo-header and transport bytes while treating the checksum field as zero. Validation checks family, protocol, reserved bytes and length; TCP data offset and UDP length are validated.

### Offload and protocol policy

- `OffloadState::Offloaded` is used only when backend metadata explicitly reports offload.
- Unknown offload metadata is not proof of offload; perform software validation.
- UDP checksum zero is NotPresent for IPv4 (RFC 768).
- UDP/IPv6 checksum is required by default (RFC 8200); zero is rejected unless a narrowly scoped tunnel exception is explicitly enabled under RFC 6935/6936.
- TCP checksum is mandatory (RFC 9293).
- A checksum detects accidental corruption; it is not cryptographic authentication.

### Caller responsibilities

- IPv4 header validator receives exactly IHL-sized header.
- TCP/UDP validation receives the complete segment/datagram and matching pseudo-header.
- IPv6 extension parsing and jumbogram policy are caller responsibilities.
- Do not validate a partial TCP fragment as if it were a complete segment.
- NIC checksum offload may affect captured checksum fields; source metadata must be trustworthy.

## 3. ICMP module

`argos_icmp` is a standalone parser/classifier. The live engine does not yet integrate it into normalized event output. Keep parsing bounded, distinguish ICMPv4 from ICMPv6, validate minimum lengths and do not treat echo payload as trusted application data.

## 4. Tests and verification

Authored native suites cover BufferPool bounds/alignment/exhaustion, stale and invalid handles, accounting and concurrent reuse; checksum RFC vectors, IPv4 header, TCP and UDP zero-checksum policy; and ICMP parser cases.

Source tests are not execution evidence. Run:
```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

ASan/UBSan and TSan must be separate builds on supported toolchains. Record exact compiler, OS, flags, SHA, command, exit code and sanitizer logs.

## Current integration/evidence state — 2027-01-02

BufferPool, checksum and ICMP remain leaf modules, not a complete live pipeline. CI #253 passed configured native tests; it did not run ASan/UBSan/TSan or soak on the owner laptop. Checksum/ICMP integration with complete datagrams/events and BufferPool integration with IP/TCP remain pending. BufferPool uses a mutex; do not describe it as lock-free. See [local/beta plan](LOCAL_BETA_VALIDATION_PLAN.md).
