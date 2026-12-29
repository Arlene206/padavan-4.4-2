## 2026-12-29 continuation checkpoint — current

## Current repository state

- Current main before this slice: `9c013a8b9ea3d6e95db2a14b21920c875a608622` (`fix(wireless): preserve 802.1X readiness errno`). Both radio startup functions restore the original readiness/read error after diagnostics on all seven fail-closed gates; the wireless-auth rollback checker covers all fourteen branches.
- This slice closes RWFS mount/teardown errno propagation gaps in `common_ex.c`. `mount_rwfs_partition()` preserves configured-policy read, MTD lookup and UBIFS mount failure statuses across logging/cleanup. `umount_rwfs_partition()` preserves mountpoint inspection, Optware teardown, filesystem unmount, MTD lookup, UBI attachment verification, detach-postcondition and incomplete-detach errors.
- `scripts/check_eeprom_mtd_read_policy.py` asserts that each primary errno is restored after the diagnostic and before the matching status return. The existing EEPROM/MTD workflow already filters `common_ex.c` and the checker on push and pull_request.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Startup recovery and backup preservation are complete; do not repeat.
- On parent `9c013a8b9ea3d6e95db2a14b21920c875a608622`, wireless 802.1X rollback #52471792381, Process lifecycle #52471792454, XY-C1 #52471792370, Process inventory #52471792674, watchdog #52471792424 and AI handoff #52471792613 were queued/pending at last poll. None validates this RWFS change.
- Last historical same-SHA XY-C1 Build/TRX/artifact PASS remains #52462359324 on older source SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`. Current L3/L4 remain unverified; physical-router L4 is NOT VERIFIED.

## Active task

Validate RWFS errno restoration on the exact current main SHA and continue caller-backed P1 startup/service-lifecycle error propagation.

- Production functions: `mount_rwfs_partition()` and `umount_rwfs_partition()` in `trunk/user/rc/src/common_ex.c`.
- Regression: `scripts/check_eeprom_mtd_read_policy.py`, executed by `.github/workflows/eeprom-mtd-read-policy.yml`.
- New assertions cover three mount failure exits and seven unmount/UBI teardown failure exits.

## Verification boundary

- Parent `9c013a8b9ea3d6e95db2a14b21920c875a608622` wireless-auth, Process, XY-C1, watchdog and AI checks were queued/pending. They do not establish PASS for this slice.
- L3 requires same-SHA XY-C1 firmware build, TRX verification and artifact upload PASS. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main`, then inspect exact-head EEPROM/MTD, wireless-auth rollback, Process lifecycle/inventory, watchdog, AP/router-mode, RC timezone/LED, XY-C1 and AI handoff Actions. Confirm the new RWFS source assertions execute, inspect failed job logs, and repair causal failures on main. Continue a caller-backed PID 1/service-lifecycle issue while checks are pending. Do not repeat startup recovery or modify the frozen backup branch. Do not claim L3/L4 without required evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending. Update only when facts materially change; otherwise leave this file untouched and avoid a no-op commit.

# Cross-session execution mandate

Finish each safe slice, commit atomically and inspect exact-SHA Actions. Startup recovery is once only. Use one complete Git tree and one commit per logical task; update main non-forced with expected parent SHA. Never force push or expose partial multi-file commits. Do not ask the user what to do next.
