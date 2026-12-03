# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Each logical slice must create all required blobs, one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the PID 1 reaper unexpected-error recovery slice: `18e9eaba078eb9a159e15f4b77bbf32b15dee48c`. Fetch live main before each further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and immutable.
- Legacy PR #1 remains closed and unmerged.
- Product-source commit `13dff7ee72854509a0851cfdbeef9fbfec2c1776` has exact XY-C1 run #47162808551 still building at the last poll (job #144454689502). Build was in progress; TRX verification and artifact upload were pending. Do not claim L3 until all three pass. L4 remains NOT VERIFIED.
- Exact 18e9 checker-only commit Actions MDEV #47163185665 and Process #47163185582 passed. AliyunDrive #47163185701 and USB storage #47163185632 also passed. The 13dff NVRAM transaction-boundary #47162808606 passed. The earlier MDEV/Process checker failure on 13dff was corrected in 18e9; do not re-open it unless a new exact-head run fails.

## Active task

### Keep PID 1 child reaping retryable after unexpected waitpid errors

- `pid1_signal_reap_available_children()` already bounded SIGCHLD-handler work by child count and EINTR retries. However, after any other `waitpid(-1, ..., WNOHANG)` error it simply broke with `reap_pending=0`. Since `ECHILD` is the only normal terminal error, an unexpected errno (or a failure without errno) could leave zombies/recovery-shell completion unobserved with no later SIGCHLD wakeup.
- This slice sets `reap_pending` for negative waitpid results other than ECHILD. PID 1's existing main-context path retries the drain after a one-second pause; a later ECHILD or no-more-ready-child result clears pending normally. It does not log or perform non-async-safe work in the signal handler.
- Added regression for EIO -> deferred pending -> main-context exact child reap -> ECHILD completion, plus an errno-less failure. Existing bounded EINTR/child-storm tests remain intact.
- Exact 18e9 MDEV #47163185665 and Process #47163185582 passed; AliyunDrive #47163185701 and USB storage #47163185632 passed. Product-source XY-C1 #47162808551 still building, no L3 claim. Physical L4 NOT VERIFIED.

## Verification boundary

- MDEV and Process workflows compile `pid1_signal_policy.c` as GNU89 with ASan/UBSan; this new slice will trigger both exact-head checks.
- No local checkout is available here, so do not claim local compilation. Wait for exact-head CI.
- Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head push Actions for this reaper fix. Verify MDEV and Process execute the added unexpected-wait-error regression and static source check; inspect actual job logs if anything fails. Recheck XY-C1 #47162808551 Build/TRX/artifact before claiming L3. Then continue the next concrete PID 1 or RC startup-result propagation defect, keeping the backup frozen.