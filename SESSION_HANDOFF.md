## 2026-12-29 continuation checkpoint — guest rollback errno

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`.
- `main` at checkpoint: `14cfcd46078581529286eef857916b97040a51e6` (default branch head fetched immediately before this documentation commit).
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Recent main history:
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
- Startup recovery/audit was already completed in the current development lineage; do not repeat it absent a concrete new signal.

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
- Completed source slice: `launch_wanx()` now captures the first negative errno from DHCP or ZCIP startup before subsequent IPv6 probes/diagnostics, carries the first failure through IPv6 status aggregation, and restores errno before returning a negative status.
- The same boundary captures negative IPv6 transport/interface probes and both `wan6_up()` paths. Regression coverage was added to `trunk/user/rc/src/tests/modem_wan_start_policy.c`; `scripts/check_modem_wan_start_status.py` enforces capture ordering and final restoration.
- Source commit: `bb0908592a4fb7952ce63db364276d89931e9a82` (message: `fix(wan): preserve DHCP errno through WANX IPv6 follow-up`).
- NVRAM close-diagnostic follow-up: No separate NVRAM close-diagnostic commit was found in the recent main history; inspect `nvram_finish_ioctl()` before assuming its close-error diagnostic path is covered.
- First next code task: inspect the static-IPv4 branch inside `launch_wanx()` for any negative-return path whose errno can be overwritten by subsequent logging or IPv6 follow-up. Keep changes limited to a demonstrable defect and add a targeted regression check.

## Verification boundary
- Exact-SHA Actions for `bb0908592a4fb7952ce63db364276d89931e9a82`: FAIL: at least one exact-SHA push workflow concluded failure.
  - ZeroTier lifecycle stability regression: queued/no conclusion (head `undefined`)
  - Wireless DBDC production cross-build: in_progress/no conclusion (head `undefined`)
  - miniupnpd atomic configuration publication regression: queued/no conclusion (head `undefined`)
  - watchdog signal lifecycle stability regression: queued/no conclusion (head `undefined`)
  - HTTPD Authentication and Security Regression: completed/cancelled (head `undefined`)
  - AP-client association status regression: completed/success (head `undefined`)
  - LAN authentication NVRAM credential snapshot regression: completed/success (head `undefined`)
  - WAN sysfs byte-counter status regression: completed/success (head `undefined`)
  - WAN gateway ARP probe socket stability regression: completed/failure (head `undefined`)
  - Wireless radio state regression: completed/success (head `undefined`)
  - RC LED NVRAM status regression: completed/success (head `undefined`)
  - AP/router mode checked-consumer regression: completed/success (head `undefined`)
  - WAN IPv4 connectivity status regression: completed/success (head `undefined`)
  - DNSMasq split-DNS reload regression: completed/cancelled (head `undefined`)
  - Router mode NVRAM update failure regression: completed/cancelled (head `undefined`)
  - DNSMasq lifecycle stability regression: completed/success (head `undefined`)
  - detect_link signal lifecycle stability regression: completed/success (head `undefined`)
  - NVRAM transaction boundary audit: completed/cancelled (head `undefined`)
  - IPv6 service-type checked-read regression: completed/success (head `undefined`)
  - USB modem WDM/NDIS physical identity stability: completed/failure (head `undefined`)
  - VPN server lifecycle stability regression: completed/success (head `undefined`)
  - Network daemon startup wait EINTR regression: completed/success (head `undefined`)
  - detect_internet signal lifecycle stability regression: completed/success (head `undefined`)
  - Process lifecycle inventory - bb0908592a4fb7952ce63db364276d89931e9a82: completed/cancelled (head `undefined`)
  - Process inventory and lifecycle fail-closed regression: completed/cancelled (head `undefined`)
  - WAN DHCP callback state stability regression: completed/failure (head `undefined`)
  - XY-C1 Firmware Validation: in_progress/no conclusion (head `undefined`)
  - WAN route operation status regression: completed/failure (head `undefined`)
  - WAN interface teardown stability regression: in_progress/no conclusion (head `undefined`)
  - Firewall Startup Stability Regression: in_progress/no conclusion (head `undefined`)
- NVRAM close-diagnostic commit Actions, if applicable: No exact-SHA push workflow run was returned; status remains unverified.

- Local router firmware cross-build was not executed in this session. Do not describe GitHub source-contract checks as a full firmware build.
- The checkpoint is mandatory; a document edit is conditional.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state before ending. Record the current main SHA, relevant exact-head Action state transitions, any active source defect, and the first concrete action for the next GPT. Do not make a no-op commit merely to synchronize a documented SHA; when these facts are already accurate, leave the file untouched and conclude the checkpoint without a commit.

## Exact first action for the next GPT
Start from the fetched `main` checkpoint `14cfcd46078581529286eef857916b97040a51e6`; do not repeat startup recovery. Fetch the current `launch_wanx()` source and its checker, inspect only the static-IPv4 failure/errno path identified above, then make one atomic source+test+checker commit if a concrete defect is confirmed. Check Actions against that exact commit SHA; while any run is pending, proceed only with an independent safe task. Re-fetch the branch head before every update and use a non-forced expected-SHA ref update.

## Cross-session execution mandate

Continue the same repository work across conversations. Use one atomic main commit per logical slice: modify source, add regression coverage, run available tests, create all blobs and one Git tree, create one commit, then update main using a non-forced compare-and-swap with the expected parent SHA. Check Actions against the exact new commit. A PENDING run is not a gate on independent work. Before context exhaustion, checkpoint the exact SHA, tests, CI results, unfinished risks, and first next action. Do not ask the user what to do next.
