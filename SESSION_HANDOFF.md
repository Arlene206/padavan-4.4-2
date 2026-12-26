# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for this source/test slice: `8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822`. Current source line includes the 802.1X result-preservation change (`9521ba3bbb070570319eb9d911546931a6411e27`) and a correction to its compact-source checker (`8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-result mapping, fallback, and sequential first-error preservation.
- WireGuard, VPN-server, MiniUPnP, GPIO button and IPTV proxy startup/containment now preserve their relevant launcher errno. 802.1X 5 GHz/2.4 GHz authenticator launches and both RSSI `doSystem()` operations now capture/normalize their individual failures; PID 1 snapshots errno around each band start and uses the errno-aware first-error merge.
- The WAN `notify_run_detect_internet(60)` trace was already normalizing failures to positive errno; no source change was necessary there.
- This slice fixes a bridge-specific instance of the same defect: `br_set_stp()` and `br_set_fd()` delegate to `fput_int()`, which follows the syscall-style `-1` + errno convention on a failed sysfs write. PID 1's boot-time LAN STP enable and forward-delay setup previously logged those raw negative statuses before merging them, so the underlying write errno was not retained. Both operations now clear/capture errno immediately, preserve the existing diagnostics/order, and merge via `rc_service_start_status_with_errno()`. The integration checker verifies capture-before-log and errno-aware aggregation for each setter. The existing GNU89 service-start policy test covers negative status normalization and first-error retention.
- The 802.1X compact-source checker assertions were repaired in `8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822` to account for its whitespace compaction removing spaces inside C string literals; that follow-up changed no firmware source.

## Exact-SHA CI and validation boundary

- The preceding 802.1X source SHA `9521ba3bbb070570319eb9d911546931a6411e27` had 54 Actions runs at the latest query: 49 queued, 1 pending and 4 cancelled, with no successful/completed PASS. Process inventory #52001139924 and XY-C1 #52001139626 were queued; Process fail-closed #52001139888 was cancelled; 802.1x event-loop/RADIUS #52001140032 was queued. The checker-repair SHA `8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822` had 12 runs, all queued at last poll.
- Validate the bridge status slice on its exact SHA. Continue polling exact 802.1X/Process/XY-C1 workflows; a cancelled run is not PASS and should be rerun only if appropriate after diagnosing concurrency/cancellation. Inspect the first causal failure rather than assuming queued/pending runs passed.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate this bridge STP/forward-delay errno propagation on its exact pushed SHA, together with the Process lifecycle checker and GNU89 service-start policy regression. Fix any causal CI failure on `main`.
2. Continue the bounded `start_services_once()` return-status audit only for remaining raw call sites with evidence of negative legacy returns. `start_watchdog_cpu()` returns only zero/positive errno-style statuses; do not rework it. The LAN selector checked-read path also has a separate status contract and should only be changed if its implementation exposes a negative errno-style return.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4. Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
