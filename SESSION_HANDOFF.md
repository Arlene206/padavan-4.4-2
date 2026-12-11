<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R29; xTun route-cache test isolation) preserve gateway routes during xTun teardown)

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
xTun routing lifecycle:
- The prior production slice moves `ip route flush cache` outside the config guard so cache invalidation is attempted even when checked NVRAM route settings are unavailable; route-specific list/delete calls remain skipped in that state.
- The test-only follow-up explicitly overrides the lingering shell `ip()` function from the preceding idempotent-stop fixture. The scoped stub logs to XTUN_NETWORK_LOG and returns the injected status 62 for cache flush, ensuring the regression actually observes the call rather than seeing the prior fixture's default success.
- The production source SHA and this test correction need exact-head xTun, Process inventory, AI handoff and XY-C1 validation. No local shell, firmware or hardware test is claimed.

## Verification boundary
- Previous production parent `cd7ac0e67a42885e0330f5bc55d2dab9d6cc7c27` is the base for this test-stub correction. Its xTun, Process and AI runs were polled earlier; see the exact commit SHA in GitHub Actions for their status.
- This commit needs fresh exact-head xTun lifecycle, Process inventory and AI handoff checks. XY-C1 must detect the production xTun source change and finish Build, TRX verification and artifact upload on the same source SHA.
- Earlier exact firmware builds #48766982691 (32f) and #48767523825 (a92) are valid only for their respective historical SHAs.
- No local shell/cross-compile result is claimed; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle/Process/AI results after the route-cache test stub correction and fix any first-causal assertion failure.
2. Check XY-C1 Build, TRX verification and artifact upload for the exact source SHA; do not infer L3 from host tests.
3. Continue with a distinct caller-backed routing cleanup issue after these checks, keeping exact-SHA Actions and one atomic tree/commit with a non-forced expected-SHA update.
4. Do not force-push or modify the frozen backup. No local/hardware test claims.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
