# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Main parent for the next source/test slice: `f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da`. Recent source commits include WireGuard boot errno aggregation (`692506ef2932422a1c91ba97271d6ae89371e768`) and VPN-server firewall-containment stop errno preservation (`f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 policy regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-status mapping and first-error preservation.
- Recent PID 1 fixes already cover lifecycle-lock-backed services and shell launchers including HTTPD, telnetd, SSH, VPN server, WireGuard, crond, networkmap, rstats, LLTD, SkipDBv2, SQM, SCUT/MentoHUST, protected listeners, and IAPPD/TPROXY. Do not repeat those completed call-site reviews without new evidence.
- WireGuard boot now clears/captures errno around both `start_wireguard()` and firewall-rejected `stop_wireguard()`, before diagnostics, and uses the errno-aware first-error helper. `scripts/check_wireguard_boot_start.py` enforces both paths.
- VPN-server firewall-rejected containment now captures the stop result's errno before logging and uses the same helper. The VPN source checker also verifies the public stop-lock wrapper restores its saved errno after logging.
- The trace of `notify_run_detect_internet(60)` in `net_wan.c` found no remaining caller defect: `notify_run_detect_internet()` snapshots errno around NVRAM, launch, and signal operations, normalizes failures to a positive errno with `detect_internet_operation_error()`, and returns that normalized status before the WAN first-error merge. Do not repeat this trace absent new changes.
- This checkpoint fixes the remaining MiniUPnP boot caller: `start_upnp_locked()` may return the legacy negative `_eval()` result while restoring its saved errno; `miniupnpd_lifecycle_lock_finish()` returns the operation status unchanged when lock release succeeds. PID 1 previously passed that raw start result to `rc_first_service_start_status()`. The firewall-rejected `stop_upnp()` branch also logged before raw aggregation. Both branches now clear/capture errno immediately around the wrapper, aggregate through `rc_service_start_status_with_errno()`, and retain the existing boot firewall gate.
- New `scripts/check_miniupnpd_boot_errno.py` checks the PID 1 start and containment call/capture/diagnostic/aggregate ordering. `.github/workflows/miniupnpd-daemon-lifecycle.yml` now runs it and watches that checker path; its existing GNU89 daemon/rollback regression and broader source contract remain in place.

## Exact-SHA CI and validation boundary

- The last observed push runs for `f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da` included WireGuard lifecycle #51999366221 (queued), Process lifecycle inventory #51999366347 (queued), Process inventory/fail-closed #51999366464 (queued), XY-C1 #51999366507 (queued), and MiniUPnP daemon lifecycle #51999366185 (queued). The overall query returned 50 queued and 2 pending, with no completed result. These do not validate the MiniUPnP slice below.
- Re-query push Actions for the exact commit containing the MiniUPnP change. Record WireGuard, VPN, MiniUPnP daemon lifecycle, Process lifecycle, and XY-C1 independently; inspect the first causal failure rather than treating cancelled, queued, pending, or ancestor runs as PASS. PENDING does not block other independent work.
- No local cross-toolchain build or host test was executed in this environment. The older XY-C1 build at production SHA `9bb7954149078c4619763e2985a92e8d507344bc` does not cover the later production-source changes. No current L3 result and no physical-router L4 test are claimed.

## Active task and next action

1. Validate the MiniUPnP slice on its exact pushed SHA: MiniUPnP daemon lifecycle and Process lifecycle Actions first, then record WireGuard/VPN and XY-C1 results independently. Fix any concrete failure on main.
2. Continue the P1 RC service-start trace at the remaining `start_gpio_btn()` call in `start_services_once()`. Follow `gpio_btn_start_failure_recover()` through the detached-daemon rollback helper and determine whether a negative launcher/wait status and errno reach PID 1 as a normalized positive status or are still merged raw. Change only a demonstrated loss/misclassification.
3. Keep L3 (target build, TRX verification and artifact) separate from L4 (physical router). Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
