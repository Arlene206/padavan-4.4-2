# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this checker repair was `dbf1ead5a4a09958c32fee05788833a5dbf02414`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- AI handoff docs #46564814312 passed on the exact `dbf1ead5...` SHA.
- Startup recovery is complete. Main-only atomic commits; no branches, PRs or force-pushes.

## Active task

- **QMI private credentials cleanup resilience:** cleanup now uses the existing bounded `config_file_unlink_staged_at()` helper instead of one-shot `unlinkat()`, for both inode-validated cleanup and the pre-identity failure cleanup path. Eight EINTR retries are bounded; transient/persistent unlink injection regressions verify retry count, retained file on exhausted failure, and subsequent successful cleanup.
- The first QMI cleanup commit's test invocation syntax was corrected on `dbf1ead5...`; the QMI C regression then compiled and passed in USB run #46564814089 before a stale Python contract assertion failed.
- This checker repair teaches the source contract to require safe delegation to the generic bounded helper, verify its underlying syscall and retry limit, and require both cleanup EINTR regression functions.

## Verification boundary

- USB run #46564814089 on `dbf1ead5a4a09958c32fee05788833a5dbf02414` is **FAIL** overall. Its `Compile and run modem QMI private credential staging regression` step passed; the next `Verify QMI modem credentials never enter process arguments` step failed solely because `scripts/check_uqmi_private_credentials.py` still searched for `unlinkat(` inside `modem_qmi_credentials_file.h` after intentional delegation to `config_file_unlink_staged_at()`.
- The new C test invocation fix is confirmed: QMI staging and parser integration reported PASS; the original malformed-call compile errors no longer appear.
- AI handoff docs #46564814312 passed on `dbf1ead5...`. Require a new exact-head AI result for this checker repair.
- XY-C1 run #46564814058 was still in progress for `dbf1ead5...` at last check. Require Build XY-C1, TRX verification and artifact upload on the QMI source SHA before claiming L3; inspect logs for the result.
- Previous write-EINTR behavior passed in USB run #46564150365 on source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`. No local full-repository build or physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh main; inspect the exact-head USB run for the source-contract repair. Require both the QMI C regression and the updated private-credentials contract to pass.
2. Require exact-head AI handoff docs PASS and XY-C1 Build/TRX/artifact PASS for the QMI cleanup source. Diagnose any failed job using that run's exact logs.
3. If jobs remain pending, continue an independent userland stability/security fix rather than waiting idly.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
