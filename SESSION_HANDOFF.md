# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Parent for the current WireGuard authorization slice: 2166c5a897d54bd670a767c557bb25a4610fba78. Fetch live main before every write.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename, or develop from it.
- Legacy PR #1 is closed/unmerged; its CA bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active task

### Firewall/autostart and remote VPN authorization

Commit f32edef397f6ec4ad84d6f7e1581bcfcda20ff02 added the checked firewall/mode gate to PID 1 persistent startup and firmware autostart. Both /etc/storage/started_script.sh and /usr/bin/autostart.sh run only when firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_status, is_ap_mode, firewall_startup_status) allows startup.

Follow-up caller review found a narrower bypass inside autostart.sh: it launched /usr/bin/wireguard.sh start directly after waiting for connectivity. The supported RC start_wireguard() and restart_wireguard() paths call services_remote_listener_start_status("WireGuard"), backed by vpn_server_runtime_start_allowed, which requires the checked remote firewall/WAN boot authorization and current runtime authorization. Direct script invocation bypassed that gate, potentially starting WireGuard when WAN startup had failed or AP mode was selected.

The current source slice passes vpn_server_start_allowed, computed from firewall_startup_policy_vpn_boot_allowed(is_ap_mode, firewall_startup_status, wan_start_status), as an explicit argument to the detached autostart process. autostart.sh defaults absent/malformed arguments to denial and starts WireGuard only for the exact checked "1" grant. The persistent started_script remains argument-free. FRP autostart already routes through /sbin/notify_frp and the RC start_frp/restart_frp authorization wrappers.

The change extends scripts/check_firewall_autostart_gate.py to verify the boot decision is passed to the detached child, the shell default is deny, and the direct WireGuard launch remains inside that authorization branch. The Firewall Startup workflow also runs sh -n on autostart.sh. This is a source/test/workflow/handoff slice; exact-head Actions are pending.

### Other validation-contract repair just completed

Commit 2166c5a897d54bd670a767c557bb25a4610fba78 updated the NFS workflow's stale function locator to inspect safe_remove_all_stor_devices_with_snapshot(), because safe_remove_all_stor_devices() is now only a compatibility wrapper. On exact SHA 2166c5a the NFS lifecycle workflow 51927482634 PASS, AI handoff documentation 51927482638 PASS, workflow size guard 51927482606 PASS, HTTPD 51927482656 PASS, 802.1x 51927482693 PASS, and all six triggered MiniUPnP checks 51927482574/51927482591/51927482650/51927482661/51927482669/51927482598 PASS.

## Verification boundary

- Production storage rollback snapshot fix: 5d32cc3be2a54a32255cf4e4bae271e12b5e59b5. Exact production XY-C1 run 51924033563 passed Build, TRX verification and artifact upload. This L3 evidence applies only to that storage source SHA.
- Storage checker syntax repair: 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. USB storage run 51926091421 and all 11 push workflows passed; XY-C1 was host-only because no firmware production input changed.
- Firewall source fix: f32edef397f6ec4ad84d6f7e1581bcfcda20ff02. Firewall checker source-order issue was corrected on 33bdeb63885c3ff7cf19e7259d806dfed73e51a1; exact Firewall Startup run 51927185282 PASS and HTTPD 51927185283 PASS. The AI docs issue from that SHA was corrected on 2166c5a897d54bd670a767c557bb25a4610fba78.
- NFS workflow contract repair: 2166c5a897d54bd670a767c557bb25a4610fba78. NFS run 51927482634 PASS; AI handoff 51927482638 PASS; HTTPD 51927482656 PASS; 802.1x 51927482693 PASS; workflow size guard 51927482606 PASS; MiniUPnP runs 51927482574, 51927482591, 51927482650, 51927482661, 51927482669, 51927482598 PASS.
- XY-C1 production run 51926784001 on production source SHA f32edef was still IN_PROGRESS at last poll (detector PASS, Build IN_PROGRESS, TRX/artifact pending). Wireless DBDC production cross-build 51926784014 was still IN_PROGRESS at last poll. NVRAM transaction audit 51926783958 PASS. Do not claim L3 until same-SHA Build, TRX and artifact all pass.
- No physical-router L4 claim.

## Exact first action for the next GPT

Fetch live main and exact-SHA push Actions for the WireGuard authorization slice. Confirm Firewall Startup executes its updated integration checker and autostart shell syntax test successfully; verify Process lifecycle, HTTPD and relevant security regressions. Because rc.c changed, inspect XY-C1 production input detection and require same-SHA Build, TRX verification and artifact upload PASS before claiming L3. Continue the still-pending prior f32edef XY-C1 / Wireless DBDC runs separately. After validation, continue with a distinct caller-backed P1 lifecycle or network consistency defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state before ending, including main and frozen backup refs, active task, exact-head Actions, source SHA covered by each test, and the precise first action for the next GPT. Before context exhaustion, record truthful commit/test/CI evidence and any real blocker. Update the handoff only when facts or the next action materially change; if it remains accurate, leave it untouched. Do not create a no-op commit merely to restate an unchanged handoff.
