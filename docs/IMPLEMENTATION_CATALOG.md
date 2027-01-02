# ARGOS implementation catalog

**Catalog version:** 1.1  
**Audited source:** `main@9b5f37abaca27f271d8e00cabd2d740710052e3a`  
**Tree size:** 66 tracked files (recursive Git tree, 2027-01-02).

## 1. State vocabulary

- **PLANNED:** no usable implementation.
- **IMPLEMENTED:** source exists; integration and tests are not implied.
- **PARTIAL:** a subset of the intended contract exists.
- **PASS / FAIL:** an identified test was executed and passed/failed.
- **NOT RUN:** no execution evidence is available for this test in the stated environment.
- **BLOCKED:** external prerequisite prevents execution.
- **SIMULATED:** fixture/mock/double; not real capture or hardware evidence.
- **VERIFIED:** evidence and artifact were inspected and linked.
- **ACCEPTED:** owner-approved functional, integration, security and operational criteria met.

Statuses apply to capability, not filenames. A source file does not prove that its feature is wired into the runtime.

## 2. Runtime capability matrix

| Capability | Canonical evidence | State | Remaining acceptance work |
|---|---|---|---|
| Linux capture | `src/capture/argos_capture_linux.c` | IMPLEMENTED / NOT ACCEPTED | ring metadata fault tests, loss accounting, physical NIC stress, stop races |
| Windows capture | `src/capture/argos_capture_windows.c` | PARTIAL / NOT VERIFIED | pinned NDISAPI SDK, library, driver, Windows host build and runtime tests |
| macOS capture | `src/core/argos_capture_stub.c` | UNSUPPORTED | no live backend |
| Ethernet/VLAN/IP decode | `src/core/argos_engine.cpp` | PARTIAL | fragment integration, more malformed-frame coverage |
| TCP/UDP metadata | `src/core/argos_engine.cpp` | PARTIAL | stream/flow layer absent |
| BufferPool | `src/core/argos_buffer_pool.*` | IMPLEMENTED | sanitizer/soak evidence and engine integration |
| Internet checksum | `src/core/argos_checksum.*` | IMPLEMENTED as leaf module | integrate with complete datagram/offload context |
| ICMP classifier | `src/core/argos_icmp.*` | IMPLEMENTED as leaf module | connect decoder and event path |
| IP reassembly | `src/core/argos_ip_reassembly.*` | IMPLEMENTED isolated | adapter, decoder integration, scheduled expiry and lease tests |
| TCP reassembly | `docs/TCP_REASSEMBLY_DESIGN.md` | PLANNED | implementation and test harness absent |
| Flow Manager | none | PLANNED | implementation absent |
| Rust HTTP/1 | `rust/src/lib.rs` | PARTIAL | reconstructed stream, body/framing policy, fuzz |
| Rust DNS | `rust/src/lib.rs` | PARTIAL | full RR/response, TCP DNS, EDNS and broader vectors |
| Rust TLS | `rust/src/lib.rs` | PARTIAL | handshake fragmentation/multiple records; decryption not in scope |
| Internal Rust FFI | `src/core/argos_rust_ffi.h`, `rust/src/lib.rs` | IMPLEMENTED | expanded negative ABI and fuzz tests |
| Public C ABI | `include/argos/argos_abi.h` | IMPLEMENTED v2 | version/size compatibility tests for future changes |
| .NET CLI | `dotnet/Argos.Control/Program.cs` | PARTIAL | API host, session manager, service lifecycle, richer tests |
| REST / WebSocket | none | PLANNED | not implemented |
| Storage/export | none | PLANNED | SQLite, JSONL, PCAP/PCAPNG, Prometheus absent |
| Studio visual shell | `argos-studio/src/App.tsx` | IMPLEMENTED | operational states and accessibility regression |
| Studio live telemetry | `argos-studio/src/lib/mock.ts` | SIMULATED | replace with tested backend clients only after API exists |
| CI | `.github/workflows/ci.yml` | IMPLEMENTED | see run-specific evidence; hardware/release not covered |
| Fuzzing | none tracked | PLANNED | corpus/harness/CI absent |
| Sanitizers | CMake options | PARTIAL | execute on supported runners and record evidence |
| Benchmarks | none tracked | PLANNED | reproducible corpus, runner and metrics absent |
| Release/SBOM/signing | none tracked | PLANNED | package pipeline and provenance absent |

## 3. Stable module inventory

| ID | Path / component | Language | State |
|---|---|---|---|
| CAP-01 | `src/capture/argos_capture_linux.c` | C11 | IMPLEMENTED; validation debt |
| CAP-02 | `src/capture/argos_capture_windows.c` | C11 | PARTIAL / NOT VERIFIED |
| CAP-03 | `src/core/argos_capture_stub.c` | C | UNSUPPORTED stub |
| DEC-01 | `src/core/argos_engine.cpp` | C++20 | PARTIAL decoder and counters |
| MEM-01 | `src/core/argos_buffer_pool.*` | C++20 | IMPLEMENTED leaf |
| INT-01 | `src/core/argos_checksum.*` | C++20 | IMPLEMENTED leaf |
| ICMP-01 | `src/core/argos_icmp.*` | C++20 | IMPLEMENTED leaf |
| IP-01 | `src/core/argos_ip_reassembly.*` | C++20 | IMPLEMENTED isolated |
| TCP-01 | future `src/core/argos_tcp_reassembly.*` | C++20 | PLANNED |
| FLOW-01 | future `src/core/argos_flow_manager.*` | C++20 | PLANNED |
| PIPE-01 | integration in `argos_engine.cpp` | C++20 | PLANNED |
| PRO-01 | HTTP/1 parser in `rust/src/lib.rs` | Rust | PARTIAL |
| PRO-02 | DNS question parser in `rust/src/lib.rs` | Rust | PARTIAL |
| PRO-03 | TLS ClientHello/SNI parser in `rust/src/lib.rs` | Rust | PARTIAL |
| ABI-01 | `include/argos/argos_abi.h` | C | IMPLEMENTED v2 |
| DOT-01 | CLI and P/Invoke in `dotnet/Argos.Control` | C# | PARTIAL |
| API-01 | future REST host | C# | PLANNED |
| API-02 | future WebSocket/event host | C# | PLANNED |
| UI-01 | `argos-studio/src` | TypeScript | DEMO shell |
| QA-01 | `tests/native/test_engine.cpp` | C++ | IMPLEMENTED tests |
| QA-02 | `tests/native/test_ip_reassembly.cpp` | C++ | IMPLEMENTED test source; run evidence separate |
| QA-03 | Rust unit tests in `rust/src/lib.rs` | Rust | IMPLEMENTED test source |
| QA-04 | `dotnet/Argos.Control.Tests/Program.cs` | C# | minimal JSON-banner contract test |
| QA-05 | fuzz targets/corpus | mixed | PLANNED |
| QA-06 | benchmarks | mixed | PLANNED |
| OPS-01 | `scripts/verify-local.ps1/.sh` | PowerShell/Bash | IMPLEMENTED orchestrators |
| OPS-02 | SBOM/release scripts | mixed | PLANNED |

## 4. Integration blockers and invariants

1. Capture memory is borrowed only during callback; async processing requires owned bounded storage.
2. BufferPool uses generational handles; release once, never by raw pointer.
3. IP reassembler is single-owner and not internally thread-safe; serialize add/expire/stats/release.
4. IP reassembly returns fragmentable payload only; header reconstruction is an adapter responsibility.
5. IPv6 overlapping fragments must discard the datagram (RFC 8200).
6. TCP sequence comparisons use serial arithmetic; active comparison window is below 2^31.
7. Conflicting TCP overlaps must be deterministic and observable; tainted streams must not be presented as trustworthy.
8. All contexts, intervals, bytes, queues, clients and timeouts are bounded.
9. Public ABI contains fixed-layout C types only.
10. UTC is for event timestamps; monotonic time is for expiry.
11. Studio demo fixtures are not production telemetry.
12. No API remote exposure without explicit authentication/authorization.

## 5. CI and evidence snapshot

At the 2027-01-02 audit, GitHub API reported `main` at `687d875...`, CI run #246 completed successfully with 8/8 jobs, and the Ruleset had eight required contexts. See [RECTIFICATION_STATUS.md](RECTIFICATION_STATUS.md). This does not imply execution of every unit-test binary, hardware capture, fuzzing, sanitizer, benchmark or release flow unless that specific job/log demonstrates it.

## 6. Documentation update policy

When a module changes, update its stable ID/status, runtime data flow, security implications, test matrix, roadmap gate and README capability summary in the same PR. Preserve historical audit dates and do not backdate new verification.

## Current evidence snapshot — 2027-01-02

main SHA is `9b5f37abaca27f271d8e00cabd2d740710052e3a`; CI push run #253 completed 8/8 PASS. Native Windows uses the stub with NDISAPI disabled. This does not prove physical capture, TCP reassembly, Studio live, fuzz, sanitizers, benchmarks or release acceptance. Weighted progress is provisionally 28/100; see [current status](CURRENT_STATUS_AND_PROGRESS.md).
