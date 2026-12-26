# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for the next source/test slice: `97f267d5b0c27245a0dd0859ec6df060fc30afff`. Current implementation line includes WireGuard boot errno aggregation (`692506ef2932422a1c91ba97271d6ae89371e768`), VPN-server firewall-containment errno preservation (`f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da`), and MiniUPnP PID 1 boot errno propagation (`97f267d5b0c27245a0dd0859ec6df060fc30afff`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 policy regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-status mapping and first-error preservation.
- WireGuard boot now clears/captures errno around both `start_wireguard()` and firewall-rejected `stop_wireguard()`, before diagnostics, and uses the errno-aware first-error helper. `scripts/check_wireguard_boot_start.py` enforces both paths.
- VPN-server firewall-rejected containment now captures the stop result's errno before logging and uses the same helper. Its public stop-lock wrapper restores its saved errno after diagnostics.
- MiniUPnP boot start and firewall-rejected stop now clear/capture errno before diagnostics and use the errno-aware first-error helper. `scripts/check_miniupnpd_boot_errno.py` and the MiniUPnP daemon lifecycle workflow enforce the integration.
- A targeted trace of `notify_run_detect_internet(60)` in `net_wan.c` found no remaining caller defect: its helper normalizes NVRAM, launch and signal failures to positive errno before the WAN first-error merge.
- This checkpoint closes a concrete GPIO button boot result-loss path. On `eval("/sbin/gpio_btn")` failure, `gpio_btn_start_failure_recover()` delegates to `detached_daemon_start_rollback_with_grace_ops()`, which intentionally returns the original negative `start_status` after restoring the saved start errno. The old `start_gpio_btn()` then logged that negative result (potentially clobbering errno) and returned it; PID 1 used a raw first-error merge, losing the actionable errno. A focused policy now maps negative status to the captured errno (or `EIO`) before diagnostics; positive statuses and success remain unchanged. The PID 1 caller also clears/captures errno and uses `rc_service_start_status_with_errno()`.
- Added GNU89 GPIO policy test cases for zero status, authoritative positive status, negative status with `ENOENT`/`EAGAIN`, and fallback `EIO`. The existing GPIO lifecycle checker asserts normalization-before-log/return and errno-aware PID 1 aggregation. The existing GPIO workflow compiles/runs this test with ASan/UBSan and runs that checker.

## Exact-SHA CI and validation boundary

- Last observed Actions for MiniUPnP slice SHA `97f267d5b0c27245a0dd0859ec6df060fc30afff`: 50 queued and 1 pending, with no completed runs at the poll. Relevant runs: GPIO button #51999534656 queued, MiniUPnP daemon #51999534654 queued, Process inventory #51999534435 queued, Process fail-closed #51999534683 queued, WireGuard #51999534524 queued, VPN server #51999534467 queued, XY-C1 #51999534461 queued, AI handoff #51999534604 queued. None were PASS at that observation.
- Re-query push Actions for the exact commit containing the GPIO change. Inspect GPIO lifecycle, Process lifecycle and Process fail-closed first; record MiniUPnP, WireGuard, VPN and XY-C1 separately. Do not infer PASS from queued/pending/cancelled or ancestor runs. A pending run does not block independent work.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate the GPIO launcher errno slice on its exact pushed SHA; fix any real CI failure on `main`.
2. Continue a bounded `start_services_once()` result-propagation trace at the next direct service-start call that returns a legacy negative launcher status. Candidate: `start_iptv_proxies()`; inspect the callee and its wrappers before changing anything. Do not repeat the completed WAN notify, WireGuard, VPN or MiniUPnP call-site reviews absent new changes.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4. Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
