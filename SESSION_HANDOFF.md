## 2026-12-29 continuation checkpoint — current

## Current repository state

- Parent SHA: `e659ab19ed381799f8a4645aca17cf58fceb7b24` (`fix(network): preserve loopback initialization errno`). `init_loopback()` now restores the interface-configuration and route-add error after diagnostics; the LAN bridge checker covers both paths.
- This slice fixes the remaining LAN identity/runtime NVRAM error chain. `reset_lan_vars_status()` restores the checked status after both hardware-address read and publication diagnostics. `reset_lan_temp_status()` restores its batch initialization failure after logging. The PID 1 `init_router()` fatal gate also reassigns `nvram_setup_status` after its WAN0 NVRAM setup diagnostic, so the status from `nvram_convert_misc_values()` survives the final startup log.
- `scripts/check_router_runtime_nvram_reset.py` now checks both LAN reset helpers and the PID 1 fatal caller. Its workflow now path-filters `net_lan.c` in addition to `rc.c`, so both ends of the error chain trigger the same GNU89 regression.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; startup recovery and backup preservation are complete. Do not repeat.
- Parent `e659ab19ed381799f8a4645aca17cf58fceb7b24` exact-head LAN bridge waits #52472516310, Process inventory #52472516076, Process lifecycle inventory #52472516244, watchdog #52472515964, XY-C1 #52472516128, AI handoff #52472515951, WAN route #52472516301, AP/router-mode #52472516114 and other host regressions were queued at last poll. No PASS was observed; these do not validate this new LAN NVRAM slice.
- Historical same-SHA XY-C1 Build/TRX/artifact PASS #52462359324 applies only to older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 remain unverified; physical-router L4 is NOT VERIFIED.

## Active task

Validate the LAN reset → PID 1 fatal startup errno chain on its exact main SHA.

- Production: `reset_lan_vars_status()`, `reset_lan_temp_status()` in `net_lan.c`, and the `nvram_setup_status` failure gate in `init_router()` in `rc.c`.
- Regression: `scripts/check_router_runtime_nvram_reset.py`; `.github/workflows/router-runtime-nvram-reset.yml` now filters both production files and runs the checker.
- The new assertions cover two hardware-address exits, the runtime subnet NVRAM failure exit and the outer PID 1 fatal diagnostic.

## Verification boundary

- Parent `e659ab19ed381799f8a4645aca17cf58fceb7b24` exact-head Actions were queued, including LAN bridge waits #52472516310, Process inventory #52472516076/#52472516244, watchdog #52472515964, XY-C1 #52472516128 and AI handoff #52472515951. They do not establish PASS for this slice.
- L3 requires same-SHA XY-C1 firmware build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, inspect the new exact-head router-runtime NVRAM reset run and LAN bridge waits run, then poll EEPROM/MTD, Process lifecycle/inventory, watchdog, WAN route, AP/router-mode, AI handoff and XY-C1. Confirm the LAN reset and PID 1 assertions execute; inspect logs and repair failures. Continue a distinct caller-backed P1 startup/service-lifecycle task while checks are pending. Never repeat startup recovery or modify the frozen backup branch. Do not claim L3/L4 without required evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
