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
- Current main HEAD: `f49c144b45f643eb43664af0647e533bdfd9ce1e` (`test(bcrelay): supply autoconf defines for fork compile`). Production source/test baseline remains `1a264be6348dd8881caca20840970dcfadacb0e6` (`fix(bcrelay): retain vfork exec handshake semantics`); descendants through current main change only workflow/docs, not firmware production source.
- Frozen archival branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807. It is owner-designated read-only and must never be modified, deleted, renamed, recreated, rebased, merged, or pruned.
- Main/backup startup recovery was completed once in this conversation. On takeover, fetch the live main ref and exact-head Actions; do not repeat the broad start-up audit.
- Legacy PR #1 is closed and unmerged; do not resume it or create a replacement PR.

## Active task — next distinct P1 caller-backed lifecycle issue

- The BCrelay daemon startup handshake slice is CLOSED. Production fix, regression coverage, compile-time branch coverage, and exact-source firmware L3 verification are complete. Do not reopen it unless new evidence shows a regression.
- Continue from the P1 queue with a distinct caller-backed RC/PID 1 or service-lifecycle status-loss defect. The current `start_services_once()` and its `init_router()` aggregation were inspected in this session; no new defect was confirmed there. Do not repeat that audit.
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
- CI commit `69aebd10503d992dc66b353d1577681f7270f42e` first added the forced `HAVE_FORK` syntax check but omitted autoconf defines; its PoPToP run #48745357140 failed for missing `VERSION`/`PPTP_FACILITY`. Current workflow commit `f49c144b45f643eb43664af0647e533bdfd9ce1e` supplies `-DVERSION='"fork-check"' -DPPTP_FACILITY=LOG_DAEMON`; exact-head PoPToP run #48745904650 passes, including step 8 `Syntax-check BCrelay fork-based daemon fallback`.

## Verification boundary — exact-head evidence
For production/test SHA 1a264be6348dd8881caca20840970dcfadacb0e6:
- PoPToP control signal descriptor regression #48744619426: PASS.
- PoPToP PID-file startup stability #48744619353: PASS.
- Process lifecycle inventory #48744619305: PASS.
- NVRAM transaction boundary audit #48744619334: PASS.
- XY-C1 Firmware Validation #48744619292 on the exact production/test SHA `1a264be6348dd8881caca20840970dcfadacb0e6`: PASS. `Cross-build XY-C1 firmware` job #149845024939 completed successfully; step #55 Build XY-C1 PASS, step #56 Verify TRX output PASS, step #57 artifact upload PASS. Artifact #16499734682 (`XY-C1-firmware-1a264be6348dd8881caca20840970dcfadacb0e6`), 13,001,337 bytes, SHA-256 `a726d2bf0f31e783b7862310dcd9d5ca5238f7acb6e1520c245781b2c782067a`. L3 VERIFIED for this exact production/test SHA only.
- The earlier PoPToP failure #48744331661 was on superseded SHA f91ca90d38b6992bf4a23d41126400f2bfeaef34; it is not the current result. The exact-head PoPToP workflow on 1a264be passes.
- No local host harness was run in this environment; GitHub Actions performed the exact-head regressions.
- AI handoff validation history: #48745264148 failed because `one atomic main commit` was missing; #48745577407 then failed because `## Active task` was missing. The required phrase/headings were restored; #48745765466 on `71281327206f49497324039253057f737d8eb599` PASS, and latest exact-head AI handoff validation #48745904661 on current code ancestor `f49c144b45f643eb43664af0647e533bdfd9ce1e` PASS.
- L3 is VERIFIED for production/test SHA `1a264be6348dd8881caca20840970dcfadacb0e6` only, using the exact Build/TRX/artifact evidence above. The workflow/docs-only descendants through current main do not alter firmware source; do not relabel the f49 workflow-only XY run as the firmware artifact source. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Fetch live main and the frozen backup ref; verify main still descends from `f49c144b45f643eb43664af0647e533bdfd9ce1e` and backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read only exact-head Actions relevant to any new change; the BCrelay L3 gate is closed.
2. Continue a distinct caller-backed P1 RC/PID 1 or service-lifecycle trace. `start_services_once()` and its `init_router()` result aggregation were checked in the immediately preceding session with no defect found; select a different concrete caller and follow its result through the final consumer before editing.
3. If a reproducible status-loss defect is found, add a focused GNU89 policy regression and source contract, make one complete Git tree/atomic commit on main, then inspect the Actions attached to that exact SHA. If no defect is established, do not manufacture a fix; leave a precise next trace target.
4. Preserve chronological first-error semantics, checked NVRAM reads, tri-state process ownership, and fail-closed cleanup. A PENDING run does not block independent safe work.
4. For each repair: source → focused regression → required host validation → one atomic Git tree/commit → expected-SHA non-forced main update → exact-head push Actions. A PENDING run does not block independent tasks; revisit it at a useful checkpoint.
5. At session end, perform the mandatory handoff checkpoint. Update documents only when facts, evidence, or the next actionable step materially change.

## Whole-repository status pointer
- REFACTOR_ROADMAP.md remains the module dashboard and priority queue. Its next priorities remain exact-SHA CI/L3 discipline, then a distinct RC/PID 1 or service-lifecycle status-loss defect, then network/wireless/router-state consistency; P2 storage/configuration follows.
- dev_log.md is newest-first. Current history is below the 120-entry rotation threshold; do not archive or copy old log records during ordinary edits.
