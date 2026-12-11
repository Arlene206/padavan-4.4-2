<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R27; idempotent xTun default-route ownership)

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
xTun lifecycle and exact routing-state ownership:
- Source SHA 5cc37b8cb42baca9d32e476ebb997cb8cc64bca0 fixed DNS route detection/removal to match exact destination and device tokens. Its exact xTun lifecycle #48769188277, Process inventory #48769188346 and AI handoff #48769188492 all PASS.
- Source SHA 19d5ee6cd5793019652bce96d1989591bcbcea68 fixes fwmark duplication: iproute2 formats the same numeric value canonically as 0x23/0x23, not 0x023/0x023, and the rule matcher now compares complete fwmark and lookup tokens. Exact xTun lifecycle #48769837083, Process inventory #48769837153 and AI handoff #48769837117 PASS.
- This slice fixes default-route ownership/idempotence: net_start() previously unconditionally added the table default route; stop identified it via substring. Start now snapshots the policy table, adds only if the exact default/dev pair is absent, and both paths propagate failed snapshots. Regressions cover tun0x near-match, repeat start, exact deletion and snapshot status 68.
- XY-C1 #48769837195 for source 19d5 was in progress before firmware-input detection at last poll; Build/TRX/artifact steps were pending. This new source SHA requires its own full firmware validation.
- No local shell/compile execution or physical-router validation is claimed.

## Verification boundary
- Exact source SHA 19d5ee6cd5793019652bce96d1989591bcbcea68: xTun lifecycle #48769837083 PASS; Process inventory #48769837153 PASS; AI handoff #48769837117 PASS. The canonical fwmark tests cover exact mask, a longer table ID and preventing duplicate rule insertion.
- Its XY-C1 run #48769837195 was IN_PROGRESS before firmware-input detection at last poll. Build XY-C1, TRX verification and artifact upload had not started.
- Exact predecessor SHA 5cc37b8cb42baca9d32e476ebb997cb8cc64bca0: xTun lifecycle #48769188277, Process inventory #48769188346 and AI handoff #48769188492 PASS; XY-C1 #48769188485 was in progress at Build with TRX/artifact pending at last poll.
- Earlier exact firmware runs #48766982691 (32f) and #48767523825 (a92) completed Build, TRX verification and artifact upload; they do not validate later xTun code.
- The current default-route change needs exact-head xTun/Process/AI/XY-C1 checks. Firmware L3 requires Build, TRX verification and artifact upload all PASS on this exact SHA. Physical-router L4 NOT VERIFIED.
- No local shell, cross-compile, or hardware test claim.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 results for the default-route change; fix any first-causal failure from job logs.
2. Confirm Build XY-C1, TRX verification and artifact upload separately for this exact source SHA. The 19d predecessor XY run was not yet through input detection.
3. After validation, inspect remaining routing idempotence/ownership, especially stale duplicate defaults and policy-rule cleanup with route snapshots; avoid repeating the now-fixed fwmark/DNS/default token checks.
4. Use one full Git tree, one atomic commit and a non-forced expected-SHA main update. Do not force-push or modify the frozen backup. No local/hardware test claims.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
