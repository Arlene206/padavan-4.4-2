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

- Exact ac2:
  - FAILURE: PID1 mdev #47158607673, Process inventory/lifecycle #47158607847, AliyunDrive WebDAV #47158607898. All three reached the boot-gating checker and failed on duplicate stale `router_ready` assertions; no Python parse error remains.
  - SUCCESS: AI handoff docs #47158607978, 802.1x #47158607887, MiniUPnP select #47158607710, UDP #47158607728, NFQUEUE #47158607753, USB storage #47158608051, HTTPD #47158607888.
- Exact product-source L3 remains confirmed only for d90 through Build, TRX and artifact. No L4 hardware evidence.
- Historical d90 NVRAM geometry audit #47154784865 failed during config geometry enumeration and remains a separate uninvestigated item; read its full log and checker before deciding whether it is actionable.

## Exact first action for the next GPT

Fetch live main and inspect exact-head Actions caused by this duplicate-assertion update. Confirm PID1 mdev #47158607673, Process integration #47158607847 and AliyunDrive #47158607898 are green when rerun for the new SHA. If they fail, read the first causal line from job logs and correct it atomically. Continue independent work while Actions are pending. Once these checker regressions pass, continue the P1 PID1 environment initialization review using the verified uClibc-ng 1.0.51 `putenv()` implementation: its realloc failure returns -1 while the ENOMEM errno assignment is commented out. Add a narrowly scoped policy/test/source check; treat PATH failure as a router-startup gate while SHELL/USER/HOME failures degrade status without unnecessarily blocking router setup. Then verify the firmware build for any changed product-source SHA; preserve the exact d90 L3 boundary and keep L4 NOT VERIFIED.
