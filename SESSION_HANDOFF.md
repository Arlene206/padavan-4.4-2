# Cross-session execution mandate

Continue as the same autonomous maintainer on live `main`. Recover repository state once per conversation, then implement concrete defects. Each logical task is one atomic main commit: create all blobs, one complete Git tree and one commit, then update `main` with `force=false` and `expected_sha`. Never force-push, create development branches or PRs, publish partial multi-file changes, or modify the frozen backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development ref: `main`.
- Parent for this source/test slice: `f704de5c640aab8e2e07eed87ad5941bf98f6b56`. Recent commits cover WireGuard boot errno aggregation (`692506ef2932422a1c91ba97271d6ae89371e768`), VPN-server stop errno preservation (`f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da`), MiniUPnP boot errno propagation (`97f267d5b0c27245a0dd0859ec6df060fc30afff`), and GPIO button startup errno normalization (`f704de5c640aab8e2e07eed87ad5941bf98f6b56`).
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it exactly; do not modify, recreate, rename, delete, or develop from it.
- Legacy PR #1 is closed/unmerged. Its valid AliDDNS work is already on main. Do not use PRs for development or validation.
- All development and commits belong on `main` only. Fetch live main immediately before every write; use one complete tree/commit and a non-forced expected-SHA ref update.

## Engineering baseline

- `rc_service_start_status_with_errno()` preserves the first nonzero boot result, keeps positive errno-style service statuses authoritative, and maps a negative legacy result to the operation's captured errno (or `EIO`). The GNU89 regression in `trunk/user/rc/src/tests/service_start_status.c` covers negative-result mapping, fallback, and first-error preservation.
- WireGuard boot clears/captures errno around both `start_wireguard()` and firewall-rejected `stop_wireguard()`; VPN-server containment retains stop errno through the public lock wrapper; MiniUPnP boot start and firewall-rejected stop both use errno-aware first-error aggregation. Their dedicated source contracts are in place.
- GPIO button boot no longer loses a failed `eval("/sbin/gpio_btn")` errno: its rollback result is normalized before logging, and PID 1 captures and uses the errno-aware aggregator.
- A bounded trace of `notify_run_detect_internet(60)` found the return already normalized to a positive errno, so no source change was warranted there.
- This slice fixes another confirmed PID 1 path: `iptv_proxy_confirm_started()` returns a nonzero launcher result unchanged; `iptv_proxy_rollback_failed_start()` preserves its original (possibly negative) status and restores the captured errno. The old `start_iptv_proxies()` merged UDPXY and XUPnPD results with raw `rc_first_service_start_status()`, so a first negative failure's errno could be overwritten by the second independent startup. It then returned through the lifecycle lock wrapper to a PID 1 caller that also used raw aggregation. Both layers now snapshot errno immediately per child start and use `rc_service_start_status_with_errno()`, while still attempting the second independent service and preserving first-error semantics.
- The IPTV lifecycle-lock finish wrapper also now restores the captured lock-release errno after its diagnostic log when release fails with no prior operation error; the old order allowed logging to overwrite errno before returning `-1`. The existing IPTV source checker covers both nested aggregation and this restore ordering, and the existing Process lifecycle regression workflow already watches `net.c`, `services.c`, the checker and `service_start_status.c`.
- The WAN `notify_run_detect_internet(60)`, WireGuard, VPN, MiniUPnP and GPIO traces are completed; do not re-audit these without new evidence.

## Exact-SHA CI and validation boundary

- Last observed push Actions for GPIO slice SHA `f704de5c640aab8e2e07eed87ad5941bf98f6b56`: 49 queued and 1 pending, no completed results. Relevant runs: GPIO lifecycle #51999835567 queued, Process fail-closed #51999835439 queued, Process lifecycle inventory #51999835668 queued, MiniUPnP #51999835683 queued, WireGuard #51999835659 queued, VPN server #51999835613 queued, XY-C1 #51999835454 queued, AI handoff #51999835381 queued. These are not PASS; none had completed at the last poll.
- Re-query the exact push SHA created with this IPTV change. Inspect Process lifecycle fail-closed and the IPTV source contract first; record XY-C1, GPIO, MiniUPnP, WireGuard and VPN workflows separately. Do not infer PASS from queued/pending/cancelled or ancestor runs. PENDING does not block other independent work.
- No local GNU89/ASan test, firmware cross-build or router test was executed in this environment. No current L3 firmware result or physical-router L4 result is claimed.

## Active task and next action

1. Validate the nested IPTV errno propagation and lock-release restoration on the exact pushed SHA; fix any causal CI failure on `main`.
2. Continue a bounded `start_services_once()` trace at another remaining direct service-start call whose callee can return a raw negative launcher result. Follow the callee through any nested aggregation and lock wrappers before changing it. Do not repeat the completed WAN notify, WireGuard, VPN, MiniUPnP, GPIO or IPTV reviews absent new evidence.
3. Keep target firmware L3 (build, TRX verification, artifact) separate from physical-router L4. Do not claim either without exact evidence.

## Mandatory handoff checkpoint

Before ending, compare live `main`, source/test baseline, exact-head Actions, validation boundary, blockers and next action with this file. Update the handoff only when those facts materially change; do not create a follow-up SHA-synchronization commit. Keep `dev_log.md` newest-first and update the roadmap only when repository-wide module state, evidence, or priority materially changes.
