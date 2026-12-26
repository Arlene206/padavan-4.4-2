# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Parent for the current validation-contract repair: 7bfe7b6eb77a23e6980acbb097915e2ba43a320b. Fetch live main before every write.
- Frozen archive: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify, recreate, delete, rename, or develop from it.
- Legacy PR #1 is closed/unmerged; its CA bootstrap work is already on main. Do not create or use PRs.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active implementation

Commit 7bfe7b6eb77a23e6980acbb097915e2ba43a320b fixes a remote WireGuard autostart bypass. PID 1 passes its already checked vpn_server_start_allowed decision to /usr/bin/autostart.sh as an explicit second argv entry. The shell defaults missing/malformed arguments to deny and only starts WireGuard when the argument is exactly "1". The persistent /etc/storage/started_script.sh remains argument-free. This preserves the regular RC service authorization while removing the direct launch bypass in autostart.

### Exact-head CI failures and repair in progress

The 59 push workflows for 7bfe7b6 were polled. Confirmed PASS include Wireless radio state 51927770337, 802.1x 51927770000, AI handoff docs 51927769962, HTTPD 51927770254, Process lifecycle inventory 51927770094, NFS 51927769943, workflow file-size guard 51927770307, WAN route 51927770385, AdGuardHome config security 51927770313, plus the other completed lifecycle/security jobs except those explicitly listed below.

Four validation-contract roots caused six workflow failures:
1. PID 1 notification queue run 51927770076: inline checker still looked for the old one-argument start_detached_script(const char *script_path) signature and old launch call strings. The production helper now takes script_path and script_argument and forwards the argument through argv. The notification workflow is updated to assert the new helper signature, forwarded argument and checked VPN gate.
2. PID 1 firewall startup run 51927770315: scripts/check_firewall_autostart_gate.py still looked for no-argument startup helper calls inside the gated PID 1 block. Updated to the exact started_script(..., NULL) and autostart(..., vpn_server_start_allowed ? "1" : "0") call forms.
3. scripts/check_dev_init_boot.py line 835: stale no-argument launch markers caused three workflow failures: mdev config run 51927769970, AliyunDrive WebDAV lifecycle run 51927769947, and Process inventory fail-closed run 51927770317. The checker now asserts both actual argument-bearing PID 1 launch calls. Those workflows reported a checker ValueError: substring not found; preceding test steps did not establish a production regression.
4. AliDDNS transport run 51927770397: scripts/check_aliddns_api_transport.py verified the CA bundle copy happened before the old no-argument autostart call. Updated the order assertion to expect the actual call carrying vpn_server_start_allowed. No CA trust-store or daemon production source change is made here.

These four checker/workflow changes are prepared as one complete atomic commit; verify publication and exact-head Actions before considering the repair complete.

Other current 7bfe7b6 runs still pending at last poll:
- XY-C1 firmware validation 51927770097 (required same-SHA Build, TRX and artifact check; do not claim L3 until all pass).
- Wireless DBDC production cross-build 51927770300.
- NVRAM transaction boundary audit 51927770242.
- USB storage hotplug stability 51927770012.

The remaining completed push workflows (including DNS, route, signal, telnetd, FRP, VPN, ZeroTier, MiniUPnP and HTTPD checks) were PASS unless explicitly listed among the six failures above.

## Historical production verification boundary

- Storage rollback snapshot fix: 5d32cc3be2a54a32255cf4e4bae271e12b5e59b5. Exact production XY-C1 run 51924033563 passed Build, TRX verification and artifact upload. This L3 evidence applies only to that production source SHA.
- Storage checker syntax repair: 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419. USB storage run 51926091421 PASS and all 11 triggered push workflows PASS; XY-C1 was host-only on that SHA because no firmware production inputs changed.
- Firewall/autostart containment: f32edef397f6ec4ad84d6f7e1581bcfcda20ff02; checker/handoff fixes 33bdeb63885c3ff7cf19e7259d806dfed73e51a1 and 2166c5a897d54bd670a767c557bb25a4610fba78 yielded Firewall Startup 51927185282 PASS, NFS 51927482634 PASS, AI docs 51927482638 PASS, HTTPD 51927482656 PASS, and 802.1x 51927482693 PASS.
- No hardware-router L4 claim.

## Exact first action for the next GPT

Fetch live main and exact-SHA Actions for the current checker-contract commit. Confirm notification queue 51927770076, Firewall Startup 51927770315, AliDDNS 51927770397, mdev config 51927769970, AliyunDrive 51927769947 and Process inventory 51927770317 all re-run and pass on the new SHA. Recheck XY-C1 Build/TRX/artifact 51927770097, Wireless DBDC 51927770300, NVRAM audit 51927770242 and USB storage 51927770012. Do not claim L3 without the same-SHA Build/TRX/artifact all PASS. Then continue a distinct caller-backed P1 networking or service lifecycle defect.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state before ending, including main and frozen backup refs, active task, exact-head Actions, source SHA covered by each test, and the precise first action for the next GPT. Before context exhaustion, record truthful commit/test/CI evidence and any real blocker. Update the handoff only when facts or the next action materially change; if it remains accurate, leave it untouched. Do not create a no-op commit merely to restate an unchanged handoff.
