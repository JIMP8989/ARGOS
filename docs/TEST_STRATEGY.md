# ARGOS test strategy and evidence policy

## 1. Result vocabulary

- **PLANNED:** not yet implemented.
- **IMPLEMENTED:** source exists; tests may not exist or run.
- **PARTIAL:** only part of contract exists.
- **PASS:** test executed with command, commit, environment and exit status.
- **FAIL:** test executed and detected a defect.
- **NOT RUN:** not executed in stated environment.
- **BLOCKED:** infrastructure, permission or dependency prevented execution.
- **SIMULATED:** fixture, mock or test double; not real hardware/capture.
- **VERIFIED:** evidence inspected and tied to artifact.
- **ACCEPTED:** owner-approved functional, integration, security and operational gates met.

Never infer PASS from source inspection, successful configuration, a green unrelated CI job or a mocked test.

## 2. Test layers

| Layer | Required cases |
|---|---|
| Capture | malformed TPACKET block/packet metadata, ring wrap, timeout, syscall failures, drop/freeze counters, callback lifetime, concurrent stop, permission failure, partial setup rollback |
| Decoder | truncation at each header boundary, length mismatch, VLAN depth, IPv4 options/fragments, IPv6 extension limits, jumbogram policy, malformed offsets, fuzz |
| BufferPool | bounds, alignment, exhaustion, stale/foreign/interior/double release, accounting, concurrent reuse, destroy-after-join |
| IP reassembly | out-of-order, duplicate, overlap, final length, expiry, memory/context/fragment caps, IPv6 RFC overlap behavior, lease release |
| TCP reassembly | sequence order/wrap, retransmit, overlap, gap, SYN/FIN/RST, midstream, tuple reuse, timeout, per-flow/global caps |
| Flow Manager | bidirectional key, generation, concurrent insert/remove, stale eviction, filtering/pagination consistency |
| Rust parsers | valid/incomplete/malformed, limits, compression loops, framing ambiguity, segmented stream integration, FFI pointer/size validation |
| ABI/.NET | ABI version, struct sizes, invalid handles, lifecycle, cancellation, native load failure, JSON stdout contract |
| REST/WS (future) | loopback default, auth, validation, rate limits, reconnect, ordering, slow clients, bounded queues |
| Storage/export (future) | transaction recovery, schema migration, rotation, disk full, quotas, PCAP/PCAPNG parse-back |
| Studio | demo/live separation, loading/empty/error/offline/stale, reconnect, keyboard, reduced motion, export cancellation |
| Release | clean install, upgrade, uninstall, rollback, manifest/hash, SBOM, signature/provenance |

## 3. Repository test inventory at audit

Tracked test sources include:
- `tests/native/test_engine.cpp`
- `tests/native/test_buffer_pool.cpp`
- `tests/native/test_checksum.cpp`
- `tests/native/test_icmp.cpp`
- `tests/native/test_capture_config.cpp` (cross-platform direction/ABI policy)
- `tests/native/test_tpacket3.cpp` (Linux-only TPACKET_V3 metadata, malformed-block rejection/count, offset overflow and TP_STATUS_KERNEL release)
- `tests/native/test_ip_reassembly.cpp`
- Rust unit tests in `rust/src/lib.rs`
- `dotnet/Argos.Control.Tests/Program.cs` (small JSON/text banner contract test)

CMake builds six common native test executables: engine, BufferPool, checksum, IP reassembly, ICMP and capture config; Linux adds TPACKET_V3 tests for malformed metadata, offset overflow, counter increment and block release (seven total). CI also has Rust, .NET, orchestrator and Studio jobs. No tracked fuzz harness/corpus or benchmark suite was present in the audited tree.

## 4. Sanitizers and fuzzing

CMake exposes separate ASan+UBSan and TSan configurations. They are mutually exclusive in this project; TSan is explicitly not configured for Windows. Actual support depends on compiler, target and runtime.

Rust fuzzing can use cargo-fuzz/libFuzzer where LLVM sanitizer/toolchain support is available. Keep fuzz targets and corpus isolated from production workspace if needed. Run on supported OS/toolchains; do not assume every sanitizer/fuzzer works on every GitHub runner.

References:
- [Rust cargo-fuzz](https://github.com/rust-fuzz/cargo-fuzz)
- [Rust sanitizer support](https://doc.rust-lang.org/unstable-book/compiler-flags/sanitizer.html)

## 5. CI evidence snapshot

GitHub API audit on 2027-01-02 reported post-merge run #271 completed/success with eight required jobs on `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`: Rust, .NET control plane, Bash Ubuntu, Native Ubuntu, Bash macOS, Native Windows, Studio React/TypeScript and PowerShell Windows.

This is PASS for those configured jobs only. It does not prove:
- real Linux/Windows NIC capture;
- NDISAPI/WinpkFilter operation;
- packet loss under load;
- TCP reassembly or Flow Manager;
- fuzz/sanitizer coverage not explicitly executed in the workflow;
- 1 Gbps, p99, RSS or soak targets;
- release installation or owner acceptance.

## 6. Evidence record template

For every meaningful PASS/FAIL, record:
- repository and exact commit SHA;
- UTC timestamp;
- OS build, architecture, CPU and NIC/driver when relevant;
- compiler/runtime/dependency versions;
- exact command and arguments;
- configuration flags and fixture/corpus hash;
- exit code and test counts;
- artifact/log path or GitHub run/job URL;
- known limitations and untested cases.

## 7. Local verification commands

Official orchestrators:
```powershell
pwsh -NoProfile -File scripts/verify-local.ps1
```

```sh
bash scripts/verify-local.sh
```

These scripts run the configured build/test stack and collect logs. A successful run on a GitHub runner is not a run on the owner's physical machine. Record the actual output; do not state local hardware validation unless it was executed on that hardware.

## 8. Acceptance boundary

A phase is not accepted until tests cover its producer and real consumer, failure/rollback paths, resource limits and security implications. The owner explicitly accepts the scoped capability/version. A green CI pipeline is necessary but not sufficient for product GO.

## Current main CI and local evidence — 2027-01-02

[Run #275](https://github.com/JIMP8989/ARGOS/actions/runs/53251002281) completed/success with eight jobs: Native Ubuntu, Native Windows, Rust, .NET, Bash Ubuntu, Bash macOS, PowerShell Windows and Studio. Native Windows builds stub, not NDISAPI. Studio runs install/typecheck/build, not live E2E. No job is a physical HP OMEN capture test.

`scripts/verify-local.ps1` runs native configure/build, CTest, Cargo, .NET build/contract and Studio dependency/build with per-step logs. Also run `pwsh ./argos.ps1 test` for orchestrator tests and native ABI self-test. See [local/beta plan](LOCAL_BETA_VALIDATION_PLAN.md).


## ARG-018 CI evidence

- Main PR #23 CI run #274 (ID 53250783380): 8/8 PASS.
- Post-merge main CI run #275 (ID 53251002281): 8/8 PASS.
- ASan+UBSan and TSan run 53250783441: both Ubuntu jobs PASS, CTest 7/7 each, no sanitizer diagnostics in reviewed logs.
- Fuzz run 53250783473: HTTP/1, DNS and TLS ClientHello each completed 1,000 iterations (`#1000 DONE`) without crash.
- These are non-blocking workflows; local HP OMEN L6 and sustained fuzz campaign remain NOT RUN.
