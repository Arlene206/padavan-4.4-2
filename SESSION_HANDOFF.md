<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R18; xTun checked config and teardown)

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
xTun startup, configuration, networking, ACL and teardown lifecycle hardening:
- c6cae773a2967074d3485ec7b82d2c4003b63bba added startup rollback and first-error teardown; cf7dc743ef3903acf230fe93590cd60c19848169 enabled safe host testing.
- dd26c71e30db2347fd2d45bbc80d0e833b303248 checked all network setup operations; 891fe9cd200a892f1d75488f290952dc7e49a28a fixed ACL error aggregation; 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172 repaired the multi-line ACL fixture.
- 0f88a7fbc5baacc796a5931103b918c9ebd4a060 added firewall/route snapshot checks to net_stop. Its test #48765434777 then exposed an incomplete table-specific test stub (production invokes -t filter -S); AI run #48765434761 also found the roadmap 96 bytes over its 131072-byte cap.
- a6bb599d6c944cf046929bfcf0cccf9e2481a3a2 switched all eight xTun settings to nvram get_checked and made teardown skip interface-specific route changes when the snapshot is UNKNOWN, while still attempting independent firewall cleanup and daemon signalling. 54a1b2e02602fcca949395d7e58b618152bfed2d corrected the explicit filter-table expectation.
- This correction models separate iptables tables and mutation state in the teardown fixture. Production stop now leaves a chain untouched when its parent jump could not be removed, avoiding accidental weakening of an active firewall, while continuing independent cleanup. Regressions cover first-error status 63, later cleanup and idempotent repeat-stop. Exact-head Actions remain required; no local shell or firmware build is claimed.

## Verification boundary
- xTun lifecycle #48765434777 on 0f88a7f failed because its initial fixture stub did not recognize production's "-t filter -S"; shell syntax, net_start and ACL regressions passed before the filter assertion. Commit 54a1b2e corrected the filter-table expectation on top of a6bb599, which also added checked NVRAM snapshot handling.
- AI handoff #48765434761 on 0f88a7f failed because REFACTOR_ROADMAP.md was 131168 bytes, 96 bytes over its 131072-byte hard limit. This commit shortens the new xTun entry. Exact-head AI validation must confirm the corrected byte count and document contract.
- On parent 54a1b2e02602fcca949395d7e58b618152bfed2d, xTun lifecycle #48765984383, Process inventory #48765984569 and AI handoff #48765984476 were IN_PROGRESS at last poll. New exact-head xTun, Process and AI runs are required after this commit.
- XY-C1 excludes trunk/user/xTun/** from its push path filter. No firmware Build/TRX/artifact validation exists for this xTun work; firmware L3 and physical-router L4 remain NOT VERIFIED.
- Earlier dd26c71 checks passed xTun lifecycle #48764213281, Process inventory #48764213373 and AI handoff #48764213356; these do not validate later xTun code.
- No local shell test or compiler run is claimed. PENDING workflows do not block independent safe work.

## Exact first action for the next GPT
1. Fetch live main and inspect exact-head xTun lifecycle, Process inventory and AI handoff runs for the checked-NVRAM and guarded-teardown slice. Diagnose any failure from the first causal job-log step.
2. Then continue with a distinct caller-backed P1 item from REFACTOR_ROADMAP.md; do not repeat completed SQM, BCrelay, storage nested-mount/canonical-path, RC LAN restart, WDS/APCLI/DBDC, WAN6, PID1 setsid or start_services_once()/init_router() audits without new evidence.
3. For each repair, create all blobs and one complete Git tree, then one atomic main commit with non-forced expected-SHA compare-and-swap. Never force-push or modify the frozen backup.
4. XY-C1 excludes trunk/user/xTun/**. Do not assign xTun firmware L3 before Build, TRX verification and artifact upload pass on one exact production SHA. Physical-router L4 remains NOT VERIFIED.
5. Perform the mandatory handoff checkpoint at session end; update this file only when facts or the next concrete action materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
