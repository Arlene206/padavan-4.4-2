## 2026-12-29 continuation checkpoint — current

## Current repository state

- Parent SHA for this slice: `989a544c52fe8bca4d4a5a78109256d94852e80c` (`fix(storage): preserve RWFS mount and teardown errno`). RWFS mount/teardown now restores its errno-style status after diagnostics across three mount and seven unmount/UBI error exits; the EEPROM/MTD checker covers them.
- This slice repairs `init_loopback()`, called from `init_router()` and recorded in PID 1's `boot_services_status`. The interface-configuration failure already normalized and assigned errno before its log but omitted post-log restoration. The loopback route path did not clear stale errno or preserve the positive errno-style `route_add()` result across its diagnostic. Both paths now restore the primary status after logging; the route branch also starts with `errno = 0`.
- `scripts/check_bridge_init_waits.py` now enforces capture/normalization/log/restore/return for interface setup and reset/call/log/restore for route setup. The existing LAN bridge workflow filters `net_lan.c` and runs this checker.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- Parent `989a544c52fe8bca4d4a5a78109256d94852e80c` Actions were still queued/pending at last poll: EEPROM/MTD #52472214365, XY-C1 #52472214139, Process inventory #52472214185, Process lifecycle inventory #52472214449, watchdog #52472214851, AP/router-mode #52472214196, router-mode NVRAM #52472214817, service-lifecycle ESRCH #52472214992, WAN route status #52472214149 and AI handoff #52472214226. No PASS was observed; these runs do not validate this newer loopback slice.
- Historical same-SHA XY-C1 Build/TRX/artifact PASS #52462359324 applies only to older SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 remain unverified; physical-router L4 is NOT VERIFIED.

## Active task

Verify loopback errno preservation on the exact current main SHA, then continue a distinct caller-backed RC/PID 1/service-lifecycle defect.

- Production: `init_loopback()` in `trunk/user/rc/src/net_lan.c`; caller in `init_router()` aggregates the returned status into `boot_services_status`.
- Regression: `scripts/check_bridge_init_waits.py`, executed by `.github/workflows/lan-bridge-init-waits.yml`.
- Source contract checks both ifconfig failure and route_add failure diagnostics.

## Verification boundary

- Parent `989a544c52fe8bca4d4a5a78109256d94852e80c` Actions above were queued/pending; none establishes PASS for this slice.
- Host source and compile regressions must PASS on the new SHA.
- L3 requires same-SHA XY-C1 firmware build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-head LAN bridge waits, EEPROM/MTD, wireless-auth rollback, Process lifecycle/inventory, watchdog, AP/router-mode, RC timezone/LED, WAN route status, XY-C1 and AI handoff Actions. Confirm the new loopback checks execute and inspect job logs. Continue a separate caller-backed PID 1/service-lifecycle defect while queued. Do not repeat startup recovery or modify the frozen backup branch. Do not claim L3/L4 without required evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
