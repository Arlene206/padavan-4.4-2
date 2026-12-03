# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For every logical source/test slice, create one atomic main commit from all required blobs and one complete Git tree; then advance main with a non-forced expected-SHA ref update. Never use development branches or PRs, never force-push, and never modify the frozen backup. Inspect Actions for the exact pushed SHA and continue independent work while CI is pending. Do not ask the user to select or authorize the next task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; do not create a no-op commit merely to synchronize a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Parent main SHA for this slice: `bcad54d3d42c1627f3ec54f661353d13b585da79`. Fetch live main before work and immediately before every ref update.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Legacy PR #1 is closed/unmerged; its former feature branch is not a workspace. Main contains the evolved AliDDNS/HMAC and CA-bootstrap implementation.

## Active task

- Commit `240aebb954b257448c77575f97f8c26c9d4634eb` moved SCUTClient, MentoHUST and ttyd lifecycle transactions into their per-daemon locked shell scripts.
- The optional-app Process checker was corrected in `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc` and `bcad54d3d42c1627f3ec54f661353d13b585da79`. Process run #47141340777 on 73e40e failed on a missing `start_` prefix in the generated helper-name assertion; the prefix correction is committed in bcad54. Exact Process run #47141882824 on bcad54 was IN_PROGRESS at the last check.
- PID 1 notification queue workflow #47139794538 on ancestor 240a failed at stale ttyd C-side restart sequencing. Its inline contract also assumed C-owned SCUT/MentoHUST lifecycle operations. This commit updates those checks to validate the shell-script delegation while preserving the real lock/readiness tests.
- Process inventory #47139794816: SUCCESS on 240a.
- Crond #47139794418 and Logger #47139794854: SUCCESS on 240a.
- AI handoff docs #47141341131: SUCCESS on 73e40e.
- XY-C1 firmware validation #47139794929 remains IN_PROGRESS on source SHA 240a at last inspection; inspect its final build/TRX/artifact status and the workflow for the latest production-source SHA before any L3 claim.

## Verification boundary

- Process run #47141340777: FAILURE on `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc`, due the helper-name assertion typo; corrected on bcad54.
- Process run #47141882824: IN_PROGRESS on exact parent `bcad54d3d42c1627f3ec54f661353d13b585da79`; must be inspected after this commit.
- PID 1 notification queue #47139794538: FAILURE on ancestor 240a at stale ttyd/SCUT/MentoHUST C-side assumptions; correction included in this commit, and exact-head rerun is required.
- AI handoff docs #47141341131: SUCCESS on 73e40e.
- No local full checkout/build is available. Do not claim local compilation or router execution.
- L3: NOT VERIFIED until exact firmware Build, TRX verification and artifact upload all pass.
- L4: NOT VERIFIED. No physical-router flash, boot or runtime evidence is available.

## Exact first action for the next GPT

Fetch live main and inspect exact-head Process, PID 1 notification-queue and AI documentation Actions triggered by this commit. On failure, read the first causal log and repair only the stale checker assertion; preserve real process lifecycle lock acquisition, identity scans, bounded readiness, rollback and launch-FD closure. Also verify XY-C1 #47139794929's final Build/TRX/artifact result and check a firmware workflow for the latest production-source SHA before any L3 claim. After these contracts pass, continue the unfinished LLTD cross-process start/stop/restart serialization task from the stability ledger; keep the per-interface PID-publication lock distinct from the RC transaction lock.
