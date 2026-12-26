# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for this source/test slice: `7e68eb61a60f8d188984c4fc7d0f166a783c89ee`. Latest source change before this slice: `7e68eb61a60f8d188984c4fc7d0f166a783c89ee` (`fix(rc): preserve LAN IAPPD restart errno`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; create the entire tree/commit atomically and use non-forced expected-SHA ref updates.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive status values authoritative, and maps a negative legacy return to captured errno or `EIO`. Its GNU89 regression covers negative mapping, fallback, and sequential first-error preservation.
- Recent PID 1/caller errno fixes cover WireGuard boot start/containment, VPN-server stop containment, MiniUPnP boot start/containment, GPIO button detached launch rollback, IPTV proxy nested UDPXY/XUPnPD starts and lock release, both 802.1X band authenticator/RSSI command startup results, and LAN full-restart IAPPD invocation.
- The 802.1X integration checker was repaired for compacted C string literals in `8a3c63bdfb0ec59b79a7edf4c70dfd96b26d0822`.
- Commit `9c975a1150eb8ea383d057b779c48f71c31d19b2` defensively wraps the PID 1 LAN bridge STP/forward-delay status boundaries. Follow-up source review clarified that `fput_string()` returns positive errno for `fopen()` failures, while the caller inputs are fixed and valid; no negative sysfs-write loss was demonstrated. Treat it as defensive hardening, not a proven failure.
- This slice fixes a confirmed wireless-radio restart result-loss path in both `restart_wifi_wl()` and `restart_wifi_rt()`. Each invokes `system("/usr/bin/iappd.sh restart")`, then logs and passes the raw result to `wireless_radio_restart_status()`. POSIX `system()` returns `-1` with errno when the shell cannot be started or waited for; the prior code retained only `-1`, and diagnostics could overwrite errno. New `wireless_restart_system_status()` preserves nonnegative wait statuses and maps a negative system result to negative saved errno (or `-EIO`), retaining the wireless restart fail-closed sign convention. Both radio-band call sites capture errno immediately before diagnostics and merge the normalized result. A GNU89 policy regression now covers success, positive wait status, negative errno mapping, and fallback.
- `scripts/check_process_lifecycle_integration.py` asserts capture/normalization/logging/merge order for both bands. The Process lifecycle workflow now compiles/runs the `wireless_restart_policy.c` regression under ASan/UBSan and includes its test file in push/PR path filters.

## Exact-SHA CI and validation boundary

- The previous LAN IAPPD commit `7e68eb61a60f8d188984c4fc7d0f166a783c89ee` last showed 31 push runs, all queued, with no PASS: Process lifecycle inventory #52002041431, Process inventory/fail-closed #52002041261, XY-C1 #52002041242, 802.1x event-loop #52002041325, Wireless radio state #52002041324, and GPIO #52002041443 were queued. Re-query this SHA if later diagnostics require it; these results do not validate the current source/test slice.
- Re-query push Actions for the exact commit containing this wireless-radio IAPPD change. Inspect Process lifecycle inventory/fail-closed and wireless radio state first; also record XY-C1, 802.1x event-loop, GPIO, MiniUPnP, WireGuard, VPN, and LAN IAPPD results separately. A queued/pending/cancelled run is not PASS. Inspect first causal job logs for failures. PENDING does not block independent work.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate this exact wireless-radio IAPPD result fix and its GNU89 regression on the pushed SHA. Fix any concrete CI/source-contract failure on `main`.
2. Continue only where a bounded caller trace demonstrates a negative-return/errno loss. The reviewed `start_lan()` DHCP-launch helper returns the shared `_eval()` status convention (positive errno-style fork/wait failures), and the manual-LAN/route helpers use checked positive errno-style statuses; do not change those paths without new evidence.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update this file only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first.
