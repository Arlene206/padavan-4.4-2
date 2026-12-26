## Latest takeover update — 2026-12-25

- Live `main` at this checkpoint: `4f77a3f1bf9922d50d381e8cd8f65e8dd4ce365d`.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify it.
- Recent product-source commits to preserve: `bd829872c630ca4d2313f872586237c04c504a6f` (checked DHCPv6 RA-only lifetime selection) and `79122d9989b383acd3d81ff472e46ac7ed3e9d5e` (do not let ancillary LAN classless-route replay failure reject an already-committed DHCP lease).
- Checker/workflow corrections: `3133a2b59208b78d0286828057dced8f4720b95d` and `7d1b5e467172bdd96e6690ac1a12ecad0685aa93` align the DHCPv6 source checks with `get_lan_dhcp6s_irt_status()` / `prepare_dns_dhcpd()`; `5775d3d317451b53794abeffab6fc0b74225279c` corrects the HTTPD workflow's embedded LAN DHCP callback test contract after the old checker line failed on the expanded ancillary-failure regression coverage.
- The previous HTTPD check on `79122d9...` failed at an embedded workflow assertion, not a compiler or C test; the exact failure was at the DHCP lease input/renewal checker. Treat this as a checker failure until the follow-up SHA's Actions are confirmed, not as a product-source failure.
- Exact Actions snapshot:
  - Exact push checks for 5775d3d: #51887858611 AI handoff documentation contract=completed/success; #51887858550 GitHub Actions Workflow File Size Guard=completed/success; #51887858640 HTTPD Authentication and Security Regression=completed/success
  - Exact push checks for 79122d9: #51887582735 NVRAM transaction boundary audit=completed/success; #51887582729 Process inventory and lifecycle fail-closed regression=completed/success; #51887582833 detect_internet signal lifecycle stability regression=completed/success; #51887582956 Wireless radio state regression=completed/success; #51887582712 Firewall Startup Stability Regression=completed/success; #51887582876 Samba share configuration stability regression=completed/success; #51887582800 WAN DHCP callback state stability regression=completed/success; #51887582669 Process lifecycle inventory - 79122d9989b383acd3d81ff472e46ac7ed3e9d5e=completed/success; #51887582844 LAN bridge and wireless settle wait regression=completed/success; #51887582801 Manual LAN resolver route-failure regression=completed/success; #51887582792 RTL8367C VLAN apply status regression=completed/success; #51887582896 detect_link signal lifecycle stability regression=completed/success; #51887582710 IPv6 service-type checked-read regression=completed/success; #51887582720 AP/router mode checked-consumer regression=completed/success; #51887582854 watchdog signal lifecycle stability regression=completed/success; #51887582888 HTTPD Authentication and Security Regression=completed/failure; #51887582909 WAN route operation status regression=completed/success; #51887582784 DNSMasq lifecycle stability regression=completed/success; #51887582827 Switch CLI ioctl failure-status regression=completed/success; #51887582715 XY-C1 Firmware Validation=completed/success
  - Exact push checks for current main: #51888062771 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #51888062773 802.1x event-loop, descriptor and RADIUS safety=completed/success; #51888062814 MiniUPnP UDP datagram receive framing regression=completed/success; #51888062767 MiniUPnP options parser whitespace and pointer safety=completed/success; #51888062834 AI handoff documentation contract=completed/success; #51888062766 MiniUPnP network and lease text input safety=completed/success; #51888062777 MiniUPnP select descriptor bounds regression=completed/success; #51888062847 MiniUPnP SSDP M-SEARCH header bounds regression=completed/success
  - XY-C1 after LAN DHCP fix: #51887582715 XY-C1 Firmware Validation completed/success; SHA=79122d9989b383acd3d81ff472e46ac7ed3e9d5e
  - XY-C1 after DHCPv6 fix: #51886860512 XY-C1 Firmware Validation completed/success; SHA=bd829872c630ca4d2313f872586237c04c504a6f
  - Earlier HTTPD checker failure on 79122d9: #51887582888 HTTPD Authentication and Security Regression completed/failure; SHA=79122d9989b383acd3d81ff472e46ac7ed3e9d5e
- No local checkout, local C execution, MIPS/TRX build or physical-router verification is available from this session. Only mark firmware L3 complete when the exact-source XY-C1 run's Build, TRX verification and artifact upload all pass. L4 remains unverified absent hardware testing.

## Exact first action for the next GPT

1. Re-fetch live `main`; inspect all push-triggered Actions for exact SHA `5775d3d317451b53794abeffab6fc0b74225279c` and the current documentation head. Confirm the HTTPD auth/security workflow no longer fails at its embedded LAN DHCP callback assertion. Inspect any failed job logs; do not infer PASS from the source commit's earlier run.
2. Confirm the XY-C1 run associated with `79122d9989b383acd3d81ff472e46ac7ed3e9d5e` (`#51887582715`) reached successful Build, TRX verification and artifact upload. The earlier DHCPv6-source build run `#51886860512` is a separate source baseline; do not conflate them.
3. Continue the P1 PID1 lifecycle audit from the actual files in `trunk/user/rc/src` and `trunk/user/rc/src/tests`: inspect session ownership/setsid error handling, PID1 signal-mask and disposition restoration, and synchronous child wait/reap behavior. Focus on a concrete mismatch between the caller and its policy/test; add a regression and source fix only when demonstrated. Do not re-audit completed DHCP, WDS/APCLI/DBDC, firewall/UPnP, or daemon restart slices without new failure evidence.
4. Work on `main` only. Each multi-file change must be one complete Git tree and one commit; update the ref non-forced using the exact fetched parent as `expected_sha`. Preserve the protected backup branch unchanged. Do not claim local tests or firmware/hardware validation not actually performed.


# Cross-session execution mandate

Continue autonomous implementation on `main` only. Startup recovery, branch inventory and protected-backup checks have already been completed. Do not repeat them without drift evidence. Work from the current repository state and implement confirmed defects with regression tests.

For every logical source slice: create all blobs, one complete Git tree and one atomic main commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. Before context exhaustion, complete the safe slice and preserve an accurate handoff. Never create partial per-file commits, force-push, or modify the protected archival branch. Check GitHub Actions for the exact resulting SHA. PENDING checks do not block independent work. Never claim a compile, firmware build, CI result or hardware validation unless it was observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live `main` at this checkpoint: `5775d3d317451b53794abeffab6fc0b74225279c`. Latest product-source commits: `bd829872c630ca4d2313f872586237c04c504a6f` (fail-closed RA/ DHCPv6 preferred lifetime selection) and `79122d9989b383acd3d81ff472e46ac7ed3e9d5e` (keep BusyBox DHCP lease consistent after post-commit LAN route replay failure). Checker/workflow follow-ups: `7760145e2dd7a1228e2f8c7ad644a6b2f69d277a`, `3133a2b59208b78d0286828057dced8f4720b95d`, `7d1b5e467172bdd96e6690ac1a12ecad0685aa93`, and `5775d3d317451b53794abeffab6fc0b74225279c`. Work remains on `main` only. Protected backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (immutable). PR #1 remains closed/unmerged; do not port its divergent historical branch wholesale. Startup recovery and branch inventory are complete; do not repeat without drift evidence.
- Recent main ancestry includes VPN AP/router containment (`af988966a3981d2b54f15550c77bc3fb42ed275e`), HTTPD stopped-state fix (`437b09c2a49ff1d613743c94d9a401d9360c06ae`), storage deferred-event fix (`0b89773d34927f44a0df70358a944aacd8df7110`), DNSMasq rollback fix (`c6b8b7f6e2d322f5dff6b23d1352aa0a6980e21e`), OpenSSH 9.7 DSA compatibility fix (`e1951189d34b40013b3545394861e85f254e676a`), wireless bridge / restart-marker fixes (`1d9868e741acc0395aa999e38d1db17f62ef90d0`, `d258abef46147f522336ab7e23a617b143e26430`), bridge checker follow-up (`6a95049fddfad5857b14b50ffc6732226bc762d3`), and infosvr restart fix (`63a667aa30f4378f6514a4c3c5c70659644dec68`).
- Infosvr: `restart_infosvr_unlocked()` now captures the stop error, scans complete process inventory, and lets confirmed ABSENT govern replacement safety. RUNNING/UNKNOWN remain fail-closed; stop-only mode still returns the original stop error/errno. Commit `63a667aa30f4378f6514a4c3c5c70659644dec68` updated source, policy, GNU89 tests and checker.
- Crond: `restart_crond_unlocked()` now performs a complete `crond` inventory scan after stop. A compensated stop error is diagnostic only when absence is confirmed; RUNNING/UNKNOWN still block replacement and preserve error reporting. STOP_ONLY continues to return the stop result. Source/policy/tests/checker were changed atomically in source commit `1074cdb156569756c35783e5800e3fdaa8657dc9`.
- The first Crond workflow for `1074cdb...` ran the compiled policy regression but failed at a stale checker assertion: it searched for RUNNING/UNKNOWN enum tokens in the caller body although those are enforced by the policy helper and C tests. The checker-only follow-up is on current main `a1001a754092668c6e6ece14d31d81daeb7cd84b`; it now checks the inventory call, policy decision and explicit RUNNING/UNKNOWN regression assertions. Exact current-main Actions: #51878515286 HTTPD Authentication and Security Regression: queued/PENDING.
- Infosvr Actions for source commit `63a667a...`: #51877722933 HTTPD daemon lifecycle stability: completed/success; #51877723136 infosvr packet and signal lifecycle stability regression: completed/success; #51877723039 Process inventory and lifecycle fail-closed regression: completed/cancelled; #51877722904 HTTPD Authentication and Security Regression: completed/cancelled. Crond source commit `1074cdb...`: #51877926226 LLTD daemon lifecycle stability regression: completed/success; #51877926470 Crond daemon lifecycle stability regression: completed/failure; #51877926399 HTTPD daemon lifecycle stability: completed/success; #51877926414 HTTPD Authentication and Security Regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure. Wireless/radio related Actions on the same source line: #51877926285 Wireless restart NVRAM marker failure regression: completed/success; #51877926397 XY-C1 Firmware Validation: in_progress/PENDING; #51877926302 LAN bridge and wireless settle wait regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure. Bridge/LAN validation for `6a95049...`: #51876905580 LAN bridge and wireless settle wait regression: completed/success. Check run conclusions before claiming PASS; pending jobs are not failures.
- The previous Wireless Radio source-checker adjustment replaced stale `return -1;` assumptions with primary-error-preserving rollback returns; the multiline YAML indentation was corrected in descendant `fb25ce8da1d934727860683a48292424d02408b9`. Exact current-main radio workflow status is in the current run list above; do not infer success from the source-only changes.
- DNSMasq focused workflow #51874656586 PASSed on descendant `15c32f7...`. Source-SHA `c6b8b7f...` XY-C1 Build/TRX/artifact, DBDC two-board build and process inventory workflows previously PASSed.
- OpenSSH exact lifecycle workflow #51875855326 PASSed on `81e09b3...`, including nonempty mocked RSA/ED25519 keys and no DSA requirement. The broader optional-app checker test was updated in `b2b8327...`; recheck current-main process-lifecycle workflow before treating that follow-up as fully validated.
- No local checkout, local shell/C tests, full current-main TRX verification, or physical router tests were performed in this session. L4 remains NOT VERIFIED.

## Completed implementation in this session

### 2026-12-26 — Fix DHCPv6 RA lifetime fail-open and LAN DHCP post-commit lease mismatch

#### RA-only / DHCPv6 preferred lifetime — product commit `bd829872c630ca4d2313f872586237c04c504a6f`

- In `prepare_dns_dhcpd()`, RA-only mode previously initialized the preferred lifetime to 600 seconds and used the legacy `is_lan_addr6_static() == 1` predicate to select 1800 seconds. A checked NVRAM read failure returned -1 and silently fell through to the dynamic 600-second configuration, allowing a different DNSMasq configuration to publish instead of failing closed.
- The preflight now obtains `get_lan_dhcp6s_irt_status()` for every enabled RA/DHCPv6 path before staging any generated files; RA-only mode consumes that checked result directly. `rc_lan_addr6_lifetime_status()` rejects unknown/error selectors without changing the output lifetime and preserves the 600/1800 policy for verified dynamic/static modes.
- Added GNU89 policy regression cases for EIO, invalid selector states, NULL output and exact dynamic/static lifetimes. The workflow source contract verifies preflight ordering and that the RA-only configuration does not call the legacy unchecked wrapper.

#### LAN DHCP BOUND/RENEW post-commit retry — product commit `79122d9989b383acd3d81ff472e46ac7ed3e9d5e`

- `udhcpc_lan_bound()` had already applied the new address and atomically published the ten-key lease tuple before replaying its DHCP classless-route manifest. If the idempotent route replay failed, it returned the route error even though the new lease was already committed. BusyBox treats callback failure as an unaccepted ACK and retains its previous in-memory lease, leaving it inconsistent with kernel/NVRAM state.
- The callback now logs the incomplete route replay and continues independent hostname, watchdog/monitor, IAPP and networkmap work, returning success for the already-committed lease. A later BOUND/RENEW replays the persisted manifest and retries missing routes.
- Extended the LAN DHCP callback policy regression with route-replay errors including ENETUNREACH/EHOSTUNREACH, and strengthened `scripts/check_lan_dhcp_deconfig.py` to verify the failure is nonfatal only after commit and that independent follow-up notifications still run.

#### Checker alignment

- `7760145e...` corrected the RA-only assertion extraction; `3133a2b...` and `7d1b5e...` aligned IPv6/WAN-route source checks with the statusful IRT helper and its actual `prepare_dns_dhcpd()` caller.
- The DHCP ancillary error list changed in the LAN test; HTTPD's embedded DHCP regression still asserted the old single-line initializer. Commit `5775d3d...` updates that workflow contract to check the extended route-error list. This was a checker-only failure; the corrected exact-head HTTPD run passed.
- No local shell/C compile was available. The focused C binaries and integration/source checks below were executed by GitHub Actions; no physical-router L4 test is claimed.


### 2026-12-25 — Restart gates use confirmed process absence

#### Infosvr restart — `63a667aa30f4378f6514a4c3c5c70659644dec68`

- The previous gate required `stop_infosvr_unlocked()` to return zero even after `process_inventory_scan("infosvr")` could prove the daemon ABSENT. A compensated stop/signal error could therefore strand infosvr offline.
- The decision helper now treats the complete ABSENT inventory as the restart authority. RUNNING and UNKNOWN stay fail-closed. The caller preserves stop status/errno for disabled STOP_ONLY requests and when absence is not confirmed; for an enabled restart, a nonzero stop result is logged and the replacement proceeds only after confirmed absence.
- Updated `services.c`, `infosvr_daemon_policy.h`, GNU89 policy tests and `check_infosvr_lifecycle.py` in one atomic tree/commit. CI status at checkpoint: #51877722933 HTTPD daemon lifecycle stability: completed/success; #51877723136 infosvr packet and signal lifecycle stability regression: completed/success; #51877723039 Process inventory and lifecycle fail-closed regression: completed/cancelled; #51877722904 HTTPD Authentication and Security Regression: completed/cancelled.

#### Crond restart — `1074cdb156569756c35783e5800e3fdaa8657dc9`

- Mirrored the same safety rule where appropriate: `stop_crond_unlocked()` is followed by `crond_process_presence()`. A confirmed ABSENT state permits restart despite a compensated stop-command error; RUNNING/UNKNOWN prevent replacement. STOP_ONLY still surfaces the stop status and errno.
- Updated the caller, `crond_daemon_policy.h`, regression cases (including RUNNING, UNKNOWN and invalid enum state) and `check_crond_lifecycle.py`. Compiled tests ran in the first workflow, which then exposed a checker-only mistake: it looked for enum tokens in the caller body. The current-main follow-up `a1001a754092668c6e6ece14d31d81daeb7cd84b` checks the actual policy and explicit C test assertions. CI at checkpoint: #51877926226 LLTD daemon lifecycle stability regression: completed/success; #51877926470 Crond daemon lifecycle stability regression: completed/failure; #51877926399 HTTPD daemon lifecycle stability: completed/success; #51877926414 HTTPD Authentication and Security Regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure.
- No local build/test was run. Do not equate the first source workflow's checker failure with a product-code failure, but do not mark the follow-up validated until exact current-main Actions PASS.

#### Wireless / bridge checker stabilization

- The Wi-Fi restart-marker rollback contract now returns the original restart failure after post-marker cleanup and preserves cleanup error reporting. The workflow source checker was updated to expect `wireless_restart_rollback_status(restart_status, -1)`; YAML indentation in those multiline assertions was corrected in descendant `fb25ce8...`.
- Bridge wait-checker follow-up `6a95049...` was aligned with the actual implementation: the shared operation status is checked once, and the two radio settle waits each use their own local status. CI at checkpoint: wireless #51877926285 Wireless restart NVRAM marker failure regression: completed/success; #51877926397 XY-C1 Firmware Validation: in_progress/PENDING; #51877926302 LAN bridge and wireless settle wait regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure; bridge #51876905580 LAN bridge and wireless settle wait regression: completed/success.
- Firmware build/TRX and physical-device results are not claimed unless the exact production SHA reports all required checks PASS.


### 2026-12-26 — OpenSSH 9.7 host-key generation compatibility

#### DSA no longer blocks first boot — `e1951189d34b40013b3545394861e85f254e676a`

- Verified against the bundled OpenSSH 9.7p1 upstream source: `ssh-keygen -A` generates RSA, ECDSA when ECC is enabled, and ED25519; it does not generate DSA.
- `trunk/user/openssh/sshd.sh` previously advertised and required `ssh_host_dsa_key`. On a fresh device, `ssh-keygen -A` therefore could succeed while the subsequent required-key validation still failed, preventing SSH startup.
- Removed DSA from active `HostKey` configuration, validation and the missing-key trigger. RSA and ED25519 remain required. The old-storage migration loop still preserves a legacy DSA file for compatibility; it is no longer configured or required.
- Added `trunk/user/scripts/tests/sshd_host_key_persistence.sh`, which invokes the real startup script with test doubles whose `ssh-keygen -A` creates RSA/ECDSA/ED25519 but no DSA. It verifies SSH starts, modern HostKey directives exist, and no DSA key is created or configured. Added it to both SSH workflow path filters and the workflow run steps.
- First exact SSH run #51875758124 exposed empty fixture files in the new test, not a product defect. The fixtures were made nonempty in `81e09b36a8ee96d1322aa32d61a35f2384823288`; exact SSH workflow #51875855326 on that commit PASSed all steps.
- The broader `check_optional_app_start_status.py` still modeled DSA as a required host key. Commit `b2b83276cf775f61b9c6cd44cdb06692ab4f4caf` moved symlink/hardlink and incomplete-generation cases to ED25519 and added assertions that DSA is not generated/configured. Exact process workflow #51876131550 on that SHA was IN_PROGRESS at last poll.
- No local tests or router validation were performed. The source/host-key behavior was exercised by GitHub Actions; firmware Build/TRX/artifact on exact current main remains unverified.


### 2026-12-26 current implementation checkpoint

#### DNSMasq failed-start rollback recovery — `c6b8b7f6e2d322f5dff6b23d1352aa0a6980e21e`

- Confirmed rollback bug in `dnsmasq_rollback_failed_start()`: when the previous DNSMasq daemon had been running, a failed replacement was stopped, the complete inventory confirmed `PROCESS_PRESENCE_ABSENT`, and the old generated DNS/ARP state restored successfully, a nonzero stop-command status still entered an `else if` branch that suppressed relaunch of the known-good previous daemon. This could leave DNS/DHCP unavailable even though rollback had proved the daemon absent and restored the previous generation.
- Decoupled the diagnostic stop status from the recovery decision. The command failure is still logged, but previous-daemon restoration now depends on the saved `was_running` state, confirmed final ABSENT inventory, and successful generated-state restoration. The original replacement-start status/errno remain authoritative.
- Updated `dnsmasq_failed_start_should_restore_previous_daemon()`, its GNU89 policy test (including RUNNING/UNKNOWN/invalid states and failed generated-state restoration), and `scripts/check_dnsmasq_start_rollback.py` to require the independent diagnostic branch, decision ordering and absence of stop-status gating.
- First exact DNSMasq workflow #51874554948 on `c6b8b7f...` executed all compiled policy regressions successfully, then failed the Python source contract because the new signature assertion searched for a function declaration inside the extracted body. Checker-only correction `15c32f7...` moved signature validation to the compact full header while retaining body checks. Exact DNSMasq run #51874656586 on `15c32f7...` PASSed all workflow steps.
- No local tests were run; the focused C regression and Python contract were executed by Actions. The source fix is on current main via the descendant chain. The current main XY-C1 and USB-storage workflows are still pending; no L3/L4 claim.


### 2026-12-25 current implementation checkpoint

#### HTTPD failed-start rollback state — `437b09c2a49ff1d613743c94d9a401d9360c06ae`

- Confirmed defect: `start_httpd_locked()` publishes the running flag before its final firewall reconciliation. If a later startup step failed and rollback proved the daemon ABSENT, recovery preserved only the primary start error and did not clear the optimistic `httpd_started=1` NVRAM state.
- Added `httpd_failed_start_publish_stopped_state()`, which permits publishing stopped state only when the post-rollback process inventory confirms `PROCESS_PRESENCE_ABSENT`. Recovery now writes `httpd_started=0` in that case, while RUNNING/UNKNOWN/invalid observations keep the fail-closed running publication. Existing primary failure status/errno remains authoritative.
- Added policy coverage for ABSENT/RUNNING/UNKNOWN/invalid observations and extended the HTTPD source contract to verify rollback → confirmed-absence decision → stopped-state write ordering.
- Exact run #51873643702 on this SHA: PASS, including the daemon policy C regression and HTTPD lifecycle integration/path-filter checker. This exact PASS is for SHA `437b...`, not a blanket CI result for newer main.

#### Storage deferred event marker exact-string semantics — `0b89773d34927f44a0df70358a944aacd8df7110`

- Confirmed inconsistency: with `USE_STORAGE`, `usb_hotplug_ms` and `usb_opt_start` were read through integer parsing, so non-canonical strings such as `01` could be treated as enabled. The no-`USE_STORAGE` branch already used `storage_service_enable_value_status()`, whose contract explicitly preserves exact `nvram_match(key, "1")` semantics.
- Both deferred-start paths now use `storage_service_enabled_status()` for those two markers. Backend read errors still fail closed and retain the retry/alarm path; canonical `"1"` is enabled, while other stored strings remain disabled, matching the established helper policy.
- The existing `storage_service_enable_policy.c` test covers exact-string behavior including `"01"`; the storage workflow source contract now requires both `try_start_stor_apps()` and `on_deferred_hotplug_dev()` to use the helper. Exact-SHA Actions are pending/in progress as listed below. No local execution is claimed.

#### Repository tree recovery

- The incomplete-tree intermediate commit and its repair are recorded in the current-state section above. No force update was used; the current main and protected backup refs were checked after the repair and again before this documentation update.


### Ralink IAPP lock creation and existing-lock metadata

- PID1 umask 0000 originally made the IAPP lock directory world-writable; creation now scopes umask 077. Existing directory/PID metadata checks require current-UID ownership, 0700 directory, one-link 0600 PID file.
- Regression, source contract and fixture issues were corrected through `53a950dabcfcfe8a26daf97f65535e7eb97cee2d`; exact IAPP workflow `51870391258` passed every shell, Python, sanitizer and optional MIPS compile step.

### Relocate IAPP lifecycle lock beneath sticky /var/lock — active commit

- Mode-0700 child directory under non-sticky `/var/run` could still be unlinked/replaced by an unprivileged user via its writable parent.
- Default path is now `/var/lock/ralinkiappd/lifecycle.lock`. PID1 creates `/var/lock` mode 1777 and a root-owned `/var/lock/ralinkiappd` mode 0700 before `mdev -s` coldplug; boot-policy regression, source contract and both IAPP/XY-C1 workflows enforce this.
- Exact-head IAPP and XY-C1 Actions are pending. No local tests or new-SHA L3 claim.
### Ralink IAPP lifecycle lock creation mode — `9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b`

- PID1 invokes `/usr/bin/iappd.sh restart` with umask 0000. Lock directory creation is scoped to umask 077, producing a 0700 directory and 0600 owner file.
- Exact IAPP workflow `51869591822` PASSed lifecycle shell tests, Python contract, GNU89 sanitizer policy test, host compile and MIPS optional-branch compile.

### Validate metadata of pre-existing Ralink IAPP lifecycle locks — source regression PASS, source checker fix in flight

- Production hardening in `74b8341225e759e3fa2d6121e0c84d139c88a73f` requires current-UID ownership and exact mode 0700 for the lock directory, plus current-UID ownership, one hard link and exact mode 0600 for the PID file.
- `74b834` first failed because an unsafe-lock test called the helper before it was sourced. The fixture was moved to the final helper-source scope and the held-lock PID changed to `$$` in `e4e979ac2a5207f24ccfdd0861cbe4e3f6f4b072`.
- On `e4e979`, IAPP shell lifecycle regression PASSed all new cases; Python checker failed only because its expected test-token quotes did not match the literal test paths. This commit removes those needless quote assumptions. Await a new exact-head run.
### Ralink IAPP lifecycle lock creation mode — `9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b`

- PID1 launches `/usr/bin/iappd.sh restart` with `umask(0000)`. The lifecycle lock directory is now created in a subshell under umask 077, yielding mode 0700 while the owner PID record remains 0600.
- Exact IAPP workflow `51869591822` PASSed all shell lifecycle, Python source contract, sanitizer policy, host compile and XY-C1 MIPS optional-branch compile steps.

### Validate metadata of pre-existing Ralink IAPP lifecycle locks — in flight

- Existing locks may outlive firmware upgrades. The previous logic checked only symlink/type and PID syntax, so a pre-fix mode-0777 directory or a group/world-accessible/hard-linked PID file could still undermine lock exclusion.
- Production hardening in `74b8341225e759e3fa2d6121e0c84d139c88a73f` requires current-UID ownership and exact 0700 for the directory, plus current-UID ownership, single link and exact 0600 for the PID file.
- `74b834` IAPP workflow `51869969724` failed at test setup because the new insecure-directory case was before its helper function source. The follow-up checker quote correction (`e8400cf7a84ecfac58f30343f8a584c00b481756`) and fixture scope/PID correction (`e4e979ac2a5207f24ccfdd0861cbe4e3f6f4b072`) are now on main. Awaiting exact-head `51870195706` to validate all regressions.

### CA trust-store directory creation under PID 1 umask — 51fd4dc99dbe4d2be872ef9bf97fc80ffa84edd2

- init_main_loop() sets umask(0000) before init_router() synchronously executes /usr/bin/copyscripts.sh. On fresh rootfs, the old bare mkdir created /etc/ssl and /etc/ssl/certs as 0777, then CA bootstrap rejected them.
- copyscripts.sh now scopes umask 022 to trusted-child mkdir; the caller mask is unchanged. copyscripts_ca_status.sh installs to a fresh path under umask 0000 and asserts both directories are 0755. AliDDNS exact run 51869151971 PASSed the full shell regression and source checker, including this case.

### Ralink IAPP lifecycle lock directory private-mode fix — in flight

- start_services_once() launches /usr/bin/iappd.sh restart from PID 1. Since PID 1 uses umask(0000), iappd_lifecycle_lock_acquire() created the transaction lock directory with mode 0777 using bare mkdir. The owner file itself is created under umask 077, but the writable directory permits unlink/replace of that file by local users and defeats lifecycle serialization.
- The active source slice changes lock-directory creation to (umask 077; mkdir ...); its lifecycle regression acquires the lock inside a umask 0000 subshell and asserts mode 0700 for the directory and 0600 for the owner file. The IAPP workflow already watches the implementation, test and checker. Local tests were not run here; exact-head Actions are required.

### OpenVPN argv2 role-contract exact-head validation

- Checker-only atomic main commit `5fb74001d23ea6c5e1dd101a6d5e6c348afa6dd7` corrected the OpenVPN PID-file authority workflow to assert the policy-level `process_identity_argv2_matches` call and the shared inventory header hash implementation.
- All 11 exact `push` Actions for that SHA completed SUCCESS, including OpenVPN PID-file authority `51868587239`, AI handoff docs `51868587298`, and workflow-size guard `51868587286`. The production OpenVPN source was unchanged by this validation correction.

### CA trust-store directory creation under PID 1 umask — main `51fd4dc99dbe4d2be872ef9bf97fc80ffa84edd2`

- `init_main_loop()` calls `umask(0000)` before `init_router()` synchronously executes `/usr/bin/copyscripts.sh`. On a fresh rootfs, the CA bootstrap creates `/etc/ssl` and `/etc/ssl/certs` through `ensure_trusted_child_directory()`. Bare `mkdir` inherited the zero umask and created 0777 directories, which the installer correctly rejected.
- Trusted-child creation now runs `(umask 022; mkdir ...)`, preserving the caller mask while making new directory modes 0755. `copyscripts_ca_status.sh` installs to a fresh target inside `umask 0000` and asserts both directory modes. `check_aliddns_api_transport.py` requires the new source implementation and regression.
- The existing AliDDNS API transport workflow already watches all changed paths. Exact-head runs were QUEUED at the last poll; no local test run or CI PASS is claimed. No firmware L3 or physical-router L4 claim.

### Handoff document single-copy repair

- Restored the handoff content from its pre-slice parent and reapplied the current checkpoint with position-based section insertion. This removes an accidental duplicate of the historical handoff body introduced while writing the previous commit; no production source or tests changed.

### MiniUPnP late-daemon rollback grace — main `2a4546749447f2baaf793811d35c81627da56f22`

- Found the same detached-launch race after the DNSMasq sibling fix: MiniUPnP's failed-start path performed one stop and one immediate process scan after its bounded launcher confirmation. The main commit now routes cleanup through the shared three-pass grace helper while holding the MiniUPnP lifecycle lock; it stops late children and does not treat UNKNOWN as stable absence.
- The exact MiniUPnP lifecycle workflow run #51856030244 was IN_PROGRESS at the last poll. The other workflows on this exact parent SHA were also still starting/running; do not call this change CI-verified yet.


### DNSMasq late-daemon rollback grace window

- Confirmed a lifecycle gap in both failed start_dns_dhcpd() and failed restart_dhcpd(): the launcher-success probe waited for a bounded interval, then rollback issued one DNSMasq stop followed by one immediate process inventory. A daemon child that became visible just after that single ABSENT observation could still be using the replacement configuration while rollback restored the previous generated files and static-ARP set.
- services_ex.c now routes failed-start cleanup through the existing detached_daemon_start_rollback_with_grace_ops() policy. It performs the original full DNSMasq stop, then three one-second process-presence checks; if a late child appears, it repeats the serialized DNSMasq stop. Configuration and ARP rollback remain blocked unless the complete grace window proves ABSENT. An UNKNOWN observation or failed grace wait remains fail-closed, and the launch failure status/errno remains primary.
- The DNSMasq lifecycle workflow now compiles and runs the shared late-daemon rollback policy regression under GNU89, -Werror, ASan and UBSan, and the source-contract checker verifies all DNSMasq callback wiring and exact push/PR path filters.
- Parent main SHA: 78c2a8af9d5e088a7d772a606a05df7b33b5cef9. The source, regression integration, workflow, development log and handoff are in one atomic main commit. Its resulting SHA must be taken from the live main ref after the commit; no self-referential hash is guessed.
- At commit creation, Actions for this exact resulting SHA are PENDING. No XY-C1 L3 firmware or physical-router L4 validation is claimed.


### Main AP bridge-attach rollback

- Source/test/workflow commit: `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559` — `fix(wifi): roll back AP when bridge attach fails`.
- Workflow contract correction: `4ca1d84ebe6a596a2d68d7955be37650c65460ea` — `test(wifi): read radio policy in AP rollback contract`.
- Confirmed defect: the 5 GHz and non-MII 2.4 GHz normal AP startup paths could raise the main AP VIF, fail to attach it to `br0`, report startup failure, and leave that VIF administratively up outside the LAN bridge.
- `wireless_bridge_membership_record()` now returns its checked status. Both normal AP startup paths gate subsequent work on the main VIF attach result and immediately compensate on failure.
- The compensation uses `wireless_stop_interface()`: the interface-down request must be confirmed before the bridge detach is attempted. The original bridge-attach error remains the primary result; rollback failure is separately logged.
- RT3352 MII startup already has its own `start_inic_mii()` fail/rollback path and was not changed.
- Added `wireless_radio_bridge_attach_failure_rollback()` policy and `test_main_ap_bridge_attach_failure_rolls_back_interface()` regression coverage for the success no-op, preservation of the attach error, successful compensation, and compensation failure.
- Extended the Wireless radio state workflow source contract to require the ordered 5 GHz and 2.4 GHz rollback paths and the interface-down-before-detach helper.

### Wireless restart stop-failure and startup rollback recovery

- Source slice A: `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41` — `fix(wifi): shut down partial stop-failure restores`. A failed stop can leave an arbitrary subset of AP/WDS/APCLI interfaces down. The old rollback restored interfaces sequentially but could leave a partially reactivated band running when one restoration failed. The new `wireless_restart_restore_after_stop_failure()` policy compensates by shutting the whole band down again; if that cleanup also fails, it invokes the explicit guest-isolation fail-closed path. All affected 2.4/5 GHz and DBDC peer rollback callers use the wrapper.
- Source slice B: `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` — `fix(wifi): retry full shutdown after startup failure`. Startup rollback previously attempted a full-band stop only once after an AP/WDS/APCLI or authenticator startup error. If it failed, a non-guest interface could remain active while the caller only applied guest-specific fail-closed handling. `wireless_restart_stop_band_with_retry()` now retries the full-band stop once and reports success only when the retry confirms shutdown; if both attempts fail, the first failure remains the returned status and the existing fail-closed path remains active.
- Tests: `wireless_restart_policy.h` adds the restore/stop/fail-closed and first-stop/retry status policies; `tests/wireless_restart_policy.c` covers successful restoration, failed restore with confirmed full stop, failed full stop escalation, invalid callback tables, retry success, and retry failure with first-error preservation.
- Workflow follow-ups corrected only stale source-contract expectations after the implementation changed the cleanup call sites: `ad095fd737f8821c33055ca05f0cefde27ae4660`, `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3`, `2a523823f7756a89e887279f385b827c94009fa1`, and `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7`. No production source was changed by these contract-only descendants.

### 2026-12-25 additional implementation slices

### PID 1 retry-alarm fallback signal responsiveness

- Production defect fixed in `4103d762527d82d648ba0a5b9f5c464f05481749`: when getitimer/setitimer failed, PID 1 fell back to nanosleep while its queued-work wait mask still blocked SIGTERM/SIGQUIT, SIGUSR1, SIGALRM and SIGCHLD. Shutdown, notification dispatch and child reaping could therefore be delayed until the full retry interval expired.
- Fallback polling now temporarily restores PID 1's original signal mask, checks queued work before sleeping, uses at-most-one-second slices, subtracts actual elapsed time (including fractional EINTR remainders), and reblocks the queued-work mask before returning to the main loop.
- Added GNU89 policy regressions for mask restore/reblock semantics, critical signal unblocking, mask-operation failures, bounded poll slices and fractional deadline advancement. The PID 1 workflow's compile/run step passed on `4103d76` under ASan/UBSan.
- The first exact PID 1 workflow #51854167173 failed at the Python source contract only: a stale assertion still required `pid1_signal_alarm_fallback_update_remaining` in init.c. The C test had already passed. Checker-only atomic follow-up `6586cb30309061fbfe68a2947b49c7a4113af2a8` updated the assertion to the elapsed-slice advancement helper; exact PID 1 run #51854284775 PASS and exact HTTPD security run #51854284833 PASS.
- At this checkpoint, unrelated checks on source SHA `4103d76` passed: USB storage #51854167169, NVRAM transaction audit #51854167146, PID 1 mdev #51854167256, PID 1 notification queue #51854167239, DNSMasq #51854167245, DNS Forwarder #51854167154, AP/router mode #51854167171, timezone NVRAM #51854167184, HTTPD #51854167237, Process lifecycle inventory #51854167232 and Process inventory/fail-closed #51854167217. XY-C1 firmware #51854167234 remains in progress at the Build XY-C1 step; TRX verification and artifact upload are still pending. Firmware L3 and physical-router L4 are not claimed.


- `66e834069ded19d6c40c9eada905577155d82d98` exports the existing full-band wireless stop-retry helper and applies it to both 5GHz and 2.4GHz 802.1X startup rollback paths in `start_services_once()`. Boot rollback therefore receives the same retry behavior already used by `restart_wifi_wl/rt()`; one successful retry confirms shutdown, while two failed stops preserve the first cleanup error and retain the existing fatal-startup gate. The public prototype is in `rc.h`.
- `wireless_restart_policy.c` now composes the retry status with `wireless_auth_start_rollback_status()` in regression coverage, including retry-success, retry-failure, and authenticator-stop-error priority. `.github/workflows/wireless-restart-marker.yml` watches `services.c` and `rc.h` and checks the boot call sites. A workflow-only follow-up corrected the checker to match the exported function signature.
- WAN6 reset test coverage was extended for transaction-begin failure (no field reads or close call; output remains zeroed) and native DHCPv6 manual DNS in the unified reset snapshot. The runtime reset snapshot still reads service mode, 6rd mode, DNS mode, address fields, relay data and resolver tuple within a single checked NVRAM generation.
- Earlier completed source slices remain: wireless stop-failure compensation `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41`; wireless startup full-band retry `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e`; PID1 synchronous shell wait pacing/tracking `c51cb5a91eae1b632ae8176b38e902b010ec4b0b` and `81a2eabb094eb7df75324cc14433c2e9c5739dfd`; WAN6 DNS mode+tuple snapshot `4d41563b1469b55b69bc5c88607228e4fb8cac9b`; and unified WAN6 reset snapshot `7309ec718adb659b7a2e66b126598e4b91bc1a2c`.



## Active task

### Current source state — main `5775d3d317451b53794abeffab6fc0b74225279c`

- The current product-source slice is complete: RA-only/DHCPv6 preferred lifetime now fails closed on an unreadable static/dynamic selector; LAN DHCP BOUND/RENEW no longer returns failure after its new lease tuple has already been committed when only the idempotent classless-route replay failed.
- Do not undo the LAN callback behavior by reintroducing a nonzero post-commit route return. The persisted `lanv_routes*` tuple is replayed on each subsequent BOUND/RENEW; source checker and GNU89 callback policy test explicitly pin this retry contract.
- Do not use `is_lan_addr6_static()` in the DNSMasq RA-only publication path; the checked `get_lan_dhcp6s_irt_status()` snapshot must complete before any staging/publication. Keep the 600-second dynamic and 1800-second static values only for verified selector states.
- The HTTPD checker follow-up `5775d3d...` changes no product C input; product source under test remains exactly `79122d9...`. No local checkout or local tests were available.

## Exact-SHA verification

### Product-source SHA `79122d9989b383acd3d81ff472e46ac7ed3e9d5e`

- WAN DHCP callback state stability #51887582800: completed/SUCCESS. All 35 workflow steps passed, including the GNU89/ASan/UBSan LAN DHCP callback policy regression and `scripts/check_lan_dhcp_deconfig.py`.
- LAN bridge/wireless settle waits #51887582844: completed/SUCCESS.
- WAN route operation status #51887582909: completed/SUCCESS, including all route and IPv6 policy binaries and the updated DHCPv6 RA lifetime source contract.
- IPv6 service-type checked-read #51887582710: completed/SUCCESS.
- DNSMasq lifecycle #51887582784, Firewall Startup #51887582712, AP/router mode #51887582720, manual LAN resolver route-failure #51887582801, watchdog signal lifecycle #51887582854, detect_link #51887582896, detect_internet #51887582833, Samba #51887582876, Wireless radio #51887582956, RTL8367 VLAN #51887582792 and Switch CLI ioctl #51887582827: all completed/SUCCESS.
- NVRAM transaction boundary audit #51887582735: completed/SUCCESS. Process lifecycle inventory #51887582669 and process inventory fail-closed regression #51887582729: completed/SUCCESS.
- XY-C1 firmware validation #51887582715: IN_PROGRESS at Build XY-C1; TRX verification and artifact upload are still pending. This run is on the exact product-source SHA `79122d9...`; the later `5775d3d...` changes only an HTTPD workflow assertion and does not change firmware inputs. Do not claim firmware L3 until Build, TRX verification and artifact upload all succeed.

### Workflow/checker follow-up SHA `5775d3d317451b53794abeffab6fc0b74225279c`

- Its parent `79122d9...` HTTPD Authentication and Security run #51887582888 failed only because the embedded DHCP source checker expected the old one-line `ancillary_failures[]` initializer after the callback test added ENETUNREACH/EHOSTUNREACH. The focused LAN DHCP callback binary and its own integration checker passed in the same source run.
- Updated `.github/workflows/httpd-security.yml` to assert the new array declaration and both added route errors. Exact corrected HTTPD run #51887858640: completed/SUCCESS.
- AI handoff documentation contract #51887858611 and GitHub Actions workflow-size guard #51887858550: completed/SUCCESS.
- Earlier checker-only follow-ups are validated on descendant exact heads: WAN route #51887195690 and IPv6 service-type #51887053510 completed/SUCCESS after the first RA-lifetime source-check expectations were aligned.

## Verification boundary

- The production-source wireless rollback slice `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` has exact DBDC (MT7615 + MT7915) and XY-C1 cross-build/TRX/artifact PASS records listed above. These firmware results do not apply to later production changes.
- The PID1 and previous wireless restart regression PASS records are exact-run references, not proof that the newest boot-startup retry commit has completed CI.
- The WAN6 reset source has transaction-generation, partial-read, close-failure, begin-failure, and native DHCPv6 manual DNS regression cases. The latest test commit Actions must be checked before marking this slice complete.
- Do not claim a firmware build for the newest boot rollback changes until the exact latest SHA has a successful production build job. No physical router validation was performed; L4 remains NOT VERIFIED.

## Production firmware and hardware evidence

- IPTV bridge-preflight production fix is `d957446ed3c2304c0b473d81758d887ab48386e7`. XY-C1 validation run `51837250359` completed SUCCESS with Build, TRX verification and artifact upload all successful. Artifact `17869146140` is 13,030,210 bytes.
- Previous confirmed L3 baseline on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 Build/TRX/upload passed in run `51831220389`, artifact `17865658984` (13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`). The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Physical-router L4 validation remains NOT VERIFIED. The GitHub Actions policy tests and build jobs are not a substitute for a physical-router test.

## Exact first action for the next GPT

1. Poll XY-C1 firmware run `#51887582715` on product-source SHA `79122d9989b383acd3d81ff472e46ac7ed3e9d5e`. At the last observed poll, `Build XY-C1` was IN_PROGRESS (step 56); TRX verification and artifact upload were pending. Record the actual final build, TRX and artifact results. If it fails, inspect the failing job log and repair the cause before claiming L3.
2. Do not wait idly on that build. Continue with a distinct, still-open P1 caller-backed source issue from `REFACTOR_ROADMAP.md`; do not reopen the two closed DHCP slices above, or repeat the completed startup/branch recovery audit, without new failure evidence.
3. Keep all work on `main`. Fetch its live head before every write; create all changed blobs, one complete Git tree and one atomic commit; then update `main` with `force=false` and `expected_sha` equal to the commit parent. Reconcile any head movement rather than overwriting it.
4. Preserve `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not create branches or PRs and never force-push.
5. Local shell/C testing and physical-router validation were unavailable. Record GitHub Actions results only for the exact SHAs and keep physical-router L4 as NOT VERIFIED.

## Mandatory handoff checkpoint

At every future handoff, inspect the live repository state and compare it with this file. The checkpoint is mandatory; a document edit is conditional. If the next action and all checkpoint facts remain accurate, do not create a documentation-only commit.


Protected backup branch HEAD: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify this branch.
