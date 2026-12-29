## 2026-12-29 continuation checkpoint — guest rollback errno

## Current repository state

- Current `main` before this commit: `593a1a112de761fcf441a30e6a310687802e1e5e` (`fix(wireless): preserve errno after interface stop diagnostics`).
- Exact validation of the previous checker repair: Wireless radio-state #52482186709 and Wireless restart-marker #52482186760 on `a1683c2` both PASS.
- Recent production fixes on main include PID 1 LAN caller (`a5a1481`), watchdog NTP refresh (`d09260e`), AP preflight (`65364af`), Optware stop/start (`2c3ee00`, `f0cf8f0`), AP-client rollback (`764ffa4`), WDS startup cleanup (`c8a5eed`), and 802.1X stop/start (`215b37b`, `34bf2bd`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.

## Active task

`wireless_guest_restart_fail_closed_with_context()` and `wireless_guest_init_bridge_fail_closed()` both return `-EIO` after recording/attempting guest isolation rollback. They emit their final failure diagnostic after cleanup but did not restore errno, allowing logging to overwrite the errno-style failure expected by callers. This commit stores the result, logs, then restores errno from the final status in both functions; the Wireless source checker asserts both orderings.

## Verification boundary

- The exact-head results for the previous interface-stop fix at `593a1a1` were not yet returned at the last poll. Check its Wireless radio-state workflow along with the new exact SHA run.
- No local firmware build, cross-build, image upload, or physical-router test is claimed in this session. Firmware L3 and hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`; inspect exact-head Wireless radio-state for this guest rollback errno correction and the preceding interface-stop fix. Diagnose failed steps from their job logs. If PASS, continue another independently verified caller-backed errno defect in network/service shutdown. Startup recovery is complete; do not repeat it. Never touch the frozen backup.

## Mandatory workflow

For each logical task: implement a bounded fix, add regression/source-order coverage, create one tree and one atomic commit, update `main` with `force:false` and `expected_sha`, then inspect Actions for that exact SHA. PENDING is not a blocker for independent work. Never force-push or expose partial multi-file commits.
