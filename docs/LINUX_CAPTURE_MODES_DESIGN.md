# ARGOS Linux capture modes design (ARG-006)

**Status:** CAP-001 direction flags and Linux filtering implemented in this change; CI pending. Physical Linux capture remains NOT VERIFIED.  
**Backend:** AF_PACKET / TPACKET_V3.  
**Current default intent:** incoming-only, non-promiscuous.  
**Audited source:** `src/capture/argos_capture_linux.c`.

## 1. Current behavior and source risk

The Linux backend opens an AF_PACKET/SOCK_RAW socket, configures TPACKET_V3 and an RX ring, then applies the requested direction filter before starting the worker. `PACKET_IGNORE_OUTGOING` is checked; `ENOPROTOOPT` triggers a warning and a classic BPF fallback. If both incoming filters are unavailable, capture continues non-fatally and reports `ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED`. Other errors from `PACKET_IGNORE_OUTGOING` fail setup.

`argos_capture_config` now appends an optional `capture_flags` field. Legacy five-field callers retain the incoming-only default. Windows returns UNSUPPORTED for explicit direction flags until equivalent filtering is implemented; the stub remains UNSUPPORTED. Promiscuous mode remains outside this change.

## 2. Proposed public configuration

The implementation appends `uint32_t capture_flags` after all legacy fields. It reads the field only when `struct_size` reaches the full appended field; the exact legacy size remains accepted, while intermediate sizes are rejected.

Proposed flags:
- `ARGOS_CAPTURE_FLAG_INCOMING = 0x00000001`
- `ARGOS_CAPTURE_FLAG_OUTGOING = 0x00000002`
- `ARGOS_CAPTURE_FLAG_PROMISCUOUS = 0x00000004`
- `ARGOS_CAPTURE_FLAG_DIRECTION_MASK = INCOMING | OUTGOING`

Semantics:
- flags 0: historical default incoming-only, non-promiscuous;
- INCOMING: incoming only;
- OUTGOING: outgoing only;
- INCOMING|OUTGOING: both directions;
- PROMISCUOUS: combine with selected direction;
- unknown bits: INVALID_ARGUMENT.

Do not add an ambiguous "default both" mode. This is a proposal; the current ABI does not contain these flags.

## 3. ABI compatibility

- Preserve existing field order and append only.
- Validate minimum legacy size before reading legacy fields.
- Read the new field only when `struct_size >= offsetof(argos_capture_config, capture_flags) + sizeof(capture_flags)`.
- Decide and test one rule for intermediate struct sizes; never read beyond declared size.
- Test legacy struct, exact new struct, truncated/intermediate size and unknown bits.
- Do not change `ARGOS_ABI_VERSION` until compatibility policy is reviewed. An optional appended field is not automatically safe unless every backend validates sizes consistently.
- Windows must return UNSUPPORTED for explicit direction/promiscuous flags until equivalent semantics are implemented; never silently ignore them.
- Stub backend remains UNSUPPORTED.

## 4. Linux direction filtering

Use packet-type metadata, not MAC-address heuristics:
- incoming-only (default): prefer kernel `PACKET_IGNORE_OUTGOING`; on `ENOPROTOOPT`, log a warning and try cBPF using `SKF_AD_PKTTYPE`. If both mechanisms fail, continue non-fatally and expose `ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED`. Any other error from `PACKET_IGNORE_OUTGOING` fails setup.
- outgoing-only: attach cBPF accepting only `PACKET_OUTGOING`; failure is fatal because the requested direction cannot be guaranteed.
- both: do not install a direction filter.
- The filter uses packet-type metadata, never MAC-address heuristics.

Do not infer direction from source/destination MAC: bridges, VLANs, virtual NICs and locally administered addresses make this unreliable.

## 5. Promiscuous mode

Use per-socket `packet_mreq` with `PACKET_ADD_MEMBERSHIP` and `PACKET_MR_PROMISC`. Avoid changing global interface flags. Keep membership associated with socket lifetime; socket close releases it. Return PERMISSION_DENIED for privilege failure and preserve errno for diagnostics.

Promiscuous capture is opt-in and must not be enabled by default.

## 6. Setup and rollback sequence

1. Validate struct size and flags before allocating resources.
2. Resolve interface index.
3. Create socket and configure PACKET_VERSION/RX_RING.
4. Bind socket.
5. Apply direction filter and verify syscall result.
6. Apply promiscuous membership if requested.
7. mmap ring.
8. Initialize synchronization and worker.
9. Publish output capture handle only after all steps succeed.
10. On any error, unwind in reverse order and preserve the primary failure status.
11. Stop: signal worker, join, unmap, close socket and release references.

Do not start worker before filters and memberships are installed.

## 7. Unit and integration tests

Pure configuration and policy tests (no raw socket privilege):
- flags 0;
- each direction individually;
- both directions;
- each valid promiscuous combination;
- unknown bit;
- legacy struct size;
- exact new size;
- truncated/intermediate size;
- `ENOPROTOOPT` is non-fatal and selects fallback/degraded behavior;
- non-`ENOPROTOOPT` syscall failures are fatal.

Linux integration tests in an isolated namespace/lab:
- inbound host-directed packet;
- locally generated outgoing packet;
- loopback;
- OTHERHOST traffic from a second machine or controlled bridge;
- each direction combination;
- promiscuous/non-promiscuous behavior;
- filter setup failure and permission denial;
- cleanup after partial setup failure.

## 8. Performance and counters

Linux kernel PACKET_MMAP uses a configurable mmap circular buffer and can reduce per-packet syscall overhead; it does not guarantee zero loss. Export distinct packet/drops/freeze counters and document their source/semantics. Measure NIC/driver drops separately where available. Benchmark with named kernel, NIC, driver, ring geometry, CPU, traffic mix, packet rate and duration.

Reference: [Linux kernel Packet MMAP documentation](https://docs.kernel.org/networking/packet_mmap.html).

## Current validation boundary — 2027-01-02

CI validates configuration/policy helpers and compilation on GitHub runners, not physical NIC capture or runtime packet-direction filtering. Keep reliability/performance claims NOT VERIFIED until kernel, NIC, driver, permissions, workload, drops and stop behavior are measured. See [local/beta plan](LOCAL_BETA_VALIDATION_PLAN.md).
