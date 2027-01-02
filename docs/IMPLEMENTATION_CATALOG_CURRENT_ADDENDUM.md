# ARGOS — implementation catalog current addendum

**Snapshot:** 2027-01-02 UTC  
**main SHA:** `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`  
**Post-merge CI:** [run #275](https://github.com/JIMP8989/ARGOS/actions/runs/53251002281) — SUCCESS, 8/8 required jobs.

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

## ARG-018 — sanitizers and fuzz smoke

| Capability | Evidence | State |
|---|---|---|
| ASan | Run 53250783441, CTest 7/7 | PASS on GitHub Ubuntu runner |
| UBSan | Run 53250783441, CTest 7/7 | PASS on GitHub Ubuntu runner |
| TSan | Run 53250783441, CTest 7/7 | PASS on GitHub Ubuntu runner |
| HTTP/1 fuzz | Run 53250783473, 1,000 iterations | PASS smoke |
| DNS fuzz | Run 53250783473, 1,000 iterations | PASS smoke |
| TLS ClientHello fuzz | Run 53250783473, 1,000 iterations | PASS smoke |

The workflows are non-blocking and are not required Ruleset checks. These results do not establish HP OMEN L6, sustained fuzzing, corpus retention, or benchmark acceptance.
