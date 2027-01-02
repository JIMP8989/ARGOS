# ARGOS technical rectification status

**Audit date:** 2027-01-02  
**Audited canonical main SHA:** `687d875b741e99b80d5cc1094752ac64a9a61a78`  
**Repository:** `JIMP8989/ARGOS` (public)  
**Scope:** repository source/documentation review and GitHub metadata; no local build or physical hardware test was run in this audit.

## 1. Executive verdict

**Engineering foundation: verified. Production readiness: NO-GO / NOT ACCEPTED.**

The repository has a working multi-language build/CI foundation and implemented leaf components. The main data path is still incomplete: IP reassembly is isolated, TCP reassembly and Flow Manager are absent, protocol parsers consume individual packet payloads, the .NET host is CLI-only, and Studio dashboard data is simulated.

## 2. GitHub governance snapshot (API read, 2027-01-02)

| Check | Observed result | Classification |
|---|---|---|
| `main` HEAD | `687d875b741e99b80d5cc1094752ac64a9a61a78` | VERIFIED |
| Branch protection flag | `protected: true` | VERIFIED |
| Ruleset | ID `31068232`, `Protect main`, enforcement `active` | VERIFIED |
| Ruleset target | `~DEFAULT_BRANCH` | VERIFIED |
| Bypass actors | empty; `current_user_can_bypass=never` | VERIFIED |
| Rules | deletion, non_fast_forward, pull_request, required_status_checks | VERIFIED |
| PR approval | one approval; stale approval dismissal enabled | VERIFIED |
| Required checks | strict mode, eight contexts | VERIFIED |
| Open PRs | zero at the pre-PR audit query; PR #13 opened afterward | VERIFIED AT QUERY TIME |
| Remote branches | `main` only before documentation work branch was created; see note below | VERIFIED AT QUERY TIME |
| CI run #246 | completed/success, 8/8 jobs on SHA `687d875...` | PASS (CI jobs only) |
| Functional direct-push rejection | no real Git client test in this audit | NOT VERIFIED |
| Functional force-push rejection | no real divergent force-push test in this audit | NOT VERIFIED |

Required check contexts:
1. `Rust`
2. `.NET control plane`
3. `Bash orchestrator (ubuntu-latest)`
4. `Native (ubuntu-latest)`
5. `Bash orchestrator (macos-latest)`
6. `Native (windows-latest)`
7. `ARGOS Studio (React / TypeScript)`
8. `PowerShell orchestrator (windows-latest)`

The API's legacy `protection.enabled=false` field does not override the active ruleset; the branch endpoint reports `protected=true`. A ruleset configuration read is not a functional enforcement test. Previous connector attempts to move main refs returned `UNKNOWN Action failed`; that response is not proof of a protected-branch rejection.

**Documentation update branch:** `docs/reconciliation-2027-01` was created from the audited main SHA for this documentation-only PR. It is not a canonical branch and is not merged. The branch inventory is therefore expected to include it until the PR is reviewed/merged and the branch is removed.

## 3. Repository audit scope

Recursive Git tree at the audited SHA: 66 tracked files. Inspected:
- root README, contribution and security policy;
- all 12 files under `docs/`;
- CMake and GitHub Actions workflow;
- C ABI header and engine/decoder;
- Linux and optional Windows capture adapters;
- BufferPool, checksum, ICMP and IP reassembly source;
- Rust parser and internal FFI;
- .NET CLI and its contract test;
- Studio App, API probe and mock fixtures;
- native tests and local verification scripts.

This was source review through GitHub; no source was compiled or executed locally during this audit.

## 4. Functional capability status

| Subsystem | Status | What the source establishes | What remains |
|---|---|---|---|
| Linux capture | IMPLEMENTED / NOT ACCEPTED | AF_PACKET, TPACKET_V3, mmap ring, poll worker, packet/drop/freeze counters | malformed ring fault injection, syscall error policy, real NIC load/loss, stop races |
| Windows capture | PARTIAL / NOT VERIFIED | optional NDISAPI adapter source | pinned SDK/import lib, driver and Windows host validation |
| macOS capture | UNSUPPORTED | stub | live backend |
| Decoder | PARTIAL | Ethernet/VLAN, IPv4, bounded IPv6 extensions, TCP/UDP metadata | reassembly and protocol pipeline integration |
| BufferPool | IMPLEMENTED leaf | bounded arena, generational handles | sanitizer/soak evidence and integration |
| Checksum | IMPLEMENTED leaf | RFC 1071 arithmetic and transport validation | complete datagram/offload integration |
| ICMP | IMPLEMENTED leaf | parser/classifier | engine/event integration |
| IP reassembly | IMPLEMENTED isolated | bounded payload assembly, interval limits, expiry, overlap policy | decoder adapter, engine ownership, expiry scheduling, all-path release |
| TCP reassembly | NOT IMPLEMENTED | design document only | implementation and tests |
| Flow Manager | NOT IMPLEMENTED | no source module | implementation and tests |
| Rust HTTP/DNS/TLS | PARTIAL | bounded packet-payload parsers | reconstructed streams, complete protocol framing |
| .NET | PARTIAL | CLI, P/Invoke, stats and capture controls | API host, sessions, auth, event service |
| Studio | DEMO / SIMULATED | UI shell, fixtures, health probe | live API/WS, real data stores, E2E |
| Storage/export | NOT IMPLEMENTED | no production writers | SQLite, JSONL, PCAP/PCAPNG, Prometheus |
| Fuzzing | NOT IMPLEMENTED | no tracked harness/corpus | targets, CI and retained regression corpus |
| Sanitizers | PARTIAL | CMake options for ASan/UBSan and TSan | execute on supported runners and retain logs |
| Benchmarks | NOT RUN / NOT IMPLEMENTED | no tracked benchmark suite | reproducible throughput, drops, CPU, RSS, p99 and soak |
| Release | NOT IMPLEMENTED | orchestrators and build scripts | SBOM, license audit, packaging, hashes, signing, provenance, rollback |

## 5. Phase 3A findings and investigation queue

These are source-review findings and risks, not all confirmed runtime defects.

### Confirmed architectural gaps
- Decoder does not invoke IP reassembler.
- TCP reassembly and Flow Manager have no implementation.
- Rust parsers are called with packet payloads, not reconstructed streams.
- .NET has no REST/WS host or session manager.
- Studio imports dashboard/flow/event values from `src/lib/mock.ts`; `api.ts` probes only `/health`.
- Windows capture is optional and unvalidated.
- No benchmark/fuzz corpus/release packaging is tracked.

### High-priority source risks to reproduce
1. Linux TPACKET block and packet metadata: validate offsets, lengths, alignment, block bounds, packet-count consistency and malformed ring recovery.
2. Linux capture setup: `PACKET_IGNORE_OUTGOING` result is ignored in current source; verify actual semantics and fail/diagnose when requested behavior cannot be established.
3. Worker shutdown and ownership: race stop, engine destroy, callback, worker exit, ring unmap and stats retrieval.
4. Capture statistics: define exact semantics of packets delivered vs kernel packets/drops/freeze counts; detect counter reset and read failures.
5. Decoder fragment metadata: verify IPv4 offset/MF/ID and IPv6 Fragment Next Header/offset/ID; prevent non-initial payload from being treated as a transport header.
6. IP reassembly: test integration descriptor, IPv6 overlap discard, duplicate policy, timeout, context exhaustion and lease release on all paths.
7. Windows adapter: verify handle ownership, thread termination, driver mode reset, event cleanup and SDK compatibility on a real host.

## 6. Studio dependency/build observations

The inspected `package.json` declares React 18, Vite 6 and Recharts `^2.15.0`. The lockfile/build observations recorded in prior status notes included Recharts 2.15.4, esbuild install-script approval and a 919.10 kB Vite chunk. Those measurements are historical build observations, not re-measured in this source audit. Do not upgrade Recharts or alter npm script policy without inspecting the actual lockfile, APIs, changelog and CI behavior. Add route-level/lazy chunking only with measured bundle analysis and regression tests.

## 7. Acceptance gates

- **Capture:** ring fault tests, lifecycle stress, kernel/interface drop accounting, physical NIC validation.
- **IP:** end-to-end fragment adapter and complete/invalid/overlap/expiry/cap tests.
- **TCP/flows:** sequence, retransmission, overlap, gaps, wrap, FIN/RST, timeout, reuse and memory caps.
- **Protocols:** segmented HTTP/DNS/TLS fixtures, parser limits, fuzz and ambiguity handling.
- **Control plane:** sessions, cancellation, API validation, loopback default, auth and bounded WS backpressure.
- **Studio:** no mock in live mode; E2E, empty/loading/error/reconnect/accessibility.
- **Security:** fuzz, sanitizer, dependency/license audit, secret redaction and threat review.
- **Performance:** repeatable workload, NIC/driver/OS/compiler details, pps/throughput, drop counters, CPU, RSS, p50/p95/p99, duration and confidence.
- **Release:** clean install/upgrade/uninstall, SBOM, hashes, signature/provenance and rollback.
- **Owner acceptance:** explicit acceptance for a named version and support matrix.

## 8. Sources and evidence

- [Repository](https://github.com/JIMP8989/ARGOS)
- [CI run #246](https://github.com/JIMP8989/ARGOS/actions/runs/53224760847)
- [Protect main ruleset](https://github.com/JIMP8989/ARGOS/rules/31068232)
- [RFC 9293 TCP](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8200 IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 8900 fragmentation considerations](https://www.rfc-editor.org/rfc/rfc8900)
- [Linux PACKET_MMAP](https://docs.kernel.org/networking/packet_mmap.html)
- [Rust cargo-fuzz](https://github.com/rust-fuzz/cargo-fuzz)
- [Microsoft NDIS filter installation](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation)

**Verdict:** CI and GitHub governance are configured/verified; core product pipeline, physical capture, security hardening, performance and release acceptance remain incomplete. No integral GO claim is supported.


## Supersession notice — 2027-01-02

This document preserves the earlier audit snapshot and its historical findings. Its prior main SHA, CI run and Ruleset observations are historical, not current metadata. The authoritative current status, weighted percentage, backlog and beta verdict are in [CURRENT_STATUS_AND_PROGRESS.md](CURRENT_STATUS_AND_PROGRESS.md); local laptop test instructions are in [LOCAL_BETA_VALIDATION_PLAN.md](LOCAL_BETA_VALIDATION_PLAN.md). Current main SHA is `9b5f37abaca27f271d8e00cabd2d740710052e3a`; CI run #253 completed 8/8 PASS. Do not use historical run #246 as the current CI result.


## Addendum — capture remediation evidence (2027-01-02)

Current main at the time of this addendum: `2764c81d2503c924750b7007c904cf7f410b42ef`. Post-merge CI run #271 (ID 53249799096) completed 8/8 PASS.

- CAP-001 direction filtering: PR #19 MERGED; INCOMING/OUTGOING/BOTH, ENOPROTOOPT fallback, degraded-state flag and Windows UNSUPPORTED policy are implemented and covered by CI. Physical Linux/NIC behavior remains NOT VERIFIED.
- CAP-002 TPACKET_V3: PR #21 MERGED; full-block metadata prevalidation, malformed-block counter, rate-limited warning, block release and backward-compatible capture stats size are implemented and covered by CI. Physical ring fault injection remains NOT VERIFIED.
- Windows CI continues to build the stub, not NDISAPI. macOS remains a capture stub. Neither is accepted as a physical backend.
- The earlier finding that PACKET_IGNORE_OUTGOING was ignored is superseded by PR #19. The historical audit text is retained; this addendum is the current implementation state.
- CAP-003 lifecycle, CAP-004 drop-counter separation, TCP reassembly, Flow Manager and the end-to-end pipeline remain open.


## Addendum — ARG-018 CI evidence (2027-01-02)

PR #23 MERGED. CI run #274 and post-merge #275 passed 8/8. ASan+UBSan and TSan passed 7/7 CTest each in run 53250783441; HTTP/1, DNS and TLS ClientHello fuzz smoke passed 1,000 iterations each in run 53250783473. This does not mark local L6 PASS or sustained fuzzing complete. Ruleset unchanged; new workflows remain non-blocking.
