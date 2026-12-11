<!-- SESSION-UPDATE-2026-12-11-R11 -->
# 2026-12-11 会话接力更新（R11；PoPToP / BCrelay）

# Cross-session execution mandate
- This repository is one continuous development effort across GPT sessions. Recover once, then execute; do not repeat closed audits.
- All engineering work stays on main. No development branches, no pull requests, no force-push.
- Each logical slice is one complete Git tree and one atomic main commit. Update main with a non-forced compare-and-swap using the live expected SHA.
- Before context exhaustion, finish the current safe slice, record exact commit/CI state, and leave the next concrete action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must compare live repository state, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Current main HEAD: `5916edffc4d4ed4df57167700b2967c6ebe8faa7` (handoff/dev-log checkpoint after the PoPToP CI-only fork-fallback compile addition). Production source baseline remains `1a264be6348dd8881caca20840970dcfadacb0e6` (fix(bcrelay): retain vfork exec handshake semantics); subsequent commits in this chain change only workflow/docs, not firmware source.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. It is owner-designated read-only and must never be modified, deleted, renamed, recreated, rebased, merged, or pruned.
- Main/backup startup recovery was completed once in this conversation. On takeover, fetch the live main ref and exact-head Actions; do not repeat the broad start-up audit.
- Legacy PR #1 is closed and unmerged; do not resume it or create a replacement PR.

## Active task — BCrelay daemon startup handshake
Relevant paths:
- trunk/user/poptop/pptpd-1.4.0/bcrelay.c
- trunk/user/poptop/pptpd-1.4.0/bcrelay_daemon_policy.h
- trunk/user/poptop/pptpd-1.4.0/tests/bcrelay_daemon_policy_test.c
- scripts/check_poptop_bcrelay_discovery.py

The production defect was a reversed status-reader mapping between two compile-time paths:
- uClinux vfork()+execve() sets FD_CLOEXEC on the status pipe write end. Successful execve() closes that descriptor, so EOF means success. The parent must call bcrelay_daemon_read_child_status().
- The non-uClinux fork() fallback does not use exec/close-on-exec to signal success. Its child explicitly writes an errno or a zero record after setsid() and chdir("/"); EOF without a complete record is an unreported child exit and must fail closed. The parent must call bcrelay_daemon_read_fork_status().
- The calls were previously reversed: successful uClinux exec could be reported as EIO, while a forked child exiting without acknowledgement could be accepted as successful daemon startup.
- 8a0d6fb7f0974b2e1d8fa172e445eb94d70d60cc strengthens the source contract to distinguish the vfork and fork branches; 1a264be6348dd8881caca20840970dcfadacb0e6 fixes the production call-site mapping.
- The existing GNU89/ASan/UBSan policy test covers exec EOF success, reported child errno, explicit fork success, and unreported fork-child exit. The PoPToP source checker now binds the branch-specific readers to the production source.
- CI commit `69aebd10503d992dc66b353d1577681f7270f42e` adds a syntax-only compile of `bcrelay.c` with `HAVE_FORK` forced, so the non-uClinux fork fallback is compiled independently of the normal target's libc-daemon/vfork selection. Exact-head PoPToP and XY-C1 workflows are queued for this CI change.

## Verification boundary — exact-head evidence
For production/test SHA 1a264be6348dd8881caca20840970dcfadacb0e6:
- PoPToP control signal descriptor regression #48744619426: PASS.
- PoPToP PID-file startup stability #48744619353: PASS.
- Process lifecycle inventory #48744619305: PASS.
- NVRAM transaction boundary audit #48744619334: PASS.
- XY-C1 Firmware Validation #48744619292: IN_PROGRESS at last observation (2026-12-11 08:25 UTC). All host regression/source-contract steps before the firmware build had completed successfully, including BCrelay discovery policy; Build XY-C1 was in progress; TRX verification and artifact upload were pending. Re-fetch the same run before making any completion claim.
- The earlier PoPToP failure #48744331661 was on superseded SHA f91ca90d38b6992bf4a23d41126400f2bfeaef34; it is not the current result. The exact-head PoPToP workflow on 1a264be passes.
- No local host harness was run in this environment; GitHub Actions performed the exact-head regressions.
- AI handoff validation #48745264148 on the R11 document commit failed because the mandatory literal rule `one atomic main commit` was missing. The follow-up #48745577407 on SHA `5916edffc4d4ed4df57167700b2967c6ebe8faa7` passed that phrase check but failed next on the missing `## Active task` section; this checkpoint renames the equivalent section and also supplies the required `## Verification boundary` heading. Re-check the new exact-head validation.
- L3 is NOT established for 1a264be until Build, TRX verification and artifact upload all PASS on this exact production SHA. The previous L3 result on 647d114af7ef5a402d7c311f09250da8e13b20da is an older source and must not be carried forward. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Fetch live main and re-check XY-C1 run #48744619292 (head SHA must remain 1a264be...). If complete, inspect all three required steps: Build XY-C1, Verify TRX output, and artifact upload. Record artifact ID/size/digest only from the run output.
2. If any step fails, inspect the first causal failing job step/log, make a focused repair/test commit directly on main, and validate the new exact SHA. Do not infer firmware L3 from a host-only green run.
3. Once that validation gate closes, continue a distinct caller-backed P1 defect from the roadmap (RC/PID 1, service lifecycle, or network/wireless/router-state). Do not reopen audits already recorded as closed without new evidence.
4. For each repair: source → focused regression → required host validation → one atomic Git tree/commit → expected-SHA non-forced main update → exact-head push Actions. A PENDING run does not block independent tasks; revisit it at a useful checkpoint.
5. At session end, perform the mandatory handoff checkpoint. Update documents only when facts, evidence, or the next actionable step materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue. Its next priorities remain exact-SHA CI/L3 discipline, then a distinct RC/PID 1 or service-lifecycle status-loss defect, then network/wireless/router-state consistency; P2 storage/configuration follows.
- dev_log.md is newest-first. Current history is below the 120-entry rotation threshold; do not archive or copy old log records during ordinary edits.
