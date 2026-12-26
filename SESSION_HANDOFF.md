# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Current parent for the next write: 33bdeb63885c3ff7cf19e7259d806dfed73e51a1. Fetch live main before every commit.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename, or develop from it.
- Legacy PR #1 is closed/unmerged; its CA bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active task

### Firewall/autostart containment change

Commit f32edef397f6ec4ad84d6f7e1581bcfcda20ff02 fixed a PID 1 boot bypass: init_router() previously launched /etc/storage/started_script.sh and /usr/bin/autostart.sh even when checked firewall/AP-mode policy rejected protected listeners. It now derives boot_scripts_start_allowed from firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_status, is_ap_mode, firewall_startup_status), and both persistent and optional startup scripts run only behind that checked predicate.

The integration checker scripts/check_firewall_autostart_gate.py verifies the actual PID 1 branch and startup script contents. The firewall workflow watches the checker and autostart script. On exact SHA f32edef, Firewall Startup first failed due to the new checker asserting the wrong source ordering for copyscripts.sh. Actual valid order is checked-gate assignment, copyscripts.sh CA trust-store preparation, then gated script launch. Commit 33bdeb63885c3ff7cf19e7259d806dfed73e51a1 corrected that assertion. Exact Firewall Startup run 51927185282 on 33b PASS, and HTTPD run 51927185283 PASS.

### Current workflow contract repair

NFS run 51926784139 on f32edef failed only in its final inline source contract, after shell syntax, NFS start/reload/rollback tests, IPv4/IPv6 ACL policy, EINTR wait and module-unload checks passed. The failure was a stale function locator: it inspected safe_remove_all_stor_devices(), which is now a compatibility wrapper. The lock-protected implementation and stop_stor_apps() call live in safe_remove_all_stor_devices_with_snapshot(). Update the workflow source check to inspect that implementation, not the wrapper. This is a test-contract repair, not evidence of an NFS production regression. The NFS workflow file itself is changed in the current pending commit so exact-head Actions re-run the corrected validation.

### Follow-up security item

The new top-level boot script gate protects persistent script startup when firewall/mode authorization is unknown or rejected. Follow up on the direct WireGuard launch in autostart.sh: the optional script calls /usr/bin/wireguard.sh start, whereas services.c::start_wireguard() separately checks services_remote_listener_start_status("WireGuard"), which includes remote/WAN authorization. Determine a fail-closed way to pass the already computed vpn_server_start_allowed decision to autostart and gate only the remote listener start without breaking AP/client compatibility. frp autostart uses /sbin/notify_frp and passes through RC's checked start_frp/restart_frp wrappers. Inspect detached_exec_start.h before choosing any child-environment implementation. Do not weaken the existing firewall gate or allow an absent authorization flag to mean allowed.

## Verification boundary

- Production storage rollback snapshot fix: 5d32cc3be2a54a32255cf4e4bae271e12b5e59b5. Exact production XY-C1 run 51924033563 passed Build, TRX verification and artifact upload. This L3 evidence applies only to that storage source SHA.
- Storage checker syntax repair: 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. USB storage run 51926091421 and all 11 push workflows passed; this SHA was host-only for XY-C1 because no firmware production inputs changed.
- Firewall source commit: f32edef397f6ec4ad84d6f7e1581bcfcda20ff02. Firewall run 51926783883 initially failed only at the now-corrected checker source-order assertion. AI handoff run 51926783285 initially failed because the canonical checkpoint wording was absent. HTTPD 51926783849 and Process lifecycle inventory 51926783356 passed. NFS run 51926784139 hit the stale wrapper locator described above.
- Firewall checker/handoff correction: 33bdeb63885c3ff7cf19e7259d806dfed73e51a1. Firewall run 51927185282 PASS; HTTPD run 51927185283 PASS; MiniUPnP runs 51927185219, 51927185229, 51927185214, 51927185273, 51927185264, 51927185195 PASS; 802.1x run 51927185295 PASS. AI handoff docs run 51927185311 still failed because the handoff omitted the required exact phrase "Before context exhaustion"; this is corrected in the current handoff content.
- XY-C1 production run 51926784001 on f32edef was still IN_PROGRESS at last poll, with Detect firmware production input changes PASS and Build XY-C1 IN_PROGRESS; TRX and artifact upload were pending. Do not claim L3 until Build, TRX and artifact all pass on the same production SHA.
- Wireless DBDC production cross-build 51926784014 was still IN_PROGRESS at last poll.
- NVRAM transaction boundary audit 51926783958 PASS.
- No hardware L4 claim.

## Exact first action for the next GPT

Fetch live main and the current commit's exact-SHA Actions. Confirm the NFS daemon start/reload workflow runs the corrected safe_remove_all_stor_devices_with_snapshot() source contract and all lifecycle/mount/ACL/module regressions pass. Confirm the AI handoff documentation contract passes with the exact "Before context exhaustion" checkpoint rule. Then inspect the still-pending exact production XY-C1 and Wireless DBDC runs, confirming TRX/artifact gates before making any L3 claim. After those gates, address the WireGuard direct-autostart remote/WAN authorization bypass as a new isolated source/test/workflow slice.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending, including main and frozen backup refs, active task, exact-head Actions, source SHA covered by each test, and the precise first action for the next GPT. Before context exhaustion, record truthful commit/test/CI evidence and any real blocker. Update the handoff only when facts or the next action materially change; if it remains accurate, leave it untouched. Do not create a no-op commit merely to restate an unchanged handoff.
