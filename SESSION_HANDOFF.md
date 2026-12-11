<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R20; xTun CLI lifecycle status propagation)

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
- Prior exact source SHA 432cbe44b477e8185cb856996dc7d6269f574cef passed xTun lifecycle #48766147149, Process inventory #48766147093, AI handoff #48766147111 and all seven triggered MiniUPnP/802.1x checks.
- 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392 added trunk/user/xTun/** to the XY-C1 push path filter because Makefile romfs installs xTun.sh into firmware. The workflow-only XY-C1 run #48766538487 is running host validation; firmware Build is expected to skip for this .github-only commit. AI handoff #48766538615 PASS; Process inventory #48766538663 was still running at last poll.
- This source slice fixes two confirmed first-error defects in xTun: NVRAM status 48 was overwritten by a later failed net_stop status, and top-level dispatch returned success instead of the lifecycle command status. The dispatcher now checks command existence before invocation, quotes argv, and exits with the function status. Tests cover status precedence, CLI status 49, successful stop and unknown command. The newly added XY-C1 filter should trigger Build/TRX/artifact validation for this production source commit.
- No local shell execution, firmware build or hardware router validation is claimed.

## Verification boundary
- Exact source SHA 432cbe44b477e8185cb856996dc7d6269f574cef: xTun lifecycle #48766147149 PASS; Process inventory #48766147093 PASS; AI handoff #48766147111 PASS; seven triggered MiniUPnP/802.1x checks PASS.
- Workflow path-filter commit 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392: AI handoff #48766538615 PASS. XY-C1 #48766538487 was in progress; initial host regression steps passed through BCrelay IPv4 parser and BCrelay discovery was active. Build/TRX/artifact steps remained pending at last poll (workflow-only input should classify as non-production and skip Build). Process inventory #48766538663 was still running after most regression steps had passed.
- Earlier xTun failures were fixed from logs: table-specific iptables fixture mismatch and over-limit roadmap; exact 432c workflow tests now pass. Current source changes require fresh exact-head xTun, Process, AI and XY-C1 workflows.
- No local shell test or local compiler run is claimed. Firmware L3 remains NOT VERIFIED until Build, TRX verification and artifact upload all pass on one exact source SHA. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 runs for the new CLI/teardown status change. Diagnose any failed first causal log step.
2. The XY-C1 push filter now includes trunk/user/xTun/**; confirm its Build, TRX verification and artifact upload all pass on the exact xTun source SHA. Do not treat the workflow-only 515dae run as source validation.
3. Continue with a distinct caller-backed xTun or other P1 defect from REFACTOR_ROADMAP.md. Do not repeat completed audits. For each repair use one complete Git tree, one atomic commit, and a non-forced expected-SHA main update.
4. No force-push or frozen-backup modifications. Firmware L3 needs exact-SHA Build/TRX/artifact; physical-router L4 remains NOT VERIFIED.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
