# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live main before this source slice was `cbc57e2df441dd16c1cbf7dc86562b63d6bbddce`.
- Engineering baseline includes the FRP paired-config rollback preflight fix in `c9dc7b9e2082595bdd7896c15bca501218b36d31`; its exact-head FRP workflow passed.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup and handoff recovery were completed once. Do not repeat broad completed audits.
- The previous AI handoff run #46563667644 failed on `c9dc7b9...` because canonical headings and the mandatory accuracy checkpoint were missing. The contract was restored in `cbc57e2df441dd16c1cbf7dc86562b63d6bbddce`; the exact-head follow-up was not present in the latest Actions list at the time of this source slice.

## Active task

- **QMI private credential staging:** `modem_qmi_credentials_write_all()` retried `write()` on `EINTR` without a bound. A continuous signal stream could spin indefinitely during startup credential staging.
- This source slice adds an eight-retry bound for consecutive `EINTR` returns. A successful partial write resets the count, so normal forward progress is not limited by prior interruptions.
- Added injectable write-call coverage in `trunk/user/rc/src/tests/modem_qmi_credentials_file.c`: a transient interruption must recover, while persistent interruption must stop at exactly nine total write attempts (one initial attempt plus eight retries), preserve `EINTR`, and remove the staged secret file and private directory.
- The USB modem identity workflow already compiles this regression with GNU89, warnings-as-errors, AddressSanitizer and UBSan. The XY-C1 firmware workflow filters both the helper and test paths.

## Verification boundary

- No local full-repository checkout/build is available in this tool session; no full C regression or firmware build is claimed locally.
- Require the exact-head USB modem identity workflow, AI handoff documentation workflow, and XY-C1 cross-build/Build/TRX/artifact workflow to pass on the resulting source SHA.
- Previous FRP exact-head run #46563667442 passed for source SHA `c9dc7b9e2082595bdd7896c15bca501218b36d31`. The AI docs run #46563667644 failed on that earlier SHA and was addressed by the canonical handoff repair in `cbc57e2df441dd16c1cbf7dc86562b63d6bbddce`; the follow-up validator result must be checked live.
- XY-C1 run #46563667996 was still in progress for FRP source SHA `c9dc7b9e2082595bdd7896c15bca501218b36d31` at the previous check. It validates FRP production inputs, not the new QMI helper; require a new exact-SHA XY-C1 run for this QMI source slice.
- No physical-router L4 validation is claimed. Prior NFS stop-race exact-head tests passed; do not reopen NFS or MTK rollback work without new evidence.

## Exact first action for the next GPT

1. Refresh `main`; inspect exact-head USB modem identity, AI handoff, and XY-C1 Actions for this source SHA. On failure, inspect the failed job steps/log and repair only the reported issue.
2. Confirm the C test's transient/persistent write injection passes under ASan/UBSan and GNU89 warnings-as-errors; then confirm XY-C1 Build, TRX verification and artifact upload all pass before claiming L3.
3. If any job remains pending, continue a separate userland stability/security source task. Do not wait idly or repeat completed FRP/NFS/MTK work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint facts. If all facts and the next action remain accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update `main` with `force:false` and `expected_sha`.
- Keep all multi-file changes in one complete Git tree/commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required test rules. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue the same implementation stream across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.
