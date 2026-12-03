# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical source/test slice, use Git data APIs to create all blobs, one tree and one commit, then advance main with a non-forced compare-and-swap using expected_sha. Each logical slice is one atomic main commit. Never force-push, create PRs or modify the frozen backup. Inspect Actions by exact head SHA and continue independent work while checks are pending. Do not ask the user what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, every session MUST inspect the live repository state, exact-head Actions, current active task, validation limits, blockers and the precise first action for the next session.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; active branch main.
- Current main SHA: b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4. Fetch live main before each commit and ref update.
- Frozen backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged.
- Legacy PR #1 remains closed/unmerged.

## Active task

### LLTD RC lifecycle serialization

- Commit 373cd143ac63dda17e187abb1d7cbb81b23ca7ea introduced the RC-wide `/tmp/.lltd.lifecycle.lock`, separate from lld2d's per-interface PID sidecar flock. Public start/stop/restart are locked; restart holds one lock while calling unlocked stop/start internals and aborts on stop failure.
- Added hardened fcntl lock header, cross-process serialization/inode/symlink/hardlink C test, checker, dedicated GNU89 ASan/UBSan workflow, and Process/XY-C1 path filters.
- Checker correction b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4: LLTD workflow #47146224877 SUCCESS; PID1 queue #47146224911 SUCCESS.
- Process inventory/integration #47146224916 was IN_PROGRESS at last check. XY-C1 #47145547085 on product-source SHA 373cd remained IN_PROGRESS at Build XY-C1. Build, TRX verification and artifact upload are required before L3 can be claimed.

### Other exact-head regressions

- AI handoff docs #47146224832 failed because this handoff omitted the mandatory end-of-session accuracy checkpoint wording; corrected in this slice, exact-head rerun required.
- USB storage #47145546839 on 373cd failed at an outdated C-owned SCUTClient stop assertion. SCUTClient and MentoHUST stop now delegate to locked scripts; the checker is updated to validate the C-to-shell path, process-identity stop and status propagation.
- Workflow-size guard #47146224738: IN_PROGRESS at last check.

## Verification boundary

- LLTD #47146224877: SUCCESS on b2c8, including GNU89/ASan/UBSan process-lock regression.
- PID1 queue #47146224911: SUCCESS on b2c8.
- Process inventory/integration #47146224916: IN_PROGRESS on b2c8.
- AI docs #47146224832: FAILURE on b2c8 due missing required checkpoint phrase; current handoff fixes that; rerun pending.
- XY-C1 #47145547085: IN_PROGRESS on 373cd, at Build XY-C1; TRX verification and artifact upload still need to pass.
- USB storage #47145546839: FAILURE on 373cd at outdated SCUTClient C-side stop contract; current slice changes checker and workflow triggers; rerun pending.
- No local full checkout/build or physical-router validation is available. L3 is pending XY-C1 Build/TRX/artifact for 373cd. L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions triggered by this checker/continuity correction. Inspect AI handoff docs, USB storage, Process inventory/integration and workflow-size runs; correct only the first causal failure. Retrieve the final XY-C1 Build/TRX/artifact result for 373cd. Once these are green, continue the next unfinished high-priority stability item from REFACTOR_ROADMAP.md. Preserve locked shell ownership for SCUTClient/MentoHUST and keep LLTD's RC-wide transaction lock distinct from lld2d's per-interface PID-publication flock. L4 remains unverified.
