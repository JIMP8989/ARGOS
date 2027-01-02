# Contributing to ARGOS

## 1. Repository workflow

- `main` is the only canonical integration branch.
- Create a narrowly scoped topic branch from the current `main`; submit a Pull Request back to `main`.
- Never push directly to `main`, force-push it, delete it, disable its ruleset or use a bypass actor.
- The observed Ruleset `Protect main` requires a Pull Request and eight required status checks; required approving reviews are configured as zero in the 2027-01-02 snapshot. Re-read the live Ruleset before every merge. Never bypass protection.
- Do not merge while checks are pending/failed, approval is stale, conflicts exist or the diff exceeds the declared scope.
- Delete the topic branch after merge when permitted; verify the remote ref is gone. Do not claim cleanup if the delete operation was not confirmed.
- Do not commit generated build trees, local captures, packet payloads, credentials, tokens or machine-specific paths.

## 2. Before changing code

1. Read `README.md`, `SECURITY.md`, `docs/ARCHITECTURE.md`, `docs/DATA_FLOW.md` and the relevant module contract.
2. Inspect the current implementation and tests; extend existing modules rather than creating parallel implementations.
3. Define the contract, ownership, concurrency, resource limits, error semantics and compatibility requirements before coding.
4. Identify negative, boundary, regression and integration tests.
5. Keep public ABI changes additive/versioned and test old/new struct-size behavior.

## 3. Required local verification

Run the applicable checks; do not mask failures with `|| true`, success fallbacks or swallowed exit codes.

```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cargo test --manifest-path rust/Cargo.toml --locked
dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release
dotnet run --project dotnet/Argos.Control.Tests -c Release
cd argos-studio
npm ci
npm run typecheck
npm run build
```

The .NET test project is a lightweight contract test executable, not a full test framework suite. Use the actual command supported by the project file and report exactly what ran. Run the repository's official `scripts/verify-local.ps1` or `scripts/verify-local.sh` for the complete orchestrated check.

## 4. Test expectations

- Native: malformed/truncated frames, offset arithmetic, VLAN and IPv6 extension limits, fragment and stream edge cases, ownership, shutdown, races and resource exhaustion.
- Rust: incomplete/malformed protocol input, length limits, compression loops, framing ambiguity and FFI pointer/size validation.
- ABI/.NET: ABI version, struct layouts, invalid handles, native library load errors, capture lifecycle and cancellation.
- Studio: loading/empty/error/offline/reconnect states, keyboard access, reduced motion, responsive layout and no demo/live confusion.
- Integration: real producer-to-consumer path; a unit test of a leaf parser is not an end-to-end test.
- Security: fuzz untrusted parser inputs; run supported sanitizers separately; review secrets, logging, filesystem and network exposure.

## 5. Evidence in Pull Requests

Include:
- purpose and scope;
- files/modules affected;
- behavior and compatibility changes;
- commands executed verbatim, OS/toolchain, commit SHA and exit status;
- test counts and relevant logs/artifacts;
- cases not run and why;
- resource, security and privacy implications;
- documentation/catalog changes.

Use the terms PLANNED, IMPLEMENTED, PARTIAL, PASS, FAIL, NOT RUN, BLOCKED, SIMULATED, VERIFIED and ACCEPTED precisely. Do not use PASS for an unexecuted check, VERIFIED for a source-code guess, or ACCEPTED without the complete acceptance gate.

## 6. Cross-language rules

- Public boundary: `include/argos/argos_abi.h`; C linkage, explicit calling convention, opaque handles, fixed-layout types and size/version validation.
- Internal Rust FFI is private and separately versioned/tested. Do not expose Rust-owned memory.
- Capture callback memory is borrowed for callback duration only. Async consumers must copy into a bounded owned buffer or use an explicitly valid lease.
- .NET must stop/join native capture before disposing handles.
- Studio talks to the .NET control plane, never directly to the native ABI.

## 7. Documentation

When behavior changes, update all affected canonical documents in the same PR: README, architecture, data flow, catalog, security, test strategy and module-specific design. Keep historical audit facts dated and do not rewrite history as if a later check had run earlier.


## 8. Current governance and evidence snapshot — 2027-01-02

Ruleset Protect main (ID 31068232) is active. The observed configuration requires PR-based integration and eight status contexts; required approving reviews are set to zero in this snapshot. Re-read the live Ruleset before governance-sensitive actions. CI push run #253 completed 8/8 PASS. This API snapshot is not a functional direct-push/force-push rejection test. Never bypass protection.
