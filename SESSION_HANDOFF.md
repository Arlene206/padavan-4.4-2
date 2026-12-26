## 2026-12-26 — Autonomous development handoff

- Repository: `Arlene206/padavan-4.4-2`; current source main before this handoff update: `16f92103f6aa3d4d73d1b87d55d68a1bc3d9ca56`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (not modified).
- Exact-source-SHA push Actions snapshot: 23 run(s); queued=22, pending=1.
- No completed failed run was returned for this SHA at snapshot time.
- Still pending/in progress:
- WAN DHCP callback state stability regression — run 52008421809 (queued)
- IPv6 service-type checked-read regression — run 52008422066 (queued)
- RTL8367C VLAN apply status regression — run 52008421821 (queued)
- Wireless DBDC production cross-build — run 52008421835 (queued)
- detect_link signal lifecycle stability regression — run 52008421887 (queued)
- Service lifecycle ESRCH race regression — run 52008421917 (queued)
- WAN route operation status regression — run 52008421865 (queued)
- Wireless radio state regression — run 52008421840 (queued)
- AP/router mode checked-consumer regression — run 52008421879 (queued)
- Samba share configuration stability regression — run 52008422015 (queued)
- LLTD daemon lifecycle stability regression — run 52008421931 (queued)
- DNSMasq lifecycle stability regression — run 52008421817 (queued)
- XY-C1 Firmware Validation — run 52008421951 (queued)
- LAN bridge and wireless settle wait regression — run 52008421987 (queued)
- Firewall Startup Stability Regression — run 52008421948 (queued)
- Switch CLI ioctl failure-status regression — run 52008421834 (queued)
- watchdog signal lifecycle stability regression — run 52008421855 (queued)
- detect_internet signal lifecycle stability regression — run 52008422068 (queued)
- Manual LAN resolver route-failure regression — run 52008421851 (queued)
- HTTPD Authentication and Security Regression — run 52008421877 (queued)
- NVRAM transaction boundary audit — run 52008422100 (queued)
- Process lifecycle inventory - 16f92103f6aa3d4d73d1b87d55d68a1bc3d9ca56 — run 52008422000 (pending)
- Process inventory and lifecycle fail-closed regression — run 52008421970 (queued)

### Work completed during this development stretch

- Fixed loss of launch errno across system()/eval() failure diagnostics and rollback in PID 1 and service startup paths, including HDD tuning, deferred IAPPD restarts, radio restart, PID 1 device initialization, emergency MTD fallback, SSH, syslogd, klogd, optional daemons, ttyd, infosvr, VPN server and UPnP containment.
- Corrected mislabeled errno fields in process inventory, readiness and lifecycle-lock diagnostics; the lock labels were corrected across the daemon lifecycle lock callers.
- Updated stale source-contract assertions that still expected pre-errno aggregation and old function-call forms (GPIO, AdGuardHome, PID 1 copyscripts/dev_init, SSH timeout, notification queue, MiniUPnP, VPN, infosvr, IPTV and related checks).
- Added or extended exact source-order/message assertions in the relevant lifecycle checkers. Where a checker failed, inspected the exact failing job/log before changing its contract.
- Commits were created with Git tree/blob/commit operations and main was advanced using non-force expected-SHA updates. No force push was used.

### Verification limits

- Exact-SHA Actions are the CI source of truth. Do not carry forward PASS claims from an earlier SHA as a PASS for the current source SHA; inspect the run list above and the exact job logs.
- No local cross-compile, complete firmware image build, or physical-router runtime test is claimed.

### First task for the next GPT

1. Check push-triggered Actions for the source SHA recorded above. For every failure, inspect the failing job log, distinguish production defect from stale source contract, then fix/test/commit atomically and recheck the new exact SHA.
2. Do not repeat startup recovery or the main/backup audit unless a ref update conflict makes it necessary. Keep the backup branch frozen.
3. Continue the focused errno/rollback audit in the touched RC lifecycle paths; do not perform broad formatting-only changes.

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
