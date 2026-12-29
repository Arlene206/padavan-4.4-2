## 2026-12-29 continuation checkpoint — current

## Current repository state

- Parent SHA: `8f434e4a7e85bc59581ace3b5e5ff650798a7e97` (`fix(rc): preserve LAN NVRAM startup errno`). LAN hardware-address and runtime subnet reset failures now preserve errno through their helper diagnostics and PID 1's outer fatal startup log; the router-runtime NVRAM workflow covers both `rc.c` and `net_lan.c`.
- This slice fixes three hard fail-closed `start_lan()` gates: unverified bridge topology, LAN identity snapshot failure, and bridge address configuration failure. Each branch already normalized and assigned the primary status before logging; it now restores that same status after `logmessage()` before returning to the service lifecycle dispatcher.
- `scripts/check_bridge_init_waits.py` now verifies assignment → diagnostic → restore → return for all three gates. Its existing LAN bridge workflow already triggers on `net_lan.c`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; startup recovery and backup preservation are complete. Do not repeat.
- Parent `8f434e4a7e85bc59581ace3b5e5ff650798a7e97` host Actions were queued at last poll, including router-runtime NVRAM #52472731553, LAN bridge waits #52472731734, Process regression #52472731110/#52472731423, watchdog #52472731693, XY-C1 #52472731177, EEPROM MTD #52472731521, WAN route #52472731771 and AI handoff #52472731468. No PASS was observed; these do not validate this new service-start gate change.
- Historical same-SHA XY-C1 Build/TRX/artifact PASS #52462359324 applies only to older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 remain unverified; physical-router L4 is NOT VERIFIED.

## Active task

Validate the `start_lan()` hard-gate errno repair on its exact main SHA, then continue caller-backed PID 1/service lifecycle work.

- Production: `start_lan()` in `trunk/user/rc/src/net_lan.c`.
- Regression: `scripts/check_bridge_init_waits.py`, executed by `.github/workflows/lan-bridge-init-waits.yml`.
- Three hard-gate branches are covered: bridge readiness, LAN identity snapshot, bridge address setup.

## Verification boundary

- Parent Actions above remain queued/pending and are not validation for this slice.
- L3 requires same-SHA XY-C1 build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect exact-head LAN bridge waits and router-runtime NVRAM jobs, then poll Process lifecycle/inventory, watchdog, WAN route, AP/router-mode, EEPROM/MTD, AI handoff and XY-C1. Confirm the three new `start_lan()` assertions run. Inspect logs and repair failures; continue one separate caller-backed PID 1/service lifecycle defect while Actions remain pending. Do not repeat startup recovery or modify the frozen backup branch. Do not claim L3/L4 without required evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
