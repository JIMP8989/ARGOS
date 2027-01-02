# ARGOS — canonical main consolidation record

**Audit/update date:** 2027-01-02  
**Canonical main SHA at audit:** `9b5f37abaca27f271d8e00cabd2d740710052e3a`.

## 1. Repository governance

`main` is the only canonical integration branch. It is protected by active Ruleset `Protect main` (ID `31068232`). Rules include deletion protection, non-fast-forward protection, pull-request requirement and required status checks. Bypass actors are empty and API reports `current_user_can_bypass=never`.

The active workflow is **topic branch → Pull Request → required CI → human approval → merge**. Historical statements elsewhere in this file that changes should be pushed directly to main are superseded and must not be followed.

## 2. Consolidation history

The prior consolidation record states PRs #2–#9, #11 and #12 were merged and PR #10 closed as superseded. The merged scope included capture/decoder foundation, ABI/lifecycle work, scripts, documentation and Windows NDISAPI transparency. Preserve the original PRs as historical evidence; do not reinterpret them as proof of present product acceptance.

## 3. Current repository snapshot

GitHub API reads on 2027-01-02 reported:
- `main` HEAD: `687d875...`;
- CI run #246: completed/success, 8/8 jobs for that SHA;
- zero open PRs at the time of the query;
- only `main` in the remote branch listing at the time of that query;
- Ruleset `31068232` active with eight required checks, one approval and no bypass actors.

The documentation rectification task subsequently created `docs/reconciliation-2027-01` from that exact main SHA to prepare a documentation-only PR. It is a temporary topic branch, not a second canonical branch. Its existence means the current branch list will include it until the PR is reviewed/merged and the topic branch is deleted.

## 4. CI evidence

Run #246: [GitHub Actions run](https://github.com/JIMP8989/ARGOS/actions/runs/53224760847). Eight required contexts reported success:
1. Rust
2. .NET control plane
3. Bash orchestrator (ubuntu-latest)
4. Native (ubuntu-latest)
5. Bash orchestrator (macos-latest)
6. Native (windows-latest)
7. ARGOS Studio (React / TypeScript)
8. PowerShell orchestrator (windows-latest)

This proves the configured jobs passed on the recorded commit. It does not prove physical capture, NDISAPI/WinpkFilter, 1 Gbps lossless operation, fuzzing, sanitizer execution unless present in those jobs, release installation or product acceptance.

## 5. Historical cleanup record

A prior branch audit documented seven obsolete refs and concluded they were safe to delete, but the old version of this file explicitly stated deletion had **not** been executed because the available GitHub integration lacked a delete-ref operation. Later repository inventory reported only `main`. The current API snapshot corroborated only `main` before the documentation topic branch was created. Do not claim an exact deletion time or actor without an audit event.

The earlier list was:
- `docs/ARG-013-align-capability-documentation`
- `fix/ARG-002-mark-windows-capture-unverified`
- `fix/ARG-009-fragment-protocol-metadata`
- `fix/ARG-010-engine-capture-lifetime`
- `fix/ARG-012-json-capture-output`
- `fix/ARG-016-ignore-root-dist`
- `work/argos-v2-foundation`

## 6. Functional enforcement remains distinct

Ruleset configuration and branch `protected: true` are verified. Functional rejection of a direct push and a genuinely divergent force-push was not tested with a real Git client in the audit. A same-SHA force push is not a valid test. Connector `UNKNOWN Action failed` responses are not evidence of ruleset rejection.

A safe test requires a disposable non-main ref or controlled fork, a real client, an explicit cleanup path and final verification of main/ruleset. Never risk main to prove that main is protected.

## 7. Technical maturity

The repository remains an engineering foundation:
- Linux capture and bounded decoder exist; physical acceptance pending.
- IP reassembly is isolated and not integrated.
- TCP reassembly and Flow Manager are not implemented.
- Rust parsers are packet-level.
- .NET is CLI-only.
- Studio uses demo data.
- Fuzzing, benchmarks, release packaging and signed provenance are absent.

See [RECTIFICATION_STATUS.md](RECTIFICATION_STATUS.md) and [IMPLEMENTATION_CATALOG.md](IMPLEMENTATION_CATALOG.md).

## Current-state reconciliation — 2027-01-02

This file preserves its historical consolidation record; it is not the current status authority. PR #13 and #14 are merged; main points to `9b5f37abaca27f271d8e00cabd2d740710052e3a`; CI push #253 completed 8/8 PASS. Current status, percentage, backlog and beta verdict are in [CURRENT_STATUS_AND_PROGRESS.md](CURRENT_STATUS_AND_PROGRESS.md). Do not reinterpret historical branch/PR notes as current state.
