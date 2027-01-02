# ARGOS development roadmap

**Baseline audited:** `main@687d875b741e99b80d5cc1094752ac64a9a61a78` (2027-01-02).  
**Goal:** move from an engineering foundation to a verifiable network inspection product without overstating maturity.

## 1. Execution rules

1. Keep `main` canonical and protected. Work in a scoped topic branch and PR; never push directly or force-push main.
2. Preserve existing working code; modify the existing module unless a measured architectural reason requires replacement.
3. Establish contracts, ownership, concurrency, limits and error behavior before implementation.
4. Security, privacy, accessibility, observability and bounded resource use are cross-cutting requirements.
5. No capability is accepted from source presence or compilation alone.
6. No throughput/loss/latency claim without a reproducible benchmark and named environment.
7. Every phase updates code, tests, catalog, architecture, data flow, security and user-facing docs together.
8. Do not implement UI against imagined API endpoints; agree and test the contract with its producer.

## 2. Phase gates

A phase is complete only when:
- its API and invariants are documented;
- ownership and shutdown are defined;
- finite memory/time/queue limits exist;
- unit, negative, boundary and regression tests pass;
- integration tests exercise the real adjacent components;
- applicable fuzzers/sanitizers have been executed;
- CI evidence is tied to a SHA and environment;
- docs/catalog match the merged implementation;
- residual risks are explicit and accepted by the owner.

## 3. Prioritized delivery

| Phase | Scope | Exit criteria |
|---|---|---|
| 3A. Source and test audit | Trace capture/decoder/reassembly/ABI/CLI/UI, inspect tests and CI, classify defects | File/function-level findings, reproducible baseline and prioritized backlog |
| 3B. Capture hardening | TPACKET metadata validation, syscall error handling, ring drop/freeze semantics, stop/join races | malformed ring tests, fault injection, concurrent stop, loss accounting |
| 3C. IP integration | normalized IPv4/IPv6 fragment descriptor, adapter, expiry scheduling, lease release | end-to-end fragmented datagrams and RFC-conformant overlap behavior |
| 3D. TCP and flows | bidirectional FlowKey, connection generations, TCP state, bounded stream reassembly | retransmission, reorder, overlap, gaps, wrap, FIN/RST, timeout and cap tests |
| 3E. Protocol streams | HTTP framing, DNS RR/TCP, TLS handshake fragmentation and UDP registry | segmented stream vectors, malformed input, fuzzing and parser integration |
| 4. Control plane | options/config, engine service, session manager, interface service, event DTO, health, REST and WS | API integration, authn/authz, loopback, cancellation, reconnect and backpressure |
| 5. Persistence/export | SQLite, retention, JSONL, PCAP/PCAPNG, Prometheus | parse-back, crash recovery, disk-full, rotation and quotas |
| 6. Studio live | API/WS clients, real stores, capture controls, filters, flow details and export | E2E with real backend, no mock data in live mode, error/reconnect/accessibility |
| 7. Hardening/performance | fuzzing, ASan/UBSan/TSan, property tests, load/soak benchmarks | no unresolved critical defects; reproducible throughput/drop/CPU/RSS/p99 |
| 8. Distribution | environment checks, SBOM, license audit, packaging, hashes, signature, provenance, rollback | clean install/upgrade/uninstall/rollback on supported OS |
| 9. Product acceptance | threat review, support matrix, operational docs, release evidence | owner-approved GO for a precisely scoped release |

## 4. Phase 3A audit result (source review only)

Repository tree contained 66 tracked files at the audited SHA. The review inspected all 12 Markdown files under `docs/`, root README/contribution/security files, CMake/CI, native capture/decoder/reassembly, public ABI, Rust parser, .NET CLI/tests and Studio source.

Confirmed architectural gaps:
- standalone IP reassembler is not connected to the engine decoder;
- TCP reassembly and Flow Manager are design-only;
- Rust parsers receive packet payloads, not reconstructed streams;
- .NET is a CLI, not an API/session host;
- Studio dashboard uses deterministic mock fixtures; API helper only checks `/health`;
- Windows capture is optional and not target-host validated;
- physical capture, fuzzing, sanitizer, benchmark and release acceptance are not evidenced by CI #246.

Source-review risks to investigate with targeted tests (not yet confirmed defects):
- Linux TPACKET block/packet metadata validation and malformed-ring handling;
- `PACKET_IGNORE_OUTGOING` setup result is ignored, so incoming-only behavior is not guaranteed by current source on every kernel;
- worker shutdown, ring release and engine lifetime under concurrent stop/destroy;
- IPv4/IPv6 fragment descriptor correctness and integration semantics;
- decoder behavior on truncated/non-initial fragments and IPv6 extension chains;
- Windows capture cleanup and SDK/driver compatibility.

## 5. First implementation sequence

Do not begin with TCP or UI in isolation. First:
1. Add deterministic tests/fault injection for Linux capture ring metadata and shutdown.
2. Harden capture setup rollback and report unsupported options explicitly.
3. Define a normalized fragment descriptor from the decoder (addresses, family, ID, protocol/Next Header, byte offset, MF flag, payload bounds).
4. Connect IP reassembler with a single owner per engine/capture and scheduled expiry.
5. Test completed payload handoff and release on every branch.
6. Only then implement Flow Manager/TCP stream reassembly.

## 6. Critical TCP contract before coding

- Canonical bidirectional 5-tuple plus connection generation.
- Separate directional sequence state; serial arithmetic modulo 2^32 and active window below 2^31.
- SYN/FIN consume sequence space; RST closes immediately.
- Deterministic retransmission and overlap handling; conflicts taint or close the stream.
- Gap signaling; no parser receives fabricated contiguous data.
- Per-direction, per-flow and global memory caps; interval caps; bounded queues.
- Monotonic timeout and explicit eviction reason.
- Metrics for observed/unique/delivered bytes, retransmits, gaps, overlaps, drops and active flows.

## 7. Delivery and acceptance

Each PR must state its phase, scope, risks, commands, CI status and residual debt. Required GitHub checks are defined in the active Ruleset and summarized in [RECTIFICATION_STATUS.md](RECTIFICATION_STATUS.md). Do not self-approve or bypass review.

The owner decides ACCEPTED/GO. Until all gates are met, product maturity remains engineering foundation / NO-GO for production deployment.


## Current baseline addendum — 2027-01-02

The current source/documentation baseline is main SHA `9b5f37abaca27f271d8e00cabd2d740710052e3a`; push CI run #253 completed 8/8 PASS. The weighted functional progress is provisionally 28%, not a product acceptance percentage. Current prioritized backlog and beta verdict: [CURRENT_STATUS_AND_PROGRESS.md](CURRENT_STATUS_AND_PROGRESS.md). Local validation procedure: [LOCAL_BETA_VALIDATION_PLAN.md](LOCAL_BETA_VALIDATION_PLAN.md). HP OMEN tests remain NOT RUN; beta remains NOT READY.
