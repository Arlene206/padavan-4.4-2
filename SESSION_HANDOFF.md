## 2026-12-29 continuation checkpoint — WDS and 802.1X checker repair

## Current repository state

- Current `main`: `34bf2bd4a9a55b6c38fca628f578759970ac6b98` (`fix(wireless): restore final 802.1X startup errno`). This slice's exact-head Actions have not yet been returned by the last query.
- Completed errno fixes: PID 1 LAN caller (`a5a1481`); watchdog NTP refresh (`d09260e`); eight wireless AP preflight paths (`65364af`); MTD Optware stop (`2c3ee00`); Optware worker-start preflight (`f0cf8f0`); AP-client rollback (`764ffa4`); WDS start cleanup (`c8a5eed`); 802.1X stop (`215b37b`); 802.1X aggregate startup after RSSI commands (`34bf2bd`).
- Exact earlier validations: Storage Optware run #52481186321 on `37b8d78` PASS; AP-client Wireless radio-state #52480126132 PASS; WDS Wireless radio-state #52481352737 on checker-corrected `2a057fa` PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.

## Active task

Repair two checker-only failures from exact parent SHA `215b37b287fba74e755a40aba2dd29a862d42586`:
1. Wireless radio-state run #52481678487 failed at `check_wireless_radio_control_error.py`: its compacted function-body matcher retained spaces inside the 802.1X stop diagnostic string. The source is compacted with `"".join(body.split())`, so the expected prefix must be `802.1Xauthenticator%sstopincomplete`.
2. Wireless restart-marker run #52481678293 failed at `check_wireless_wisp_identity.py`: its WDS assertion expected the old direct return expression, while the WDS errno fix now stores the result, merges snapshot failure, restores errno after cleanup and returns the result.

The current commit will update only these two Python contracts plus this handoff and dev log. No production C change is part of the checker repair.

## Verification boundary

- The failed #52481678487 log shows all earlier C/policy compile and regression steps passed, including the wireless policy ASan/UBSan binary. Failure was only the compacted 802.1X stop-log string lookup.
- The failed #52481678293 log shows restart-preflight and wireless policy compile/run passed. Failure was only the stale WDS return-shape assertion.
- The exact-head Wireless radio-state result for the latest 802.1X start/stop commits must still be checked after this checker repair. Firmware L3 and physical-router L4 are NOT VERIFIED.
- DBDC and XY-C1 validation on the earlier WDS SHA `c8a5eed` were still pending at last poll; do not infer a result for later SHAs.

## Exact first action for the next GPT

Fetch live `main`, inspect exact-head Wireless radio-state and Wireless restart-marker Actions triggered by the checker repair, and inspect exact failed-step logs. If PASS, continue with a separately confirmed source defect in a network/service errno-return path. If FAIL, fix the demonstrated assertion or production cause and rerun. Startup recovery was already completed; do not repeat it. Never touch the frozen backup.

## Mandatory workflow

For each logical task: modify source or checker, add/adjust regression coverage, validate, make one atomic commit, then inspect Actions for the exact commit SHA. PENDING checks do not block independent tasks. Build all changed files into one Git tree and one commit, then update `main` with non-forced compare-and-swap using the expected parent SHA. Never force-push or expose a partial multi-file commit.
