# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for this source/test slice: `f463162f4fef225f03714437f81b9f81b725d199`. The immediately preceding source/test slice is IPTV proxy errno propagation (`f463162f4fef225f03714437f81b9f81b725d199`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-result mapping, fallback, and sequential first-error preservation.
- WireGuard, VPN-server, MiniUPnP, GPIO button and IPTV proxy startup/containment now preserve their relevant launcher errno at their PID 1/caller aggregation boundaries. IPTV proxy child starts capture independently so a second command cannot overwrite the first child's errno; its lock-release failure restores errno after diagnostics.
- The WAN `notify_run_detect_internet(60)` trace was already normalizing failures to a positive errno; no source change was necessary there.
- This checkpoint fixes a confirmed pair of remaining 802.1X paths. `start_8021x_wl()` and `start_8021x_rt()` launch `rt2860apd`/`rtinicapd` using `eval()`; a negative legacy launcher result can carry its cause in `errno`. The old code logged the raw result and then ran additional `iwpriv` commands, allowing diagnostics or those commands to overwrite the launch errno while `wireless_radio_status_merge()` retained the negative status. Both launchers now clear/capture errno immediately and normalize their result through `rc_service_start_status_with_errno()` before logging. Each subsequent RSSI `doSystem()` command likewise captures/normalizes its own result before diagnostics, preserving the first nonzero status. PID 1 additionally snapshots errno immediately around both band-start wrappers and merges through the errno-aware first-error helper, including early legacy negative returns.
- `scripts/check_process_lifecycle_integration.py` now enforces 5 GHz and 2.4 GHz eval capture/normalization-before-log, both RSSI command capture/normalization paths, and PID 1 capture-before-rollback plus errno-aware first-error aggregation. The Process lifecycle regression workflow already watches `net_wifi.c`, `services.c`, the checker and the shared service-start policy test; the existing GNU89 policy regression covers the helper semantics.

## Exact-SHA CI and validation boundary

- The last observed push Actions for the preceding IPTV SHA `f463162f4fef225f03714437f81b9f81b725d199` had 54 queued and 1 pending, with no completed result. Relevant runs included Process lifecycle inventory #52000264292 and Process fail-closed #52000264341 (both queued), GPIO #52000264570, MiniUPnP #52000264631, WireGuard #52000264969, VPN server #52000265044 and XY-C1 #52000264742 (queued). This was not a PASS for the IPTV slice.
- Re-query push Actions for the exact 802.1X source/test commit. Inspect Process lifecycle inventory and Process fail-closed first, then record XY-C1, GPIO, MiniUPnP, WireGuard, VPN and IPTV-related results independently. Never infer PASS from queued/pending/cancelled or ancestor runs. PENDING does not block independent work.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate the 802.1X errno propagation slice on its exact pushed SHA. Inspect any failing job logs, fix concrete regressions on `main`, and re-run the exact-SHA workflow.
2. Continue the bounded `start_services_once()` status audit only for remaining raw-return call sites with evidence of negative legacy process-launch results. The `start_watchdog_cpu()` candidate was inspected and only returns zero/positive errno-style statuses; do not rework it. Review remaining STP/bridge result sources only where their actual return convention demonstrates errno loss.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4. Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
