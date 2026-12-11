<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R21; corrected xTun CLI status regression)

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
xTun lifecycle correctness and target-build coverage:
- Source commit 32f763ec17a6d340ef4338267408d7ebbabba949 fixed two production defects: xtun_teardown() no longer overwrites an initial NVRAM read failure with a later net_stop error, and top-level command dispatch now preserves argv and the lifecycle command's exit status.
- Exact xTun lifecycle run #48766982692 failed in the new regression fixture, not POSIX syntax or production source: the test step passed shell syntax, net_start/ACL/network-stop status and idempotence checks, then the malformed inserted grep assertion split the words "must not configure..." into grep filenames. This follow-up rebuilds that whole test block from the last clean fixture, rather than applying another partial string substitution.
- The new regression checks NVRAM status 48 remains first when net_stop returns 62; subprocess CLI reports status 49, successful stop returns 0, and unknown commands return 1. XY-C1 path filter includes trunk/user/xTun/**; exact source 32f's firmware build is pending in run #48766982691.
- AI handoff on 32f (#48766982756) PASS. The test-only correction triggers host tests; it does not change the production xTun source or substitute for the pending exact 32f Build/TRX/artifact run.
- No local shell execution or hardware router validation is claimed.

## Verification boundary
- Exact source 432cbe44b477e8185cb856996dc7d6269f574cef: xTun lifecycle #48766147149, Process inventory #48766147093, AI handoff #48766147111 and seven MiniUPnP/802.1x regressions PASS.
- XY-C1 path-filter commit 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392: AI handoff #48766538615 PASS; Process inventory #48766538663 PASS. XY-C1 #48766538487 progressed into Build XY-C1 (the workflow did not skip Build), and TRX verification/artifact steps were pending at last poll. This is a workflow-configuration SHA, not an xTun source validation.
- Source SHA 32f763ec17a6d340ef4338267408d7ebbabba949: xTun run #48766982692 FAIL in the test fixture after shell syntax and earlier lifecycle checks passed. Job log: the broken line generated grep attempts for separate words including "must", "not", "configure", and "routes"; repair is a clean block replacement. AI handoff #48766982756 PASS. Process inventory #48766982721 and XY-C1 #48766982691 were still running; XY-C1 was before firmware-input detection/Build at last poll.
- The corrected test-only commit must rerun xTun/Process/AI checks. XY-C1 run #48766982691 is tied to exact source 32f and remains the primary Build/TRX/artifact validation.
- No local shell test or local compile is claimed. Firmware L3 requires exact-source Build, TRX verification and artifact upload all PASS. Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT
1. Inspect the exact-head xTun lifecycle, Process inventory and AI handoff runs for this clean test-block repair; diagnose any failure from its first causal log step.
2. Continue polling XY-C1 run #48766982691 for source SHA 32f763ec17a6d340ef4338267408d7ebbabba949 through Build, TRX verification and artifact upload. The path-filter correction is active; only this exact source run can establish xTun firmware L3.
3. Continue with a distinct caller-backed P1 issue from REFACTOR_ROADMAP.md. For each repair create one complete Git tree and one atomic commit, then a non-forced expected-SHA main update. Do not force-push or touch the frozen backup.
4. No local checkout tests or hardware L4 are claimed. Update this handoff when exact test/build outcomes materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
