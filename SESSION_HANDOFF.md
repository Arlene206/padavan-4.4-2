<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R28; preserve gateway routes during xTun teardown)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on main. No development branches, pull requests, force-push or changes to the frozen backup.
- Each multi-file logical change uses Git data APIs to create all blobs, one tree, one atomic main commit, followed by a non-forced expected-SHA compare-and-swap of main.
- Before context exhaustion, finish the current safe slice, record exact commit and CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- This checkpoint is the current main commit; fetch live main to obtain its exact SHA before continuing.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807. Owner-designated read-only: never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and the main/backup comparison were already completed in the preceding takeover. Do not repeat the broad startup audit; inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout/compiler test was performed in this environment. Do not claim local compilation or runtime validation.

## Active task
xTun lifecycle and exact route ownership:
- Source SHA `2a0b2acc38ca3ebfb87b7e15780a6a25b1a82292` made default-route setup idempotent, added an exact destination/device matcher, and fails closed when its routing-table snapshot fails. xTun lifecycle #48770138909, Process inventory #48770138933 and AI handoff #48770138868 PASS.
- XY-C1 #48770139010 for source 2a was in progress before Build XY-C1; TRX and artifact steps had not started. No firmware L3 claim.
- Follow-up found the route matchers still accepted `via` gateway routes when the destination and device matched. This is not the direct route xTun installs. The current slice excludes gateway routes from both DNS and default-route ownership: startup does not skip its direct route because of a foreign gateway route, and teardown does not delete that route. Regression covers both route classes.
- Exact-head xTun, Process, AI and XY-C1 validation for the gateway-route guard is pending. No local shell execution, firmware build or physical-router validation is claimed.

## Verification boundary
- Exact SHA `2a0b2acc38ca3ebfb87b7e15780a6a25b1a82292`: xTun lifecycle #48770138909 PASS; Process inventory #48770138933 PASS; AI handoff #48770138868 PASS. Default-route tests cover exact match, near-device mismatch, idempotent start and failed snapshot status 68.
- XY-C1 #48770139010 was IN_PROGRESS before firmware Build; Build/TRX/artifact status had not advanced at last poll. Earlier XY runs for 19d5 and 5cc are not substitutes.
- The current gateway-route ownership slice needs exact-head xTun, Process, AI and XY-C1 validation. Firmware L3 requires Build + TRX verification + artifact upload PASS for this exact source SHA. Physical-router L4 NOT VERIFIED.
- No local shell, cross-compile or hardware test claim.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 runs for the gateway-route ownership guard; diagnose any failed first-causal step.
2. Follow XY-C1 through Build, TRX verification and artifact upload for this exact production SHA; an in-progress run is not a completed firmware gate.
3. Continue with the next caller-backed xTun/network issue only after validation; preserve failure propagation and never mutate a route that the service does not own.
4. Use one full Git tree and one atomic commit per logical fix, then update main non-forced with expected SHA. Do not force-push or modify the frozen backup; do not claim local or hardware tests.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
