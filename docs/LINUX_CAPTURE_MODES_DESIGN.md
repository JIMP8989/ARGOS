# ARGOS Linux capture modes design (ARG-006)

**Status:** design proposal; not implemented.  
**Backend:** AF_PACKET / TPACKET_V3.  
**Current default intent:** incoming-only, non-promiscuous.  
**Audited source:** `src/capture/argos_capture_linux.c`.

## 1. Current behavior and source risk

The Linux backend opens an AF_PACKET/SOCK_RAW socket, configures TPACKET_V3 and an RX ring, binds the interface and attempts `PACKET_IGNORE_OUTGOING=1` under a compile-time guard. The return value is ignored. Therefore outgoing exclusion is an intent, not a guaranteed behavior on every kernel/header combination.

The current public `argos_capture_config` has block size/count, frame size and retire timeout only. It has no direction or promiscuous flag. The backend does not explicitly enable promiscuous mode.

## 2. Proposed public configuration

If approved for implementation, add a final `uint32_t capture_flags` field to `argos_capture_config`, preserving prior field order. Read it only when `struct_size` reaches the end of the field.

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
- incoming-only: prefer kernel PACKET_IGNORE_OUTGOING when supported, but check setsockopt result. If unavailable, attach a classic socket BPF filter using `SKF_AD_PKTTYPE` and reject PACKET_OUTGOING.
- outgoing-only: socket filter accepts only PACKET_OUTGOING.
- both: do not set ignore-outgoing and do not attach a direction filter.
- if required filter cannot be installed, fail capture setup explicitly; do not claim the requested direction.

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

Pure configuration tests (no raw socket privilege):
- flags 0;
- each direction individually;
- both directions;
- each valid promiscuous combination;
- unknown bit;
- legacy struct size;
- exact new size;
- truncated/intermediate size.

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

CI #253 proves build/test on a GitHub Ubuntu runner, not physical NIC capture or validation of each capture mode. Keep reliability/performance claims NOT VERIFIED until kernel, NIC, driver, permissions, workload, drops and stop behavior are measured. See [local/beta plan](LOCAL_BETA_VALIDATION_PLAN.md).
