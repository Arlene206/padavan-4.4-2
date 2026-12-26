# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical source/test/workflow slice is one atomic main commit: create every required blob, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Repository and compatibility

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Parent of the current firewall/autostart source slice: 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. Fetch live main before further writes.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename or develop from it.
- Legacy PR #1 is closed/unmerged; its CA bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. No physical-router L4 validation is available or claimed.

## Completed storage validation repair

Production storage rollback snapshot fix: 5d32cc3be2a54a32255cf4e4bae271e12b5e59b5. It moved removable-device inventory capture under the shared storage operation lock, held the snapshot through eject/unmount/postconditions, and transferred ownership only after verified eject. Firmware-abort restore replays only the pre-eject active devices. The exact production source SHA 5d32cc3 has a successful XY-C1 Build/TRX/artifact run 51924033563.

Validation checker repair commit: 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. It replaced invalid Python && with and in scripts/check_storage_safe_remove.py while retaining both declaration assertions. Exact-head USB storage run 51926091421 PASSED every step, including checked eject and persistence gates. All 11 push-triggered workflows on that SHA succeeded. XY-C1 run 51926091480 was host-only because the production-input detector found no firmware production changes; Build/TRX/artifact were skipped. Do not call that a new L3 firmware build.

## Active firewall/autostart containment fix

A caller-backed security flaw was found in PID 1 boot sequencing. init_router() calls start_services_once(), which properly gates or stops wildcard listeners when checked firewall or AP-mode prerequisites fail. However, it then unconditionally launched both /etc/storage/started_script.sh and /usr/bin/autostart.sh. The optional autostart script can launch AdGuardHome, Shadowsocks and WireGuard, and executes the persistent ap_script.sh. This bypassed the same firewall containment gate used by built-in listeners and could reopen wildcard listeners after containment.

The new source slice reuses the exact checked predicate:
firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_status, is_ap_mode, firewall_startup_status).
Both persistent user startup and firmware optional autostart run only if this predicate allows them. Unknown AP-mode state and failed router firewall prerequisites skip both; a verified AP boot retains its existing policy. The existing firewall_startup_policy.c GNU89/ASan/UBSan regression already tests the predicate truth table. Added scripts/check_firewall_autostart_gate.py to assert the real PID 1 caller uses the checked gate, keeps both detached launch calls inside its allowed branch, logs the denial branch, and checks that autostart includes wildcard-sensitive daemons and persistent script execution. The firewall workflow now triggers on the checker and autostart script and executes this integration test.

This multi-file source/test/workflow/handoff slice is published atomically with parent 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. Fetch live main to establish the resulting commit SHA and exact Actions state; do not infer publication or CI status from this note.

## Verification and exact first action

For the completed checker-repair SHA 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419:
- USB storage run 51926091421: SUCCESS, including all checked-storage/eject/persistence assertions.
- AI handoff documentation run 51926091464: SUCCESS.
- HTTPD security run 51926091532: SUCCESS.
- MiniUPnP runs 51926091424, 51926091380, 51926091407, 51926091402, 51926091427, 51926091426 and 51926091428: SUCCESS.
- XY-C1 run 51926091480: host-only SUCCESS; Build, TRX and artifact steps SKIPPED because no firmware production input changed.
- Production L3 remains attached to 5d32cc3 and run 51924033563. Router hardware L4 NOT VERIFIED.

Exact first action for the next GPT: fetch live main and push-triggered Actions for that exact SHA. Confirm the Firewall Startup workflow actually runs scripts/check_firewall_autostart_gate.py and that its policy/source tests pass. Also inspect Process lifecycle and HTTPD runs. Since rc.c is a production source change, inspect the XY-C1 detector; require Build XY-C1, TRX verification and artifact upload all PASS on the same exact production SHA before claiming new L3. If detector says no production input changed, report host-only validation and skip L3 claims. Do not infer status from the parent SHA.

After these checks, continue a distinct caller-backed P1 lifecycle/rollback defect. PID 1 boot-result propagation, SIGCHLD retry/reaping, shutdown stop_services()/stop_services_lan_wan() caller review, detached-daemon cleanup status, 802.1X rollback readiness and storage-eject snapshot race have already been covered. Avoid repeating closed work without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending each session, inspect live main and the frozen backup refs, the current active task, exact-SHA Actions, the source SHA covered by each test, and the precise first action for the next GPT. Update this handoff only when facts or the next action materially change. Record truthful commit/test/CI evidence and blockers. Do not create a no-op handoff commit.
