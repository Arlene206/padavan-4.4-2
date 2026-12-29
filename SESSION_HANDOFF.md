## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current main before this slice: `78e7c18317fc13243aa21e9004f200f4d855e3d3` (`fix(rc): preserve factory EEPROM failure errno`). Five `get_eeprom_params()` factory data publication failures now restore their captured status after logging; `scripts/check_eeprom_mtd_read_policy.py` covers all five.
- This slice fixes the fail-closed 802.1X readiness/error gates for both radios. `start_8021x_wl()` and `start_8021x_rt()` each had seven branches that assigned an error to errno, logged it, and returned without restoring errno. They now restore the exact status after every diagnostic (radio schedule, main AP probe, RSSI settings, main AP recheck/race, authentication selector and bridge readiness).
- `scripts/check_wireless_auth_start_rollback.py` now checks assignment → log → restore → return for all fourteen early-failure gates. The existing wireless-auth workflow filters `net_wifi.c` and executes the checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- Parent `78e7c18317fc13243aa21e9004f200f4d855e3d3` exact-head runs were queued at last poll: EEPROM MTD #52471568178, router-mode update #52471568529, AP/router mode #52471568196, Process inventory #52471568537, XY-C1 #52471568435, AI handoff #52471568199 and watchdog #52471568265. These do not validate this new 802.1X source change.
- Last historical same-SHA XY-C1 Build/TRX/artifact PASS remains #52462359324 on older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 are unverified; physical-router L4 is NOT VERIFIED.

## Active task

Validate the 802.1X errno preservation change on its exact main SHA, while polling factory EEPROM and the other RC errno slices.

- Production: `start_8021x_wl()` and `start_8021x_rt()` in `trunk/user/rc/src/net_wifi.c`.
- Regression: `scripts/check_wireless_auth_start_rollback.py`, executed by `.github/workflows/wireless-auth-start-rollback.yml`.
- Both functions contain seven checked early-return branches; all fourteen are asserted by the source contract.

## Verification boundary

- Parent `78e7c18317fc13243aa21e9004f200f4d855e3d3` exact-head checks listed above were queued, not PASS for this new change.
- L3 requires same-SHA XY-C1 Build, TRX verification and artifact upload to PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-head wireless-auth start/rollback, EEPROM MTD, router-mode update, timezone, RC LED, MTD storage, Process, watchdog, AI handoff and XY-C1 runs. Confirm all fourteen source assertions execute. Diagnose failed jobs from logs; continue a caller-backed RC/PID 1 or service-lifecycle task while checks are pending. Never repeat startup recovery or modify the frozen backup branch. Do not claim L3/L4 without the required evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically, and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
