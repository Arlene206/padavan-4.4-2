# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for this source/test slice: `9c975a1150eb8ea383d057b779c48f71c31d19b2`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before each write; create the entire tree/commit atomically and use non-forced expected-SHA ref updates.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive status values authoritative, and maps a negative legacy return to captured errno or `EIO`. Its GNU89 regression covers negative mapping, fallback, and sequential first-error preservation.
- Recent PID 1/caller errno fixes cover WireGuard boot start/containment, VPN-server stop containment, MiniUPnP boot start/containment, GPIO button detached launch rollback, IPTV proxy nested UDPXY/XUPnPD starts and lock release, and both 802.1X band authenticator/RSSI command startup results.
- The 802.1X integration checker was repaired for compacted C string literals in `8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822`.
- Commit `9c975a1150eb8ea383d057b779c48f71c31d19b2` added errno-aware capture at the PID 1 LAN bridge STP and forward-delay setters. A follow-up source review clarified that `fput_string()` returns positive errno on `fopen()` failure and these callers use fixed, valid bridge path components; no negative sysfs-write loss was demonstrated. Treat that change as defensive status-boundary hardening, not as a confirmed reproduced defect. `service_nvram_match_status()` likewise resolves through the checked NVRAM helper and returns positive errno-style statuses.
- This slice fixes a confirmed LAN restart propagation case: `system("/usr/bin/iappd.sh restart")` can return `-1` with errno when the shell cannot be started or waited for. The old caller passed this raw result into `lan_restart_record_status()`, which logged it and retained `-1` in the first-error aggregate; subsequent HTTPD signal work could overwrite errno. The caller now clears/captures errno immediately, normalizes via the shared helper, and only then records the result. Positive shell wait statuses remain unchanged.
- `scripts/check_process_lifecycle_integration.py` asserts system-call errno capture, normalization, and recording order. The existing Process lifecycle workflow already includes `net_lan.c`, this checker, and the GNU89 shared result-policy test.

## Exact-SHA CI and validation boundary

- On source SHA `9c975a1150eb8ea383d057b779c48f71c31d19b2`, the latest exact-head query showed 49 queued runs and 1 pending, with no completed result. Process inventory #52001516327 was queued and fail-closed #52001516507 pending; 802.1x event-loop #52001516504 and GPIO #52001516551 were queued. No relevant PASS was available at that poll.
- Re-query Actions for the exact commit created with this IAPPD change. Inspect Process lifecycle inventory and fail-closed, XY-C1, wireless 802.1x and the affected LAN lifecycle checks separately. A pending or queued run does not validate the commit; inspect causal failure logs where a run completes.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate this LAN restart IAPPD errno propagation on its exact pushed SHA, including Process lifecycle integration and XY-C1. Fix any concrete failing test on main.
2. Continue only where a bounded call trace establishes a negative-return/errno loss. Do not repeat the completed WAN notify, WireGuard, VPN, MiniUPnP, GPIO, IPTV, 802.1X or LAN bridge status reviews absent new evidence.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update this file only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first.
