<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R25; exact xTun DNS route identity)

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
xTun lifecycle correctness and exact route ownership:
- Exact source SHA 2760a1fb7bd0b2c2b246131457c11ec40312ebaf closes a start-path firewall hazard: failed iptables -N no longer blindly triggers a parent-jump best-effort delete followed by chain flush/zero. It checks the chain snapshot, propagates inventory/detach failures, and preserves active NAT/filter/mangle chains if their hooks cannot be removed.
- Exact 2760 Actions: xTun lifecycle #48768663492 PASS; Process inventory #48768663865 PASS; AI handoff #48768663600 PASS. XY-C1 #48768663536 remained queued before firmware-input detection at last poll.
- Review identified another concrete route consistency issue: DNS route detection and deletion use substring grep on "$DNS dev $IFACE", which can mistake a similarly named interface such as tun0x for tun0. This slice uses iproute2 field/token matching for exact destination and device in both start and teardown; regressions cover near-match, exact-existing, and exact-delete cases.
- XY-C1 path filter includes trunk/user/xTun/**. No local shell/compile or hardware router validation is claimed.

## Verification boundary
- Exact SHA 2760a1fb7bd0b2c2b246131457c11ec40312ebaf: xTun lifecycle #48768663492 PASS; Process lifecycle inventory #48768663865 PASS; AI handoff #48768663600 PASS. The host lifecycle suite includes NAT/filter/mangle failed-detach cases and verifies -F/-Z are not attempted while a parent hook remains.
- XY-C1 #48768663536 was IN_PROGRESS at last poll before firmware-input detection; Build, TRX verification and artifact upload had not started.
- Exact predecessor 9af4e1caca5cc1eaa34e3f9b4b76ecd57806a260 had xTun/Process/AI PASS and XY host-only validation PASS with Build/TRX/artifact skipped. It does not establish firmware L3.
- Earlier source XY-C1 #48766982691 (32f) and #48767523825 (a92) entered Build XY-C1 but had not reached confirmed TRX/artifact completion at the last recorded poll.
- This exact-DNS route source/test slice needs fresh xTun, Process, AI and XY-C1 checks. Firmware L3 requires Build, TRX verification and artifact upload all PASS on the exact source SHA. Physical-router L4 NOT VERIFIED.
- No local shell, cross-compile or hardware test claim.

## Exact first action for the next GPT
1. Inspect exact-head xTun lifecycle, Process inventory, AI handoff and XY-C1 for the exact DNS destination/device matcher. Fix any failed first-causal step from its job log.
2. Confirm firmware Build, TRX verification and artifact upload for the exact source SHA separately; older source builds are not substitutes.
3. Continue with the next caller-backed xTun/network defect only after this route matcher validates. In particular retain command failure propagation and treat missing/failed snapshots distinctly.
4. For each repair use one full Git tree, one atomic commit and a non-forced expected-SHA main update. Do not force-push or modify the frozen backup. No local/hardware test claims.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
