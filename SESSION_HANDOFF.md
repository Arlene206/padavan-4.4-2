<!-- SESSION-UPDATE-2026-12-11-R16 -->
# 2026-12-11 Session Handoff (R32; cover every bridge-bound service restore path)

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
Complete LAN restart bridge-readiness enforcement:
- Base SHA `e338b2294074af552972e727042c3daea25873bb`: LAN bridge/wireless wait workflow #48772716859 PASS (GNU89 policy regression, EINTR-safe wait test and Python source-contract checker); Process inventory #48772716596 PASS; AI handoff #48772716732 PASS; AP/router status-consumer regression #48772716450 PASS.
- XY-C1 #48772716692 was still running Build XY-C1 at last poll; TRX verification and artifact upload were pending.
- Follow-up source review found the first e338 guard covered only the normal successful restart path. Four early-abort recovery paths also relaunch infosvr, LLTD and networkmap after their stop operations. Those calls could bypass the readiness guard, especially when stop_lan() recovery failed or the previous LAN readiness state was already unknown.
- This commit centralizes all bridge-bound service launches in lan_restart_start_ready_bridge_services(). Normal restart requests all three; rollback branches pass their per-service rc_service_restart_after_stop() predicates, so a daemon is restored only when its stop was confirmed. Every path checks lan_interface_readiness_status() first and leaves the daemons stopped on unknown/not-ready state. The static checker now asserts there are exactly five gated call sites and no direct daemon launch inside full_restart_lan().
- Exact-head validation for this follow-up is pending. No local compile, shell test, firmware build or hardware test is claimed.

## Verification boundary
- Exact SHA `e338b2294074af552972e727042c3daea25873bb`: LAN bridge/wireless wait #48772716859 PASS; Process inventory #48772716596 PASS; AI handoff #48772716732 PASS; AP/router status consumers #48772716450 PASS.
- XY-C1 #48772716692 was IN_PROGRESS during Build XY-C1; TRX and artifact upload not yet run. Firmware L3 not verified.
- Current exact-ownership helper refactor requires exact-head LAN bridge/wait, Process, AI and XY-C1 validation. Physical-router L4 NOT VERIFIED.
- No local shell, cross-compile or hardware test claim.

## Exact first action for the next GPT
1. Inspect the exact-head LAN bridge/wireless wait, Process inventory, AI handoff and XY-C1 runs for the complete bridge-bound service restore gate; fix the first failed job step if any.
2. Confirm the source-contract test covers all five call sites and the four rollback stop-predicates; do not equate host-only XY-C1 with firmware L3.
3. Continue with a distinct caller-backed LAN/WAN lifecycle defect only after these gates; do not repeat closed wireless restart or xTun ownership audits.
4. Use one complete Git tree and one atomic commit per logical change, then update main non-forced with expected SHA. Never force-push or modify the frozen backup; do not claim local or hardware tests.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- dev_log.md is newest-first. This checkpoint adds one record; keep the root log below its 120-entry rotation threshold and hard size limit.
