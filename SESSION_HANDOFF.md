# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For every logical source/test slice, create one atomic main commit from all required blobs and one complete Git tree; then advance main with a non-forced expected-SHA ref update. Never use development branches or PRs, never force-push, and never modify the frozen backup. Inspect Actions for the exact pushed SHA and continue independent work while CI is pending. Do not ask the user to select or authorize the next task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; do not create a no-op commit merely to synchronize a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Parent main for this LLTD source slice: `a3ce324f62d6e7b182ce4027545154a764ae7d35`. Fetch live main before work and immediately before every ref update.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Legacy PR #1 is closed/unmerged; its former branch is not a workspace.

## Active task

- LLTD start/stop/restart are serialized by a dedicated RC-level transaction lock, separate from lld2d's per-interface PID publication lock. Existing readiness, start-time PID identity and targeted rollback remain in `start_lltd_unlocked()`; private restart holds one lock across stop/start; public callers remain unchanged.
- Added lock header/test, source checker, dedicated GNU89 ASan/UBSan workflow, and Process/XY-C1 path filters. The existing Process checker also had a ttyd restart-order false positive; its assertion now scopes to the restart arm.
- Completed production baselines: PPTP rollback, RStats/logger serialization, crond fail-closed timezone startup, and SCUTClient/MentoHUST/ttyd shell-owned lifecycle locks.

## Verification boundary

- Process lifecycle #47143714343: FAILURE on exact parent `a3ce324f62d6e7b182ce4027545154a764ae7d35`; first cause was the ttyd checker comparing `func_stop`/`func_start` across all case arms rather than the restart arm. Corrected here; exact-head rerun required.
- AI handoff docs #47143714487: SUCCESS on exact parent `a3ce324f62d6e7b182ce4027545154a764ae7d35`.
- XY-C1 #47139794929: SUCCESS on earlier source SHA `240aebb954b257448c77575f97f8c26c9d4634eb` (Build, TRX and artifact upload). It predates LLTD production changes and does not validate this slice.
- No local full checkout/build is available. L4 is NOT VERIFIED; no physical-router flash/boot/runtime evidence exists.

## Exact first action for the next GPT

Fetch live main and inspect exact-head LLTD lock, Process lifecycle, AI docs and XY-C1 workflows. Read causal logs for any failure; verify the GNU89 ASan/UBSan lock regression and source checker, then verify firmware Build XY-C1, TRX and artifact upload for this LLTD source SHA before claiming L3. Continue independent work while checks are pending.
