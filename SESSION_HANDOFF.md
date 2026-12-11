<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R34; fix bridge helper C identifier shadowing)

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
LAN restart bridge-readiness helper — C compile blocker corrected:
- Exact SHA `e1ef76062a08682bff0e26da0514d99dae28fa2f`: LAN bridge/wireless workflow #48773536344 PASS (GNU89 bridge C policy test, shared EINTR wait regression and source-contract checker); AI handoff #48773536358 PASS. The source-change firmware build was not run by this checker/docs-only commit.
- A production C defect was found in the new bridge helper: boolean parameters named `start_lltd`, `start_infosvr` and `start_networkmap` shadowed global function identifiers with the same names. The expressions `start_lltd()`, `start_infosvr()` and `start_networkmap(1)` would attempt to call integer parameters and fail compilation of net_lan.c.
- This commit renames only the selector parameters to `should_start_*`, keeping function calls and per-branch restore predicates unchanged. The source-contract workflow now explicitly forbids these three shadowing declarations.
- Exact-head LAN, full firmware Build/TRX/artifact and physical-router checks for this correction are pending. No local compile or router test is claimed.

## Verification boundary
- Exact SHA `e1ef76062a08682bff0e26da0514d99dae28fa2f`: LAN bridge/wireless #48773536344 PASS; AI handoff #48773536358 PASS.
- 4bd LAN run #48773258676 failed only on the preceding whitespace-normalization source assertion after both GNU89 and EINTR C tests passed. e1ef corrected that assertion and its exact-head LAN workflow passed.
- Current production-source correction requires exact-head LAN source-contract and a real firmware cross-build. Firmware L3 and physical-router L4 remain unverified.
- No local shell, cross-compile or hardware test claim.

## Exact first action for the next GPT
1. Inspect exact-head LAN bridge/wireless and AI handoff Actions for the C identifier-shadow fix; diagnose any failed source or compile gate.
2. Confirm the helper's three selector parameters remain distinct from the three called functions and all five normal/rollback call sites preserve the readiness gate and stop-success predicates.
3. Follow the relevant XY-C1 workflow for this production-source commit through Build, TRX verification and artifact upload; don't treat host-only checks as firmware L3.
4. Continue with a distinct caller-backed LAN/WAN lifecycle defect after validation. Use one full Git tree and one atomic commit per task, expected-SHA non-forced main update, no force-push, no frozen-backup changes and no unverified test claims.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
