# SESSION HANDOFF — 2026-12-25 (PPPoE selector validation and checker repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Repository and branch state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`. This handoff is included in the commit immediately following base SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; the resulting commit is THIS COMMIT.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, merge from, or delete it.
- Startup recovery and the legacy branch/PR inventory were completed once earlier in this conversation. Do not rerun a broad repository audit merely because a new chat starts.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Exact validation boundary

- Base SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`: WAN route regression `51815346088` SUCCESS; AI handoff docs `51815346257` SUCCESS; Firewall Startup `51815346282` FAILURE due to the above checker NameError. The correction is in THIS COMMIT.
- XY-C1 firmware run `51815346082` was IN_PROGRESS when last inspected. The previous firmware run `51815051500` on `d28183a...` failed at the same checker typo before Build/TRX, so no L3 is claimed for the new PPPoE source changes.
- Exact-head push Actions for THIS COMMIT must be fetched next. Verify Firewall Startup, USB modem/WAN source-contract workflows, AI docs, and XY-C1. If the corrected checker fails, fetch its job logs and repair the real cause.
- A prior exact firmware L3 pass exists only for production SHA `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`. That result does not validate later WAN source changes. Require Build + TRX + artifact success on one exact production SHA before advancing the L3 baseline.
- Physical router validation was not performed. L4 remains NOT VERIFIED.
- Local source checkout/tests were unavailable in this environment; do not report local tests as run.

## First action for the next session

1. Fetch live `main` and the exact `push` Actions for THIS COMMIT. Triage and repair any remaining checker failure; the two undefined identifier references have been corrected.
2. Once PPPoE checks pass, resume the top P1 RC/PID 1 lifecycle queue in `REFACTOR_ROADMAP.md`: inspect `setsid()` failure handling and the `EPERM` acceptance predicate `init_router_session_identity_matches()`, then inspect `process_pidfile_read_identity()` behavior when PID-file read returns ENOENT while a matching daemon remains in procfs. Make one narrow caller-backed fix with GNU89 regression coverage if a reproducible defect remains. Do not reopen the completed PPPoE selector slice.
3. Continue independent P1 lifecycle work while unrelated Actions are pending. Update the roadmap only if its module status/priority materially changes. Keep firmware L3/L4 boundaries explicit.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.
