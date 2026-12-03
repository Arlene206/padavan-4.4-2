# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- PID 1 SIGUSR1 production/test commit: `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`; downstream checker integrations are committed at `c4755ea7f163010edfc1b4e56902b0df797aeedb`. The current boot-checker follow-up is parented to c4755. Fetch live main before any further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Legacy PR #1 is closed and unmerged. Its head `ba48e22609e0c81ad757b06756fe91d05f39cbf6` is 17 commits ahead and 8,110 behind current main at the last comparison; it changes 13 paths. Do not resume its closed branch or assume its changes are missing without a path-by-path current-main check.
- PID 1 product-source tree `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0` has exact XY-C1 run #47166028245 SUCCESS, with Build XY-C1, TRX verification and artifact upload all PASS. This L3 result does not cover the current SIGUSR1 source change.
- MDEV #47166027997 and Process #47166028127 passed the direct-`init.c`-include XY-C1 trigger checker for the prior source tree. The latest pre-slice main head `af19fc9` had AI handoff, 802.1x and MiniUPnP select/NFQUEUE/UDP Actions PASS. No exact-head validation for the current change exists yet.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Keep SIGUSR1 blocked unless PID 1 installed its event handler

- Before this slice, `init_main_loop()` unblocked SIGUSR1 after `init_signals()` without knowing whether SIGUSR1's own handler installation succeeded. If the event-mask setup or SIGUSR1 `sigaction()` failed, the kernel could retain the default terminating disposition; unblocking a pending/new SIGUSR1 could then terminate PID 1 even though the boot gate correctly rejected router startup.
- The block also occurred after handler installation, leaving an avoidable interval in which SIGUSR1 could arrive before the handler was safely established.
- The source change moves the SIGUSR1 block before handler installation, captures the per-SIGUSR1 handler result separately from unrelated signal failures, and only unblocks when both the block and matching handler setup succeeded. If either prerequisite fails, PID 1 skips unblocking and keeps router notifications disabled.
- Added a GNU89 policy predicate and regression cases for success, handler failure, block failure, and both failures. Updated the duplicated boot source checker and the MDEV workflow's inlined contract to require block-before-install ordering and guarded unblock.
- Production/test commit: `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`. The initial MDEV checker run exposed the whitespace assertion mismatch described above; the follow-up changes only the duplicated checker contract and handoff/log. No local checkout/build was available; do not claim local compilation.

## Verification boundary

- Exact-head MDEV #47170530464 passed all GNU89/ASan/UBSan PID 1 policy tests but failed the duplicated boot checker at a whitespace-sensitive assertion; `6749608` normalizes that checker. Exact-head Process #47170529411 and HTTPD #47170529325 exposed stale copies of the old `init_signals(void)` / unconditional event-install contract; Process additionally failed the NVRAM boundary audit's old `signal_status=init_signals()` predicate. This checker integration updates `check_nvram_transaction_boundary.py` and both HTTPD inlined signal contracts to enforce block-before-install and guarded-unblock semantics. XY-C1 #47170529315 on product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was still running at last poll; it remains the required Build/TRX/artifact validation.
- The latest completed L3 firmware validation is for product-source tree `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0` only. The current source change requires a new same-source Build/TRX/artifact pass before L3 can be updated.
- No local checkout or target build is available in this execution. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch the live main ref and inspect exact-head MDEV, Process, NVRAM transaction-boundary and HTTPD security Actions after the checker-integration commit. Confirm policy compilation, the duplicated boot checker, NVRAM audit, and both HTTPD inlined signal contracts all pass. Also poll XY-C1 #47170529315 on source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` and verify Build XY-C1, TRX verification and artifact upload. Repair any failure as a separate atomic main commit without weakening the new fail-closed signal rule. Then continue the next concrete PID 1/RC startup or signal-lifecycle defect; do not repeat the completed environment, child-reaper or direct-header-trigger audits. Keep the frozen backup immutable and L4 explicitly NOT VERIFIED.


## 2026-12-03 latest CI checkpoint

- MDEV #47172087274 exposed a whitespace mismatch in the four new retry-order assertions: `loop_compact` uses single-space normalization, not whitespace removal. Corrected in the current checker-only commit.
- HTTPD #47172087229 passed on main SHA `008dcb9822bd55cfe519055dab6b4098e89e9652`. Process #47172087210 was still running. NVRAM boundary #47171875870 was still running on `c4755ea`.
- XY-C1 #47170529315 remains pending on product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`; L4 remains NOT VERIFIED.


## 2026-12-03 — MDEV workflow follow-up

- On main `07d9dee`, MDEV #47172447118 passed every policy compile/test and the standalone PID 1 boot initialization status checker, then failed in a later inlined hotplug-publication source contract that still expected `init_signals();` before the retry alarm.
- This commit updates that final duplicate to require SIGUSR1 block → `init_signals(&usr1_handler_status)` → deferred-mdev alarm ordering. The main source checker now passes through its retry-order assertions.
- HTTPD #47172447386, MiniUPnP checks, 802.1x and AI handoff checks passed on 07d9. Process #47172447214 was still in progress at last poll.
- XY-C1 run #47170529315 completed SUCCESS on product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`, including Build XY-C1, TRX verification and artifact upload. This establishes L3 for that product tree only; physical-router L4 remains NOT VERIFIED.
