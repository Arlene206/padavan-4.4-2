# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. Each logical slice must create all required blobs, one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, every session MUST inspect the live repository state, exact-head Actions, current active task, validation limits, blockers and the precise first action for the next session.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the current duplicate-checker assertion fix: `ac2ce36acf22d85ee3001ac4cf5b6033a3bb5397`. Fetch live main before every further write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; last observed unchanged and immutable.
- Legacy PR #1 remains closed and unmerged.
- PID 1 `chdir("/")` production change is at `d90e0fb2d3d1df73984d947b0aebe74aa9925f0c`. Exact XY-C1 run #47154784815 passed Build XY-C1, TRX verification and artifact upload; L3 is confirmed for that exact product-source tree only. Later commits ba2e/8c/244/ac2 are checker/workflow/handoff-only; no firmware product files changed.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### Reconcile all duplicated PID 1 router_ready source assertions

- Main parent `ac2ce36acf22d85ee3001ac4cf5b6033a3bb5397` fixed the Python syntax error in the chdir assertion; the single-line Python assertion is parsed and the integration section prints `PID 1 required boot environment gating integration: PASS`.
- Exact-head ac2 failures:
  - PID 1 mdev #47158607673, job #144439451378: failed at `check_dev_init_boot.py:856`, because a duplicate source assertion still expected `router_ready` without `directory_status == 0`.
  - Process integration #47158607847, job #144439459065: failed at the same stale assertion.
  - AliyunDrive WebDAV #47158607898, job #144439453014: failed at the same stale assertion.
- Inspection found two stale occurrences in the checker (around lines 856 and 1577), while the earlier assertion near line 401 already correctly included `directory_status`. This commit updates both stale copies to match the actual PID1 gate. No production firmware behavior changes.

## Verification boundary

- Current main before this product change: `9e6153082e8024c7f93a9b1f68a6ad1634d4fa6c`.
- PID 1 source previously gated startup on checked root CWD and safe NVRAM state, but still ignored failures from each `putenv()` assignment. This commit now captures each result/errno, retains the first error, continues independent environment assignments, logs once and gates router initialization/ready state on complete publication.
- The existing Process inventory workflow compiles `init_router_result_policy.c` under GNU89 with ASan/UBSan. This commit extends that test and the boot/NVRAM source checkers; exact-head Actions are pending.
- XY-C1 L3 evidence must be confirmed against exact product-source SHA `d90e0fb2d3d1df73984d947b0aebe74aa9925f0c` (#47154784815); do not rely on the older b578 build. Physical L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Check exact-head Process inventory, PID 1 mdev, AliyunDrive and NVRAM boundary workflows. The new `init_router_result_from_putenv()` tests must run under GNU89 + ASan/UBSan, and source checks must verify per-entry errno capture plus router-start gating. Inspect and resolve the earlier Process clock initialization policy failure from its failed step output; do not assume this putenv change fixes it. If host checks pass, continue adjacent PID 1 startup-result paths. Confirm exact d90 XY-C1 Build/TRX/artifact state before claiming L3; physical L4 remains NOT VERIFIED.
