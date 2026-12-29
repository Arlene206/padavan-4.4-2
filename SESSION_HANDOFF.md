## 2026-12-29 continuation checkpoint — guest rollback errno

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main`: `bd4173d94f12271b50325a74c8a19083ff1ec4bd`.
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Recent main commits:
- `bd4173d94f12271b50325a74c8a19083ff1ec4bd` — docs(dev): checkpoint WAN errno handoff
- `14cfcd46078581529286eef857916b97040a51e6` — fix(wan): restore errno after WAN PVID diagnostics
- `f496b1a40b1ebdf8b26a4bb36280a38342ad5fb9` — test(wan): fix DHCP renewal diagnostic assertion
- `bb0908592a4fb7952ce63db364276d89931e9a82` — fix(wan): preserve DHCP errno through WANX IPv6 follow-up
- `3a67816c197d609c3c8f93a3bb94784ec8f4c428` — test(wan): include shared process inventory header
- `6e979c100610ce6055b557e4e244c2fa2c7c06f3` — fix(rc): limit errno capture to -1 launch failures
- `5885629ba42b327658677d4ff8ce2ed1c8df403d` — test(wan): use shared first-negative errno regression
- `e08c7f20c5560301d5efd98e330c4ff1f904850c` — fix(wan): retain first negative launch errno across WAN setup
- `26302eb0906172048060cf9610c85bec81c2f034` — fix(wan): preserve PPP launch errno through startup rollback
- `63345315112aa720810ded22c305c749b1f8fbe4` — test(vpn): fix callback errno fixture variable
- `3a918532ab57c061e08e5ab453bb3351dacb0784` — test(watchdog): align NTP reset failure contract
- `a048e8702e1e31e734f30edd7c7f00bdf0839a0c` — test(wan): correct USB modem errno checker contracts
- Startup recovery and backup/main audit were completed previously. Do not repeat them absent a concrete new signal.

## Completed work

- `a5a1481`: PID 1 LAN startup result/errno propagation.
- `d09260e`: watchdog NTP refresh errno preservation.
- `65364af`: wireless AP preflight errno restoration.
- `2c3ee00`, `f0cf8f0`: MTD Optware stop and worker-start errno handling.
- `764ffa4`: AP-client startup rollback errno preservation.
- `c8a5eed`: WDS startup cleanup errno restoration.
- `215b37b`, `34bf2bd`: 802.1X stop and aggregate-start errno preservation.
- `593a1a1`: wireless interface-down and bridge-detach diagnostics no longer clobber errno.
- `b622ad5`: guest AP fail-closed rollback diagnostics no longer clobber errno.

## Active task
- Completed commit `bb0908592a4fb7952ce63db364276d89931e9a82`: fixed `launch_wanx()` so negative DHCP/ZCIP errno is captured immediately, carried through IPv6 transport/interface checks and both `wan6_up()` paths, and restored before a negative return.
- Added regression coverage to `trunk/user/rc/src/tests/modem_wan_start_policy.c` and source-order assertions to `scripts/check_modem_wan_start_status.py`.
- NVRAM close-diagnostic follow-up: No matching close-diagnostic commit appears in the last 30 main commits; inspect `nvram_finish_ioctl()` before assuming close-error errno survives `perror()`.
- Next code task: inspect only the static-IPv4 branch inside `launch_wanx()` for a demonstrated negative-status errno loss after cleanup/logging; add a focused regression test and checker contract only if confirmed.

## Verification boundary
- WANX fix `bb0908592a4fb7952ce63db364276d89931e9a82`: **FAIL**.
- HTTPD Authentication and Security Regression: completed/cancelled (`undefined`)
- AP-client association status regression: completed/success (`undefined`)
- LAN authentication NVRAM credential snapshot regression: completed/success (`undefined`)
- WAN sysfs byte-counter status regression: completed/success (`undefined`)
- WAN gateway ARP probe socket stability regression: completed/failure (`undefined`)
- Wireless radio state regression: completed/success (`undefined`)
- RC LED NVRAM status regression: completed/success (`undefined`)
- AP/router mode checked-consumer regression: completed/success (`undefined`)
- WAN IPv4 connectivity status regression: completed/success (`undefined`)
- DNSMasq split-DNS reload regression: completed/cancelled (`undefined`)
- Router mode NVRAM update failure regression: completed/cancelled (`undefined`)
- DNSMasq lifecycle stability regression: completed/success (`undefined`)
- detect_link signal lifecycle stability regression: completed/success (`undefined`)
- NVRAM transaction boundary audit: completed/cancelled (`undefined`)
- IPv6 service-type checked-read regression: completed/success (`undefined`)
- USB modem WDM/NDIS physical identity stability: completed/failure (`undefined`)
- Firewall Startup Stability Regression: completed/failure (`undefined`)
- VPN server lifecycle stability regression: completed/success (`undefined`)
- Network daemon startup wait EINTR regression: completed/success (`undefined`)
- detect_internet signal lifecycle stability regression: completed/success (`undefined`)
- Process lifecycle inventory - bb0908592a4fb7952ce63db364276d89931e9a82: completed/cancelled (`undefined`)
- Process inventory and lifecycle fail-closed regression: completed/cancelled (`undefined`)
- WAN DHCP callback state stability regression: completed/failure (`undefined`)
- Wireless DBDC production cross-build: in_progress/no conclusion (`undefined`)
- XY-C1 Firmware Validation: in_progress/no conclusion (`undefined`)
- WAN route operation status regression: completed/failure (`undefined`)
- WAN interface teardown stability regression: completed/success (`undefined`)
- watchdog signal lifecycle stability regression: completed/success (`undefined`)
- miniupnpd atomic configuration publication regression: in_progress/no conclusion (`undefined`)
- ZeroTier lifecycle stability regression: completed/success (`undefined`)
- NVRAM close-diagnostic follow-up: not found in the last 30 commits; not claimed as completed.
- No run returned.
- No local router firmware cross-build was run. Source-contract tests and a firmware build are distinct verification levels.
- The checkpoint is mandatory; a document edit is conditional.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state before ending. Record the current main SHA, relevant exact-head Action state transitions, any active source defect, and the first concrete action for the next GPT. Do not make a no-op commit merely to synchronize a documented SHA; when these facts are already accurate, leave the file untouched and conclude the checkpoint without a commit.

## Exact first action for the next GPT
Start at current `main` `bd4173d94f12271b50325a74c8a19083ff1ec4bd`. Do not repeat startup recovery. Inspect `launch_wanx()` static-IPv4 error paths and `nvram_finish_ioctl()` close-error diagnostic only as the next bounded review; implement a fix only when a concrete errno-loss path is verified. Commit the complete source/test/checker tree atomically, update `main` with `force=false` and `expected_sha=bd4173d94f12271b50325a74c8a19083ff1ec4bd`, and inspect Actions for that exact commit SHA.

## Cross-session execution mandate

Continue the same repository work across conversations. Use one atomic main commit per logical slice: modify source, add regression coverage, run available tests, create all blobs and one Git tree, create one commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Check Actions against the exact new commit. A PENDING run is not a gate on independent work. Before context exhaustion, checkpoint the exact SHA, tests, CI results, unfinished risks, and first next action. Do not ask the user what to do next.
## 2026-12-29 — WAN lifecycle errno checkpoint

- Main at checkpoint: `1a03f9aa5a81de6ab8db19afd36cac76e7e18dfd`. The session's latest source/test/checker commit is `fc3ca056d0a0829eec50a80d982822eea0983164` (`fix(wan): preserve daemon stop errno during teardown`); it adds immediate errno capture for `stop_igmpproxy()` and `stop_auth_kabinet()`, extends the WAN teardown regression, and strengthens its workflow source-order assertions. If main is now ahead of that SHA, inspect the intervening commit(s) before writing.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- The preceding WAN-down work generalized the first raw-negative errno accumulator across VPN notification, IPv6 type detection / `wan6_down()`, static address clear and forced interface-down cleanup. The latest slice completed the audit of two additional negative-return lifecycle stops: IPTV proxy lock release and authenticator service stop. The regression models first-error retention across both subsequent stops, IPv6 cleanup and public diagnostics.
- Exact-head Actions for `fc3ca056d0a0829eec50a80d982822eea0983164` at checkpoint:
  - XY-C1 Firmware Validation: in_progress (run 52500503690)
  - WAN interface teardown stability regression: success (run 52500503701)
  - WAN DHCP callback state stability regression: success (run 52500504038)
  - Process inventory and lifecycle fail-closed regression: cancelled (run 52500503962)
  - Firewall Startup Stability Regression: success (run 52500504006)
  - AI handoff documentation contract: success (run 52500504008)
  - WAN route operation status regression: success (run 52500503842)
- No local target firmware build or full local test suite was run. Do not mark CI PASS without checking the exact SHA's run and job conclusions.

### First task for the next session

1. Poll push-triggered Actions for `fc3ca056d0a0829eec50a80d982822eea0983164`, especially WAN interface teardown, WAN route status, WAN DHCP, Firewall Startup, USB modem, Process lifecycle and XY-C1. Investigate any FAIL from job logs; do not wait on PENDING jobs.
2. If green, continue the raw-negative return audit of `wan_down_internal()`: verify that every status-returning helper not captured in `first_failure_errno` normalizes errors to non-negative status values. Focus on `del_dhcp_routes_by_prefix()`, route/static-route deletion and conntrack flush; add capture only where the callee can genuinely return raw `-1` with meaningful errno.
3. Keep the established atomic workflow: full Git tree → one commit → non-force CAS update of main → exact-SHA Actions check. Backup branch is immutable.

