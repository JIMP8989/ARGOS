# ARGOS — Sanitizer and parser fuzzing strategy

## CMake sanitizer configurations

The CMake options are intentionally separate:

- ASan + UBSan: `-DARGOS_SANITIZERS=ON`
- TSan: `-DARGOS_THREAD_SANITIZER=ON`

Do not enable both in one build directory. TSan runs only on Ubuntu/Linux in CI.

Reproduce ASan/UBSan:

```powershell
cmake -S . -B build-asan -DARGOS_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan --parallel 2
ctest --test-dir build-asan --output-on-failure
```

Reproduce TSan on Linux:

```bash
cmake -S . -B build-tsan -DARGOS_THREAD_SANITIZER=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tsan --parallel 2
ctest --test-dir build-tsan --output-on-failure
```

CI uses separate Ubuntu jobs named `Native Ubuntu ASan+UBSan` and `Native Ubuntu TSan`. They are initially non-blocking and are not added to the main Ruleset's eight required checks. Their results remain visible and must be reviewed; non-blocking does not mean ignored.

## Rust parser fuzz targets

The independent `rust/fuzz` cargo-fuzz package contains:

- `http1`: `parse_http1_request_bytes`
- `dns`: `parse_dns_question`
- `tls_client_hello`: `parse_tls_client_hello_sni`

Each CI smoke run executes 1,000 libFuzzer iterations with a 64 KiB maximum input and a five-minute step timeout.

Reproduce from the `rust` directory with nightly Rust and cargo-fuzz installed:

```bash
cargo fuzz run http1 -- -runs=1000 -max_len=65536 -timeout=5
cargo fuzz run dns -- -runs=1000 -max_len=65536 -timeout=5
cargo fuzz run tls_client_hello -- -runs=1000 -max_len=65536 -timeout=5
```

Fuzz smoke is initially non-blocking and is not a required Ruleset check. A clean 1,000-iteration smoke run is not a proof of parser correctness or a substitute for a sustained fuzz campaign, corpus retention, crash triage and regression tests.

## Evidence states

- CONFIGURED: workflow and target definitions exist.
- PASS: a specific Actions run completed with no sanitizer report or fuzz crash.
- NOT RUN: no matching workflow run exists for the commit.
- NOT VERIFIED: no physical HP OMEN sanitizer/soak result has been supplied.

The main eight-job CI remains unchanged. These workflows add visible, non-required validation without altering the Ruleset.

## Verified CI evidence — PR #23

- Main CI PR run #274 (ID 53250783380): 8/8 PASS.
- Post-merge main CI run #275 (ID 53251002281): 8/8 PASS on `80c023ab1a9a7c9cb31d0b2c9740ed5d7a99cf49`.
- ASan+UBSan job and TSan job (run 53250783441): both PASS, each CTest 7/7; reviewed logs contain no sanitizer diagnostics.
- Fuzz smoke (run 53250783473): HTTP/1, DNS and TLS ClientHello each reached `#1000 DONE`, without crash.
- Status: CI PASS; HP OMEN L6 NOT RUN; sustained fuzz campaign NOT DONE.
