# Current session handoff — 2026-12-03

## Cross-session execution mandate

Continue the same main-only engineering job. Fetch live main and exact-head Actions before resuming. For multi-file work, create every blob, one complete tree and one commit whose parent is current main, then advance main with a non-forced expected-SHA update. Never create/use development branches or PRs, never force-push, and never touch the frozen backup. Do not idle on pending CI; continue independent work and do not ask the user to choose the next task.

## Repository state

- Repository: `Arlene206/padavan-4.4-2`; development writes target `main`.
- Main parent for this checkpoint: `af8e7418faad541f798cfa0bd2945281e8bcd17e`. Fetch live main before work and immediately before every ref update.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- Legacy PR #1 is closed/unmerged; its former feature branch is not a workspace. Main contains the evolved AliDDNS/HMAC and CA-bootstrap implementation.

## Completed engineering and test baselines

- PPTP detached-start rollback: `vpn_server.c` now stops only `pptpd`, rescans tri-state process inventory after launcher/readiness failure, preserves the primary errno and leaves shared `xl2tpd` untouched. Focused policy tests and checker follow-ups completed; VPN lifecycle run #47133514844 SUCCESS on exact SHA `e6ef6f2d61a2e513f4592216106fa274a2c6f0ac`.
- RStats start/stop/restart serialization is implemented in `6f577f27b385134c83d25f82b71f23d9fafffa02`; checked enable-state, PID identity and readiness behavior reside in `*_unlocked()` implementations. Mainline dependent checker corrections are in progress; do not revisit production locking.
- syslogd/klogd lifecycle serialization is implemented in `841ed5034e7d8166d392658d4b3ffdc4df494d8c`. Logger workflow #47134312416 and AI handoff docs #47134312323 passed on exact parent `b6c72eae272304c8d2109bdba7abcfccc47d83e8`.
- Process lifecycle #47134312320 failed on `b6c72eae` at a stale klogd public-wrapper assertion. Commit `945817bfbc4c94d42d54eaa856600bc83d2267f3` moved klogd/syslogd start assertions to unlocked bodies. Parent Process run #47135051199 on `945817bf` then failed at the next stale RStats assumption (`start_rstats()` rather than `start_rstats_unlocked()`).
- Commit `af8e7418faad541f798cfa0bd2945281e8bcd17e` updated the logger stop integration contract to validate public lock/delegation/release and private daemon-specific stop behavior. Process run #47135465389 on `af8e7418` was IN_PROGRESS at checkpoint creation; its checker still contains the RStats assertion corrected by this checkpoint.

## Validation boundary

- L1: source/contract review for PPTP rollback, RStats and syslogd/klogd lifecycle serialization.
- L2: VPN #47133514844 PASS on `e6ef6f2`; logger #47134312416 PASS and AI docs #47134312323 PASS on `b6c72eae`. Latest process results: #47135051199 FAILURE on `945817bf`; #47135465389 IN_PROGRESS on `af8e7418`; the new exact-head process run after this checker update is still required.
- XY-C1 run #47134312450 on `b6c72eae` remained IN_PROGRESS at last poll. Check Build XY-C1, TRX verification and artifact upload; do not infer L3 from a pending/host-only result.
- L4: NOT VERIFIED. No physical-router flash, boot or runtime evidence is available.

## Exact first action for the next GPT

Fetch live main and inspect the Process lifecycle run triggered by this checker update. If it fails, use the first causal assertion/log to correct the next stale contract without weakening it. Also inspect XY-C1 #47134312450. Only claim L3 after successful firmware build, TRX validation and artifact upload for the relevant production source. Then resume the highest-priority unfinished module in `REFACTOR_ROADMAP.md`; do not repeat PPTP, RStats production locking or logger lock implementation.
