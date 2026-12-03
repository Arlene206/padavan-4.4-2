# Current session handoff — 2026-12-03

# Cross-session execution mandate

Continue the same main-only engineering job. For every logical source/test slice, create one atomic main commit from all required blobs and one complete Git tree; then advance main with a non-forced expected-SHA ref update. Never use development branches or PRs, never force-push, and never modify the frozen backup. Inspect Actions for the exact pushed SHA and continue independent work while CI is pending. Do not ask the user to select or authorize the next task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live main, exact-head Actions, active source/test baseline, validation limits, blockers and the precise first next action. Update this file only when those facts materially change; do not create a no-op commit merely to synchronize a SHA or timestamp.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Main parent for this checkpoint: `e0ee55b22de101aa47ce3667cb32e30bac0264e1`. Fetch live main before work and immediately before every ref update.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Legacy PR #1 is closed/unmerged; its former feature branch is not a workspace. Main contains the evolved AliDDNS/HMAC and CA-bootstrap implementation.

## Active task

- PPTP detached-start rollback is implemented: launcher/readiness failures stop only `pptpd`, rescan tri-state process inventory, preserve the primary errno and leave shared `xl2tpd` untouched. VPN lifecycle #47133514844 PASS on exact SHA `e6ef6f2d61a2e513f4592216106fa274a2c6f0ac`.
- RStats start/stop/restart serialization is implemented in `6f577f27b385134c83d25f82b71f23d9fafffa02`; checked enable-state, PID identity and readiness behavior live in `*_unlocked()`. The integration checker was corrected on `e0ee55b22de101aa47ce3667cb32e30bac0264e1` to inspect `start_rstats_unlocked()` and verify all three public wrapper locks.
- syslogd/klogd lifecycle serialization is implemented in `841ed5034e7d8166d392658d4b3ffdc4df494d8c`. Logger lifecycle #47134312416 PASS on exact `b6c72eae272304c8d2109bdba7abcfccc47d83e8`.
- Process workflow #47135931427 on `e0ee55b22de101aa47ce3667cb32e30bac0264e1` was IN_PROGRESS at last poll; the new RStats unlocked-body and wrapper-lock checks need this exact run to complete.
- AI handoff docs #47135931057 on `e0ee55b22de101aa47ce3667cb32e30bac0264e1` failed because this file lacked the mandatory checkpoint heading/sentence and canonical required section headings. This checkpoint restores those required contracts and current task/status details.

## Verification boundary

- L1: source/contract review for PPTP rollback, RStats and syslogd/klogd lifecycle serialization.
- L2: VPN #47133514844 PASS on `e6ef6f2`; logger #47134312416 PASS on `b6c72eae`. Process #47135051199 and #47135465389 failed on prior SHAs due stale checker contracts; #47135931427 is the exact Process run for the RStats checker update and was pending. AI handoff docs #47135931057 failed on `e0ee55b22de101aa47ce3667cb32e30bac0264e1`; this commit restores its required document structure.
- XY-C1 #47134312450 on `b6c72eae` remained IN_PROGRESS at last poll, at Build XY-C1. Inspect the Build, TRX verification and artifact upload steps; do not infer L3 from a pending/host-only run.
- L4: NOT VERIFIED. No physical-router flash, boot or runtime evidence is available.

## Exact first action for the next GPT

Before context exhaustion, inspect live main and exact-head Actions triggered by this checkpoint. Prioritize Process lifecycle and AI handoff documentation; read the first causal job log on any failure and correct the next stale contract without weakening assertions. Also inspect XY-C1 #47134312450. Only claim L3 after a successful firmware build, TRX verification and artifact upload for the relevant production source. Then resume the highest-priority unfinished module in `REFACTOR_ROADMAP.md`; do not repeat PPTP, RStats production locking or logger lock implementation.
