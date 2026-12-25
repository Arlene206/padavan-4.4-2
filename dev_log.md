## 2026-12-25 — Correct FRP checker after PID1 watchdog transition

- Exact-head FRP lifecycle run `51803368482` on `2d063359e4533270fb2485296ed2e4d0c22ca76e` passed all shell syntax, asynchronous startup, FRP watchdog notification, selective FRPS stop, NVRAM-independent containment, procfs identity and lock regressions. It failed only in `scripts/check_frp_lifecycle.py`: the watchdog order assertion still searched for the removed `frp_start` call, and the final regression marker list still expected the old `expect_check_start` helper.
- Updated those source-contract markers to require `frp_notify_pid1`, the new notification-based test helper, and added `trunk/user/rc/Makefile` to the path-filter coverage for the installed `notify_frp` symlink. No production code changed. Re-run FRP/Firewall/Process/XY-C1 Actions on the new SHA.

## 2026-12-25 — Gate wildcard FRPS listeners through PID1 firewall authorization

- FRP's generated server configuration publishes wildcard `bind_port`, dashboard and HTTP vhost listeners. Its watchdog, boot autostart and firmware-update rollback could start FRPS directly, bypassing the protected-listener policy used by other LAN-facing services.
- Added `/sbin/notify_frp` as a fixed rc applet that queues the existing PID1 `RCN_RESTART_FRP` path. Watchdog and autostart enqueue instead of launching; firmware rollback calls the checked C start wrapper. FRPS start/restart require a checked `frps_enable` selector and protected-listener authorization; selector-read or authorization failure triggers a role-scoped stop.
- Runtime firewall revocation stops FRPS under the existing lifecycle lock without depending on NVRAM or terminating outbound FRPC. Exact process identity preflight and verified TERM-to-KILL escalation are retained. Added shell/source-contract regressions for PID1 notification errors, role isolation and UNKNOWN procfs state. Exact-head Actions are pending; no production firmware build or hardware test is claimed.

## 2026-12-25 — Update UDPXY detached-start checker after firewall gate

- Exact-head WAN route run `51802262177` on `10fa460b5d17e1c00da24cded733fd3e936fcb07` failed only in its shared detached-daemon readiness stage: `scripts/check_udpxy_startup.py` still expected the pre-gate local declaration without `listener_status`. The Process lifecycle run `51802262097` and Firewall Startup Stability run `51802262228` both passed on the same SHA, including the new SmartDNS/UDPXY/XUPnPD paths.
- Updated the UDPXY checker to require the new `listener_status` local. Its existing ordered assertion already checks disabled → protected-listener firewall gate → interface validation → process inventory. This was a stale source contract, not a runtime or compiler failure; the WAN workflow must rerun on the new SHA.

## 2026-12-25 — Fail closed for wildcard SmartDNS listeners

- The generated SmartDNS configuration binds its primary UDP listener to `:$sdns_port` (all IPv4 interfaces), or `[::]:$sdns_port` when IPv6 server mode is enabled; TCP listeners use the same wildcard forms. The optional secondary server also defaults to an empty address, producing `bind :$sdnse_port`, with optional `[::]` dual-stack listening. SmartDNS documentation confirms `:port` listens on IPv4 and `[::]:port` listens on IPv4/IPv6; restricting a listener to one interface requires an explicit `@device`. citeturn178410search0turn178410search1
- Added the shared `services_protected_listener_start_status("SmartDNS")` check to both checked boot-start and runtime-restart paths. Disabled SmartDNS may still run its shell restart handler to clean up stale state; enabled SmartDNS cannot bypass firewall authorization. Added `stop_smartdns` to runtime protected-listener revocation under `APP_SMARTDNS`, so a failed firewall refresh also requests shutdown of an already-running instance.
- Extended the dedicated SmartDNS lifecycle checker to pin wildcard bind configuration, checked enabled-mode ordering, both startup gates, and runtime stop registration. The Process Lifecycle workflow already runs this checker and includes `services.c` in its path filters. No local build/test is claimed because a local checkout remains unavailable; exact-head Actions validation is required.

## 2026-12-25 — Update shared RC integration contract for protected IPTV listeners

- Exact Process lifecycle run `51800921949` on `ed27edc0836dad4f1bf8e6db5bb681a8eb8aeb0b` passed the earlier lifecycle regressions, including the IPTV-specific stages, then failed in `scripts/check_process_lifecycle_integration.py` because its UDPXY source contract still required the pre-gate local declaration `int port = 0, port_status, port_enabled, interface_status;`.
- Updated the integration contract to require the new `listener_status` local and assert disabled → protected-listener authorization → interface snapshot → proc inventory ordering for UDPXY. Added the analogous disabled → XUPnPD authorization → LAN snapshot → proc inventory ordering check. The failure was a stale source assertion, not a C compile or runtime regression; exact-head Process lifecycle, Firewall Startup Stability, XUPnPD storage, and XY-C1 validation are still required after this checker update.
- The exact-head Firewall Startup Stability run `51800922380` passed; XUPnPD trusted storage run `51800921794` passed. XY-C1 firmware validation remained in progress at handoff.

## 2026-12-25 — Gate wildcard IPTV HTTP listeners on verified firewall state

- Security review found that `start_udpxy_locked()` launches UDPXY without an explicit listen address. UDPXY documents `-a` as the listen-address option and defaults it to `IPv4_ALL`, so an enabled proxy can bind a wildcard HTTP listener while router firewall startup is failed or unverified. XUPnPD also publishes an HTTP port without a matching protected-listener authorization check.
- Routed both enabled launch paths through the shared `services_protected_listener_start_status()` gate before process inventory, storage/config mutations, or daemon launch. Disabled services remain no-ops; AP and verified router-mode behavior continue to be decided by the existing central firewall policy.
- Added UDPXY/MSD Lite and (when built) XUPnPD to runtime listener revocation, so an unsuccessful runtime firewall refresh attempts to stop already-running IPTV listeners. Exported the shared gate in `rc.h` and extended the UDPXY, XUPnPD, and IPTV lifecycle source contracts to pin disabled → authorization → inventory ordering and revocation coverage.
- Existing Process Lifecycle and Firewall Startup Stability workflow path filters already include the changed C sources, header, and regression checkers. Exact-head Actions validation is required after publication. The container has no working GitHub DNS/checkout, so no local compilation or regression PASS is claimed.

## 2026-12-25 — Update firewall notification checker for propagated listener teardown errors

- Exact-head Firewall run `51800642806` and USB modem/WAN run `51800642736` on `76ba8dd20cfc8b2e4bb26bf77e74f223ee382450` passed the new listener policy test, the CLI firewall result contract, and the modem/WAN propagation checks. Both then failed on a second stale assertion in the shared checker: the FIREWALL notifier expected a bare runtime-refresh call, while the implementation now correctly nests it in `rc_notify_merge_action_result()` so containment failures are reported.
- Updated the remaining branch token to require that result-propagating wrapper while retaining notification ordering assertions. Source is unchanged; latest exact-SHA Firewall, USB modem/WAN, XY-C1 and Process Actions must close the regression loop.

## 2026-12-25 — Order nested CLI status contract by outer return assignment

- Static review of checker commit `72bae050851cdbed563e8b981831468d7fe5241f` found the new order assertion mistakenly placed the inner listener-refresh call before its enclosing `ret = rc_first_service_start_status(` expression. In C source the outer assignment necessarily appears first; the separate compact assertion already verifies the nested argument structure.
- Corrected the order check to enforce firewall invocation → mode read → combined return assignment, retaining the nested-expression tokens separately. Await exact-head Firewall, XY-C1 and Process Actions after this checker-only fix.

## 2026-12-25 — Use the shared whitespace normalizer for CLI firewall contract

- Before another Actions run, review of the checker-only commit `22d2d96fe3d6cca1c382c82ce4e45f561d84c44c` caught an over-escaped regular expression in its new normalization line. Replaced it with the checker's existing `compact()` helper and explicit assertions for the nested first-error expression.
- No production code changed. The exact-head Firewall Startup run `51800479151` must validate the corrected source contract along with the policy suite.

## 2026-12-25 — Align shared modem/WAN checker with firewall containment result propagation

- Firewall Startup Stability run `51800269806` on exact SHA `103f9b2de30298d1bad709200609f0c7407968d4` passed the firewall policy compile/run, runtime listener revocation source contract, UPnP restart policy, and workflow path contracts. It then failed in the shared `scripts/check_modem_wan_start_status.py` because the CLI firewall branch no longer assigns `ret = firewall_status`: it correctly combines the firewall result with the new listener-containment result via `rc_first_service_start_status()`.
- Updated the checker to assert that nested status-combination expression and preserve the restart → mode-read → listener-refresh → returned-status order. Production source is unchanged; exact-SHA Firewall and dependent regressions must confirm the updated contract.

## 2026-12-25 — Bind listener revocation test before workflow source assertions

- Firewall Startup Stability run `51800096403` on exact SHA `2e0ca25bce4b9698e28ea7066946807aac40059e` compiled and executed the new GNU89 ASan/UBSan policy test successfully, then failed in its inline source contract with `NameError: startup_test is not defined`. The newly-added test marker assertion referenced the test file without loading it in this step.
- Added the explicit `tests/firewall_startup_policy.c` read next to the other source inputs. The firmware/policy implementation is unchanged; exact-head Firewall and Process Actions must validate the complete contract after this checker-only fix.

## 2026-12-25 — Stop already-running wildcard listeners when runtime firewall authorization is revoked

- Caller-backed review found that the runtime firewall refresh only cleared the future-start authorization flag. A router-mode transition or failed firewall/NAT refresh could therefore leave HTTPD, telnetd, SSHD and enabled optional wildcard listeners running under the previous authorization.
- Added a tested stop sweep for every service gated by the protected-listener policy. The sweep attempts all teardown callbacks, preserves the first failure, and the notification/CLI callers now propagate containment errors.
- Added sanitizer-backed callback coverage plus workflow source contracts for the stop inventory and all caller status paths. Exact-head Actions and production firmware validation remain pending.

## 2026-12-25 — Align Process workflow AdGuardHome rollback contract with guarded service startup

- Exact Process lifecycle run `51798747118` on `35e03b60d6051b9ab0a2703e220867b4ab27c134` passed earlier service snapshot/policy tests and reached the inline firmware rollback contract, then failed at its old assertion that `firmware_update_start_adguardhome()` directly invokes `/usr/bin/adguardhome.sh start`. The current wrapper is feature-guarded and delegates to `start_adguardhome()` in `services.c`, which checked-reads `adg_enable`, skips disabled mode, then applies the protected-listener firewall gate before launching.
- Replaced the obsolete bypass expectation with assertions for the `APP_ADGUARDHOME` compile-time guard, wrapper delegation, checked enabled-mode read, disabled-mode early return, protected-listener gate ordering, and final service script invocation. The dedicated firmware checker had already been aligned to this service implementation; this closes the duplicate stale contract in the Process workflow.
- Exact-head Process lifecycle and XY-C1 validations are required after publication; no firmware build or host test result is inferred from this checker edit.

## 2026-12-25 — Normalize firewall notification branch before ordered assertions

- Exact USB-modem and Firewall Startup Stability runs `51798508222` and `51798508218` on `e66ad6c6d7bffb3bbe8ef7c1381a5baf4fffa168` reached the new branch-specific contract but failed because `compact()` preserves single spaces; its tokens did not match the whitespace-free C fragments the contract intended to test.
- Switched only the extracted `RCN_RESTART_FIREWALL` branch to the same whitespace-free normalization already used for global RC call counts. Its required capture/merge/mode/first-error/listener-refresh tokens are consequently compared consistently, while branch scoping and order checks remain unchanged.

## 2026-12-25 — Update PPPoE semantic ordering check for LAN ingress gate

- WAN route operation run `51798426657` on `088cd4b177d7ae233eeaf19e0b58001f474fd891` passed the PPPoE shell regression and the preceding WAN route/PPP lifecycle checks, then failed in `scripts/check_pppoe_mwan_status.py` line 240 because its source-order assertion still searched for the old classifier prefix `PREROUTING -m comment`. The production rule now correctly emits `PREROUTING -i br0 -m comment`.
- Updated the semantic checker to anchor the order assertion to the LAN-bridge-scoped first classifier, while retaining the private route → fwmark rule → classifier ordering check. Runtime PPPoE and WAN DHCP tests passed on the same SHA; the WAN route workflow's source checker must rerun on the updated checker SHA.

## 2026-12-25 — Normalize captured-status tokens in modem source checker

- Firewall Startup Stability run `51798318010` on `bc7ec9d59e1daf8d2d782a8a9443f23acef2ea09` passed the corrected workflow notification-function split and ran the shared modem/WAN source checker. It then failed because the new checker compacted the C branch whitespace but its required declaration token still included a space after `int`; the source contains `int nat_module_status = ...`, which compacts to `intnat_module_status=...`.
- Removed the unmatched type-prefix space from both captured-status tokens, keeping the remainder of the branch-scoped order assertions against the compact source unchanged.

## 2026-12-25 — Make PPPoE-MWAN fixture reset deterministic

- Exact WAN/PPPoE runs on `d12afcb734f8f5e367bcc32b688f0fb534ae7a7f` passed the sparse-peer assertions but then stopped when the next sparse test attempted to `mkdir ppp2` while a prior fixture had left that directory behind. The original `reset()` cleared log/state files but never removed extra mocked interfaces, so a ppp2 created in one scenario leaked into the next.
- Updated `reset()` to recreate the mocked sysfs interface tree from scratch and clear PPP2_UP along with the other scenario overrides. Also fixed the second copy of the unavailable-peer negative grep, which still lacked `--` before its leading `--set-mark` pattern and produced a grep option error/false PASS.
- The subsequent two-peer tests now get ppp0+ppp1 regardless of which sparse topology ran before; exact WAN/PPPoE/DHCP CI must confirm all cases.

## 2026-12-25 — Fix firewall workflow notification signature escape

- Firewall Startup Stability run `51797979656` on `9f69a6a3c94871f62b19472ee7301ea8c0ad8ecf` passed the corrected helper-owner assertion, then failed at inline Python line 20 with `IndexError`. The workflow split `rc.c` on the literal two-character sequence `\\n`, although the C function signature contains an actual newline between `void` and `handle_notifications`.
- Changed the Python string escape to `\n` so the split matches the source signature and the existing per-notification branch checks can run. Earlier firewall C policy compilation and its unit regression passed on the failed run; the rest of that step was skipped after the source-contract exception.

## 2026-12-25 — Read AdGuardHome rollback gate from its service implementation

- XY-C1 run `51797947692` on `b94c4d16871dde4004ee3b0a0f23fe741231c3a0` passed the new feature-guard/delegation checks, then failed because the expanded checker looked for `start_adguardhome()`'s NVRAM/firewall gate in `rc.c`; that implementation is in `services.c`, already loaded as `services_source`. The source call spans multiple lines, so the checker must normalize whitespace before asserting it.
- Updated the test to extract the service function from `services_source`, normalize it, and verify checked enable-mode read → disabled-mode return → protected-listener firewall gate → script invocation. The wrapper in `rc.c` remains checked for its compile-time feature guard and delegation.
- Exact-head XY-C1 and process-lifecycle checks remain required.

## 2026-12-25 — Count both guarded NAT reload notification paths

- The exact USB modem run `51797904729` on `9917fd8bd0412c47bbf2b988a8bfdaed089af199` exercised the new branch-scoped firewall contract but failed one remaining global count: the checker expected only one `nat_module_status = reload_nat_modules()` call in `rc.c`. Inspection confirmed there are two legitimate calls: one in the guarded `RCN_RESTART_NETFILTER` branch and one in `RCN_RESTART_FIREWALL`, each merging the captured result; no branch uses the obsolete inline reload expression.
- Corrected the global source-contract counts from one to two. The detailed firewall-branch contract remains scoped to `RCN_RESTART_FIREWALL` and still verifies its first-error and protected-listener refresh order.

## 2026-12-25 — Isolate normal PPPoE peer-down fixture from sparse-peer case

- Exact WAN DHCP callback run `51797904738` on `9917fd8bd0412c47bbf2b988a8bfdaed089af199` reached the final peer-down assertion after the new sparse topology checks passed, then reported `peer-down left a stale policy rule`. The test had reused the previous sparse case's PPP_NUM=3 / ppp1-absent / ppp2-present topology and then attempted to simulate ppp1-down again, so the expected two-to-one rule transition was invalid.
- Added a fresh normal two-peer setup boundary after the sparse classifier/route checks. The repeated-WAN and peer-down assertions now start from ppp0+ppp1 with default PPP count, then remove ppp1 and verify only the ppp0 rule/table remains.

## 2026-12-25 — Correct firewall startup contract owner for checked boot policy

- Firewall Startup Stability run `51797185267` on `b1b2ee97e67070b5d3e30a1e1cab18a277c63e3b` compiled and passed the C firewall startup policy test, then its inline Python source contract failed at line 12. It expected `firewall_startup_policy_protected_listeners_boot_allowed_checked()` to be called directly from `rc.c`; the current implementation passes the checked mode/firewall snapshot through `services_set_protected_listeners_boot_policy()` in `rc.c`, and the setter in `services.c` owns the call to the policy helper.
- Corrected the workflow assertion to verify the helper invocation in the service setter, while retaining its existing checks that RC supplies the mode and firewall snapshot and the public header exposes the setter. Exact workflow Actions validation is required on the next SHA.

## 2026-12-25 — Align firmware rollback AdGuardHome contract with guarded service entry point

- XY-C1 Firmware Validation run `51797185196` on `b1b2ee97e67070b5d3e30a1e1cab18a277c63e3b` passed earlier firmware source checks then failed at `scripts/check_firmware_update_notification.py` line 462 because it still required the rollback helper to contain a direct `/usr/bin/adguardhome.sh start` call. The current wrapper is compile-time guarded by `APP_ADGUARDHOME` and delegates to `start_adguardhome()`; that service entry point performs checked NVRAM mode validation, skips when disabled, then enforces `services_protected_listener_start_status("AdGuardHome")` before invoking the script.
- Updated the checker to pin the compile-time feature guard, the checked service delegation, and NVRAM/firewall gate ordering. The assertion also explicitly rejects the old direct wrapper bypass. No production source was changed.
- Exact-head XY-C1 and process-lifecycle validation still required after this contract update.

## 2026-12-25 — Align NAT reload notification contract with runtime firewall refresh

- Exact Process lifecycle run `51797185170` and USB modem WDM/NDIS run `51797185246` on `b1b2ee97e67070b5d3e30a1e1cab18a277c63e3b` passed earlier daemon, PPPoE relay, wireless, and modem checks then failed in `scripts/check_modem_wan_start_status.py`: it still expected `rc_notify_merge_action_result(action_result, reload_nat_modules())`. The live `RCN_RESTART_FIREWALL` branch now captures `nat_module_status`, captures and merges `firewall_status`, reads current AP/router mode, combines the first NAT/firewall error, then refreshes protected-listener authorization.
- Replaced the obsolete direct-call assertion with a branch-scoped ordered contract for both captured results, first-error selection, checked mode read, and runtime listener refresh. This only updates the checker; the production branch already implements this sequence.
- Exact-head process-lifecycle, USB-modem, and XY-C1 regressions must execute the new assertion on the next source SHA.

## 2026-12-25 — Normalize negative grep for static PPP peer mark

- The follow-up fixture commit `1fd8b9ab5b4d20176264914ac50204a9134609fb` correctly changed the sparse-peer route expectation to ppp0+ppp2, but its in-line string replacement malformed the pre-existing negative grep expression. Rewrote that one test line as a complete shell command using `grep -Fq --` so the leading `--set-mark` pattern is handled as data, not an option.
- Exact-head PPPoE/WAN/DHCP runs must verify the corrected fixture; no runtime PASS claimed here.

## 2026-12-25 — Correct sparse PPPoE-MWAN route fixture and grep option handling

- Exact run `51797451950` (PPPoE lifecycle), `51797452064` (WAN route), and `51797451996` (WAN DHCP callback), all on `380b428c7c321b00cdf5db7280484e9efdeb04c6`, advanced beyond the previous shell syntax and /16-prefix failures, then failed the newly inserted multipath assertion. The assertion was located in the sparse-peer test (`PPP_NUM=3`, ppp1 absent, ppp0 and ppp2 active) but incorrectly expected the normal ppp0/ppp1 route. Updated it to expect ppp0 and ppp2 with the fixture's real ppp2 address. Also fixed a preexisting negative grep whose pattern began with `--set-mark` and was parsed as a grep option, causing a false PASS.
- The ingress AWK check and the prior route setup tests were reached only after this fixture assertion; exact reruns must confirm them and the subsequent idempotence/cleanup cases.

## 2026-12-25 — Repair PPPoE-MWAN ingress regression fixture

- Exact-head WAN route run `51797032775` and PPPoE lifecycle run `51797032868` on `43c6698904b2b1c0e02b551195f6bf4395f8e5f6` stopped at `bash -n` because the newly inserted AWK fixture was not preserved as one valid quoted shell command; the original multipath route assertion also lost its `grep -Fq` prefix during replacement. WAN DHCP callback run `51797032824` independently reported that its existing /16 LAN classifier expectation had not been updated for the new `-i br0` argument.
- Restored the full multipath grep command, updated the expected /16 classifier argv to include `-i br0`, and collapsed the AWK check to a single quoted command. It checks every logged mangle PREROUTING append for a `-i br0` pair, including the restoration rule where the interface selector follows its owner comment.
- The production route change remains unchanged. Exact-head WAN route, PPPoE lifecycle, WAN DHCP and XY-C1 checks must verify the corrected regression fixture.

## 2026-12-25 — Repair PPPoE-MWAN ingress regression fixture

- Exact-head WAN DHCP callback run `51797032824` failed in the PPPoE-MWAN fixture because the new LAN-ingress gate changed the generated mangle rule to include `-i br0`, while the configured-`/16` assertion still expected the old unscoped command.
- The same fixture file had two malformed multipath-route assertions: one was reduced to a bare `grep -Fq`, and another lost its command prefix. The latter also made `bash -n` fail. Restored both exact route-log checks and updated the /16 assertion to match the guarded rule.
- This is a test-only repair; exact-head WAN callback and PPPoE-MWAN lifecycle Actions must confirm runtime behavior and shell syntax after publication.

## 2026-12-25 — Update RC CLI firewall refresh source contract

- Exact-head process-lifecycle regression run `51796821690` on `cc6c1dbdc30a82d4231e6e73ee38dea6ca625f73` completed its earlier daemon, WAN, modem and IPv6 checks, then failed in `scripts/check_modem_wan_start_status.py` because its CLI `restart_firewall` assertion still expected the direct `ret = restart_firewall();` form.
- The current CLI branch captures the firewall result, refreshes the protected-listener runtime authorization from the checked AP/router mode and firewall result, then publishes `ret = firewall_status;`. Updated the source contract to require this order and both status values rather than the obsolete direct call. Production code is unchanged in this repair.
- The prior exact-head failure remains recorded; the updated regression must pass on a new exact SHA before this contract is considered verified.

## 2026-12-25 — Restrict PPPoE-MWAN classifiers to LAN bridge ingress

- Caller-backed route review found that the managed mangle PREROUTING rules classified TCP/UDP destination port 443 and source-address selectors without an input-interface gate. Only the later CONNMARK-to-MARK restoration was restricted to `-i br0`; a forwarded HTTPS connection arriving through a WAN PPP peer could therefore acquire the configured last-peer connmark, then have its LAN server reply policy-routed through a different peer, breaking return-path symmetry.
- Added `-i br0` to the dynamic LAN-subnet, TCP/UDP 443 and static-client classifiers. The existing runtime fixture now verifies that every generated managed mangle PREROUTING rule is bridge-ingress-only; the semantic source contract pins all five rule templates. Existing WAN and XY-C1 workflow path filters already include the production script, test and checker.
- Local repository checkout was unavailable because the container could not resolve github.com; no local regression PASS is claimed. Exact-head WAN regression and XY-C1 Build/TRX/artifact Actions are required after publication.

## 2026-12-25 — Align RC firmware-restore and SSH source contracts with guarded service startup

- Exact-head Actions exposed two stale source contracts after the RC service-start refactor at `c43b1ac81ad945239aa407efd512a0ae4df5e77f`. XY-C1 Firmware Validation run `51795811455` passed its preceding host regressions but its firmware-update checker still required the old direct `system()` launch for AliyunDrive WebDAV. Process inventory/lifecycle run `51795811115` passed its preceding checks but its SSH checker did not account for the newly added protected-listener authorization gate before process inventory.
- Updated the firmware-restore checker to require the compile-time `APP_ALDRIVER` gate and reuse of `start_aldriver()`, preserving the checked NVRAM/firewall-aware service entry point and final readiness check. Updated the SSH checker to pin the protected-listener gate before process inventory, and to distinguish that early gate return from the later launcher-result check. No production source was altered in this checker-only repair.
- The failures are checker/source-contract mismatches, not failed runtime tests. Exact-head reruns are required; the XY-C1 firmware build was skipped after its pre-build checker failure. Wireless DBDC run `51795811456` was still pending at this checkpoint.

## 2026-12-25 — Add the mandatory pre-context-exhaustion handoff instruction

- Exact AI handoff run `51794147089` on `53b8569b5f0f79ae6fc900b689888d0e44216434` passed the `one atomic main commit` assertion, then failed the next cross-session contract assertion because `SESSION_HANDOFF.md` did not contain the literal `Before context exhaustion`.
- Added the precise end-of-session requirement to the handoff mandate and changed the first next-session action to verify the complete validator on the new exact SHA. The source code is unchanged; this is a focused handoff contract repair.

## 2026-12-25 — Complete the exact handoff contract phrase required by CI

- Exact AI handoff run `51794006108` on `62f97d68f90c4eb4a2f8db0e94cc1916b5a0e846` progressed past the prior missing checkpoint section, then failed at the next validator assertion: `handoff is missing cross-session execution rule: one atomic main commit`.
- Restated the existing Git workflow mandate to include the exact atomic-main-commit requirement. This is a documentation-validator compatibility correction; the new commit's AI handoff run must verify the complete checker, including archive inventory and hash integrity.

## 2026-12-25 — Restore mandatory end-of-session handoff checkpoint

- Exact AI handoff run `51793456143` on `86316c36bee3f8e5c26406df84671260d7e32b10` failed because `SESSION_HANDOFF.md` lacked the mandatory end-of-session accuracy checkpoint required by `scripts/check_ai_handoff_docs.py`; its required current-state, active-task, verification-boundary and exact-first-action headings were also absent.
- Restored the validator-required section structure and checkpoint language, and reconciled the handoff with the current source baseline `7669389c...`, modem regression PASS on `554cd938...`, Firewall Startup PASS on `7669389c...`, plus the still-pending XY-C1 and Wireless DBDC runs. This is a documentation/CI repair; the exact new-SHA AI contract must still confirm it.

## 2026-12-25 — Fail closed for wildcard listeners when AP/router mode is unknown

- Found a boot-path security fail-open: `init_router()` uses `is_ap_mode = 1` as an AP-safe bridge fallback when `get_ap_mode_status()` fails, then skips WAN/firewall setup. The same fallback flag reached `firewall_startup_policy_protected_listeners_boot_allowed()`, whose unconditional AP exception enabled HTTPD, telnetd, SSHD and optional wildcard listeners despite an unverified mode/firewall state.
- Added a checked listener policy that rejects any nonzero AP/router mode read status before applying the confirmed-AP exception. `rc.c` now passes the original `ap_mode_status`; confirmed AP mode remains compatible and confirmed router mode still requires verified firewall startup. The policy regression covers EIO/negative status with the AP-safe fallback and positive router/AP cases. The Firewall Startup workflow source contract now enforces this call path.
- Source/test/workflow commit: `7669389c446c5f042cd79b04ef2e482de4d97599`. Exact AP-mode checked-consumer, process-inventory, router-mode NVRAM and workflow-size runs PASS (`51793282615`, `51793282672`, `51793282556`, `51793282686`). Firewall Startup `51793282680`, XY-C1 `51793282701`, and AI handoff `51793282726` were still running/queued at checkpoint; no firmware L3 claim.

## 2026-12-25 — Preserve optional empty APNs in Sierra and NCM scripts

- Exact COMGT run `51792187111` on `5e6bffe000ad7b1cac31c6777d7fc97255061c7d` compiled and passed all prior modem regressions, dial-number runtime cases, APN source contracts, and valid / malicious APN runtime cases for Generic, TD-SCDMA, T0 and Sierra. It failed the Sierra optional-empty compatibility case: the new per-character validator entered `$mid()` with length zero and took the APN error path before the existing empty-APN command behavior.
- Added an explicit zero-length jump to the already validated loop-exit label in Sierra and NCM. This preserves optional empty APNs while still rejecting values longer than 32 bytes; the required non-empty behavior in Generic/TD/T0 is unchanged. Added source regression coverage for the empty bypass. The same COMGT run must now confirm both Sierra and NCM empty APNs and the remaining NCM rejection boundary.

## 2026-12-25 — Apply the APN loop label fix to all dynamic modem scripts

- Exact COMGT run `51792015030` on `6007921e18998b2cff36b6fea42d347034d12496` stopped during the APN source contract: the test expected the new unique `:apnvalid` label but the five source files on that commit still used `:apnok`. Previous run `51791652901` had already shown `:apnok` collides with Sierra's original modem-success label.
- Applied the unique `:apnvalid` loop label and all matching jumps in Generic, TD-SCDMA, T0, Sierra and NCM, leaving Sierra's original response handler untouched. This is the actual source-side part of the regression fix; exact-head runtime verification is still required.

## 2026-12-25 — Avoid APN validator label collision in Sierra scripts

- Exact COMGT run `51791652901` on `b00b7e6f492b70a61febdc1259f1947320cff592` passed compilation, all legacy C regressions, static source/UI/preset checks, and the runtime dial/Generic/TD/T0 APN cases, then failed when running Sierra: COMGT reported a duplicate `:apnok` label. The pre-existing Sierra script already uses `:apnok` as its modem response-success label.
- Renamed the new APN character-gate success label to the distinct `:apnvalid` in all five APN consumers and updated the source regression. No validation rules or modem response labels changed. The exact-head rerun must verify Sierra, NCM, optional-empty and length-boundary cases.

## 2026-12-25 — Correct the APN source-contract command-prefix assertion

- Exact-head COMGT run `51791506204` on `d807e6a2939562f04e66e711dff1588f4c7eb074` passed interpreter compilation and all existing C regressions, then failed the new static source contract on Generic. The checker compared an unescaped AT-parameter fragment against C-style escaped quotes in the COMGT script source; production script command syntax is correct.
- Narrowed the static source assertions to the command prefixes (the runtime pseudo-modem assertions still match the actual unescaped AT commands). This is a test-only correction; APN runtime behavior remains unverified until the exact-head rerun passes.

## 2026-12-25 — Validate APNs before interpolating them into modem AT commands

- Traced `modem_apn` into five dynamic COMGT consumers: Generic, TD-SCDMA, T0, Sierra and NCM. The first three only bounded length; Sierra and NCM interpolated the value with no length or character checks. A quote or CR could break out of the quoted AT parameter and inject a modem command.
- Added a 0–32 byte ASCII allowlist (`A-Z`, `a-z`, digits, dot and hyphen) before `AT+CGDCONT` or `AT^NDISDUP` in all five scripts. Generic/TD/T0 retain their existing non-empty requirement; Sierra/NCM retain their optional-empty behavior. All 226 nonempty ISP APN presets were verified compatible, max length 26.
- Added matching APN UI feedback and extended the COMGT host/pseudo-modem regression to cover all five APN consumers, malicious CR input, the 32-byte bound and optional-empty compatibility. The workflow now watches Sierra/NCM source files.
- Runtime Actions must confirm the exact pseudo-modem suite; no hardware test or firmware L3 claim is made here.

## 2026-12-25 — Correct the Rogers COMGT failure label

- Exact-head COMGT run `51790582646` on `5a6e2d30d624dce41a668d3b4ab40f2183b6464a` compiled and passed the previous COMGT suites; the six-script pseudo-modem test exercised valid Generic/EVDO/TD/Verizon/Rogers dials, then failed on the malicious Rogers number with `Label "dialerror" not found`.
- The Rogers script's existing failure label was written `dialerror:` instead of COMGT's required `:dialerror`; invalid numbers therefore produced a parser/runtime error instead of reaching its ATH failure path. Corrected the production label and tightened the source contract to require colon-prefixed syntax.
- PTY raw-mode fix is otherwise working: this run advanced past the earlier echo-loop failure. Re-run exact-head COMGT to confirm Rogers invalid input and the final T0 cases now pass.

## 2026-12-25 — Disable PTY echo in the COMGT pseudo-modem fixture

- The verbose exact-head trace on `344da3b5bc5763f008a12ddbfc8a1627faa3c397` showed COMGT opening the PTY and sending the expected ATZ, APN and dial commands. The test harness was feeding terminal-echoed modem replies back into its command parser, causing an echo/reply loop; this explains the prior timeout.
- Explicitly place the temporary slave TTY in raw mode (including ECHO off) before closing the harness descriptor and launching COMGT. Keep the descriptor closed for COMGT's O_EXCL open. Failure diagnostics now cap the command/output tail to avoid flooding Action logs.
- This is a fixture correction only; the exact-head COMGT runtime rerun must confirm all six consumers and rejection cases before the runtime policy is marked verified.

## 2026-12-25 — Instrument COMGT pseudo-modem startup after repeat timeout

- The first PTY lifecycle adjustment (closing the test's temporary slave fd before COMGT launch) did not resolve the exact-head Generic timeout on `860d2f03255e653f70378f464a62e6da8700ba7b`. The run still failed at the first valid case with no modem data observed; existing COMGT regressions and interpreter compile passed.
- Added COMGT verbose output to the harness, allowed a full script timeout to complete, and throttled transient PTY-master `EIO` while COMGT has not opened the slave. This is diagnostic instrumentation, not a claim that the serial-emulation issue is fixed. The next exact-head COMGT run must expose the startup trace and validate the result.

## 2026-12-25 — Correct COMGT pseudo-modem exclusive TTY fixture

- The exact-head COMGT workflow on `7e88da49615d18c04a84037d73c7aa72e5e1bd2b` passed the existing COMGT regressions, compiled the interpreter, and passed the dial-number source/preset/UI checks, but the first valid Generic pseudo-modem runtime case timed out without receiving modem data.
- The harness had kept the temporary `openpty()` slave descriptor open while COMGT opened the same terminal with `O_EXCL`. Closed the harness descriptor before spawning COMGT so the test no longer competes with the program for exclusive TTY access. This is the suspected fixture cause; the exact-head rerun must confirm the runtime test now passes.
- No production modem validation logic changed in this correction. Exact-SHA COMGT, handoff and XY-C1 runs remain the required verification boundary; firmware L3 and physical-router L4 are not claimed.

## 2026-12-25 — Reject unsafe USB modem RAS dial numbers before ATD

- Traced the user-configurable `modem_dialnum` setting from `Advanced_Modem_others.asp` through the COMGT device scripts. Six scripts sent the NVRAM value directly into `ATD`/`ATDT`; none bounded its length or rejected CR, semicolons, whitespace or other modem-command characters.
- Added a 1–32 character allowlist (ASCII digits, `*` and `#`) immediately before the modem dial command in every dynamic dial-number consumer: Generic, EVDO, TD-SCDMA, Verizon, Rogers and T0. Rejected values take the existing hang-up/failure path before any `ATD`/`ATDT` is sent. Fixed-dial T500 remains unchanged.
- Added matching UI length/format feedback, plus a host regression that builds and runs the real COMGT interpreter against a pseudo modem for all six scripts. The test exercises accepted presets, a CR-based AT-command injection attempt, empty/overlong values and boundary length; it also verifies every current ISP preset remains compatible.
- The COMGT workflow now watches all affected scripts and UI assets and runs the pseudo-modem regression. Exact-head host Actions, handoff validation and XY-C1 Build/TRX/artifact results must be checked for this atomic commit; no firmware L3 or physical-router L4 is claimed.

## 2026-12-25 — Bound local-control PPTP dial numbers and PPP peer paths

- Traced the PPTP call-manager path to `pptp_call_open()`: the 64-byte `phone_num` wire field is documented as NUL-terminated, but the old code copied up to all 64 bytes and narrowed `strlen(phonenr)` into a 16-bit field before clamping. A number longer than `UINT16_MAX` could wrap the length, and a 64-byte number left no terminator. The new helper clears the fixed field, caps the copy at 63 bytes, writes NUL, and only then converts the bounded length.
- Replaced PPPD `call <peer>` filename construction's `int`-sized length and `slprintf` concatenation with a checked `size_t` path policy. It preserves the existing rejection of absolute names and exact `..` components, supports nested peer names, checks addition overflow, and copies into an exactly sized allocation.
- Added GNU89/ASan/UBSan regression cases for empty/short/exact/oversized dial numbers, path traversal, nested valid peer names and length arithmetic overflow. Added a source-contract checker, dedicated host workflow and exact XY-C1 path-filter coverage.
- Exact-head PPPD host regression and XY-C1 Build/TRX/artifact validation pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Validate USB modem RAS peer filenames before launch

- The latest handoff flagged `launch_wan_modem_ras()` building `call_file[16]` and `call_path[32]` with unchecked `snprintf` calls before any validation. Its only production caller is the `start_wan()` loop, which currently iterates `unit = 0; unit < 1`; the helper now accepts only unit 0, rejects relative peer directories, and checks both formatting results for negative/truncated output.
- Replaced the small output buffers with sizes derived from the fixed primary-WAN peer name and `PPP_PEERS_DIR`; the helper clears outputs on error, returns errno-style `EINVAL`/`ENAMETOOLONG`/system errors, and the launch path aborts before writing or unlinking a peer file when formatting fails.
- Added GNU89 policy regressions for the valid peer name/path, negative/out-of-range units (including `INT_MIN`/`INT_MAX`), a relative directory, and both call-file/path truncation cases. Extended the existing modem source-contract checker; the existing USB modem regression workflow already compiles this test with ASan/UBSan and checks the source, and the XY-C1 workflow already watches all affected paths.
- Exact-head modem policy/source-contract and XY-C1 Build/TRX/artifact results pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Handoff checkpoint: xl2tpd framing boundary and modem follow-up

- Source/test checkpoint: `f6daf1fce63f97d2925e6bf78088b6a4401caca1`; this documentation commit is a child and does not change production code.
- Exact-head Actions observed at handoff: Process lifecycle inventory - f6daf1fce63f97d2925e6bf78088b6a4401caca1 success (run 51785827868); AI handoff documentation contract success (run 51785827894); VPN server lifecycle stability regression success (run 51785827840); NVRAM transaction boundary audit success (run 51785827913); XY-C1 Firmware Validation success (run 51785827900).
- Next source task: trace modem local-control dial-number bounds and PPP options path construction, starting from `usb_modem.c` and its checker. Require actual caller and unit bounds; do not infer safety from small buffer truncation.

## 2026-12-25 — Correct exact-capacity trailing-comment test fixture

- The exact-SHA VPN lifecycle run `51785611146` on `5651046e5767c05616e6ab0150e8a0e38ed17622` passed the preceding xl2tpd LNS, bounded-string and IPv4 range tests, but the new exact-capacity comment regression failed because its C fixture contained literal backslash-n characters (`\\\\n`) rather than line-feed escapes. The line reader correctly treated it as one oversized physical line.
- Corrected the fixture to use C `\\n` escapes for two physical lines. The production line-reader change is unchanged; rerun the full VPN lifecycle suite on this descendant before treating the boundary as verified.

## 2026-12-25 — Preserve the exact-capacity option plus trailing-comment boundary

- Final review of the new line reader found a compatibility edge: an option occupying exactly `capacity - 1` bytes is valid, but a semicolon immediately after it was being counted as overflow because the delimiter itself could not be stored in the buffer. Updated the reader to recognize that delimiter at the first byte beyond the stored prefix and discard the rest of the line, while still rejecting any extra option byte before a later semicolon.
- Added a boundary regression proving a 7-byte option in an 8-byte buffer still accepts a long trailing comment, and that an 8-byte option followed by a semicolon remains rejected. Existing overlong-line draining and long-comment tests remain unchanged.

## 2026-12-25 — Escalate XUPnPD UI restarts after bounded SIGTERM grace

- Caller-backed review found that `lua_core_restart()` sent SIGTERM, waited five seconds for the exact PID/start-time generation, then exited even if the daemon was still alive. A daemon that ignores SIGTERM could therefore leave the UI restart request accepted but never restart the service.
- Added a generation-aware signal gate: SIGTERM and the bounded SIGKILL escalation both re-read the PID file and `/proc/<pid>/stat`; a missing PID file is tolerated only while the exact original /proc generation remains live. Reused PIDs, replacement PID files, unreadable state and UNKNOWN procfs state fail closed. After SIGKILL, the helper waits a second bounded five-second interval and restarts only after confirmed disappearance.
- Added policy regression coverage for exact/missing/replaced/unreadable PID-file states and reused/UNKNOWN generations. Extended the source contract to pin the SIGTERM → wait → SIGKILL → wait ordering. The xupnpd restart workflow and XY-C1 path filter already cover these source/test inputs.
- No local checkout was available for a host compile in this session. Exact-head XUPnPD ASan/UBSan/source-contract and XY-C1 Build/TRX/artifact results are pending; physical-router L4 remains NOT VERIFIED.

## 2026-12-25 — Clarify source-head versus handoff-only main tip

- The previous checkpoint records `5963852ed2b9776f6466a726ec1972cfacf3cf30` as the source head, and then creates a documentation-only commit to update `SESSION_HANDOFF.md` and `dev_log.md`. Clarified that distinction so the next developer resolves the live `main` ref rather than mistaking the pre-handoff source parent for the current tip.

## 2026-12-25 — Handoff checkpoint: xl2tpd input hardening

<!-- 2026-12-25 autonomous continuation -->
## 2026-12-25 — 持续开发接力

- 当前源码检查点：`457e52300107bf5806c82c4c31f183b51c7228a6`；最近提交：`docs: hand off xl2tpd parser hardening and CI status`。
- 核心实现：xl2tpd 默认 LNS 候选解析后再发布，确认替换时保留旧对象供活动隧道使用，并跳过相同配置生成；VPN Server/VPN Client 恢复共享 xl2tpd 时，防止显式停止或 firewall 失败路径重新开放 VPN listener。
- Dial-number 路径安全文件未存在于当前 main，仍需重新实施并验证；以当前 main 的实际文件和提交为准，不继承未确认的写入状态。
- Actions（仅列本 SHA）：
  - MiniUPnP network and lease text input safety: in_progress (run 51785112348, 457e52300107)
  - AI handoff documentation contract: in_progress (run 51785112290, 457e52300107)
  - MiniUPnP select descriptor bounds regression: in_progress (run 51785112340, 457e52300107)
  - 802.1x event-loop, descriptor and RADIUS safety: in_progress (run 51785112320, 457e52300107)
  - MiniUPnP NFQUEUE SSDP packet framing regression: completed/success (run 51785112272, 457e52300107)
  - MiniUPnP SSDP M-SEARCH header bounds regression: completed/success (run 51785112287, 457e52300107)
  - MiniUPnP UDP datagram receive framing regression: completed/success (run 51785112278, 457e52300107)
  - MiniUPnP options parser whitespace and pointer safety: completed/success (run 51785112312, 457e52300107)
- 测试说明：GitHub Actions 结果只证明对应 CI job；尚无路由器实机测试证据。


- Main checkpoint before this documentation commit: `5963852ed2b9776f6466a726ec1972cfacf3cf30`.
- Both xl2tpd config parsers now use the shared bounded physical-line reader. Local GNU89 ASan/UBSan line-framing regression passed; the exact-head VPN lifecycle Action also passed, including the new line-framing test.
- Exact-head XY-C1 firmware run `51784817992` and NVRAM boundary run `51784817813` were still in progress at the last poll. The handoff identifies these as the next verification items; no TRX or physical-router L4 pass is claimed.

## 2026-12-25 — Use bounded physical-line framing for live LNS reloads

- Follow-up caller audit found the live default-LNS reload parser still had a second, independent `fgets()` loop. It rejected some overlong fragments but silently skipped leading-NUL lines and accepted embedded NULs, so the initial config parser and runtime reload path did not enforce the same input contract.
- Routed `read_default_lns_config()` through the shared bounded physical-line reader; NUL/overlong input now aborts the candidate parse, preserves the current live default-LNS object, and records the precise line. The duplicated fragment/comment continuation and length check are removed. The same regression helper already covers NUL handling, overlong-line draining, comments and EOF semantics.

## 2026-12-25 — Correct NUL-leading line regression expectation

- The first local ASan/UBSan execution exposed an incorrect test expectation, not a reader defect: a line beginning with NUL is rejected, but the reader still stores the ordinary byte following the NUL before finishing the drain. The buffer is terminated at index 1, so the assertion now checks the terminator there. The complete host regression then passed.

## 2026-12-25 — Reject malformed and oversized xl2tpd config lines

- Replaced the parser's fragment-based `fgets()` framing with a bounded physical-line reader. This removes the `buf[strlen(buf) - 1]` underflow when the first input byte is NUL, rejects embedded NULs (including after ordinary text), and rejects option text longer than the 1023-byte parser buffer instead of silently treating a split fragment as a separate setting.
- The reader continues consuming an invalid physical line before returning, so subsequent input cannot be misinterpreted as a fresh option. Long trailing comments remain allowed when the comment marker is inside the bounded option prefix; an oversized option cannot hide behind a later semicolon.
- Added GNU89 ASan/UBSan regressions for leading/middle NUL, max-length/final unterminated line, overlong-line draining, long comments and invalid-argument handling; wired the helper into xl2tpd Makefile, VPN source-contract checks and push/PR filters. Exact-host and XY-C1 results are pending for this commit.

## 2026-12-25 — Correct abbreviated IPv4 suffix negative fixture

- The first local sanitizer run caught a test-fixture mistake: `10.2-9` is a valid one-component abbreviation, not a missing-prefix case. Changed the negative fixture to the address `10`, which has no separator to replace. The helper then rejects it with `EINVAL` without mutation; the corrected GNU89 ASan/UBSan host test passes.

## 2026-12-25 — Bound xl2tpd parser strings and abbreviated IPv4 range expansion

- Hardened remaining fixed-size parser destinations: legacy/global auth filenames, LAC remote-host names, and named LNS/LAC section identifiers now use the shared bounded string-copy contract and reject values that cannot fit with a terminating NUL.
- Removed a stack overflow and one-past-end read in `set_range()`: the old code copied an unbounded host token into a 16-byte stack buffer and walked from a one-past pointer while dereferencing it. Added a bounded suffix-expansion policy preserving abbreviated ranges (`192.168.1.2-20`, `-17.30`, and `-4.5.6`), with explicit capacity/prefix checks and ASan/UBSan boundary tests.
- Added the helper/test to the xl2tpd Makefile dependency, VPN workflow push/PR filters and source checker. The local GNU89 `-Wall -Wextra -Werror` ASan/UBSan result and exact-head Actions are recorded after commit. Physical-router L4 is not inferred.

## 2026-12-25 — Trigger WAN route regression for its source checker

- The f31fce parent exposed a stale signature in `scripts/check_ppp_wan_options.py`; the checker was updated in `f39c96449a7a60478499e5442dac8de51c8e4bba` to inspect the new shared L2TP policy helper, but that script was not in the WAN route workflow's push/pull-request path filters.
- Added the checker itself to both trigger lists so this and future source-contract changes run the same WAN-route suite. The workflow-file change should trigger the exact-head suite; no PASS is assumed until the new run completes.

## 2026-12-25 — Bind PPP WAN option checker to the shared L2TP policy helper

- Exact-head WAN route run `51782175125` on `f31fce294e1cdbe2ac24b790a3d1c74a526c610b` failed only at `scripts/check_ppp_wan_options.py:108`: the checker still extracted the old monolithic `safe_start_xl2tpd_locked()` implementation.
- The source was refactored into `safe_start_xl2tpd_locked_with_policy(allow_vpn_server)`, with separate wrappers for the full shared daemon and clients-only restore. Updated the WAN checker to inspect the actual policy helper and assert that the public wrappers pass `1` and `0` respectively; this remains a source-contract-only correction.
- Exact descendant Actions are required; the f31fce run is recorded as a stale-checker FAIL.

## 2026-12-25 — Align VPN restore checker with clients-only L2TP recovery

- The exact-head VPN server lifecycle run `51782175146` on source SHA `f31fce294e1cdbe2ac24b790a3d1c74a526c610b` passed the preceding compile/runtime regressions and failed only in the source checker: its shared-transport restore assertion still required an unconditional `safe_start_xl2tpd_locked()`.
- The new restore path deliberately selects full server restoration only when both firewall and server-start gates passed; otherwise it restores WAN/VPNC clients through `safe_start_xl2tpd_clients_locked()`. Updated the checker to assert the validated flag and both branches instead of the superseded unconditional call. No production code changed in this checker-only slice.
- Exact-head verification is required for this descendant; the f31fce parent run was a checker FAIL, not a production test failure.

## 2026-12-25 — Correct xl2tpd string-option diagnostic line endings

- Follow-up review of the first bounded-string commit found that its two parser error messages contained a doubled backslash, printing the characters `\\n` rather than ending the diagnostic line. Corrected both C literals; the bounded-copy behavior and test contract are unchanged.
- The parent `353ec7b322e0ed365b8bbac9b0ce15eb560f418f` has exact-head VPN server lifecycle, XY-C1 and workflow-size Actions queued at publication; this descendant requires its own exact-SHA checks.

## 2026-12-25 — Reject unterminated xl2tpd fixed-size string options

- Caller-backed review found that xl2tpd's shared `set_string()` used `strncpy(ptr, value, len)` and accepted a value of exactly `len` bytes without a terminating NUL. The config reader accepts much longer lines than the 100-byte `STRLEN` fields, so a long LNS/LAC option could turn later string consumers into out-of-bounds readers.
- Added a bounded, zero-padding-preserving copy policy that rejects values whose length is greater than or equal to the field capacity with `ENAMETOOLONG`; routed `set_string()` through it and added boundary, zero-padding, and invalid-argument regression coverage. The VPN workflow now compiles/runs the test under ASan/UBSan and watches both new paths on push and pull requests.
- Local standalone host regression compiled with GNU89, `-Wall -Wextra -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer and passed. Full VPN lifecycle and firmware XY-C1 Actions must be checked against the resulting exact commit SHA; no firmware L3 or router L4 claim is made by the local helper test.

## 2026-12-25 — Fix xl2tpd LNS reload source-check whitespace matcher

- Exact-head VPN server lifecycle run `51780664527` on `0944483609bd8c484c838e4f6cbae6fc4a753730` passed all 36 preceding compile/runtime regressions, including the shared LNS lifetime test, then failed only at `scripts/check_vpn_server_lifecycle.py:262`.
- The source checker stripped all whitespace from `lns_parser` but searched for a token that still contained spaces (`fopen(gconfig.configfile, "r")`). Changed the expected token to the compact form; production xl2tpd C code is unchanged.
- This atomic checker repair triggers the VPN server lifecycle workflow. Exact-head rerun and the in-progress parent XY-C1/process/NVRAM checks must be inspected independently; no new L3 claim is made by this test-only change.

## 2026-12-25 — Cover PPPoE detector as a firmware production input

- `trunk/user/pppoe/Makefile` installs `detect.sh` into `$(ROMFSDIR)/usr/bin/detect.sh`, so changes to the route detector alter shipped firmware content. The XY-C1 path filters already include `trunk/user/pppoe/detect.sh`, and the input detector treats its unknown runtime path as a firmware input; however, `scripts/tests/test_xy_c1_firmware_inputs.py` only protected `mwan.sh` and the package Makefile, leaving this newly modified runtime script without an explicit regression assertion.
- Extended the PPPoE runtime-input test to require one XY-C1 workflow path entry for `detect.sh`, verify that it is not classified as host-only, and confirm the package's `romfs` install rule. The changed test file is itself listed in `FIRMWARE_VALIDATION_CHECKERS`, so this commit intentionally forces the exact-source XY-C1 Build/TRX/artifact path.
- Parent exact-SHA verification: PPPoE-MWAN run `51778132319` PASS (including detector Bash syntax and full `tests/detect_status.sh` sparse-peer regression); Process inventory `51778132357` PASS. XY-C1 run `51778132566` passed all host regressions and its PPPoE fail-closed contract, but correctly skipped Build/TRX/artifact because the parent push changed only test/docs relative to its source parent. The current validation-contract commit is expected to force a full build; inspect its exact-head Actions before claiming L3.

## 2026-12-25 — Repair sparse-peer regression shell quoting

- Exact-head PPPoE-MWAN run `51777888709` on `f2a19842555bc730212252836dae5f997f60a450` passed `sh -n mwan.sh` and the existing mwan lifecycle test, but Bash syntax validation failed in the new detector test: the generated multiline ANSI-C quoted grep patterns lost their opening quote.
- Replaced those three brittle matchers with extended regular expressions using `[[:space:]]`, preserving assertions for dense classifier buckets 0/2 and 1/2 and absence of a 3-slot classifier. `bash -n detect.sh` passed; the actual `detect_status.sh` execution was skipped because its syntax check failed.
- This is a test-only follow-up; no production source changes. Exact-head rerun of PPPoE regression is required.
## 2026-12-25 — Balance PPPoE-MWAN classifiers across active peers

- Caller-backed review found a production defect in `trunk/user/pppoe/detect.sh`: private routes/selectors are created only for live peers and counted in `active_count`, but the mangle nth classifiers used configured `PPP_COUNT` plus sparse peer indexes. With PPP0 and PPP2 live while PPP1 is down (configured count 3), classifiers covered buckets 0/3 and 2/3, leaving bucket 1/3 without an owner and allowing those new flows to fall through without a managed CONNMARK.
- Changed the classifier denominator to `active_count` and added dense `active_packet` numbering while preserving the actual peer marks/tables (21/210, 23/230). Added an end-to-end sparse-peer regression with PPP0+PPP2 active and PPP1 absent; it asserts two buckets (0/2, 1/2) and no three-slot classifier.
- Existing PPPoE-MWAN workflow triggers and runs the detector regression; XY-C1 filters both production and test paths. Exact-head Actions for this production change are pending at publication. No local checkout was available; no local test result is claimed.

## 2026-12-25 — Align process lifecycle DNSMasq resolver diagnostic contract

- Exact-head Process inventory and lifecycle run `51775034877` on production SHA `a5bb534a6c22983ab7e907f46bf38f778a8533eb` reached its final shared-library/RC integration contract and failed at `scripts/check_process_lifecycle_integration.py:2206`. The sole stale assertion still expected `resolver file published but DNSMasq process state is unknown`; the production diagnostic now correctly covers both the resolver and split-DNS server file: `resolver or split-DNS file published but DNSMasq process state is unknown`.
- Updated the one source-contract token to the actual diagnostic. No production source changed.
- Validation state on the source SHA `a5bb534a6c22983ab7e907f46bf38f778a8533eb`: XY-C1 run `51775034426` succeeded end-to-end; its job `160061099599` shows `Build XY-C1`, `Verify TRX output`, and artifact upload all PASS, so firmware L3 is VERIFIED for that exact production source tree. WAN route `51775034461`, DNSMasq split-DNS `51775034667`, detect-link `51775034405`, wireless radio `51775034668`, WAN IPv4 `51775034847`, and many other source workflows PASS. Process lifecycle `51775034877` is checker-only FAIL above. HTTPD `51775034967` and DNSMasq lifecycle `51775034343` are stale checker failures on the source SHA and have since been repaired by descendants.
- Most recent exact-head SHA `fb7ff5cd0ce98e1e42754ea32f59e70b19756221`: DNSMasq lifecycle `51777140805` PASS; HTTPD `51777140804`, AI handoff `51777140868`, workflow size `51777140871`, 802.1x `51777140922` and all six MiniUPnP runs PASS. The current process-checker correction's exact-head Actions are pending at publication.
- PPPoE detector CI integration `2eba65bd39c3c1a5d377bb40afac37da22948908` remains independently verified: PPPoE workflow `51776558980` PASS including detector syntax and route-policy regression.

## 2026-12-25 — Update DNSMasq lifecycle lock-release count for split-DNS branches

- Exact-head DNSMasq lifecycle run `51776874141` on `9fbfb62c1e7a97abbbc8830ee390c9b028012e1a` passed the split-DNS helper binding and earlier lifecycle checks, but failed in inline source-contract step 22, Python line 104. The stale assertion expected exactly five `file_unlock(lock);` calls.
- The current `fill_dnsmasq_servers_status(int *changed)` body has nine explicit unlock exits: snapshot failure, stage-open failure, overlay failure, flush failure, unchanged-stage close failure, unchanged-stage discard failure, unchanged-content success, publication failure, and changed-content success. Updated the checker comment and expected count to nine. This preserves the exact branch-level lock-release contract; no production C changed.
- On the same SHA, DNSMasq steps 1–21 preceding the inline contract passed; only step 22 failed. AI handoff `51776874123`, workflow-size guard `51776874119`, HTTPD `51776874127`, 802.1x `51776874151`, and all six MiniUPnP workflows PASS. The workflow-integration parent `2eba65bd39c3c1a5d377bb40afac37da22948908` has PPPoE-MWAN run `51776558980` PASS, including the new detector syntax and `tests/detect_status.sh`; those results do not transfer to this DNSMasq checker descendant. This count-fix commit's Actions are pending at publication.

## 2026-12-25 — Align DNSMasq lifecycle inline checker with split-DNS status helper

- Exact-head DNSMasq lifecycle run `51776297610` on `0912ee2c153a01caa20695a099bf23b9385fb0e4`: failed only at step `Verify daemon start postconditions and RC exit status propagation` (step 22). The prior step `Verify DNSMasq failed-start rollback and lock contract` (step 10) PASSed after the declaration matcher correction.
- Root cause is another stale matcher in the workflow's inline Python source contract: it extracted `fill_dnsmasq_servers(void)` as `servers_writer` and then searched that compatibility wrapper for split-DNS snapshot and publication logic. Those operations now live in `fill_dnsmasq_servers_status(int *changed)`; the legacy wrapper delegates to that helper.
- Updated the inline checker to inspect the status implementation, assert the compatibility wrapper delegation, and verify the changed flag plus compare-before-publish guard. No production C code changed. The fix commit's exact-head DNSMasq Actions are pending at publication.
- PPPoE route-detector coverage integration `2eba65bd39c3c1a5d377bb40afac37da22948908` triggered PPPoE multi-WAN workflow `51776558980` plus workflow-size guard `51776558961`, AI docs `51776558990`, HTTPD `51776559053`, 802.1x `51776559101`, and MiniUPnP jobs; they were IN_PROGRESS at last check. No results are carried forward to this checker-fix SHA.

## 2026-12-25 — Wire the PPPoE-MWAN route detector regression into Actions

- The repository contains `trunk/user/pppoe/detect.sh` and its substantial `tests/detect_status.sh` harness covering owner-only firewall cleanup, policy table/selector rollback, peer-up/down reconciliation and route snapshots. The dedicated workflow `.github/workflows/pppoe-mwan-lifecycle.yml` previously filtered and executed only `mwan.sh` plus `tests/mwan_lifecycle.sh`; it did not include the route detector or its test in either push/PR filters and never ran the existing route-policy regression.
- Added both detector files to push and pull-request path filters; added Bash syntax checks and execution of `tests/detect_status.sh` to the existing dedicated workflow. This turns an orphaned route-policy regression into a required run whenever either the detector or its test changes. No production routing behavior changed.
- The checker-signature fix at `0912ee2c153a01caa20695a099bf23b9385fb0e4` is currently validating: DNSMasq lifecycle `51776297610` is IN_PROGRESS, alongside HTTPD `51776297577`, 802.1x `51776297578`, and several MiniUPnP checks; completed MiniUPnP checks `51776297587`, `51776297858`, `51776297562`, `51776297533` and AI handoff `51776297583` PASS on that exact SHA. The current workflow-integration commit's exact-head Actions are pending at publication. No local full checkout was available.

## 2026-12-25 — Correct DNSMasq status-helper declaration matcher

- Exact-head run `51776062100` on `31b9171fe99de14d31853649031d4a537b481d80` again failed only in `Verify DNSMasq failed-start rollback and lock contract`, now at checker line 235. The production declaration is `int\nfill_dnsmasq_servers_status(int *changed)`, not `static int\n...`; previous repair had changed the wrapper selection but assumed the wrong storage class for the implementation.
- Corrected the checker to match the actual non-static `int` definition. The same source read independently confirms `int\nfill_dnsmasq_servers(void)` for the compatibility wrapper. No production C source changed.
- On `31b9171`, HTTPD `51776062114`, AI handoff `51776062113`, 802.1x `51776062155`, and all six triggered MiniUPnP workflows PASS; DNSMasq lifecycle `51776062100` is the sole failure. This follow-up's exact-head Actions are pending at publication; no full local checkout was available.

## 2026-12-25 19:12:48 — Align DNSMasq rollback checker with the split-DNS status helper

- Exact-head DNSMasq lifecycle run `51775626907` on `98387b7626ed150cfa83d306987103e3eb204358` passed the preceding generated-file, GNU89, DNSMasq file, restart-policy and NVRAM-option checks, then failed only in `scripts/check_dnsmasq_start_rollback.py:236`. Its source matcher still extracted the compatibility `fill_dnsmasq_servers(void)` wrapper, so it could not find the overlay loader moved into `fill_dnsmasq_servers_status(int *changed)`.
- The checker now inspects the status implementation for the last-known-good overlay failure guard and separately verifies that the legacy entry point delegates to it. No firmware C source changed.
- On the same prior SHA, HTTPD `51775626913`, workflow-size guard `51775626899`, AI handoff `51775626971`, all six triggered MiniUPnP checks and 802.1x `51775626882` PASS; DNSMasq lifecycle is the sole failed check. This descendant's exact-head Actions are pending at publication; no local full-checkout test was available. L3/L4 for the latest source remain NOT VERIFIED.

## 2026-12-25 19:08:47 — Align DNSMasq split-DNS source contracts with the status API

- Main source commit `a5bb534a6c22983ab7e907f46bf38f778a8533eb` added `fill_dnsmasq_servers_status(int *changed)`, compare-before-publish behavior and a sticky DNSMasq reload request. Two exact-head Actions failures were stale source contracts, not production regressions: HTTPD `51775034967` still expected the old resolver call and old log text; DNSMasq lifecycle `51775034343` still extracted the legacy wrapper instead of the status implementation.
- Updated `scripts/check_dnsmasq_integer_options.py` to validate the implementation helper, legacy wrapper delegation, changed flag and unchanged-content comparison. Updated the HTTPD source contract to the new resolver status call and diagnostic strings. No production C source changed in this checker repair.
- Base-SHA evidence: split-DNS reload `51775034667`, workflow-size guard `51775034312`, and AI handoff docs `51775034741` PASS on `a5bb534a6c22983ab7e907f46bf38f778a8533eb`; HTTPD `51775034967` and DNSMasq lifecycle `51775034343` failed at the stale assertions above. This commit's exact-head Actions are pending at publication; no local full-checkout host test was available. L3/L4 for the latest source remain NOT VERIFIED.

## 2026-12-25 — Propagate PPP IPv6-down resolver refresh failures

- `ipv6down_main()` previously called `wan6_down()` and then discarded the result of `refresh_resolvconf_nonfatal("PPP IPv6 down", 0)`. This could return success to the PPP callback after resolver publication or DNSMasq reload failed.
- The callback now accumulates the resolver result after IPv6 teardown, preserving an earlier teardown error and still releasing the session lock before returning.
- Extended the WAN route-status source contract to require teardown → resolver refresh → status accumulation → unlock → return ordering.

## 2026-12-25 — Repair PPP VPN DNS source contracts and restore workflow-size headroom

- The PPP VPN up callback fix in `9554ecb` changed the resolver call from a discarded one-line expression to a captured `refresh_status` whose error is accumulated and logged. The VPN client source checker still expected the old one-line form; updated it to assert the ordered status propagation and diagnostic.
- HTTPD `51774063331` exposed an undefined `body` helper in the DNSMasq source-contract heredoc; use its declared `function_body` helper for the PPP callback.
- Workflow-size run `51774063318` measured `.github/workflows/httpd-security.yml` at 486681 bytes, 281 bytes over the 475 KiB limit. Removed six assertions duplicated verbatim against the same unchanged source variables; retain each unique safety assertion.

## 2026-12-25 — Propagate PPP VPN client DNS resolver refresh failures

- `ipup_vpnc_main()` committed the pushed DNS snapshot but ignored the return from `refresh_resolvconf_nonfatal("VPN client DNS update", 0)`. The callback could therefore report success despite resolver/DNSMasq publication failure.
- The callback now accumulates the refresh result and logs the failure without replacing an earlier callback error.
- Added source-order regression checks in VPN lifecycle and HTTPD workflows. The HTTPD contract already checks the OpenVPN multiline status-propagation change from `97ae9dc`.

## 2026-12-25 — Propagate OpenVPN client DNS resolver refresh failures

- `on_client_ifup()` stored the pushed DNS snapshot but ignored the return from `refresh_resolvconf_nonfatal("OpenVPN client DNS update", 0)`, allowing the callback to report success after resolver/DNSMasq publication failed.
- The callback now accumulates the refresh status after a successful NVRAM write and logs failures without overwriting an earlier error.
- Added a source-order regression to the VPN server lifecycle checker. The adjacent checker NameError was corrected in `107e111a5f5d47527ef743c45ea34e0adfbf22e7`.

## 2026-12-25 — Align VPN DNS cleanup contract after resolver-retry change

- The VPN restore source checker had two independent stale contracts. The first expected the old `else if` branch and was repaired in `a451247035c3fcd0342ce8199e7b37c6253f3a22`; its exact HTTPD, workflow-size and AI handoff runs passed.
- Exact VPN server lifecycle run `51772635543` then exposed a second stale ordered assertion: it required an old generic `if (status != 0)` before domain snapshot cleanup, although current code first retries resolver reconciliation and then attempts domain cleanup independently. Updated the assertion to verify snapshot-read → retry decision → domain clear → final error publication, without weakening the production contract.
- The actual DNS retry policy passed its dedicated GNU89/ASan/UBSan workflow `51772033850` on production SHA `30a642c`; DHCPv6 DNS retry and its consumer suites passed on `5f9381a` as recorded in the handoff.

## 2026-12-25 — Deduplicate WAN post-link hook dispatch across LED/NVRAM retries

- In `dl_handle_link_wan()`, WAN state refresh may repeat while an LED selector read or NVRAM mirror publication is still failing. The previous code queued `post_wan_script.sh` whenever `dl_counter_total > 1`, so a refresh retry with no new physical link transition could replay the user hook every polling cycle.
- Captured `dl_status_wan_old` before the handler updates it and added `detect_link_wan_notification_required()`. Notifications now require an actual old/current status difference and the existing startup grace period; the first known state uses the `-1` sentinel and is still notified once. Added GNU89 ASan/UBSan policy tests for initial down/up, real transitions, unchanged retry samples and grace period.
- Atomic production/test/workflow commit: `cea73952275b761bddb9286551908d5ebf5bbb88`. Exact detect-link run `51770587683` PASS; HTTPD `51770587670`, workflow-size guard `51770587689`, AI handoff `51770587719`, RC LED `51770587710`, AP/router `51770587612`, singleton launch `51770587664`, WAN IPv4 `51770587687`, USB modem identity `51770587686`, and process inventory artifact `51770587688` PASS. XY-C1 `51770587722`, NVRAM audit `51770587661`, Process lifecycle fail-closed `51770587656`, and USB storage hotplug `51770587701` were IN_PROGRESS at last poll.

## 2026-12-25 — Process the first valid WAN PHY sample even when link-down

- The initial implementation `e177ffef4216f01d70ba8658cdc39a1feb355523` already called `dl_publish_wan_nvram_status()` unconditionally; the residual defect was that `dl_status_wan_old` initialized to zero, making the first valid down sample skip the remaining WAN handler.
- Changed the previous-state sentinel to `-1` in `e3e93703fab60898939e0b753f892d8284fc0382` and expanded the policy regression. Its first exact run failed due to a malformed comment terminator; corrected in `2be5691548888786d7b9b5189b52951ae019dfa5`. Exact detect-link run `51770253396` PASS on `2be569...`; HTTPD `51770253467` and process inventory artifact `51770253420` PASS. The earlier e3 failure is not a passing result.
- Earlier XY-C1 run `51768923158` on `e177ff...` passed Build XY-C1, TRX verification and artifact upload. Current `cea7395...` build remained pending at last poll; do not extend the earlier L3 claim to the current SHA.

## 2026-12-25 — Bound EINTR retry for NVRAM device opens

- Concurrent commit `dca98151cb57a3091806cffd8db61a5fae324e09` routes the NVRAM adapter's get/getall/set/commit/clear opens through `nvram_device_open()`, combining `O_RDWR|O_CLOEXEC` with the shared finite EINTR retry helper. Added transient EINTR, persistent EINTR exhaustion, non-EINTR single-attempt and CLOEXEC tests.
- Exact NVRAM audit `51770093385` on `dca981...` was cancelled by a later push; no PASS is claimed. The current-SHA audit `51770587661` was still in progress.

## 2026-12-25 — Close PPPoE no-peer, DNSMasq and firewall snapshot interruption gaps

- PPPoE-MWAN: fixed the all-peers-unavailable path so the detector removes only its owned routes/rules, leaves an independent main default untouched, avoids empty default-route replacement and skips static-client marks for absent peer tables. Added no-peer and unavailable-static-peer regressions; exact WAN route run `51768851578` PASS on `5ce126d70f6ed6fd0150279fa00002f79a15212e`.
- DNSMasq: bounded repeated EINTR on config unlink, staged-file and directory fsync, and directory open. Fault injection covers transient retry, persistent retry exhaustion and preservation of the existing published config. Exact DNSMasq lifecycle run `51765472894` PASS on `8fbc60ad157f614aeb99c47e37fd9d3574d39f97`.
- Firewall snapshot lifecycle: bounded EINTR around mkstemp, F_GETFD/F_SETFD, fchmod and unlink. Added transient, persistent and non-EINTR fault-injection tests for each operation. Exact Firewall Startup Stability run `51767836182` PASS on `66b6287d67932cd417b2ba4880179520a44d129d`.
- CI maintenance: repaired exact-source checker expectations after helper extraction and cleaned HTTPD inline-Python indentation regressions; exact HTTPD, RC LED, workflow-size and AI handoff runs `51769083017`, `51769083178`, `51769082995`, `51769082990` PASS on `cc9ca6f596069487376b2546871c2a9640597839`. Current main `8121fcdaf3a15c93ea4fc27fb49a50db911ef0cf` AI handoff, 802.1x and six MiniUPnP regression workflows PASS.
- Remaining verification boundary: XY-C1 build/TRX/artifact run `51768923158` and NVRAM audit `51768923239` were still IN_PROGRESS on `e177ffef4216f01d70ba8658cdc39a1feb355523`; firmware L3 and physical-router L4 are not verified. No local firmware build was run.

## 2026-12-25 — Fix initial WAN-down state publication to NVRAM

- The first successful PHY sample can be WAN-down while both `dl_status_wan` and `dl_status_wan_old` are initialized to zero. The existing change-only condition then skipped `dl_handle_link_wan()` and never called `dl_publish_wan_nvram_status()`, leaving the `link_wan` mirror at a stale previous value.
- Added `detect_link_wan_status_refresh_required()` so a current state differing from the last successfully published NVRAM value triggers the handler even when the physical link did not transition. The NVRAM publication helper only advances its cached value after a successful write, so failed initial publication retries on subsequent polls.
- Added policy regressions for initial-down and initial-up publication, suppressing duplicates after success, changed state, LED selector read failures, and retry while publication remains unconfirmed. Exact-source detect_link workflow `51768923264` PASS; WAN IPv4 `51768923433`, AP/router `51768923225`, singleton launch `51768923276`, HTTPD `51768923315`, USB hotplug `51768923320`, USB modem `51768923238`, process inventory `51768923299`, size guard `51768923130`, and AI docs `51768923303` PASS on source SHA `e177ffef4216f01d70ba8658cdc39a1feb355523`.
- The first RC LED integration check failed only because its source assertion encoded the old inline condition; updated it in `cc9ca6f596069487376b2546871c2a9640597839`. Exact RC LED `51769083178`, HTTPD `51769083017`, size guard `51769082995`, and AI docs `51769082990` PASS. XY-C1 #51768923158 was still in Build XY-C1; TRX/artifact pending, so firmware L3 remains unverified. NVRAM #51768923239 and process lifecycle #51768923335 were pending.

## 2026-12-25 — Repair exact HTTPD Python checker indentation

- Repeated exact-head HTTPD runs exposed several over-indented statements in inline Python heredocs (Samba shared-folder boundary, root-managed AliDDNS staging, and Shadowsocks/update-route wiring). Used the first causal job log for each SHA and made small workflow-only descendant fixes; intermediate SHAs with later checker failures were not marked PASS.
- Final indentation repair is `f0bd4a5fdd619a5d5c5f7cbd70e2c4ea3bf08458`; exact HTTPD `51768466847`, AI handoff `51768466815`, and workflow-size guard `51768466860` PASS.

## 2026-12-25 — Accept dynamically allocated PPP WAN callback IFNAMEs

- Main base SHA: `e60f36bd1d4f5f603316bcb5330df41a1873e043`; resulting commit: THIS COMMIT.
- `mwan.sh` supports up to 255 PPPoE-MWAN sessions with `LINKNAME wan0..wan254`, and the kernel PPP generic driver allocates PPP unit IDs dynamically starting at 0. But WAN callbacks passed the numeric `pppN` IFNAME through a parser capped at `VPNC_PPP_UNIT=5` and a second validator with the same cap. The constant is the VPN client's `minunit`, so valid WAN callbacks for `ppp5+` were rejected before the already-correct LINKNAME-to-logical-WAN mapping.
- Updated both IFNAME gates to `INT_MAX`; strict canonical parsing, link identity checks and callback-generation fencing remain unchanged. Added regression boundaries for `ppp254`, `ppp2147483646` and rejected `ppp2147483647`.
- Updated `scripts/check_ppp_mwan_callback_identity.py` to enforce both gates and the HTTPD workflow's mirrored source assertion to expect the new parser cap. Current HTTPD workflow size remains 486340 bytes (budget 486400).
- At the start of this slice, workflow size guard #51756467426 PASS; HTTPD #51756467401 and AI docs #51756467398 were in progress on parent `e60f36bd1d4f5f603316bcb5330df41a1873e043`. New exact-head test results are pending.

## 2026-12-25 — Make HTTPD resolver prototype checker whitespace-tolerant

- Main base SHA: `210ea6c7f82cb7ea9115ef31a206d203bb35db1b`; resulting commit: THIS COMMIT.
- HTTPD Authentication/Security run #51755436877 on `cb869e0...` and #51755515647 on `210ea6c...` both failed at inline Python line 164. The previous checker-only update compared a literal single space after `int`, while `rc.h` uses two spaces in its existing prototype formatting (`int  refresh_resolvconf_nonfatal(...)`).
- Replaced both literal checks with `re.search(r"\\bint\\s+...")` assertions for `refresh_resolvconf_nonfatal()` and `refresh_resolvconf_nonfatal_no_notify()`, and imported `re`. This preserves the required return type and exact argument contract without brittle whitespace matching. No production C changed.
- The same job's DNSMasq generated-file step had passed its C compile/run regressions and earlier source assertions before reaching this prototype assertion; HTTPD tests after the failing step were skipped. On `cb869e0...`, AI docs #51755436882 and 802.1x #51755436917 passed; workflow-size guard #51755436866 passed. Exact HTTPD rerun pending.

## 2026-12-25 — Align HTTPD security workflow with status-returning resolver API

- Main base SHA: `75a55579ad92aaa25850854db31c45698710083c`; resulting commit: THIS COMMIT.
- Exact-head HTTPD Authentication and Security run `51754551700` on source `828ccfaf...` completed with failure in the DNSMasq generated-file trust-boundary inline checker at Python line 164. All preceding compile/policy, safe-read, resolver publication, DNSMasq reload, lifecycle and file-safety steps passed.
- The lone failing assertion expected `void refresh_resolvconf_nonfatal(...)` in `rc.h`. The VPN resolver cleanup production change at `828ccfaf...` intentionally changed the API to `int`, and current `rc.h` declares both `refresh_resolvconf_nonfatal()` and `refresh_resolvconf_nonfatal_no_notify()` as `int`.
- Updated the workflow source contract to require both current `int` prototypes. No production code or regression fixture changed.
- On parent `828ccfaf...`, exact VPN checker repair #51754894547 PASS and AI handoff #51754894634 PASS; WAN route, NFS, Wireless radio, Process lifecycle, NVRAM and 802.1x runs on the prior source SHA were PASS. XY-C1 #51754552085 and Wireless DBDC #51754552173 were still running. Main subsequently advanced through PPPoE-MWAN callback identity commits `127b4ab...` and `75a555...`; their exact-head validations were still running at last poll.

## 2026-12-25 — Align VPN DNS checker with resolver status propagation

- Main base SHA: `828ccfaf24fc4c8f2cfd5addd3082c0a5500f6eb`; resulting commit: THIS COMMIT.
- Exact-head VPN server lifecycle run `51754552231` failed at `scripts/check_vpn_client_nvram_state.py:182` after the preceding VPN policy/compile tests passed. The source checker still expected the old statement-style `refresh_resolvconf_nonfatal("VPN client DNS removal", 0);` and therefore did not match the new status-returning resolver cleanup.
- Updated the checker to require successful clearing of `vpnc_dns_t`, capture of `refresh_resolvconf_nonfatal()` into `refresh_status`, accumulation of that status, and independent domain-snapshot cleanup. No production C code changed in this checker-only repair.
- Exact-head WAN route regression `51754551586` PASS (69 steps); NFS lifecycle regression `51754551607` PASS. XY-C1 `51754552085` was still in cross-build; TRX verification/artifact upload had not run at last poll. NVRAM audit and AI handoff exact-head runs remain to be checked on the resulting SHA.

## 2026-12-25 — Propagate resolver refresh errors from VPN DNS teardown

- Main base SHA: `cc8d65eb15e5b772b1b1a717e8d3324836b8081e`; resulting commit: THIS COMMIT.
- `restore_dns_from_vpnc()` cleared `vpnc_dns_t` and called the deliberately nonfatal `refresh_resolvconf_nonfatal()` without observing its status. When resolver publication failed, the resolver updater retained the last-known-good file (which could still contain the VPN nameserver), but VPN teardown returned success and hid the incomplete cleanup.
- The nonfatal resolver wrappers now return the underlying `update_resolvconf()` status while continuing to keep WAN connectivity up; existing callers that do not need the status remain unchanged. VPN DNS teardown captures and accumulates that result while still attempting independent domain-snapshot cleanup, so stop/ip-down paths report an incomplete resolver rebuild without preventing link teardown.
- Added exact-source regression assertions for the wrapper return path, updated public prototypes, VPN cleanup aggregation, and continued domain cleanup. The VPN workflow is triggered by all changed source/checker paths. No local MIPS build or physical-router test was run; validate the exact commit with VPN lifecycle and WAN route Actions.

## 2026-12-25 — Sync process-lifecycle optional daemon contracts

- Main base SHA: `8bb7107017b511a308f53267cc2690739f21f252`; resulting commit: THIS COMMIT.
- Exact dfe-head Process inventory/lifecycle run `51751813680`, job `159986218085`, failed in `scripts/check_process_lifecycle_integration.py:3274` with `ValueError: substring not found`. Earlier LLTD PID-file, process inventory, procps bounded-open and daemon startup checks passed; the stale optional-daemon loop still demanded inline declarations such as `int dnsforwarder_start_status = start_dnsforwarder();`.
- Current PID 1 deliberately gates DNS Forwarder, vlmcsd and iperf3 behind `protected_listeners_boot_start_allowed`, starting behind verified firewall readiness and calling each stop path otherwise. The checker now separates unguarded optional services (SkipDBv2, SCUT, MentoHUST) from protected wildcard listeners and asserts each gate/start/containment/diagnostic/first-error path. No production C changed.
- AliyunDrive checker contract fix is on main as `8bb7107017b511a308f53267cc2690739f21f252`; its new exact-head workflow `51752345966` and AI docs `51752345940` were IN_PROGRESS at last poll. VPN lifecycle `51752179683` and AI docs `51752179729` on SHA `0120181` both completed PASS. NVRAM audit `51751813901` completed PASS; XY-C1 build/ TRX/artifact job `51751813779` remained IN_PROGRESS. No local MIPS build or physical-router test was run.

## 2026-12-25 — Align AliyunDrive WebDAV boot contract with firewall gate

- Main base SHA: `0120181d7c3e815c606b1809adcb66dd82b99d0b`; resulting commit: THIS COMMIT.
- Exact-head AliyunDrive WebDAV lifecycle run `51751814181`, job `159986327492`, passed PID 1 required-boot-environment, persistent startup/shutdown script status, system-time and switch-link integration checks, then failed only the checker assertion that expected unconditional `int aldriver_start_status = start_aldriver();`.
- Current `services.c` correctly starts wildcard-bound WebDAV only when `protected_listeners_boot_start_allowed` is true; on an unverified router INPUT firewall it logs the skip and calls `stop_aldriver()` to contain an existing listener. The source contract now requires both branches, the diagnostic and first-error aggregation; no production C or daemon code changed.
- VPNC source-contract repair commit `0120181d7c3e815c606b1809adcb66dd82b99d0b` triggered VPN server lifecycle run `51752179683` (QUEUED at last check). Its AI docs companion `51752179729` was IN_PROGRESS. On parent dfe SHA, Firewall Startup `51751813688`, Shadowsocks `51751813695`, DNS Forwarder `51751814001`, PID 1 `51751813691`, WAN route `51751814142`, SSHD `51751814084`, AdGuardHome `51751813990`, and AI docs `51751813942` all PASS. XY-C1 `51751813779` and NVRAM `51751813901` remained in progress; no local MIPS or physical-router test was run.

## 2026-12-25 — Refresh VPNC startup helper source contract

- Main base SHA: `dfe273352430b405fb755cf7d46812d42d7ff26c`; resulting commit: THIS COMMIT.
- Exact-head VPN server lifecycle run `51751813703` failed at `scripts/check_vpn_server_lifecycle.py:1319` after the GNU89 ASan/UBSan detached-xl2tpd readiness regression passed. The checker still expected inline comparisons `xl2tpd_status == 1` / `< 0`; current `vpn_client.c` correctly centralizes the fresh-start/already-running decision in `xl2tpd_start_policy_vpnc_connect_required(xl2tpd_status)`.
- The checker now verifies the production helper call, helper definition, and its existing C regression covering fresh status 0, shared-running status 1, absent/failure, UNKNOWN and invalid positive status. No VPN production C source or policy test changed; this is a source-contract repair only.
- On base SHA `dfe273352430b405fb755cf7d46812d42d7ff26c`, PASS: Firewall Startup `51751813688`, Shadowsocks `51751813695`, DNS Forwarder `51751814001`, PID 1 queue `51751813691`, WAN route `51751814142`, AI handoff docs `51751813942`. IN_PROGRESS: XY-C1 `51751813779`, NVRAM audit `51751813901`. QUEUED at last poll: SSHD `51751814084`, AdGuardHome `51751813990`. No local MIPS build or physical-router test was run.

## 2026-12-25 — Gate DNS Forwarder and synchronize protected-listener checks

- Main base SHA: `f9585f5a3bbd2f4a31d0df51bf622854e840223a`; resulting commit: THIS COMMIT.
- Review of `dns-forwarder-1.2.1/hev-main.c` confirms its listener default is `0.0.0.0`; the web UI exposes a configurable bind-IP field and the launcher passes it to the daemon. PID 1 previously launched DNS Forwarder unconditionally, with no guarantee the configured bind is loopback or LAN-only. It now starts only when `protected_listeners_boot_start_allowed` is true, otherwise calls `stop_dnsforwarder()` to contain a pre-existing process and preserves the first startup/containment error.
- Exact-head Firewall Startup Stability `51751207603`, PID 1 queue `51751207723`, AI handoff docs `51751207374`, and SSHD rollback `51751207391` PASS on base SHA `f9585f5a3bbd2f4a31d0df51bf622854e840223a`. Shadowsocks lifecycle `51751207463` and AdGuardHome config security `51751207436` failed only at their stale unconditional-boot source assertions after the shell/lifecycle/config tests passed; their checker contracts now assert the firewall gate and containment path. DNS Forwarder launch `51751207611` was IN_PROGRESS at last poll; XY-C1 firmware validation `51751207558` was IN_PROGRESS.
- The new Firewall Startup source-contract inventory includes APP_DNSFORWARDER, and the DNS, Shadowsocks and AdGuardHome service-specific checkers now enforce the same gate. No local MIPS build or physical-router test was run; exact-head Actions on this commit are the verification boundary.

## 2026-12-25 — Gate Shadowsocks wildcard SOCKS listener on firewall readiness

- Main base SHA: `e3a5758a46463608b0442c303189ff075010429c`; resulting commit: THIS COMMIT.
- Review of `trunk/user/shadowsocks/ss/genssconfig.lua` confirmed its SOCKS5 inbound uses `local_address = "0.0.0.0"`; the V2Ray/Xray local inbound also leaves the listen address at its wildcard default. The Shadowsocks shell launcher prepares transparent-proxy NAT rules but does not establish the router's inbound filter. PID 1 previously started the local-only-compatible firmware-restore path even when firewall readiness was unverified.
- Gated `start_ss_for_firmware_restore()` with `protected_listeners_boot_start_allowed`; on a rejected boot, use the serialized `stop_ss()` path to contain any existing listener. First-error aggregation is preserved. The Firewall Startup source contract now includes `APP_SHADOWSOCKS`.
- AdGuardHome wildcard UI/DNS gating is committed on parent SHA `e3a5758a46463608b0442c303189ff075010429c`; its Firewall Startup run `51750959633` was QUEUED at this checkpoint. No local MIPS compile or physical-router validation was run; recheck both exact-head workflows after this commit.

## 2026-12-25 — Gate AdGuardHome wildcard listeners on firewall readiness

- Main base SHA: `5b469038077315da65b4a3e13fb270c21eeec56b`; resulting commit: THIS COMMIT.
- Source review found AdGuardHome's generated default config binds its management UI to `0.0.0.0:3030` and DNS to `0.0.0.0:5335`. Its launcher installs/removes DNS PREROUTING redirection and edits dnsmasq upstream, but does not establish the router INPUT filter protecting the wildcard web UI. Unlike HTTPD, ttyd, AliyunDrive WebDAV, vlmcsd and iperf3, PID 1 started AdGuardHome regardless of `protected_listeners_boot_start_allowed`.
- Gated `start_adguardhome()` with that shared verified-firewall flag and call `stop_adguardhome()` when the gate is closed, preserving the first startup/containment error. The firewall source-contract workflow now requires both branches for `APP_ADGUARDHOME`; the existing compiled policy test already covers the gate's router/AP-mode semantics.
- Exact base SHA `5b469038077315da65b4a3e13fb270c21eeec56b`: PID 1 queue run `51750623335` PASS, AI handoff docs run `51750623221` PASS, HTTPD authentication/security run `51750623351` PASS. SSHD checker commit `05c2f8b` run `51750443137` PASS on its own exact SHA. No local toolchain or physical-router test was run; await new-head Firewall Startup workflow for this C-source change.

## 2026-12-25 — Align PID 1 listener contract with protected-firewall gate

- Beijing time 2026-12-25 15:55 CST (UTC+8); base main SHA: `05c2f8b4640aa5f80bb1f67df4febef358ee2c76`; resulting commit: THIS COMMIT.
- Main's firewall startup gate now covers administrative and optional wildcard-bound listeners. The exact SHA `d4e6e28cf1d47a0ce590a3c626ec2933dd37a140` Firewall Startup Stability run `51750165362` passed, but PID 1 notification queue run `51750165400` failed at its APP_TTYD source assertion because the workflow still expected an unconditional `int ttyd_start_status = start_ttyd();` and the old log text.
- Replaced those assertions with the actual `protected_listeners_boot_start_allowed` gate, the start and stop/containment calls, and the aggregated status check. The checker-only SSHD repair landed independently as `05c2f8b4640aa5f80bb1f67df4febef358ee2c76`; its exact-head SSH workflow `51750443137` was in progress at the last poll. No firmware C source or local test was changed/performed in this slice.
- Recheck PID 1 and AI handoff Actions on the resulting exact SHA; inspect the SSHD run for the checker repair and do not transfer its state to a different SHA. XY-C1/NVRAM and other network workflows remain independently pending; no L3/L4 claim.

## 2026-12-25 — Rebuild PPPoE-MWAN stateful regression from intact base

- The exact SHA `255b1e933b1016a8d51519989565a01064d4f693` fixed the production script helper placement, but WAN-route Actions then exposed a second splice error in the test harness: the inserted repeated-run section had landed inside a later test command, producing a shell syntax failure. Rebuilt the test file from its intact pre-change version, then inserted the stateful rule/route mock and scenarios at unique complete-line anchors.
- The rebuilt regression now checks repeat-event idempotence, stale peer removal, and rule-inspection/deletion/table-flush failures before new policy. CI on the new exact SHA is required; no local shell run is claimed.

## 2026-12-25 — Repair PPPoE-MWAN route helper placement after failing CI

- Exact SHA `46f5c588dcab4f28f10626a1371f0f8322ad961a` exposed a malformed source splice: the generated route-rule parser was split around the lock/main section and its remaining lines were stranded after the script's terminal `exit`, causing Bash syntax failure. Rebuilt `detect.sh` from the intact pre-helper prefix and single intact main-script tail, inserted complete parser/cleanup functions before lock acquisition, and retained cleanup before new policy construction.
- The stateful regression remains in place; the follow-up exact-head WAN and XY-C1 workflows must pass before this change is considered validated.

## 2026-12-25 — Reconcile PPPoE-MWAN policy routes on every WAN transition

- `wan_up_internal_with_route_status()` and `wan_down_internal()` both invoke `/usr/bin/detect.sh`. The detector previously removed only owner-tagged iptables rules; it never retired the matching per-peer `ip rule fwmark 2N table 2N0` or the table's default route. A later WAN-up/down event could therefore leave a disconnected peer's route active, retain an obsolete gateway, and make a subsequent `ip route add` fail because the table already had a default route.
- Added a strict parser for the exact managed fwmark/table tuple shown by `ip rule show`; each matching rule is deleted and only its corresponding private table is flushed. Failure of rule inspection/deletion/table cleanup poisons cleanup and blocks new firewall/routing policy. Per-peer routes use `ip route replace` after cleanup.
- Extended the stateful shell mock to retain ip-rule and route-table state across invocations. New regressions exercise repeated WAN reconciliation with a changed PPP0 address, peer disappearance, and fail-closed route cleanup errors. Exact-head WAN-route Actions must pass before claiming this slice validated.

## 2026-12-25 — Compare ASUS DDNS suffix using DNS case rules

- The ASUS managed-suffix check used byte-sensitive `memcmp`, while DNS hostnames are case-insensitive. Valid mixed/uppercase names could be rejected even though the general hostname policy accepts them. Added a bounded ASCII-only case fold for the suffix and regression cases with uppercase/mixed-case names, retaining the exact suffix boundary and existing root-dot handling.

## 2026-12-25 — Correct the 254-octet unrooted DNS fixture

- The exact-head DDNS regression exposed a fixture arithmetic error: the unrooted test omitted the separator between its final two labels, so its generated length was 251 instead of the asserted 254. Added the missing dot; the test now actually exercises the intended over-limit hostname. Production validator unchanged.

## 2026-12-25 — Enforce DNS presentation length with and without the root dot

- Boundary review found the DDNS hostname validator allowed 254 characters even without a terminal root dot. DNS presentation allows at most 253 text characters without the dot, while 254 is valid only when the final character is the root dot.
- Split the length bound by presentation form and added a sanitizer-backed pair of boundary tests: a 254-character rooted name remains valid; an unrooted 254-character name is rejected. The OpenVPN source checker now pins both bounds.

## 2026-12-25 — Fix OpenVPN hostname checker source binding

- Exact SHA `fd57bd9dfb555a63dde7c84d4a5f2f535ec868da` OpenVPN run `51744254404` compiled and passed all seven sanitizer-backed policy tests, including the 254-character root-dot fixture, but its source-contract step raised `NameError`: the new assertion referenced `vpn_openvpn` while the checker already names that file's content `source`.
- Corrected the assertion to inspect the existing `source` binding. No firmware code or test fixture changed in this follow-up. Exact-head Actions will confirm the checker correction.

## 2026-12-25 — Account for earlier output-pointer rejection in MTK port contract

- Tightened the new integration check so `phy_status_port_bytes()` may reject null output pointers before the newly added port guard, while still requiring the unsupported-port rejection to occur before its hardware ioctl. This preserves the implementation's early argument validation rather than weakening it.

## 2026-12-25 — Guard MTK switch status and link-control API port IDs

- A follow-up backend parity audit found that the MTK low-level per-port APIs still forwarded arbitrary port IDs to the switch ioctl, while the RTL8367 equivalents rejected unsupported IDs. The guarded CLI did not cover internal callers of `phy_status_port_link()`, `phy_status_port_speed()`, `phy_set_link_port()`, or `phy_status_port_bytes()`.
- Reused the MTK backend's explicit UAPI-port whitelist in all four public per-port wrappers, returning `-EINVAL` before issuing the ioctl. Negative signed IDs become unsupported when converted to the unsigned lookup key; the existing policy unit test includes the `UINT_MAX` rejection case.
- Added a source-integration regression to the switch workflow to ensure all four wrappers guard before ioctl. The existing ASan/UBSan policy test exercises whitelist membership. Exact-head Actions must confirm the change.

## 2026-12-25 — Accept maximum-length fully-qualified OpenVPN hostnames

- Review of the new final OpenVPN endpoint guard found an edge-case incompatibility in `openvpn_safe_remote_host()`: it rejected any text length above 253 before removing a terminal DNS root dot. A valid 253-character DNS name written with its trailing dot is 254 characters and was therefore rejected even though the DDNS policy accepts it.
- Moved the 253-character bound after root-dot normalization. Added a sanitizer-backed 254-character fully-qualified hostname regression and a source-order assertion so the limit remains applied to the DNS name rather than its presentation dot.
- Exact-head Actions are required to validate this fix; no firmware build or router test is claimed here.

## 2026-12-25 — Align VPN server lifecycle source check with checked WAN endpoint reads

- The exact SHA `0877c661708505e166e07ac74c64e5ba313a4cb2` VPN server lifecycle run `51743835525` passed its sanitizer-backed C regressions but failed the static source checker because it still expected the retired `get_wan_unit_value()` call and direct-pointer validation.
- The current exporter uses `get_wan_unit_value_copy_status()`, validates the copied IPv4 literal, aborts on read errors, and only considers IPv4 after a clean IPv6 miss. Updated the checker to assert this checked-copy sequence and the final `openvpn_safe_remote_host()` guard before emitting the `remote` directive. No production behavior changed.
- The same source-checker failure must be considered resolved only when the workflow passes on this exact follow-up SHA.

## 2026-12-24 — Correct C escape sequences in hostname injection regression

- Reviewed the newly added DDNS hostname injection test source and found its generated C literals had one excess backslash: the supposed newline case tested a literal backslash-plus-`n`, and the empty-result assertion used a multi-character constant instead of `'\\0'`. Corrected the C escape sequences so the test passes an actual newline at runtime and compares the real NUL terminator. Added a comment-marker case as well.
- The hostname validator implementation itself is unchanged. Exact-head Actions will compile this corrected regression under `-Werror`.

## 2026-12-24 — Reject unsafe DDNS names before OpenVPN remote directive export

- Review of the new caller-owned endpoint showed a separate output-validation gap: a DDNS hostname containing a newline or other configuration syntax was copied verbatim into `fprintf(fp, "remote %s %d\\n", ...)`. This could turn NVRAM-controlled text into additional OpenVPN client directives in an exported profile.
- Added a bounded ASCII DNS-name validator (label length, label characters, hyphen placement, at least two labels, optional trailing root dot and total length) and applied it to primary and secondary DDNS host selection. This rejects whitespace/control characters, semicolons, quotes, backslashes, empty labels and overlong labels before the value reaches the OpenVPN config writer.
- Added sanitizer-backed regression cases for newline/directive injection, whitespace, separators and malformed DNS labels; retained valid ASCII/punycode names and fully-qualified trailing-dot names. Exact-head Actions are pending.

## 2026-12-24 — Make DDNS provider resolution order explicit

- Exact SHA `1327dca81f214a405647acc4aeeb3585c69bf4e0` OpenVPN regression run `51742251802` again passed all sanitizer-backed policy tests and the base OpenVPN checker, but the DDNS source contract still encoded the wrong textual order: it expected the `get_inadyn_system()` calls before `ddns_fqdn_select_status()`, although both were arguments inside that call. C does not guarantee argument evaluation order.
- Moved primary/secondary provider alias resolution into explicit local assignments after the NVRAM snapshot and before the pure selector call. Updated the static contract to enforce that sequence rather than relying on argument text order. This also makes the runtime evaluation order clear.

## 2026-12-24 — Correct escaped function-signature delimiter in DDNS checker

- A follow-up review of `50678ece1213d086ffa581b7b097f203ac17c785` found that the checker source encoded the function-signature delimiter as a literal backslash-plus-`n`, not Python's newline escape. Corrected the string literal so it locates the actual two-line C signature. This is a checker-only repair; the source and sanitizer-backed C policy test are unchanged.
- The previous failure remains documented against its exact SHA; exact-head Actions validation is pending.

## 2026-12-24 — Fix DDNS resolver source-check extraction

- Exact SHA `3d11923190e726364f9c4dfd9a2576a893a13cda` OpenVPN regression run `51741952437` / job `159954679106` passed all six sanitizer-backed C policy tests, including the new DDNS FQDN test, and passed the existing OpenVPN source contract. The added DDNS source checker then failed because its generic `body()` helper mistakes the `fields[] = {` array initializer (declared before the function's first statement) for the function's opening brace, so it never examined the actual resolver calls.
- Changed the checker to slice the resolver from its signature to the following compatibility-wrapper comment. This preserves ordering checks over the complete function, including its array declaration and snapshot/selection calls. No firmware source changed in this follow-up.

## 2026-12-24 — Tighten DDNS resolver invalid-input tests and workflow filters

- Reviewed the first OpenVPN endpoint patch before treating it as validated. The new host policy now clears a valid destination before rejecting a malformed input tuple; its regression explicitly verifies the distinction between a writable buffer with invalid inputs and a zero-length output.
- Corrected two static-checker expressions to compare the whitespace-compacted C call sites exactly. Also normalized the OpenVPN workflow push and pull-request path filters so each new DDNS source/test path appears exactly once in each block; the initial insertion had duplicated push entries and missed the pull-request block.
- No firmware behavior changed in this follow-up. Exact-head validation is pending.

## 2026-12-24 — Snapshot and own the OpenVPN exported DDNS endpoint

- `get_ddns_fqdn()` returned a pointer into the shared NVRAM cache. The OpenVPN client-profile exporter kept that pointer while opening/writing the staged configuration and running helpers that may read other NVRAM values; the hostname could therefore be overwritten before the `remote` directive was emitted. The same export path also used the unchecked `get_wan_unit_value()` cache pointer for its IPv4 fallback.
- Added a checked DDNS endpoint API that copies enable/provider/hostname fields under one NVRAM transaction, resolves the legacy provider precedence in a bounded pure policy helper, and returns a caller-owned string. The compatibility API now uses stable static storage. OpenVPN export aborts on DDNS or WAN address read failures and uses checked copied WAN IPv4 values.
- Added unit coverage for provider precedence, ASUS suffix rules, IPv6-tunnel exclusions, disabled/missing settings, ownership after source mutation, invalid inputs and overflow. The OpenVPN workflow now compiles the policy test with ASan/UBSan and verifies the snapshot/copy call path. Target firmware build remains separate from host policy validation.

## 2026-12-24 — Align firewall builder contract with IPv6 snapshot helper

- Exact SHA `b9817a9e9702e9bdf824c269b314fb5c14cea93f` Firewall Startup Stability run `51740092197` / job `159948737602` passed its earlier compiled policy and NVRAM tests, then the later generic source check raised `ValueError: substring not found`. The checker still treated `ip6t_filter_default(void)` as a rule-file builder, but it is now the compatibility wrapper that checked-reads NVRAM and delegates; the actual writer is `ip6t_filter_default_with_snapshot(int)`.
- Updated the generic check to validate both IPv4/IPv6 snapshot-taking writers for boolean validation before file creation, leaving normal checked-read requirements on the other builders. This changes only the test contract.

## 2026-12-24 — Keep HTTPD security workflow inside file-size budget

- Exact SHA `22e9ef9b3ce364cea867b588802d8aa89c97662f` workflow-size run `51739997082` / job `159948438969` detected `.github/workflows/httpd-security.yml` at 486,456 bytes, 56 bytes above its 486,400-byte budget. Compressed the newly-added IPv6 snapshot/wrapper source check without changing its assertions, leaving room below the enforced limit.
- This was a workflow-size guard failure, not a firmware or test failure. The compacted workflow will be rechecked on its new SHA.

## 2026-12-24 — Normalize whitespace in firewall default-policy source check

- Exact SHA `2c7e4509d4bfa7e238fcd96c264ba313b9de30ba` Firewall Startup Stability run `51739765592` / job `159947720940` passed all compiled firewall regressions through the checked NVRAM test (step 9), then failed the source check at Python line 241. IPv6 intentionally retains a legacy extra space before `"ACCEPT"` in the FORWARD default-policy `fprintf`; the new exact-string assertion rejected equivalent C output.
- Normalize whitespace in each extracted IPv4/IPv6 filter body before checking INPUT/FORWARD DROP-vs-ACCEPT expressions. Production behavior is unchanged; rerun is pending.

## 2026-12-24 — Preserve YAML/Python indentation in HTTPD workflow contract

- Reviewed the `46f4c59e09f9223f2c12b8ba7f4f96837f7236bb` diff immediately after creating the HTTPD firewall-source-check update and caught that the inserted multiline Python block was under-indented in the YAML `run: |` section. Corrected every inserted line to the block's established ten/fourteen-space indentation before treating that workflow revision as validated.
- No production files changed. The corrected workflow is committed separately so its exact SHA can be checked by Actions.

## 2026-12-24 — Update HTTPD security workflow for shared IPv6 boot snapshot

- Exact SHA `40b8c9b704a314702712394b8a94c9b05d7f7006` HTTPD Authentication/Security run `51739598035` / job `159947172371` failed only in its firewall source-contract assertions. It still required `init_router()` to call the old NVRAM-reading `ip6t_filter_default()`, and searched that wrapper for the implementation's `return result;`; the implementation now correctly lives in `ip6t_filter_default_with_snapshot()` while the public wrapper retains the checked NVRAM read.
- Updated the workflow to verify the snapshot helper body, public wrapper delegation, and the boot call using the shared checked snapshot. No production C source changed in this follow-up; exact-head validation is pending.

