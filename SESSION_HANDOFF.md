<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R26; canonical xTun fwmark rule ownership)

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
xTun lifecycle and exact policy-route ownership:
- Source SHA `5cc37b8cb42baca9d32e476ebb997cb8cc64bca0` adds exact DNS route destination/device matching to both startup and teardown. xTun lifecycle #48769188277, Process inventory #48769188346 and AI handoff #48769188492 all PASS.
- XY-C1 #48769188485 for source 5cc was IN_PROGRESS with Build XY-C1 active; TRX verification and artifact upload had not started at last poll. Earlier source 2760 XY-C1 #48768663536 was also still building; neither run establishes firmware L3.
- New caller-backed defect: the script used `0x023/0x023`, while bundled iproute2 5.12 prints the same mark/mask as `0x23/0x23`. The previous substring check therefore failed to recognize the existing rule and could create duplicates; matching `lookup 200` could also mistake table 2001. This commit normalizes the mark and compares the exact `fwmark` and `lookup` fields. Regressions cover canonical existing rules, a longer table ID, and a different mask.
- Exact-head xTun, Process, AI and XY-C1 checks for this current source/test slice are pending. No local shell execution, firmware build, or physical-router validation is claimed.

## Verification boundary
- Exact SHA `5cc37b8cb42baca9d32e476ebb997cb8cc64bca0`: xTun lifecycle #48769188277 PASS; Process inventory #48769188346 PASS; AI handoff #48769188492 PASS. The lifecycle suite covers the DNS route matcher.
- XY-C1 #48769188485 (source 5cc) had Build XY-C1 IN_PROGRESS; TRX and artifact steps pending. XY-C1 #48768663536 (source 2760) was also IN_PROGRESS at last poll. Neither has a confirmed Build + TRX + artifact sequence.
- The current fwmark normalization/token-matching slice requires exact-head xTun, Process, AI and XY-C1 validation. Firmware L3 requires Build, TRX verification and artifact upload all PASS for this exact source SHA. Physical-router L4 NOT VERIFIED.
- No local shell, cross-compile, or hardware test claim.

## Exact first action for the next GPT
1. Inspect the exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 runs for the canonical fwmark rule fix; diagnose any failed first-causal step from its job log.
2. Follow XY-C1 through Build, TRX verification and artifact upload for the exact production source SHA; do not infer L3 from an active job or an older commit.
3. Continue with a distinct caller-backed xTun/network defect after these checks. Preserve command failure propagation and distinguish missing resources from failed snapshots.
4. Use one full Git tree and one atomic commit per logic task, then update main non-forced with expected SHA. Do not force-push or modify the frozen backup; do not claim local or hardware tests.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
