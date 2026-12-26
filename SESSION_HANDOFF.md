# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Latest source commit under validation: `9521ba3bbb070570319eb9d911546931a6411e27` (`fix(rc): preserve 802.1X authenticator startup errno`). Its parent is `f463162f4fef225f03714437f81b9f81b725d199`, which contains the IPTV proxy errno fix.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-result mapping, fallback, and sequential first-error preservation.
- WireGuard, VPN-server, MiniUPnP, GPIO button and IPTV proxy startup/containment preserve their relevant launcher errno at their PID 1/caller aggregation boundaries. IPTV proxy child starts capture independently and its lock-release failure restores errno after diagnostics.
- The WAN `notify_run_detect_internet(60)` trace was already normalizing failures to a positive errno; no source change was necessary there.
- The current 802.1X source fix changes both `start_8021x_wl()` and `start_8021x_rt()`: `eval()` results from `rt2860apd`/`rtinicapd` are now immediately paired with captured errno and normalized before diagnostics; each of the two RSSI `doSystem()` operations per band also captures/normalizes its own result. PID 1 snapshots errno around the 5 GHz/2.4 GHz wrapper calls and uses the errno-aware first-error aggregator while preserving the existing rollback order.
- The accompanying Process lifecycle checker enforces both bands' launch/RSSI capture order and PID 1 result aggregation. A follow-up checker-only repair updates its compact-source assertions to account for whitespace being removed inside C string literals; it does not change firmware source behavior.

## Exact-SHA CI and validation boundary

- Exact push Actions for source SHA `9521ba3bbb070570319eb9d911546931a6411e27`: 54 runs were visible at the latest poll, 51 queued and 3 pending, with no completed result. Process inventory run #52001139924 was queued; process inventory/fail-closed #52001139888 was pending; XY-C1 #52001139626 was queued; 802.1x event-loop/descriptor/RADIUS safety #52001140032 was queued. The other related lifecycle runs were also queued/pending. This is not a PASS.
- The checker repair commit must be validated on its own exact SHA as well. Re-query Process lifecycle inventory/fail-closed and XY-C1 first, then 802.1x and related wireless/lifecycle Actions. Inspect the first causal failed job logs; do not treat queued/pending/cancelled or ancestor runs as PASS. PENDING does not block independent work.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate the 802.1X source and checker changes on their exact pushed SHAs; fix any concrete CI issue on `main`.
2. Continue the bounded `start_services_once()` status audit only for remaining raw-return call sites with evidence of negative legacy process-launch results. `start_watchdog_cpu()` was inspected and only returns zero/positive errno-style statuses; do not rework it. Review remaining STP/bridge result sources only where their actual return convention demonstrates errno loss.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4. Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
