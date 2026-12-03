# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent main SHA for the current PID 1 signal-safety slice: `af19fc9394d48ebdfa439a9a5b4f7ad93f8c8500`. Fetch live main before any further write.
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
- Parent main SHA: `af19fc9394d48ebdfa439a9a5b4f7ad93f8c8500`. This change has not yet been committed or validated by Actions. No local checkout/build was available; do not claim local compilation.

## Verification boundary

- Exact-head MDEV security regression, Process integration/source checker and XY-C1 must be checked after this atomic commit. XY-C1 should trigger because `init.c` and the directly included `pid1_signal_policy.h` are in its path filters.
- The latest completed L3 firmware validation is for product-source tree `348d8b7d9f778d9247b85f9dd0c77a1802f3bca0` only. The current source change requires a new same-source Build/TRX/artifact pass before L3 can be updated.
- No local checkout or target build is available in this execution. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch the live main ref and inspect exact-head Actions for the new PID 1 SIGUSR1 slice. Confirm the MDEV policy compile/test and source-contract steps pass, inspect Process if it runs, and verify XY-C1 Build XY-C1, TRX verification and artifact upload all pass on the exact product-source SHA. Repair any failure as a separate atomic main commit without weakening the new fail-closed signal rule. Then continue the next concrete PID 1/RC startup or signal-lifecycle defect; do not repeat the completed environment, child-reaper or direct-header-trigger audits. Keep the frozen backup immutable and L4 explicitly NOT VERIFIED.
