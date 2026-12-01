# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this compile repair was `7aaeed3678b8f54bb837b872979c7e6bb1d5d180`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- AI handoff contract passed exact-head run #46564623020 on `7aaeed3678b8f54bb837b872979c7e6bb1d5d180`.
- Startup recovery is complete; do not repeat broad completed audits. Main-only atomic commits; no branches, PRs or force-pushes.

## Active task

- **QMI private credentials cleanup resilience.** `modem_qmi_credentials_file_cleanup()` performed one inode-checked `unlinkat()` per call, and the caller's cleanup wrapper only made two attempts. This follow-up uses the existing `config_file_unlink_staged_at()` helper, which retries EINTR at most eight times, for the validated cleanup path and pre-identity failure cleanup.
- Regression coverage injects three transient unlink EINTRs and requires success on call four; persistent EINTR must stop at exactly nine calls, preserve the file/directory for a safe later retry, and then remove both after the fault is cleared.
- The previous write EINTR fix passed the full USB modem identity workflow #46564150365 on exact source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`.

## Verification boundary

- Exact-head USB run #46564623135 on `7aaeed3678b8f54bb837b872979c7e6bb1d5d180` **FAILED** in the QMI credential staging C test compile. The new cleanup test functions were defined, but their calls in `main()` had literal backslash-`t` prefixes; GCC emitted stray-backslash, implicit-declaration and unused-function errors. This commit fixes those two call lines only; require a clean exact-head rerun.
- AI handoff docs #46564623020 passed on `7aaeed3678b8f54bb837b872979c7e6bb1d5d180`. A new docs run is required for this repair commit.
- XY-C1 run #46564623083 was still in progress on `7aaeed3678b8f54bb837b872979c7e6bb1d5d180`; no Build/TRX/artifact PASS may be claimed. Require exact-head firmware validation on the resulting source SHA.
- No local full-repository build or physical-router L4 validation is claimed. Prior FRP and NFS slices remain closed absent new failures.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head USB modem identity run, AI handoff docs run and XY-C1 run. Require the C test to compile with GNU89, Werror, ASan/UBSan and execute both unlink EINTR cases.
2. If USB fails again, inspect the exact compiler/test output; do not infer pass from the earlier write EINTR run.
3. Require XY-C1 cross-build, Build, TRX verification and artifact upload to pass on this source SHA before claiming L3. While checks are pending, continue an independent stability/security fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
