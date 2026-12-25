# SESSION HANDOFF — 2026-12-25 (VPN listener runtime containment)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; base SHA for this atomic repair: `f19253418b79c8e01827fd935e78fc1bb2ba85d6`; resulting commit is THIS COMMIT.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, merge from, or delete it.
- Startup recovery and branch inventory were already completed once; do not repeat broad audit without new drift evidence.

## Active task

- Runtime VPN authorization/revocation changes from `f19253418b79c8e01827fd935e78fc1bb2ba85d6` were caught by exact-head VPN lifecycle run `51818675188`, job `160200264429`, step 40: the AP-mode restart path called public `stop_vpn_server()` before taking the lifecycle lock. This violated the private non-recursive helper contract.
- THIS COMMIT acquires the VPN lifecycle lock before AP-mode teardown and calls `vpn_server_stop_with_shared_restore_locked()`; stop errno and lock-release errors are preserved. The source-integration checker asserts lock-before-stop and stop-before-release and rejects public start/stop wrappers inside restart.
- Next verify exact-head VPN lifecycle plus Firewall Startup's GNU89 policy unit and remote-service integration checker. Other workflows can proceed independently while pending.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Base SHA `f19253418b79c8e01827fd935e78fc1bb2ba85d6`: VPN server lifecycle run `51818675188` FAIL (job `160200264429`, step 40) due to the pre-lock public stop call; THIS COMMIT fixes that path.
- Base SHA `f19253418b79c8e01827fd935e78fc1bb2ba85d6` exact push runs for Firewall Startup `51818675881` and XY-C1 Firmware `51818675868` were queued; WireGuard lifecycle `51818675774` was in progress; Process lifecycle `51818675564` was queued. Query final outcomes.
- Base SHA earlier `bb62e719ce9f11c083e7f150e08f9c0e40595c00`: Firewall Startup `51817566061` PASS; Process lifecycle `51817565888` was superseded by checker repair; XY-C1 `51817565918` was pending at last record.
- Production L3 for later PPPoE/WAN-auth changes remains unverified until Build, TRX verification and artifact upload all pass on one exact production SHA. Prior unrelated L3 evidence applies only to `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`.
- Physical router testing was not performed; L4 remains NOT VERIFIED. No local checkout/tests were available.

## Exact first action for the next GPT

1. Fetch live `main` and exact push Actions for THIS COMMIT. VPN server lifecycle must pass the non-recursive-helper checker; Firewall Startup must pass the GNU89 policy unit and remote VPN integration checker. Inspect and fix any real failure.
2. Poll base SHA runs `51818675881` (Firewall Startup), `51818675868` (XY-C1), `51818675774` (WireGuard lifecycle), and `51818675564` (Process lifecycle); do not treat base results as this commit's results.
3. Inspect XY-C1 Build/TRX/artifact status on the exact production SHA; L3 requires all stages to pass on one SHA.
4. Continue remaining P1 roadmap work while unrelated Actions are pending. Preserve L4 as NOT VERIFIED; never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
