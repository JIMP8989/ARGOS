# ARGOS — implementation catalog current addendum

**Snapshot:** 2027-01-02 UTC  
**main SHA:** `2764c81d2503c924750b7007c904cf7f410b42ef`  
**Post-merge CI:** [run #271](https://github.com/JIMP8989/ARGOS/actions/runs/53249799096) — SUCCESS, 8/8 required jobs.

This addendum supersedes the older Linux-capture status and evidence snapshot in [IMPLEMENTATION_CATALOG.md](IMPLEMENTATION_CATALOG.md). The original catalog remains preserved as a historical audit artifact; use this addendum for current capture status.

## Current capture capability

| Capability | Current implementation | Evidence | Acceptance |
|---|---|---|---|
| Linux direction filtering (CAP-001) | INCOMING default, OUTGOING, BOTH; PACKET_IGNORE_OUTGOING with cBPF fallback; degraded-state flag | PR #19, CI #266, post-merge #267 | Source/CI implemented; physical Linux NIC NOT VERIFIED |
| TPACKET_V3 metadata (CAP-002) | Whole-block prevalidation, malformed-block counter, rate-limited warning, TP_STATUS_KERNEL release | PR #21, CI #270, post-merge #271 | Source/CI implemented; physical ring fault injection NOT VERIFIED |
| Windows NDISAPI | Optional adapter; default CI builds stub with ARGOS_WITH_NDISAPI=OFF | Native Windows CI | NOT VERIFIED; SDK/driver/hardware required |
| macOS capture | Stub | Native macOS build | NOT IMPLEMENTED |

## Test inventory

- Six common CTest executables run on Windows/macOS CI.
- Ubuntu runs those six plus Linux-only `argos_tpacket3_tests` (7/7).
- New tests cover direction config/ABI policy, unsupported-option fallback, malformed TPACKET metadata, offset overflow, malformed-block count and block release.
- The tests are synthetic/CI tests. They do not establish physical capture, packet-loss performance, shutdown soak, or hardware acceptance.

## Unchanged product gates

- Weighted functional progress remains 28% provisional; no recalculation is made by this addendum.
- HP OMEN L0-L7 validation remains NOT RUN.
- CAP-001/002 are not accepted until Linux host/NIC validation and ring fault injection.
- CAP-003 lifecycle, CAP-004 drop counters, TCP reassembly, Flow Manager, API/WS and live Studio remain pending.
- Windows CI uses the stub; it is not NDISAPI verification.
- Product remains NO-GO / NOT ACCEPTED; beta NOT READY.
