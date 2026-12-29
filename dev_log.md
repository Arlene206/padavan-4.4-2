## 2026-12-29 — Preserve iNIC bridge attach errno and align WAN contracts
- On exact SHA `9fa0389a584dd8876f2c0fda5710e4a8cff9eff8`, Wireless radio-state #52571037720 passed the first stale call-shape contract and then failed at embedded Python line 1539: an old `if (!all_started)` assertion remained even though startup now uses the helper's concrete negative `operation_status`. Updated the YAML contract to require the explicit status gate and reject the obsolete boolean gate.
- Exact-SHA Wireless radio-state #52570563641 failed at embedded workflow Python line 1536 after the earlier wireless/interface policy, bridge-membership and AP-client snapshot regressions passed. Embedded YAML source checks still expected the direct iNIC bridge-helper call; after the production caller began assigning its negative return to `operation_status`, those checks became stale. Updated the workflow's source, ordering and status-gate assertions; this follow-up changes only test contracts.
- Wireless review found `wireless_bridge_membership_record()` left errno uncleared before the raw bridge ioctl, allowing stale errno to be used on a raw `-1` result. It now clears errno before the call. More importantly, `start_inic_mii()` ignored the helper's concrete negative status and overwrote it with generic `-EIO`; the caller now propagates the actual bridge error through rollback. The GNU89 policy regression models bridge `EACCES`, and the source checker guards both changes.

- Exact SHA `ccf2b741ee6a8aaf57bea4732389599461d1463e`: USB modem #52568833321 and Firewall #52568833534 reached the sysctl errno source contract, then raised `ValueError` because `compact_tokens()` removes the space in `return restart_status;`. The assertion now uses the normalized token `returnrestart_status;`.
- WAN route #52568833640 reached the static IPTV policy contract after the earlier VLAN rollback and startup checks passed. It failed because the checker still expected a direct `route_status_accumulate` return; the implementation deliberately attempts multicast after route failure, merges route/proxy statuses, then restores the first errno. The checker now asserts this exact ordered sequence.
- These are checker-only corrections; no production source was modified. GNU89/policy tests before the checker failures passed. Exact-head host/firmware results must be checked on the new commit.

## 2026-12-29 — Normalize multiline WAN errno source contracts

- On exact SHA `b1a36e047e16b12f61104733c2cb19d69feac4d4`, USB modem #52568315018 and Firewall #52568314791 failed at the final PPPoE diagnostic-order assertion: `compact_tokens()` removes whitespace inside C string literals, so the checker searched for a spaced diagnostic token that cannot exist in its normalized stream. It now orders the actual diagnostic against call/capture/status offsets in the raw extracted C function.
- WAN route #52568314852 passed preceding WAN and IPTV policy tests, then its publication-rollback assertion failed because the helper's errno-restoring return spans multiple lines. Its contract now checks the whitespace-free function body and requires the full publish → errno capture → rollback → status merge → errno restore path.
- The changes are source-checker-only. Exact-head host and firmware Actions must validate them; no product source behavior is changed.

## 2026-12-29 — Align WAN first-errno and IPTV publication rollback checks

- On exact SHA `49397ba5c941fa67460cf40c522add02b48d2886`, USB modem #52567954332 and Firewall #52567954278 advanced beyond the macro-boundary check but failed at a later assertion: `compact()` folds whitespace to spaces, while the source contract expected a whitespace-free C token stream. The first-errno expression is now checked with `compact_tokens()`.
- WAN route #52567954371 reached the IPTV publication policy check and exposed another stale assertion: the old check required a direct `route_status_accumulate` return. The actual policy captures the publication errno, performs VLAN rollback, aggregates status, then restores the first errno. The checker now requires those steps in the new order.
- These were source-checker mismatches, not production-source changes. The GNU89/policy regression steps before the failing assertions passed. Exact-head reruns are required; no firmware L3 or hardware L4 result is claimed.

## 2026-12-29 — Repair WAN errno and VLAN rollback checker contracts

- Exact SHA `bf97f750737f3ceed9690de4149fa16d5dd35815`: USB modem #52567465663 failed in `check_modem_wan_start_status.py` with `ValueError`; the macro slicer searched for literal backslash-n text rather than the actual blank-line delimiter in `net_wan.c`. The WAN route workflow #52567465742 failed a stale `check_wan_vlan_setup.py` assertion expecting a direct `return status;`, while the rollback now restores first errno through `wan_viptv_start_restore_failure_errno()`.
- Corrected both source contracts: slice the real macro boundary before removing C line continuations, and require the bridge rollback's first-errno merge/restore path. No production source changed.
- The preceding GNU89/policy regressions passed in both failing workflows before the final source assertion. Exact-head reruns are required. No same-SHA firmware artifact or physical hardware validation is claimed.

## 2026-12-29 — Fix checker normalization for errno-preserving WAN macro

- Exact-head Firewall #52567147465 on `5ff68f1...` reached the updated WAN regression and failed at the macro check. The implementation uses C preprocessor line continuations, whereas the checker passed the whole source through whitespace-folding `compact()`; its no-space token expectation could never match.
- The checker now isolates `RC_WAN_LOGMESSAGE`, removes backslash-newline continuations and compares normalized tokens. This is a test-contract correction only; no production source is changed.
- Re-run all exact-head host and firmware workflows after this correction. Same-SHA Build/TRX/artifact and hardware evidence remain unclaimed.

## 2026-12-29 — Preserve the first negative errno in system-control refresh

- The second `set_passthrough_pppoe(1)` caller is in `restart_all_sysctl()`. It previously logged relay errors and continued independent SMB fastpath work without preserving a raw `-1/errno` result. The same function also aggregates other operations that can use the negative errno convention.
- Added immediate first-negative errno capture for AP-mode lookup, conntrack, SYN-cookie configuration, IGMP/MLD, WAN stop, PPPoE relay and SMB fastpath. The first negative cause is restored before return after later logging/follow-up; positive status results retain existing first-status semantics.
- Added a regression for relay `ECONNREFUSED` surviving later fastpath `EIO` and diagnostic errno clobbering. The WAN checker now enforces immediate capture and final restore for every raw negative-capable status call in this function.
- No local checkout/toolchain is available. Validate via exact-head WAN/Firewall Actions and same-SHA XY-C1/DBDC build artifacts; no L3/L4 result is claimed.

## 2026-12-29 — Correct PPPoE WAN checker string-literal expectation

- Exact SHA `ca3ecc97188980dde31dc97e929213e3364e7523` Actions exposed a checker-only failure shared by Firewall Startup, USB modem identity, Process lifecycle regression and XY-C1: the normalized token stream preserves whitespace inside C string literals, while the new checker expected the diagnostic string with all spaces removed.
- The actual source diagnostic is `"PPPoE passthrough startup incomplete (status=%d)"`; corrected the checker expectation without changing production code. The GNU89 modem WAN policy test and preceding source checks passed before this final assertion failed.
- Re-run exact-head host/firmware Actions after the correction. DBDC was still in progress at the last poll; do not claim L3 without Build/TRX/artifact PASS on one identical SHA. No L4 test is available.

## 2026-12-29 — Preserve IPTV errno across rollback, multicast and diagnostics

- Follow-up review found the earlier `start_wan_internal()` capture was too late for some IPTV errors: `launch_viptv_wan()` logs before returning, and static startup continues into multicast after route failure. Both paths could replace the original raw `-1/errno` before the caller captured it.
- Added shared first-error/restore helpers to the IPTV startup policy. Static route, multicast and snapshot rollback now retain the first concrete errno; VLAN publish/rollback and old-VLAN remove/identity restore do the same. Bridge/VLAN rollback paths capture first errno before subsequent cleanup. IPTV diagnostics now use an errno-preserving log wrapper.
- Added regressions for route errno surviving multicast failure, multicast-only errno, snapshot failure surviving address clear, VLAN publication errno surviving rollback, and old VLAN removal errno surviving identity restoration, plus EIO fallback. The WAN checker now validates source/callback contracts and the compiled policy test registration. Exact-head Actions required; no local compiler, firmware or hardware validation claimed.


## 2026-12-29 — Preserve PPPoE passthrough startup errno before WAN return

- A second caller-backed gap remained at the tail of `start_wan_internal()`: `set_passthrough_pppoe(1)` returned a status that was aggregated, but its errno was not captured. The helper's launch/configuration paths can set errno, and a later remote-service result calculation or diagnostic could replace the raw `-1` cause before the WAN result reached PID 1.
- Clear errno and feed the immediate result into the existing WAN first-negative errno accumulator. Added a GNU89 policy regression for `ECONNREFUSED` surviving a later `EBUSY` clobber and the errno-less `EIO` fallback; the standalone checker now requires call/capture/status/log order. The Firewall workflow also watches this regression file directly.
- No local checkout/toolchain was available. Validate the policy test and checker with exact-head Firewall/USB/WAN Actions; verify XY-C1 Build/TRX/artifact on the same source SHA. No L3/L4 result is claimed.

## 2026-12-30 00:36 Beijing — Restore required handoff checkpoint wording

- Exact main SHA `7899f53dff40ba8e5629f74434f72c637a50e69c`: AI handoff documentation run `52565059989` failed because the live checkpoint used equivalent wording but omitted the exact required statement enforced by `scripts/check_ai_handoff_docs.py`.
- Restored the mandatory end-of-session accuracy-check sentence while retaining the rule that a document edit is conditional on material state change. This documentation-only governance repair changes no product source.
- Local validator was not run because no repository checkout is available in this session. Exact-head Actions must validate this correction; no L3/L4 claim.

## 2026-12-29 — Make IPTV startup errno source contract formatting-independent

- Exact main SHA `fa57fb93cd1ec59b41d234c484d0798248638391`: Firewall Startup #52564396051 and USB modem identity #52564395761 both passed their preceding policy and source checks, then failed at line 885 of `check_modem_wan_start_status.py`. Both failures had the same cause: the new IPTV error-capture call is formatted across lines after its opening parenthesis, but the checker matched a whitespace-sensitive fragment.
- Changed only the source checker to compare the IPTV call, first-errno capture, status aggregation and diagnostic order as normalized C tokens. The existing production errno fix and runtime regression are unchanged.
- Exact-head Firewall, USB modem and WAN regressions must pass on the correction SHA. XY-C1 Build/TRX/artifact are still required for L3; no physical-router L4 validation is claimed.


## 2026-12-29 — Preserve IPTV startup errno in WAN boot result

- Found a concrete gap in `start_wan_internal()`: `launch_viptv_wan()` is intentionally best-effort and its status is aggregated, but the call did not clear/capture errno. It can return raw `-1`; later WAN setup and logging can overwrite the original IPTV VLAN/client failure cause before PID 1 receives the final status.
- The caller now clears errno before IPTV startup and records the first negative `-1/errno` result immediately, without aborting core WAN startup. Added a regression for preserving `ENETDOWN` across later failures/diagnostics and the errno-less `EIO` fallback; the standalone source checker now enforces call/capture ordering.
- Exact-head WAN Actions are required for this change. No local GNU89 run, firmware build, or router test is claimed.


## 2026-12-29 — Align standalone WDS errno checker with first-error cleanup

- Exact-head Wireless run `52561014581` on `9d06ae4fe12f499460533d82c2bfff284d9cb130` passed compiled radio/guest policy tests and the earlier AP-client/DBDC contracts, then failed in `scripts/check_wireless_radio_control_error.py`. The standalone checker still searched for the removed generic startup-result merge and rejected the new `wireless_radio_shutdown_result_with_status(all_started, first_status)` flow.
- Reworked the WDS check to require snapshot failure capture, per-VIF and bridge first-error merges, final cleanup merge, status-bearing result, and errno restoration immediately before return for both bands. Production behavior and ABI are unchanged.
- Exact-head Wireless rerun is required. DBDC production cross-build and XY-C1 firmware validation from the product-source SHA `722edf694c34b7af28f232c0923a3ffe37c58e18` were still in progress at the last exact poll; no target build or router validation is claimed here.


## 2026-12-29 — Match WDS cleanup output checker to first-error merge

- The next exact-head Wireless run `52560473369` on `0cfc4e5a0ec1e6fa8c6f7e59f62f0ab0ca9eee4f` passed the policy executables and source checks through APCLI/DBDC peer restore, then failed at the WDS public cleanup-status contract. The workflow still expected direct assignment `*cleanup_failure_status_out=cleanup_status`, while the WDS implementation correctly merges the cleanup cause into the caller's existing status with `wireless_radio_status_merge()`.
- Updated that one stale assertion to require the first-status-preserving merge. Both 5GHz and 2.4GHz WDS functions were checked to confirm the merge is present; no production source changed in this commit.
- Exact-head Actions must rerun before this checker slice is considered green. No local target build or hardware test is claimed.

## 2026-12-29 — Align inline WDS snapshot contract with first-error result

- Exact-head Wireless run `52560068040` on `722edf694c34b7af28f232c0923a3ffe37c58e18` passed the compiled wireless radio/interface lifecycle policies and earlier source checks, then failed at the inline WDS source checker. It still required `wireless_radio_status_merge(-snapshot_status, result)`, the old generic-result merge removed by the first-error WDS implementation.
- Replaced that stale assertion with checks for the WDS snapshot failure becoming `first_status`, the first interface-UP and bridge-attach causes joining the same error accumulator, and the final status-bearing shutdown result. Verified both 5GHz and 2.4GHz production function bodies contain these markers before committing.
- Exact-head Wireless and DBDC/XY builds must rerun against this checker change. No local target build or router test is claimed.

## 2026-12-29 — Keep WDS bridge status local out of RT3352 MII builds

- The 2.4GHz WDS path omits bridge membership operations for RT3352 MII, so its bridge result local is now declared only for non-MII builds. This avoids an unused-variable warning in toolchains that promote warnings to errors; the WDS status/error flow is unchanged.
- Exact-head DBDC and XY-C1 builds remain the compile verification gate. No local target build or hardware test is claimed.

## 2026-12-29 — Repair WDS consumer checks and bound the session handoff

- Exact-head Wireless run `52559340266` on `0d8e06fb8dfb9e3af9821c72340cedeefdde6d96` ran the compiled wireless radio/interface lifecycle policy regression successfully, then failed in the guest teardown checker because it expected the former generic cleanup result. Updated that contract to require the cleanup context's first precise status.
- Exact-head Wireless restart marker run `52559340081` on the same SHA failed because the WISP identity checker still expected WDS' former generic startup-result merge and Boolean interface control. Updated it to validate the first-error status path.
- Replaced the stale, over-limit handoff with a bounded checkpoint containing the required Verification boundary, exact prior-SHA Actions, frozen backup and next tasks. The new main SHA requires fresh exact-head Actions; no local target build or hardware test is claimed.

## 2026-12-29 — Preserve WDS interface and bridge startup causes

- Implemented raw WDS VIF startup status/errno capture for all four indices on both radio bands. The first normalized interface-UP or bridge-attach failure is retained while the remaining configured WDS interfaces are still attempted, then returned after group rollback.
- Extended the shared startup-disable context to retain its first precise DOWN/detach error. Bridge-managed cleanup uses the status-returning stop helper; non-bridge-managed cleanup captures errno and treats an absent optional VIF as already down. Cleanup completeness remains independent from the primary WDS failure.
- Added a wireless-radio policy regression for first interface-UP errno, bridge-attach errno and first-error dominance. Updated the wireless workflow source contracts to validate raw WDS calls, ordering and exact cleanup status. Exact-head Actions are the verification gate; no local target build or hardware test is claimed.

## 2026-12-29 — Align main AP source checker with raw errno path

- Wireless exact-head run `52557755872` on `91dc065ea17bdb9388820510b24520a03b8f1a8b` passed earlier radio, bridge, guest and HW-NAT source contracts, then failed at `scripts/check_wireless_radio_control_error.py:248` because that checker still required `wif_control_success(main_ifname,1)` and synthetic `-EIO`.
- Updated the check to require errno clear, raw `wif_control()`, immediate errno capture, normalization, rollback with the original status, errno restoration and return before M2U. The MLME-before-VIF gate remains checked.
- Checker-only correction. The exact-head workflow must rerun; no local firmware build or hardware test is claimed.

## 2026-12-29 — Restore APCLI and main-AP raw-status workflow assertions

- Exact-head Wireless run `52557001311` on `e87fa48f9062808ffe2022d2cf850777048d1fd3` failed in the source-contract step after all compiled radio/guest policies and preceding guest isolation checks passed. The inline WISP check had regressed to the obsolete `wif_control_success(ifname_apcli,1)` gate; the same script's following AP schedule contract still expected Boolean main-AP interface-up and synthetic `-EIO` rollback.
- Restored both errno-aware contracts: raw `wif_control()`, errno clear/capture, status normalization, rollback with the concrete status, and fail-before-bridge/M2U publication. Production sources were not changed in this checker correction.
- Exact-head Wireless and XY-C1 workflows must rerun. No local target build or hardware validation is claimed.

## 2026-12-29 — Fix APCLI workflow checker variable shadowing

- Exact-head Wireless run `52555677823` on `fa857c8851474c6b85d240f37f0569153cd9ff1b` passed the compiled wireless/guest policies and source scripts, then failed in the embedded APCLI contract with `TypeError: argument of type 'int' is not a container or iterable`.
- The checker reused `radio_policy` for an integer source offset earlier in the same Python block, then later treated it as the policy-header string; `regression` was also not the loaded test-source variable. Switched the assertions to the block's stable `notification_policy` and `notification_test` inputs.
- Workflow-only test correction; exact-head Wireless Actions must rerun. No production source changed in this commit.

## 2026-12-29 — Align WAN caller contract with APCLI errno propagation

- Exact-head USB modem WAN status run `52555308939` on `eeac0512089d89d979d9f4726c7105c49e689dec` passed the compiled modem and WAN status policies plus other source checks, then failed at the APCLI startup consumer assertion because `scripts/check_modem_wan_start_status.py` still expected the removed `wif_control_success()` Boolean branch.
- Updated this independent WAN contract to require mode-resolution rollback before raw APCLI interface activation, immediate errno capture, status normalization, and failure return before bridge/publication work for both bands. The production fix and regression helper already exist; this commit only updates the stale checker.
- Exact-head WAN Actions must rerun. No local firmware build or physical-router validation is claimed.

## 2026-12-29 — Anchor iNIC interface failure gate after status normalization

- Exact-head iNIC signal run `52555502907` on `ddb73b7cb8c5718a228b456f1c5984e3db9062a7` passed all four compiled policy executables, then failed in the new source-order assertion: `start_inic_mii()` contains an earlier unrelated `if (operation_status != 0)` for reset settling before the AP radio-off transition.
- The contract now locates the interface-UP failure gate only after the raw `wif_control()` errno capture and normalization marker, then checks errno restoration and the fail-start jump before the later radio-on transition and bridge publication.
- Checker-only correction; exact-head iNIC signal Actions must rerun. No local build or hardware test is claimed.

## 2026-12-29 — Update APCLI production checker for preserved startup errno

- Exact-SHA Wireless radio state run `52555308797` on `eeac0512089d89d979d9f4726c7105c49e689dec` passed the compiled wireless and guest policy tests, then failed in `scripts/check_guest_lan_isolation_status.py:940`: two older source assertions still expected `wif_control_success(ifname_apcli, 1)`.
- Both APCLI bands now call raw `wif_control()`, capture errno, normalize it and pass the concrete status to `wireless_apcli_start_fail()`. The production checker now verifies snapshot-before-UP and the complete capture → normalize → failure rollback → bridge attach ordering for both bands.
- Checker-only correction; the new APCLI policy regression passed earlier in the run. Exact-head Wireless radio state Actions must rerun. Concurrent iNIC checker work was preserved in parent `ddb73b7c`.

## 2026-12-29 — Align iNIC startup checker with errno-preserving interface activation

- Exact-source iNIC signal workflow run `52554550788` on `6c0826de3f4c2443f51c1753348b1d8535f664e3` passed all compiled policy binaries and failed only in `scripts/check_inicd_signals.py`: its startup contract still required the removed Boolean `wif_control_success(ifname_inic, 1)` call.
- The production `start_inic_mii()` path now clears errno, calls raw `wif_control()`, captures errno immediately, normalizes through `wireless_radio_shutdown_operation_status()`, and routes failures to the existing fail-start rollback before the radio-on transition or bridge publication. Updated the checker to enforce that full order for RT3352.
- Checker and log only; production source is unchanged in this commit. Exact-head iNIC signal and wireless Actions must revalidate. No local target build or physical-router test is claimed.

## 2026-12-29 — Preserve AP-client interface startup errors

- The 5GHz and 2.4GHz AP-client startup paths still used `wif_control_success()` and replaced driver failure with generic `-EIO` before calling `wireless_apcli_start_fail()`. That discarded the initiating error even though the rollback policy already preserves a concrete primary status across interface/bridge cleanup.
- Both bands now clear errno, call raw `wif_control()`, capture errno immediately, normalize with `wireless_radio_shutdown_operation_status()`, and pass the negative errno to the existing cleanup transaction. Failed startup still exits before bridge attach or auto-connect configuration.
- Extended the APCLI policy regression to compose raw `-1 + errno`, positive errno and missing-errno normalization with primary-error precedence over cleanup failures; updated the wireless workflow to enforce the capture/normalize/fail-before-bridge order for both bands. No local compile or router test is claimed.

## 2026-12-29 — Anchor AP main failure-gate lookup after normalization

- Exact-SHA Wireless radio state run `52554550710` on `6c0826de3f4c2443f51c1753348b1d8535f664e3` passed compiled wireless/guest policy tests and all preceding source checks, then failed in the inline AP-main startup ordering contract for `start_wifi_ap_rt_internal`.
- The checker searched for the first `if (operation_status != 0)` in the whole function; that function has an earlier, unrelated status gate in the RT3352 MII branch. The assertion now anchors the relevant gate after the normalized `wif_control(IFNAME_2G_MAIN, 1)` call, then checks rollback and errno-preserving return order. Applied identically to both AP bands.
- This is a source-contract checker correction, not a C behavior change. DBDC and XY-C1 builds at the parent SHA are still in progress; exact-head Actions on this correction must validate the wireless regression.

## 2026-12-29 — Keep non-MII AP errno local out of RT3352 builds

- A compile-matrix review of the primary AP status propagation change found `operation_errno` is only referenced in the non-RT3352 AP branch of `start_wifi_ap_rt_internal()`; the RT3352 MII branch reuses `operation_status` but does not need that errno local.
- Moved only `operation_errno` under `#if !defined(USE_RT3352_MII)` to avoid an unused-local warning in MII builds while retaining a shared `operation_status` for the MII startup path.
- This is a compile-configuration hygiene correction; exact-SHA DBDC and XY-C1 validation remain the required build evidence.

## 2026-12-29 — Preserve primary AP and iNIC interface startup errors

- The primary 5GHz and 2.4GHz AP bring-up and RT3352 iNIC main-interface bring-up still converted every `wif_control()` failure to generic `-EIO`, discarding the driver errno even though rollback already accepts a normalized concrete status.
- These paths now clear errno, call the raw interface control API, capture errno immediately, normalize through `wireless_radio_shutdown_operation_status()`, and pass the concrete negative errno to rollback and the caller. iNIC cleanup continues to preserve the primary error across interface/isolation/RGMII teardown.
- Updated the wireless workflow source contract to check raw status capture, normalization, fail-before-bridge/MLME sequencing, and retained error propagation. Existing host policy tests cover the normalizer. This session did not run a local target build or hardware test.

## 2026-12-29 — Correct guest isolation recorder name in inline workflow contract

- Exact-head Wireless radio state run `52553840862` on `ad2323e00e91c8206d0f104ad133af5129907d2e` passed the compiled policy executables and guest-isolation checker, then failed at the duplicated `control_guest_wl/rt` source-order contract with `ValueError: substring not found`.
- The production callers use `wireless_guest_isolation_record()`; the inline checker mistakenly searched for the nonexistent `wireless_guest_isolation_status_record()` at both activation and deactivation checkpoints. Corrected those two checker literals; no production source was changed.
- Exact-head Wireless Actions must continue through remaining source contracts before this workflow slice can be marked PASS. No local firmware build or physical-router test is claimed.

## 2026-12-29 — Separate RT3352 guest activation and disabled-radio publication checks

- Exact-SHA Wireless radio state run `52553573019` on `3a77770d92886187e7e55ce6f9a8b2f6fc0b9ae4` passed the compiled policy and prior inline checks, then raised an assertion in the RT3352-specific workflow contract.
- The contract incorrectly required guest-VIF UP to precede `mlme_state_rt(radio_on)`. That MLME call belongs to the mutually exclusive `!inic_enabled` path, whereas guest-VIF UP only runs when `inic_enabled && guest_allowed`; these operations are not ordered relative to each other. The check now enforces guest enable → status helper → failure gate, while retaining the independent `!inic_enabled` → MLME publication assertion.
- Workflow-only correction to accurately model the two branches. Exact-head Wireless Actions are required again; no target build or router test is claimed.

## 2026-12-29 — Normalize whitespace in the RT3352 iNIC startup contract

- Exact-head Wireless radio state run `52553318267` on `0365db99812180d0307cd5dc1516f6a7a1add309` passed the policy and shared guest-isolation checks, then failed in the RT3352-specific inline workflow assertion. The status helper call spans lines in C source; the new assertion searched the raw function substring for a single-line literal and raised `ValueError: substring not found`.
- Changed this narrow contract to search whitespace-compacted source for the iNIC helper call and its nonzero-status gate, requiring both before MLME publication. This corrects the checker representation only; the production implementation is unchanged.
- Exact-head Wireless radio state and documentation/size Actions must be rechecked. No local target build or router hardware test is claimed.

## 2026-12-29 — Fix remaining iNIC guest startup workflow assertion

- The exact-head Wireless radio state run `52552970465` on `f5e21b1656f2aea842776bcb8a836a30c10737aa` passed the radio/guest policy executables and shared source checkers, then failed in the workflow's RT3352-specific inline source contract. One remaining assertion still searched for the removed `wif_control_success(IFNAME_INIC_GUEST, 1)` call.
- Updated that iNIC guest startup contract to require the status-preserving helper and its failure gate before MLME radio publication. This is a workflow-only correction; exact-head Actions must rerun the complete wireless regression.
- No local target build or physical-router test is claimed.

## 2026-12-29 — Align wireless restart workflow with guest VIF errno helper

- Exact-SHA Wireless radio state run `52552514449` on `8fceb5c5e0755a3341a21f4ca94811724ccbfae9` passed the GNU89 wireless policy and guest-isolation tests plus prior source contracts, then failed in the workflow's duplicated guest-startup assertion: it still searched for the removed Boolean `wif_control_success()` calls.
- Updated the embedded startup contract to validate the shared helper's errno-clear/capture/normalization/restore behavior and the DOWN → bridge attach → isolation stage → UP order for 5GHz, 2.4GHz, and iNIC guest VIFs. DOWN errors must be saved across isolation reconciliation before returning; UP errors must stop before successful publication.
- Workflow/checker-only correction. Exact-head Actions on the new main SHA must rerun the wireless regression; no local target firmware build or physical-router test is claimed.

## 2026-12-29 — Align inline wireless workflow with guest AP status forwarding

- Exact-SHA Wireless radio state run `52552203112` on `4b8a61e82f2ceee6b44aaff3087b863c504b42e9` passed the compiled wireless policy, guest isolation policy, and preceding source contracts, then failed in the workflow's duplicated inline checker because it still required the removed `wif_control_success()` up/down gates.
- The production caller now captures raw `wif_control()` status and errno, normalizes and records the cause, and only publishes a successful scheduler transition after the gate. The embedded contract now checks this order for both bands and requires failed down requests to continue through bridge detach.
- Workflow/checker-only correction; exact-head Wireless radio state Actions must validate the updated contract. No local target firmware build or hardware test is claimed.

## 2026-12-29 — Preserve guest AP startup transition errors

- The AP-start paths still used Boolean `wif_control_success()` wrappers for guest-VIF DOWN/UP, converting concrete driver errno (including optional-VIF disappearance during DOWN) into generic `-EIO`.
- Added a shared guest-interface status helper: it captures backend errno immediately, normalizes UP to the radio's negative-errno convention, and treats ENODEV during DOWN as an idempotent already-stopped VIF. On failure, errno is restored from the normalized status.
- Applied it to 5GHz guest AP and 2.4GHz guest AP/iNIC guest AP startup. When DOWN fails, the existing isolation reconciliation still runs, then the original errno is restored before returning. Updated ordering checks for the new helper calls; existing host policy tests exercise both status normalizers.
- No local compile or router test is claimed. Exact-SHA Wireless radio state and DBDC build workflows are the next validation gate.

## 2026-12-29 — Align guest activation ordering checker with raw status calls

- Exact-SHA Wireless radio state run `52551696384` passed radio policy, guest isolation policy, and the early source checks, then exposed two remaining legacy assertions in the checker: it still searched for `wif_control_success(ifname_ap,1)` inside the guest activation functions.
- Those functions now intentionally call raw `wif_control()` and normalize the captured result/errno. The ordering check now locates that raw call, while the adjacent stricter assertions continue checking immediate errno capture, normalization and status recording.
- Checker-only correction; production source and host regression had passed earlier steps in the failed run. Exact-SHA Actions are required again.

## 2026-12-29 — Make compact guest operation assertions position-specific

- The checker correction for the guest-disable paths revealed that a generic compact recorder prefix could match an earlier state-read record, making the order assertion ambiguous.
- The down/up assertions now match the unique whitespace-free C call labels for the target operations; the readable labels are still checked against unmodified source. This preserves exact operation-order verification without false matches.
- No production source change in this slice. Exact-SHA Wireless radio state regression is the validation gate.

## 2026-12-29 — Fix compact-source checker string-literal matching

- The follow-up run for `766be28788f933492c8a6c20d591a0f813411d9a` exposed a checker-only false negative: the checker removes all whitespace from C source, including spaces inside quoted diagnostic strings, but the newly added expected markers retained those spaces.
- The checker now matches the normalized call prefix in compact source and independently verifies the exact diagnostic label against the unmodified function body. Applied to both down and activation operation checks.
- The production C changes and policy regressions had already passed their earlier compile/test steps; this correction fixes the checker assertion, not the firmware behavior. Exact-SHA Actions are required again.

## 2026-12-29 — Preserve interface errors when activating guest APs

- The 5GHz and 2.4GHz guest activation paths also discarded `wif_control()` failures through the Boolean wrapper and replaced them with `-EIO`, even when the backend supplied a concrete interface errno or a hardware-NAT rollback reason.
- Both paths now capture the raw interface result and errno immediately, normalize to negative errno through the existing radio policy, and record the actual activation failure before entering fail-closed cleanup. The AP-change flag is published only after a successful normalized result.
- Added direct policy coverage for success, raw `-1` with and without errno, positive errno and already-normalized errors. The source checker verifies both band paths use the captured result. No local build or hardware test is claimed; exact-SHA Actions are the validation gate.

## 2026-12-29 — Align guest-disable checker with status-preserving down path

- Exact-SHA Wireless radio state run `52550832602` confirmed the radio policy and guest isolation host tests pass, then failed at `check_guest_lan_isolation_status.py:396` because a legacy source assertion still required the removed `wif_control_success()` Boolean gate.
- Updated the checker to assert the new raw `wif_control()` status capture occurs before guest operation recording and bridge detach. The prior checker block already verifies errno reset, immediate capture, shared normalization and scheduler publication gating in both bands.
- This is a checker-only correction; source behavior remains the tested `764ec9a4064c10bbebb411f96e39436d2bb758af` change. Exact-SHA Actions for the correction are the next validation gate.

## 2026-12-29 — Preserve interface errors when manually disabling guest APs

- Both band-specific guest AP disable paths still passed interface-down results through Boolean `wif_control_success()` and replaced every failure with generic `-EIO`, discarding the real backend errno.
- 5GHz and 2.4GHz paths now clear errno, capture the raw `wif_control()` result and errno immediately, and normalize through the same tested radio policy used by fail-closed rollback. Scheduler state publication remains gated on successful down confirmation.
- Extended the production source checker to enforce the capture/normalization order in both band paths. Existing policy regressions cover backend errno, absent VIF and first-error precedence. No local build or hardware test is claimed; exact-SHA Actions remain the validation gate.

## 2026-12-29 — AP-client WAN coherent mode snapshot and status audit

- Fixed the APCLI configuration-generation race: mode, WISP band and MAN interface are now captured in one NVRAM transaction. Existing snapshot API compatibility is retained.
- Added callback-based regression coverage for transaction ordering, AP-mode short-circuit, begin/read/end failures, invalid mode, invalidated outputs and first-error preservation when transaction release also fails.
- CI contract updates: `3cee3018c8c9f7d16a31e5652f3c3c2f18c6f35a`, `7e43bd5a362248777a5be078db3f0c6c95a80ad3`, `5eaf6110ae8d4be9a52b89b9e1f26014fdee517d`, `cc796f15708098179e7ac1bec2453d144a0940c0`, `f348352a68648a35b06adbe56c87fdbffc91e6ab`.
- Exact-SHA Actions: Wireless restart NVRAM marker regression `52548797771` PASS on `f348...`; Wireless radio state regression `52548190918` PASS and XY-C1 Firmware Validation `52548190932` PASS on `7e43...`.
- Audited status/errno normalization, transaction begin/end, first-error preservation, reconciler and restart callers; no additional proven production defect. No speculative change.
- No local host test/MIPS build or physical-router test was performed; XY-C1 is CI validation only.
- Source/checker baseline before this handoff-only documentation commit: `f348352a68648a35b06adbe56c87fdbffc91e6ab`.

## 2026-12-29 — Resolve rollback helper declaration-order build failure

- Exact-SHA Wireless radio state run `52550053666` and HTTPD Authentication/Security run `52550053542` both exposed a header declaration-order failure: the newly added rollback status helper called `wireless_radio_shutdown_operation_status()` before its static-inline definition.
- The rollback helper now applies the same established `-1/errno` normalization locally after preserving the original probe error and optional-VIF ENODEV behavior. The regression already exercises these branches; no production logic or assertions were removed.
- Both runs failed at compile time before test execution. The corrected exact-SHA Actions must be rechecked; no local build is claimed.

## 2026-12-29 — Preserve guest AP rollback interface-down errors

- The guest rollback path previously called the Boolean `wif_control_success()` wrapper, losing the down operation's backend status and errno before the rollback aggregator recorded it. A missing optional guest VIF also did not use the repository's established idempotent `ENODEV` stop contract.
- Rollback now clears errno, captures the `wif_control()` result and errno immediately, normalizes them through a shared radio-policy helper, and restores the normalized errno before returning. If both the original state probe and down request fail, the first probe error remains primary; the independent postcondition probe continues to verify that the VIF is actually down.
- Added policy regression coverage for backend errno, missing errno, positive errno, first-error precedence and absent-interface handling; the production checker enforces the source ordering. No local compile or router hardware test is claimed; exact-SHA Actions are the validation gate.

## 2026-12-29 — Correct guest ebtables command errno and module-unload status handling

- Every guest-isolation ebtables command now clears errno immediately before `doSystem()`, then records that command's own result; module-presence probes also start with a clean errno so an earlier failure cannot leak into a later diagnostic.
- `module_smart_unload()` returns boolean success (1 for success/already-in-use, 0 for failure), not the zero-success status convention used by the guest isolation aggregator. Normalize the boolean before recording, preventing successful module cleanup from being reported as a failure.
- Added a policy regression for both boolean outcomes and extended the production source checker to enforce each command/probe/unload boundary. No local checkout/build or physical-router test was available; exact-main Actions are the validation gate.



## 2026-12-29 — Guest-isolation errno provenance and current checkpoint

- Main checkpoint parent SHA: `103f47b826a034347158c6bc5f774193bd6a9b4e`; latest commit message: `test(wifi): preserve snapshot read error on release failure`.
- `90691a5748fe94b059842215edd7735a391906af`: added first errno to guest isolation's status record; records status before logging; fail-closed result restores the originating error; policy regression covers syscall errno, child wait status, first-failure priority and later errno replacement.
- `0b64984681da6461f73185e0cff96be55e76900e`: iNIC lifecycle lock validates `/tmp` is a root-owned sticky directory before opening the lockfile; test coverage rejects untrusted parent metadata.
- `79eae1b7ec88b40871a9d491417c3423b477c267`: wireless restart preserves earliest errno across guest isolation, APCLI WAN recovery and IAPP `system()` outcomes; policy tests distinguish child wait status from errno.
- Current exact-head Actions: HTTPD Authentication and Security Regression: in_progress (run 52544737493); AP/router mode checked-consumer regression: in_progress (run 52544737368); XY-C1 Firmware Validation: in_progress (run 52544737361); Process lifecycle inventory - 103f47b826a034347158c6bc5f774193bd6a9b4e: in_progress (run 52544737379); NVRAM transaction boundary audit: in_progress (run 52544737354); Wireless radio state regression: in_progress (run 52544737417); Process inventory and lifecycle fail-closed regression: in_progress (run 52544737348).
- Exact-SHA guest isolation runs: NVRAM transaction boundary audit: completed/success (run 52543076226); Process inventory and lifecycle fail-closed regression: completed/success (run 52543076504); Wireless DBDC production cross-build: in_progress (run 52543076431); XY-C1 Firmware Validation: in_progress (run 52543076336); iNIC signal lifecycle stability regression: completed/success (run 52543076210); Process lifecycle inventory - 90691a5748fe94b059842215edd7735a391906af: completed/success (run 52543076256); watchdog signal lifecycle stability regression: completed/success (run 52543076265); Wireless 802.1X boot rollback fail-closed regression: completed/success (run 52543076634); AP/router mode checked-consumer regression: completed/success (run 52543076212); Wireless radio state regression: completed/failure (run 52543076287); Wireless restart NVRAM marker failure regression: completed/success (run 52543076188); USB modem WDM/NDIS physical identity stability: completed/success (run 52543076666); HTTPD Authentication and Security Regression: completed/success (run 52543076310).
- Exact-SHA iNIC lifecycle runs: iNIC signal lifecycle stability regression: completed/success (run 52541464222); AP/router mode checked-consumer regression: completed/success (run 52541464224); Process lifecycle inventory - 0b64984681da6461f73185e0cff96be55e76900e: completed/success (run 52541464275); HTTPD Authentication and Security Regression: completed/success (run 52541464220); NVRAM transaction boundary audit: completed/success (run 52541464311); Wireless DBDC production cross-build: completed/success (run 52541464517); XY-C1 Firmware Validation: completed/success (run 52541464356).
- The current guest command-boundary slice clears errno before error-capable operations and extends its checker to enforce the order. It still requires exact-SHA CI validation; this session has not run a local build or hardware test.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## 2026-12-29 — Align wireless restart/process checks and workflow-size/trigger contracts

- Main baseline SHA `d6486010a051366acf1f766da023e8cc688935c8`. Wireless restart marker run `52537883323` failed at the stale direct-return assertion; production now assigns `result_status`, restores saved marker errno, and returns the result. The marker checker now validates that sequence.
- HTTPD Security run `52537883313` failed during inline workflow parsing at line 88. The affected workflow now has an explicit `workflow_dispatch` event boundary so the trigger parser can delimit push, PR and manual events.
- Workflow-size guard run `52537883270` reported the HTTPD security workflow 36 bytes above its 486,400-byte cap. A standalone explanatory comment was removed; no test or workflow step was dropped.
- The process lifecycle checker ordering is aligned with the implementation: errno is restored after result merging and before the final return. The wireless radio-state run `52537883271` was pending at the last poll and must be rechecked on this exact commit.
- This slice changes checker/workflow/handoff files only; no production source changed. No local test, firmware build, or hardware validation is claimed.

## 2026-12-29 — Preserve NVRAM marker errno and align remaining wireless restart checks

- Exact checker commit `57b36525d35cd4f2af07e72ee789395bbdfd1518` Actions exposed three follow-ups: wireless radio state run `52535968486` still expected a short-circuit AP/WDS/AP-client expression; restart marker run `52535968518` found an invalid multiline Python string in the auth-start checker; AI handoff run `52535968560` required the exact checkpoint sentence. The guest-isolation checker itself passed.
- The inline radio-state contract now checks sequential `start_status` assignments and their failure/cleanup gates. The auth-start checker peer-start literals are repaired, and the handoff checkpoint uses the validator's exact sentence.
- Further review found the marker path still converted callback failures through `wireless_radio_restart_status()`, which discards errno-style detail and yields generic `-EIO`. Both radio restart paths now normalize marker status using the already captured `restart_errno`, preserving `-ENOSPC` and legacy `-1/errno` results. The marker regression covers the `-1/ENOSPC` case and verifies later recovery/rollback does not replace it.
- This is a production-plus-regression/checker slice; no local host or MIPS run is claimed. Exact-SHA Wireless radio state, marker, and AI handoff Actions must verify it.
 
## 2026-12-29 — Align WLAN restart checkers and repair handoff checkpoint

- Exact commit `488d0ef4122c4ee2c056a1eae9547da79ce84784` Wireless radio state run `52535529470` failed in `check_guest_lan_isolation_status.py` because it still asserted the removed direct return expression. Wireless restart NVRAM marker run `52535529449` failed because it still searched for the removed short-circuit DBDC peer VIF start. The underlying wireless policy executable and earlier DBDC/auth cleanup checks passed.
- Updated the guest-isolation checker to validate the saved final result and marker errno restoration, and changed the authenticator cleanup checker to locate the new sequential peer startup call while retaining the existing order assertions for fail-closed teardown.
- AI handoff `52535529546`, 802.1X boot rollback `52535529469`, and process lifecycle inventory `52535529454` passed on `488d0ef...`. DBDC cross-build `52535529416`, XY-C1 firmware validation `52535529391`, and NVRAM boundary audit `52535529445` were still running at last poll.
- Rewrote `SESSION_HANDOFF.md` completely after the preceding partial splice damaged section boundaries. This follow-up changes checkers/continuity only; no additional production source change or local host/MIPS test is claimed.

## 2026-12-29 — Preserve wireless restart startup failure status and errno

- `restart_wifi_wl()` and `restart_wifi_rt()` previously used short-circuit AP/WDS/AP-client startup expressions, then returned `wireless_restart_rollback_status(restart_status, -1)` after rollback. This discarded the failed helper's actual status; rollback and diagnostics could also overwrite its errno. The same generic `-1` existed after primary and DBDC-peer 802.1X launch failure.
- Both restart paths now execute VIF startup sequentially, capture the initiating status and errno before rollback, preserve an earlier reload-marker failure, retain existing DBDC/APCLI rollback order, and restore errno before returning the normalized status. The successful-path marker errno is restored after later diagnostics.
- Added policy tests for negative errno-style, positive errno, and legacy `-1` results with/without errno, plus source-order checks for all eight primary/peer VIF/authenticator failure paths. Existing wireless-radio-state workflow covers the touched source/header/test/checker files; exact-SHA CI remains to be checked.
- No local test/build toolchain or physical router was available. No firmware L3 or hardware L4 result is claimed.

## 2026-12-29 — Verify deferred-start and Samba checker fixes; continue wireless lifecycle audit

- Main exact SHA `eda988824a32544fd46d89caabf83b903e7eaef2` contains the USB deferred-start multiline status contract and the corrected Samba transaction durability caller contracts.
- Exact-head Actions for this SHA:
- MiniUPnP SSDP M-SEARCH header bounds regression `52531218958`: PASS (head `undefined`).
- AI handoff documentation contract `52531218725`: PASS (head `undefined`).
- GitHub Actions Workflow File Size Guard `52531218934`: PASS (head `undefined`).
- 802.1x event-loop, descriptor and RADIUS safety `52531218817`: PASS (head `undefined`).
- MiniUPnP select descriptor bounds regression `52531218824`: PASS (head `undefined`).
- MiniUPnP network and lease text input safety `52531218816`: PASS (head `undefined`).
- MiniUPnP UDP datagram receive framing regression `52531218743`: PASS (head `undefined`).
- MiniUPnP options parser whitespace and pointer safety `52531218877`: PASS (head `undefined`).
- MiniUPnP NFQUEUE SSDP packet framing regression `52531218836`: PASS (head `undefined`).
- Validate storage hotplug workflow syntax `52531218753`: PASS (head `undefined`).
- HTTPD Authentication and Security Regression `52531219011`: PASS (head `undefined`).
- USB storage hotplug stability regression `52531218832`: PASS (head `undefined`).
- Exact-head completed failures: 0; pending/in-progress: 0. The next source task is a focused audit of WLAN restart/reload rollback and lock-release error propagation in `net_wifi.c`; no production change is claimed from that audit yet.
- L3 firmware build/TRX/artifact validation is confirmed only for product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` (XY-C1 run `52527718146`). No physical-router L4 test was performed.

## 2026-12-29 — Fix USB deferred-start checker whitespace contract and repair handoff

- Exact USB hotplug run 52530335641 on SHA ec1c76bf165fdb4f38f5ed53e0d83709e3471229 failed at inline Python line 1136. The checker compared a single-line assignment string, but production formats the same rc_first_service_start_status() call over multiple C lines in the child-result failure branch. The checker now normalizes whitespace and separately checks that branch's conditional status merge and the async Optware launch-failure branch's -1 merge/return.
- Samba transaction durability checker exact-head run 52530630989 passed on a3c6fcfe9b36ad7330a0bc4145b62587a034b55c. The AI handoff run 52530630973 on that SHA failed only because the handoff lacked the exact capitalized phrase Before context exhaustion; the handoff is rewritten with required headings, rules, exact CI state and next action.
- This slice changes the USB workflow source contract and continuity records only; no production code changed. Exact-head USB and AI handoff Actions are pending for the resulting main SHA. XY-C1 run 52529607169 for product SHA 35e4a2530985ed3eb6d5271563999855a7544afc was still IN_PROGRESS at last check.
- No local checkout/build, firmware L3 or physical-router L4 validation is claimed.

## 2026-12-29 — Align Samba transaction errno checker with immediate first-error capture

- Samba share stability on exact parent SHA `35e4a2530985ed3eb6d5271563999855a7544afc` failed at `scripts/check_samba_transaction_durability.py:379`. The failed check required the old one-time unconditional operation errno snapshot in both callers.
- `start_wins()` still uses that snapshot and keeps it before transaction-lock release. `run_samba()` now intentionally captures required `nmbd` and `smbd` errors immediately, captures checked fastpath status before logging, and at `out:` uses global errno only if no earlier failure was saved. Preserve these different contracts rather than changing production logic to satisfy a stale common assertion.
- Updated the checker to assert each immediate capture and its ordering in `run_samba()`, retain the original `start_wins()` snapshot check, and continue enforcing transaction-lock release before cleanup-status merge and final errno restoration.
- The checker correction also fixes the AI handoff validator's literal required phrase `one atomic main commit`, which failed on prior SHA `ec1c76bf165fdb4f38f5ed53e0d83709e3471229` because markdown delimiters interrupted the phrase. USB exact-head run `52530335641` was still in progress at last poll.
- No local test build, firmware L3/TRX or physical-router L4 result is claimed.

## 2026-12-29 — Correct final USB deferred-start checker assertions

- The first USB hotplug checker correction `f1ce049db1f31c3a556c59d36f13ef229206e810` fixed the direct `... , 1` status assertion but left a stale direct return for the Optware `-1` case and compared the final unlock in the whole function. The exact-head run `52528866381` reached this next assertion and failed; the subsequent current-main run `52529607140` was still running when inspected.
- Production `try_start_stor_apps()` assigns `rc_first_service_start_status(integrated_start_status, need_optware ? -1 : 0)` to `result_status` and returns that variable. Its `storage.lock` release after `start_stor_apps()` precedes `storage_optware_start_async()`. The checker now asserts these exact semantics.
- This commit changes only the workflow source contract and handoff/log. A separate Samba share workflow on parent SHA `35e4a2530985ed3eb6d5271563999855a7544afc` run `52529606956` failed at `check_samba_transaction_durability.py:379`, because its unconditional operation errno snapshot assertion no longer matches `run_samba()`'s immediate first-error capture and fallback. That is the next focused checker fix.
- No local compile, firmware L3/TRX or physical-router L4 validation is claimed.

## 2026-12-29 — Preserve the first Samba daemon/fastpath transition error

- `run_samba()` previously reduced required `nmbd` and `smbd` start/reload failures to `daemon_failed = 1`, performed further daemon and fastpath operations, and only read global `errno` at the shared `out:` label. A later operation or `logmessage()` could overwrite the initiating failure. The second `config_smb_fastpath_status(1)` call similarly set failure state without capturing its positive errno-style result before diagnostics.
- Clear errno before each required daemon transition; capture its `-1/errno` result immediately through `rc_first_service_start_errno()`. Capture the post-transition fastpath positive status through the same first-error helper before logging. The shared exit path now falls back to global errno only when no operation-specific failure has already been captured.
- Added a GNU89/Werror regression for first required-daemon failure surviving a later daemon and fastpath failure, and for fastpath failure remaining primary when both daemon transitions succeed. The Samba fastpath checker now verifies exact source ordering/capture in addition to the existing status-returning API contracts.
- No local checkout/toolchain was available. Exact-head Samba share stability and other path-filtered Actions must validate this slice; no firmware L3/TRX or physical-router L4 result is claimed.

## 2026-12-29 — Correct stale USB hotplug caller-graph checker contract

- Exact product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` USB storage hotplug workflow run `52527717928` failed in its final Python caller-graph checker at stdin line 1133. All earlier USB hotplug job steps passed.
- The failed assertion expected `return rc_first_service_start_status(integrated_start_status, 1);`, but production `try_start_stor_apps()` deliberately assigns the merged result to `result_status` and returns that variable. The implementation also releases `storage.lock` after integrated startup and before the Optware worker launch. This is a stale source-contract test, not an observed lock leak.
- Updated the checker to require the actual `result_status` assignment and return, and to anchor the unlock-order assertion after `start_stor_apps()` rather than using the last unlock anywhere in a multi-branch function.
- On the same product SHA, WAN DHCP, Firewall Startup, AI handoff, Process lifecycle and Process inventory runs passed. XY-C1 run `52527718146` remained in progress; its host RC service-start status and nested storage mount/unmount tests passed, while the firmware build/TRX steps were still pending.
- The next exact-head USB checker run and AI handoff contract must pass. No firmware L3/TRX or physical-router L4 claim is made.

## 2026-12-29 — Restore required AI handoff section headings

- The handoff checkpoint commit `b8cbe5b9e9ab5385439fb1128fdea693d7635469` failed its exact-head documentation validator `52527901573`. The failure was specific and direct: `scripts/check_ai_handoff_docs.py` requires literal headings `## Active task` and `## Verification boundary`; the rewrite had renamed the latter and folded the active task into a completed section.
- Restore both required headings and keep the active item focused on validating the committed SMB fastpath propagation slice. Refresh exact SHA run status: product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` WAN DHCP callback and Firewall Startup PASS; AI handoff on that SHA PASS; Process lifecycle PASS; XY-C1 and Process inventory still in progress at the last poll.
- No source change is involved in this repair. The new checkpoint SHA must pass the AI handoff contract before it is treated as valid.

## 2026-12-29 — Propagate checked SMB fastpath failure from sysctl restart

- `restart_all_sysctl()` already aggregates failures from conntrack, SYN-cookie, IGMP/MLD, WAN stop and PPPoE passthrough. PID 1 uses its return status to decide whether to acknowledge the restart notification.
- Under `APP_SMBD`, the function previously called the legacy `void config_smb_fastpath(1)` wrapper, which discarded the result from `config_smb_fastpath_status(1)`. The checked helper still writes a safe disabled state on selector/process/address/sysfs failure, but its positive errno-style result was lost, so PID 1 could acknowledge a refresh that was incomplete.
- Capture the status-returning call and merge it using `rc_first_service_start_status()`. Added a regression proving a fastpath error keeps the notification pending and cannot replace an earlier sysctl failure; the WAN DHCP callback workflow now asserts the exact caller uses the checked API and first-error aggregation.
- Parent exact-head SHA `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`: Firewall Startup Stability `52526373202` PASS (33/33), AI handoff `52526373224` PASS, Process lifecycle `52526373419` PASS, NVRAM `52526373220` PASS. XY-C1 `52526373251` was host-only; Build/TRX/artifact steps were skipped, so no L3 claim.
- No local checkout/toolchain is available. New exact-head WAN/XY/Firewall/AI Actions must validate this change; no physical-router L4 test is claimed.

## 2026-12-29 — Repair stale runtime listener revocation checker after positive errno fix

- Exact main SHA `4c00cad8f623a00a88d99787f03cdbf1286552e5` Firewall Startup Stability run `52525970910` failed at `scripts/check_firewall_remote_service_revocation.py`: line 88 still expected the superseded negative-status-only EIO fallback, while production now preserves a positive errno-style status with `first_errno = first_status > 0 ? first_status : EIO`. The policy source change and regression are intact; this was a stale checker assertion.
- Updated the checker to match the exact compact production condition. Also fixed one accidental indentation omission in the regression test without changing its assertions.
- No production policy change in this checker correction. Exact-head Firewall Startup Actions must pass independently; no target firmware image or physical-router validation is claimed.

## 2026-12-29 — Preserve positive errno-style stop status in runtime listener revocation

- `firewall_startup_policy_stop_protected_listeners_if_denied()` cleared errno before each callback and recorded the first nonzero status, but only synthesized EIO for a negative status. Existing runtime stop callbacks return positive errno-style statuses (for example EIO) without setting errno, so the helper returned a failure while leaving errno zero.
- The boot listener-group helper already had the correct fallback: use the first positive status when errno is unset, otherwise EIO for a negative status. Applied the same rule to runtime revocation so `services_refresh_protected_listeners_runtime_policy()` can preserve the error across its later logs and errno restoration.
- Extended the runtime listener regression to start with a stale errno and assert that the positive EIO result is also published as errno. Added a source-checker contract for the production fallback and regression.
- This slice is based on parent `856eec6cb08e2f8d459762c17ceb134ac3128605`; inspect VPN-independent Firewall Startup Actions for the new exact SHA. No firmware/device validation is claimed.

## 2026-12-29 — Correct VPN-up checker token in the intended assertion

- Exact SHA `313f7248aafddcf42f5d23d1fc2bbcd090dd4b42` includes the disconnect callback hook/relay-stop errno fix. Its VPN lifecycle job was queued/pending at the time of the check; the preceding checker-only SHA `edaa2ce0be5bf98dbcc3e8e45ffa753c103a908d` failed at the VPN-up assertion because the earlier replacement had matched a separate disconnect mode-errno assertion first, leaving this newly added up token unchanged.
- Corrected the one-line expectation only inside the `ordered(up, ...)` block to match the actual multi-line `vpn_server_callback_first_errno(saved_errno, errno)` formatting. The earlier disconnect assertion remains aligned with its own multi-line source.
- No production code changed in this checker correction. Re-run exact-head VPN and AI Actions; no firmware/device validation is claimed.

## 2026-12-29 — Preserve VPN server disconnect hook and relay-stop errno

- Audited the disconnect callback after the VPN-up caller fix. The optional down hook passed a nonzero `_eval()` child status into `cleanup_failed` without normalizing/capturing errno; final bcrelay stop used `kill_services()` but likewise failed to save its result errno.
- Clear errno before launching the down hook, normalize ordinary child failure through `vpn_server_callback_command_failure_errno()`, and preserve its first errno before logging. Capture errno from the final `kill_services()` result with EIO fallback before its diagnostic/final lock release.
- Added policy regression coverage for child status normalization, errno-less stop failure and first-error retention, with source-order assertions for both production branches.
- Parent `edaa2ce0be5bf98dbcc3e8e45ffa753c103a908d` VPN lifecycle run `52525221280` FAILED only at the VPN-up checker formatting assertion after all C policy tests passed; this was corrected by the intervening checker-only commit `edaa2ce0be5bf98dbcc3e8e45ffa753c103a908d`. Its exact-head VPN and AI runs were queued at last poll. This new source/test/checker slice requires its own exact-head Actions; no device testing is claimed.

## 2026-12-29 — Match VPN-up errno checker to multi-line source

- Exact SHA `ceac5e851e3ea6e45c0f9040c3f638d4aa3c8d67`: AI handoff contract run `52525221232` success; Process inventory run `52525221337` in_progress; VPN lifecycle run `52525221280` failed only at the new Python source-order assertion after all GNU89/Werror/ASan/UBSan policy tests had passed.
- The new source correctly records `kill_services()` failure with a multi-line `vpn_server_callback_first_errno(saved_errno, errno)` call. The checker incorrectly demanded a one-line rendering; replaced that token with the multiline call prefix while retaining its ordering assertion.
- No production source changes in this correction. Exact-head VPN and AI workflows must be checked again.

## 2026-12-29 — Preserve first error across VPN server PPP-up cleanup

- Follow-up caller audit found multiple `ipup_vpns_main()` branches that set `cleanup_failed` but left `saved_errno` unset: multicast ifconfig, remote-LAN route installation, bcrelay stop/start, LAN bridge readiness rejection and optional up-hook failure.
- Capture errno-style route/readiness/kill-services failures and normalize synchronous `_eval()`/command child status through `vpn_server_callback_command_failure_errno()`. Clear errno before command launches so normal child exit codes cannot inherit stale parent errno; preserve the first failure through later cleanup and logging.
- Added a focused callback-policy regression and exact source-order assertions for every updated VPN-up operation.
- Parent `b4882718f51bdc3a3448344c1e96cebc0cd83a03` VPN lifecycle run `52524099423` passed its firewall errno slice. This new source/test/checker slice requires its own exact-head Actions; no firmware/router validation is claimed.

## 2026-12-29 — Normalize VPN firewall command errno before callback cleanup

- `_eval()` returns a child exit status for normally exited `/bin/iptables`; a normal nonzero exit does not set parent errno. The old helper could report stale caller errno as the firewall failure cause.
- Clear errno before both idempotence-check and add/delete `_eval()` calls. On failure preserve an explicitly reported `_eval()` infrastructure errno only when it matches the returned status; otherwise map the child failure to EIO. Restore it after logging. Invalid interface rejection now reliably reports EINVAL.
- The down callback captures firewall failure before continuing lease and relay teardown. Lease-file cleanup now also normalizes firewall command status rather than treating every positive child exit code as an errno.
- Added policy regressions and exact-source checks for both command invocations, the cleanup caller and down-callback propagation. Exact-head VPN/AI Actions must validate this slice; no firmware/device test is claimed.

## 2026-12-29 — Add invalid-peer EINVAL callback regression

- Parent `6a072423cc37be1dd6218ff59c748259761d62eb` moved the invalid-peer route status and first-error capture before its log call, correcting the ordering flagged by the previous VPN source checker.
- Added policy assertions that an invalid peer's EINVAL is preserved when it is the first failure and does not replace an earlier EACCES. This test-only slice makes the intended first-error precedence explicit.
- Parent exact-head VPN lifecycle run `52523908825` was still in progress at last poll. Verify this complete test/handoff SHA independently; no firmware or device result is claimed.

## 2026-12-29 — Fix VPN callback regression test invocation spelling

- Exact SHA `6bdaa3dadeb6d0baf9d5c9b90da3c6564230d13d`: AI handoff, HTTPD, 802.1x, MiniUPnP, workflow-size guard and other attached regressions passed; VPN lifecycle run `52522883635` failed while compiling the callback regression.
- The source test definition was `test_down_route_and_inventory_errno_survive_teardown()`, but its call in `main()` had the misspelled `...survives_teardown()`. GNU89/Werror correctly reported an implicit declaration and the defined static function as unused.
- Corrected the call to the exact function name. Production VPN code is unchanged in this correction. Exact-head VPN/AI runs must be checked on the new commit.

## 2026-12-29 — Add shared include path to VPN callback regression build

- Exact SHA `952e602a5729a327405abdb870ae26e30fd69c73` AI handoff contract passed, but VPN lifecycle run `52522597522` failed at the callback-policy compile step: the new test includes `process_inventory.h`, while that command only supplied `-I trunk/user/rc/src`.
- Added `-I trunk/user/shared/src` to the focused GNU89/Werror callback-policy compile command. The production firmware include graph already includes this shared directory; this aligns the isolated host test compile with the header dependency it now exercises.
- Verify the exact SHA after this workflow-only correction. The source and checker updates are in parent `c0fd91769182df1edb3fe224691277f92847a73f`; no additional production source behavior changed.

## 2026-12-29 — Extend process-scan errno preservation to VPN connect callbacks

- Review of the shared bcrelay inventory paths showed that `ipup_vpns_main()` had the same UNKNOWN/invalid snapshot error loss as the disconnect callback. The first commit's broad text replacement landed only in the first (connect) occurrence, so the exact-source checker and an immediate diff review exposed that disconnect still needed the same guard.
- Applied the same `process_inventory_presence_errno()` capture to `ipdown_vpns_main()`; kept the connect-side correction because it independently fixes the equivalent defect. The checker now requires capture-before-snapshot-release in both callbacks.
- This correction is based on the committed route/process scan slice; the exact-head VPN/AI workflows for that parent had not yet appeared in the Actions API at last poll. Verify the new SHA rather than relying on the parent result.
 
## 2026-12-29 — Preserve VPN server disconnect route and process-scan errno

- The down callback received positive errno-style remote-LAN route failures (including an invalid peer route intent), logged them and continued teardown without adding the first cause to its final `-1`/errno result.
- An unknown bcrelay process inventory also logged `snapshot.error` but did not preserve it; the snapshot cleanup occurred before the callback returned, so the operation errno needed to be selected before release.
- Capture route status through the first-error selector and call `process_inventory_presence_errno()` before snapshot release. Positive `_eval()` statuses are untouched and are not treated as errno.
- Added regression cases for route-vs-later-scan precedence and UNKNOWN/RUNNING/ABSENT process scan errno selection, plus exact-source order checks. The separate VPN client down audit found route helpers return positive errno values, journal I/O normalizes raw syscall failures, and DNS/NVRAM/hooks use positive statuses; no additional client-side raw errno gap was confirmed.
- Exact parent `bc4f024da677ef9963a330db07704e9eff568bb7` passed VPN lifecycle run `52521999754` and AI handoff contract run `52521999689`. Verify those workflows again on this SHA. No full firmware/device validation is claimed.

## 2026-12-29 — Preserve VPN disconnect lease-inventory errno through teardown

- The disconnect callback could fail lease-lock acquisition, safe lease-file pruning, lease-lock release or final lifecycle-lock release, then continue teardown and return `-1` without retaining the first raw errno.
- Capture the first errno immediately at each of these failure boundaries and use the saved value in diagnostics. The existing best-effort teardown sequence and lease-retention conditions are unchanged.
- Added a focused first-error regression and source-order assertions. No positive command-status helper was reinterpreted in this slice.
- The prior exact-head VPN lifecycle run `52521638530` and AI handoff contract run `52521638539` passed for parent `504c0799fcd45c605c6ca12e50ddfed142133c03`; validate this expanded server slice against its own exact SHA.

## 2026-12-29 — Preserve VPN client callback authentication errno after logging

- Both VPN client PPP callbacks logged an identity-gate failure and immediately returned -1, allowing the diagnostic to overwrite errno even though the lifecycle gate had preserved the original identity/release error.
- Capture the gate errno before logging and restore it after the diagnostic in both up and down callbacks. Stale callbacks remain successful no-ops and keep their existing behavior.
- Added client callback policy coverage for errno restoration/EIO fallback and source-order assertions requiring capture → log → restore → return. The VPN server lifecycle workflow already watches the touched client source, test and checker.
- The shared PPP callback gate errno policy also passed a host GNU89/Werror/ASan/UBSan harness. No full firmware build or hardware test is claimed.

## 2026-12-29 — Align VPN down-route checker with explicit errno return

- Exact-head VPN lifecycle run `52520295822` for `f2845d96faff8eb0476c31096d7987db0d4c1fcc` compiled and ran every preceding VPN regression successfully, then failed in the source checker because the down-callback route assertion still expected the old ternary return. The down callback already uses an explicit final failure block to restore the saved snapshot errno.
- Updated the route-result contract to retain the up callback's ternary return while requiring the down callback's explicit failure/success returns. This is checker-only; no production source behavior changed.
- The same exact SHA's AI handoff contract and Process lifecycle inventory passed. Re-run VPN lifecycle and handoff Actions on this correction SHA; no local full-checkout or firmware/device test is claimed.

## 2026-12-29 — Preserve VPN connect callback lock-release errno

- The successful-lease path in `ipup_vpns_main()` continued multicast, route, relay and optional-hook work after `vpn_server_lease_lock_release()` failed, but it only set `cleanup_failed`; later operations and diagnostics could overwrite the lock's real errno. The final lifecycle-lock release had the same raw `-1`/errno contract and logged before returning.
- Capture both release failures immediately through the callback first-errno selector, preserve the earliest value across subsequent cleanup, and restore it before the aggregate failure return. Existing append/acquire rollback paths remain unchanged.
- Added a focused regression simulating a lease-lock unlock/close failure followed by another cleanup errno and a source-order contract covering both lock releases and final restoration. `_eval()` was traced separately: its failures are normalized to positive errno/status results, not raw negative errno, so those command statuses are not treated as lock-release errno.
- Focused GNU89/Werror/ASan/UBSan callback-policy test is rerun for this slice. Exact-head VPN workflow and all other Actions must be checked for the resulting SHA; no firmware or device validation is claimed.

## 2026-12-29 — Align VPN lifecycle and handoff contracts with the errno fix

- Exact-head VPN workflow for `8608915607b753e5cd08a26169f22ae566e8d87f` compiled and ran all preceding VPN policy tests successfully, then its lifecycle source checker failed because the custom-hook assertion still required the old `return cleanup_failed ? -1 : 0;` form for the down callback. The errno fix intentionally uses an explicit final failure block; updated the checker to assert the new down form while leaving the up form unchanged.
- The exact-head AI handoff validator rejected the replacement handoff because it lacked the canonical repository/task/verification/next-action headings and mandatory accuracy-checkpoint section. Restored the validator contract in the active checkpoint.
- This is a checker/document-contract correction only; no additional production behavior changed. Revalidate both workflows on the new exact main SHA.

## 2026-12-29 — Preserve VPN disconnect callback snapshot errno through cleanup

- `ipdown_vpns_main()` recorded the errno from a failed checked NVRAM callback-mode snapshot, but then continued route, firewall, lease, hook, relay and lifecycle-lock cleanup and returned `-1` without restoring that saved errno. Diagnostics or later syscalls could replace the primary read failure.
- Clear stale errno before the snapshot, retain the first meaningful errno with an EIO fallback, and restore it on the final failure return after all independent teardown has run. Existing cleanup ordering and fail-closed relay behavior are unchanged.
- Added a GNU89 callback-policy regression for first-error retention across later cleanup errno changes and errno-less failures; strengthened `check_vpn_server_lifecycle.py` to require the production capture/restore ordering.
- Focused GNU89/Werror/ASan/UBSan callback-policy test passed locally using the production policy/test source and the matching lifecycle errno helper. The full lifecycle source checker and integrated workflow must be confirmed on the exact pushed SHA; no firmware or device validation is claimed.

## 2026-12-29 — Align modem WAN source checker with shared first-errno state

- The exact-head Process inventory run `52516159528` for `bbf1bf7a087cc9f336d7c75968ae258c6af2fb5f` failed in `scripts/check_modem_wan_start_status.py` at the WAN IPv6 source assertion. Production WAN-up now uses the shared `first_failure_errno` slot for IPv4 notifications and IPv6 type/tunnel failures, but the modem checker still required the removed `ipv6_failure_errno` identifier.
- Updated the two IPv6 capture expectations and final restoration assertion to the WAN-wide first-errno variable. This is checker-only; the underlying IPv6 capture code already migrated in `eeaebcc37b6464e2ea153bfcbda671f357551a28`.
- Re-run Process inventory against the new exact SHA. The other exact-head runs for `bbf1bf7...` were: WAN teardown PASS; AI handoff PASS; HTTPD and WAN route QUEUED; WAN DHCP IN_PROGRESS at last check.

## 2026-12-29 — Preserve errno from MAN/WAN teardown resolver and firewall notifications

- `man_down_internal()` already retained the first raw errno from proxy teardown but did not capture `queue_wan_firewall_restart("MAN down")`. That queue delegates to `notify_rc_status()`, which can return raw `-1` with errno; the later proxy capture is skipped because aggregate status is already negative, so a subsequent cleanup/log operation can overwrite the initiating errno.
- Added immediate errno capture around MAN-down resolver refresh and firewall restart queue. Added matching capture around WAN-down resolver refresh so a raw resolver failure cannot be masked by later interface teardown.
- Added GNU89 regression coverage for a WAN resolver failure followed by successful interface cleanup and a MAN firewall-queue failure followed by later proxy cleanup. Strengthened workflow source contracts for all three call sites.
- WAN-up errno regression passed on `eeaebcc37b6464e2ea153bfcbda671f357551a28` via Actions run `52515480920`. This new teardown slice still requires exact-head Actions; no local firmware build or hardware test is claimed.

## 2026-12-29 — Finish migrating IPv6 capture arguments to WAN-wide errno state

- Immediate post-commit source inspection found two IPv6 helper arguments still named `ipv6_failure_errno` after moving the declaration and final restore to `first_failure_errno`. Replaced both remaining references so IPv6 and IPv4/notification failures share the same declared first-failure slot; the checker already asserts the old identifier is absent.
- This follow-up corrects the source before relying on the queued workflow result. The prior SHA's WAN route job must not be treated as a valid pass for the corrected tree.

## 2026-12-29 — Preserve raw errno across WAN-up notifications and follow-up actions

- `wan_up_internal_with_route_status()` aggregated failures from `queue_wan_firewall_restart("WAN up")` and `notify_rc_status("start_vpn_client")`, but did not snapshot their raw `-1` errno. Later independent notifications, monitor startup, post-up hooks, or logging could overwrite errno while the function still returned the earlier negative status. Only the IPv6 path previously captured errno, and that restoration was compiled only with IPv6 support.
- Added a WAN-wide first-negative errno snapshot. Clear errno before each late status-returning service/notification/script operation, capture immediately after the call, and restore the first raw failure before returning a negative aggregate. Migrated IPv6 captures to the same first-failure slot so the first failure across the whole WAN-up sequence remains authoritative.
- Added GNU89 policy regression coverage for firewall-queue failure followed by VPN notification failure and later errno clobbering, plus the inverse case where VPN notification is the first failure. The WAN route workflow now asserts all operation capture sites and the unconditional final restore.
- No local firmware cross-build or physical-router test was run. The exact commit's WAN route Actions must compile/run the policy regression and source checker.

## 2026-12-29 — Fail closed on NVRAM transaction lock-release errors

- `nvram_api_lock_finish()` could return `-1` with errno reset to zero when the underlying NVRAM operation failed without setting errno. It now routes operation and lock-release outcomes through a shared completion policy: the operation error remains primary, a successful operation is failed if its transaction lock cannot be released, and missing negative-result errno becomes EIO.
- Made unlock-versus-close errno precedence a separately testable policy; unlock failure wins over a later close failure, with EIO fallback for missing syscall errno.
- Added lock-policy regressions for unlock/close precedence, error normalization, invalid descriptors, positive business-success results followed by unlock failure, primary-error retention and errno-less operation failure. Extended the NVRAM boundary checker to enforce the production adapter and regression contracts.
- No local checkout/compiler, firmware cross-build, MIPS build or hardware test was available or claimed. Validate the resulting commit with exact-head NVRAM transaction boundary Actions.

## 2026-12-29 — Correct bridge teardown checker newline escaping

- Corrected the embedded Python source assertion so its string literal represents the actual newline and tab characters in `disassembly_bridges_wan()`; the previous checker-only revision contained a doubled backslash and would compare literal `\\n` text instead.
- No firmware source or test behavior changed in this follow-up.

## 2026-12-29 — Preserve WAN bridge teardown errno across independent cleanup

- `disassembly_bridges_wan()` normalizes every failed bridge operation to status `-1` and continues: bridge-index lookup, `ifconfig()`, port detachment and bridge removal. A raw `-1` from `ifconfig()` could therefore be followed by port cleanup and diagnostics that changed errno; the full WAN restart then entered another NVRAM error-state update, obscuring the initiating cause.
- Clear errno before each independent operation, capture the first meaningful errno with `wan_teardown_first_error_errno()`, and restore it immediately before returning the aggregate failure. Preserve absent-bridge handling (ENODEV remains a skip) and the existing continue/skip bridge-removal policy.
- Added a GNU89 teardown policy regression for primary errno surviving later port cleanup and for lookup failure normalization. Strengthened the workflow's source contract to require the operation captures and final errno restoration.
- No local firmware cross-build or physical-router test was run. Exact-head WAN teardown Actions must compile and run the regression.

## 2026-12-29 — Avoid stale errno when a raw DHCP deconfig error has no errno

- Tightened the same IPTV deconfig errno fix: when the operation selected for the returned negative status has no errno, explicitly restore zero rather than falling back to an earlier operation's errno or leaving a later successful callback's stale errno.
- Added regressions for a raw address-clear failure with no errno followed by a successful route callback that leaves errno set, and for a later raw route failure with no errno taking precedence over an earlier address-clear errno.
- The result-status precedence is unchanged; this only keeps errno associated with the exact callback whose negative status is returned.

## 2026-12-29 — Update Process L2TP status/errno contract

- Exact-head Process inventory run `52512170023` on `6cd5417ed10c2b399c8e6a0c25f0f4d378756667` passed the source signature checks but failed at the next stale assertion: the helper no longer directly returns `route_status_l2tp_server_start_result()`. It stores the aggregate, derives the primary failure errno across WAN/NVRAM/daemon startup, restores that errno, and returns `status`.
- Updated the embedded workflow assertions and ordering check to verify the result assignment, failure-errno selector, errno restoration and final return. The source implementation was already correct; this is checker-only.
- The separate IPTV DHCP raw-errno fix is commit `ef20f8076df578c02e1163613fec68b06d37cb38`; its 16 exact-head Actions were queued when last checked. Check both commit SHAs independently.

## 2026-12-29 — Preserve raw errno in IPTV DHCP deconfig operations

- `dhcp_lease_viptv_deconfig_apply()` runs address clearing and route deletion independently, then returns whichever failure `dhcp_lease_deconfig_status()` selects. A raw `-1` from the address clear could therefore lose its errno when route cleanup ran afterward; likewise, a later successful clear could leave stale errno when the route operation itself returned `-1`.
- Clear errno before each callback, capture the errno associated with each raw negative status, and restore the errno belonging to the operation whose negative status is selected for return. Clear errno before the final metadata publisher so a raw `-1` there also cannot inherit stale errno.
- Extended the existing GNU89 DHCP lease policy regression with address-clear, route-precedence, successful-clear/failed-route, and metadata-publisher raw errno cases. The WAN DHCP callback workflow already compiles and runs this test.
- Exact-head Actions for this source/test commit are required; no local compile or hardware test is claimed.

## 2026-12-29 — Fix Process inventory L2TP signature assertion

- The Process inventory job on `67f4e425a27cce1a32d2a01a032529d0f9488a84` failed at the newly added check because `body()` returns only the function body, excluding the declaration. The check therefore looked for `int wan_start_errno` in the wrong slice.
- The checker now normalizes the complete `net_wan.c` source and verifies the complete three-argument function declaration, independent of line wrapping. The function-body extraction remains anchored on the stable two-argument prefix.
- Checker-only correction; exact-head Process inventory Actions on the new SHA are required.

## 2026-12-29 — Refresh DHCP and WAN route callback contracts

- The exact-head WAN DHCP callback regression failed at embedded Python line 821 because it still expected the former nested `route_status_accumulate()` return from `zcip_viptv_deconfig()`. Replaced that assertion with checks for current status aggregation, first negative errno capture/restoration and final return.
- The exact-head WAN route regression failed at embedded Python line 479 because it still expected the old nested return from generic `udhcpc_deconfig()`. Updated both duplicated workflow assertions to require `callback_status`, first-error errno capture/restoration and the final return.
- The workflow-size guard reported `.github/workflows/httpd-security.yml` at 486589 bytes against a 486400-byte limit. Condensed three explanatory comments only; all executable checks remain unchanged. New file size: 486284 bytes.
- Re-run WAN DHCP callback, WAN route and workflow-size guard on this exact SHA; source regressions are not considered passed until those Actions complete.

## 2026-12-29 — Preserve the first raw errno during DHCP address rollback

- `dhcp_wan_interface_apply()` calls the injected clear/set operation and then performs a best-effort rollback after failure. The production callbacks call `ifconfig()`, which can fail with raw `-1` and errno during socket creation or interface-name setup; a later rollback call can overwrite that errno before the helper returns.
- Clear errno before each forward operation, capture errno immediately when that operation returns raw `-1`, clear errno before rollback, and restore the primary errno after rollback while retaining the separate rollback status.
- Added GNU89 regression cases for a failed clear followed by a failed restore, and a failed new-address set followed by a failed old-address restore. Both assert that the primary errno survives.
- The existing WAN DHCP callback workflow compiles and runs `tests/dhcp_wan_interface_policy.c`; no local build, hardware test or new Actions PASS is claimed yet.

## 2026-12-29 — Align WAN teardown and L2TP source contracts

- The Process inventory checker searched for the full `merge_l2tp_server_start_status()` signature as one line, but the third `wan_start_errno` parameter is on a continuation line. Updated the selector to the stable two-parameter prefix and explicitly assert the third parameter exists in the parsed function body.
- The WAN DHCP callback workflow still expected the pre-fix direct nested return. It now verifies the `callback_status` aggregate, first-negative errno capture/restoration and return path added by `49568e467b2ec75dee99eeb6c5083dc93f3cd0cf`.
- The WAN firewall checker had the same stale direct-return assumption for MAN teardown. It now verifies cleanup status propagation and errno restoration in `udhcpc_deconfig()`.
- Checker-only maintenance; no firmware source changed. Validate Process inventory, WAN DHCP callback, WAN route and XY-C1 jobs against the resulting exact SHA. Earlier SHA failures remain failures, not retroactively PASS.

## 2026-12-29 — Align HTTPD's duplicated IPTV DHCP deconfig contract

- The HTTPD security job's DHCP lease checker retained a copied assertion requiring `udhcpc_viptv_deconfig()` to return a direct `route_status_accumulate(...)` expression. The IPTV errno fix now assigns the aggregate into `status`, captures and restores the first raw errno, then returns `status`. Updated the embedded source contract to test the real error-propagation behavior.
- The independent WAN DHCP workflow's publisher selector was corrected in `0bae5222a4415166c8ffe1e792b51ced07386fe2` to select the function definition rather than its forward declaration.
- Checker-only change; no production source changed here. Exact-head HTTPD regression must verify the fix.

## 2026-12-29 — Select the DHCP NVRAM publisher definition, not its prototype

- The WAN DHCP callback checker extracted `wan_dhcp_nvram_state_publish()` by searching forward from the restore helper. That selected the earlier forward declaration, so its brace matcher captured the next unrelated function body and the `publish_attempted` assertions failed even though the implementation contains the expected guarded rollback logic.
- Change the source selector to `rindex()` so the checker anchors to the actual function definition. No production code changed. Verify with the exact-head WAN DHCP callback workflow.

## 2026-12-29 — Refresh WAN IPTV deconfig source contracts after errno fix

- Exact-head WAN DHCP callback run `52509520506` and WAN route run `52509520272` on `9c3b19957ca85caa350839b0b128982a97de5ede` failed only in stale source assertions: the embedded DHCP workflow expected the old direct `return route_status_accumulate(...)`, while the VLAN checker expected the old ZeroConf aggregate expression. The IPTV deconfig implementation now accumulates into `status`, captures the first negative errno, restores it before return, and returns `status`.
- Updated both checkers to assert the current aggregate/errno-preservation contract; no production behavior changed in this checker-alignment commit. The exact-head WAN callback and WAN route workflows on the new SHA must verify these assertions.
- In parallel, commit `4f8b719a424d45b74ddef7c079800b06285a0d31` corrected malformed `udhcpc_viptv_main` and `zcip_viptv_main` function declaration boundaries. Verify that SHA's Actions separately.

## 2026-12-29 — Correct IPTV DHCP applet entrypoint signatures

- Review of `9c3b19957ca85caa350839b0b128982a97de5ede` found the source splice duplicated the `int`/function-name boundary for `udhcpc_viptv_main()` and `zcip_viptv_main()`. The errno handling was present, but the malformed declarations would prevent the WAN DHCP callback code from compiling.
- Restored both C function signatures and extended the IPTV source checker to parse both entrypoint bodies as well as the deconfig helpers.
- The prior exact-head callback Actions are not considered valid; verify the new correction SHA.

## 2026-12-29 — Preserve raw errno from DHCP deconfig address cleanup

- `udhcpc_deconfig()` clears the old address with `ifconfig()`. The helper normalizes ioctl errors to positive errno values, but socket creation and interface-name preparation still return raw `-1` with errno. The callback previously aggregated that status, then performed conntrack and MAN/WAN cleanup without retaining the first errno, so the DHCP callback could return `-1` with an unrelated errno.
- Clear errno before the address-clear call and capture a raw `-1` immediately. Capture a later raw cleanup failure only when no earlier operation failed, then restore the first errno before returning a negative aggregate status. Positive status-returning errors remain authoritative.
- Added a GNU89 policy regression for both early-address and later-cleanup failure ordering, plus a source-order assertion in `check_wan_manual_gateway.py`. The existing WAN teardown workflow compiles/runs the regression and invokes the checker.
- No local firmware cross-build or physical-router test was run; use the exact new main SHA's Actions result for CI validation.

## 2026-12-29 — Align embedded L2TP workflow with the errno-aware helper

- Exact-head Process inventory and lifecycle run `52508511932` on `473205baf3b1441be4ad683ec246a2ebb1ff64de` passed the first 130 checks, then failed in its embedded LAN/PID 1 source-contract block because `body()` still searched for the old two-argument `merge_l2tp_server_start_status()` definition. The production helper and all three updated callers use the third `wan_start_errno` argument.
- Updated the embedded workflow's function-body signature to match the live three-argument definition. This is a checker-only correction; no firmware source behavior changed. Validate the correction commit's exact-head Actions.

## 2026-12-29 — Preserve IPTV DHCP/ZeroConf proxy-stop errno

- Both `udhcpc_viptv_deconfig()` and `zcip_viptv_deconfig()` called `stop_igmpproxy()`, then emitted diagnostics and returned the aggregated status without preserving a raw `-1`/errno from proxy lifecycle-lock release. This differed from the corrected MAN and WAN teardown callers.
- Capture the first negative errno immediately around each fallible IPTV deconfig operation, clear stale errno before calls, retain the existing first-status precedence, and restore the captured errno before returning a negative status. ZeroConf address, route and metadata cleanup still run independently, and multicast shutdown still runs after earlier failures.
- Added GNU89 regression coverage for EDEADLK surviving a later EBUSY diagnostic and for retaining an earlier positive error; added an exact source-order checker to `wan-dhcp-callback-stability.yml`. Exact-head Actions will provide compile/runtime verification; no local firmware build or hardware test is claimed.

## 2026-12-29 — Update embedded PID 1 workflow for the L2TP errno handoff

- The process lifecycle regression on `0603fbee8ce64321d68c80bef44528fd7925064b` failed in the embedded LAN/PID 1 workflow assertion because it still required the two-argument `merge_l2tp_server_start_status()` call. The standalone `check_process_lifecycle_integration.py` had already been corrected, but `.github/workflows/process-lifecycle-regression.yml` duplicated the old caller contract.
- Updated the full-restart assertion and the full-restart/reconnect/deferred loop to require the captured `wan_start_errno`, its placement after `start_wan_with_remote_service_status()`, and its propagation into the three-argument merge helper. No firmware source change in this slice.
- The same workflow on `c7a521918ffd6437b4a9554017922a7d53f2ed9f` was still in progress when this repair was prepared; validate the new exact-head run rather than infer success from the source edit.

## 2026-12-29 — Preserve IPTV lock-release errno through MAN teardown

- `stop_igmpproxy()` can return raw `-1` with a meaningful errno when the IPTV proxy lifecycle lock fails to release. `man_down_internal()` aggregated that negative status but logged the multicast teardown error and returned without restoring errno, so the caller could receive a stale diagnostic errno. The sibling WAN teardown path already captures and restores this errno.
- Capture the first negative errno immediately after MAN's `stop_igmpproxy()`, before status aggregation or logging, and restore it before returning a negative status. Earlier positive route/snapshot errors remain the primary returned status.
- Extended the GNU89 teardown policy regression and `check_wan_manual_gateway.py` source-order contract. The existing `wan-teardown-stability.yml` already compiles/runs this test and invokes the checker. Exact-head Actions pending; no local target firmware build or physical-router test is claimed.

## 2026-12-29 — Align process lifecycle checker with L2TP errno forwarding

- The process-lifecycle regression run `52506439200` on `4d846a37e99491ec579bb5919c2fb7f66a9cb9aa` passed every preceding runtime and source-contract check, then failed at `scripts/check_process_lifecycle_integration.py:2655`: its reconnect assertion still expected the old two-argument L2TP status merger. The same stale two-argument contract remained in the full-restart branch at line 5674.
- Updated both source contracts to require the captured `wan_start_errno` argument and verify that capture occurs after `start_wan_with_remote_service_status()` and before the merger. No production source change is indicated by this failure.
- Re-run the process-lifecycle workflow on the correction SHA. Prior exact-head checks on `4d846a37...`: WAN route, USB modem identity, firewall startup, DHCP callback, and AI handoff checks passed; XY-C1 firmware cross-build and process lifecycle were still running, with process lifecycle failing only at the stale checker assertion described above.

## 2026-12-29 — Fix L2TP caller checker tokenization

- The corrected WAN route workflow indentation and L2TP merge helper whitespace matcher are now on main, but the shared modem checker still used `compact()` (single-space normalization) for assertions written as whitespace-free C tokens. Switched the three WAN caller contracts to `compact_tokens()`; the second caller loop now keeps both spaced and token-compacted forms so its existing formatting-sensitive assertions remain valid.
- No runtime source change in this slice; this is a focused regression-checker repair for the L2TP errno-preservation change.

## 2026-12-29 — Normalize all L2TP errno handoff contracts

- Exact-head USB modem and WAN route workflows on `2b4bdd6a375ef39c06808c62640d4fce1a270579` exposed two remaining stale source contracts after the production L2TP helper was changed to accept the captured WAN errno. The modem checker found the correct function but compared token strings against whitespace-normalized-with-spaces source; the route workflow still expected the old two-argument call and old helper signature.
- Normalize the L2TP helper body to whitespace-free C tokens for the exact capture assertions. Update the WAN route workflow's full-restart and reconnect/deferred callers to require the saved `wan_start_errno`, its capture after WAN startup, and its propagation into the three-argument merge call.
- These are regression-checker contract fixes; the production L2TP errno handoff remains unchanged. Re-run both WAN route and USB modem workflows on the new exact SHA.
- The first combined checker patch exposed an indentation error in the embedded WAN workflow Python (the workflow-file guard rejected that revision before jobs ran); this follow-up restores the YAML block indentation. The modem checker now uses `''.join(source.split())` for token compaction, avoiding regex-escape ambiguity.
- A diff review then caught that the first inserted assignment still had the original ten-space YAML prefix duplicated; normalized that line to match the surrounding Python block before treating the workflow as validated.

## 2026-12-29 — Align WAN teardown and modem contracts with L2TP errno handoff

- The WAN route workflow sanitizer-backed policy tests passed, but the shared modem/WAN source checker still had one old function signature and a second old two-argument merge assertion. Updated both to the three-argument helper that consumes the saved WAN errno.
- The WAN teardown workflow contained stale two-argument call assertions in full restart and deferred reconnect. Updated these to require immediate errno capture and propagation to the L2TP merge helper.
- A concurrent checker-only commit already corrected the separate deferred-watchdog checker; this commit handles the remaining source/teardown contracts without altering production code.

## 2026-12-29 — Align deferred reconnect checker with L2TP errno handoff

- The WAN route workflow on `5b9dfaa7c4318a9e0332efd875a008b6fd31c176` passed its ARP, MTU and earlier source checks, then `check_wan_deferred_watchdog_status.py` failed because it still required the old two-argument `merge_l2tp_server_start_status()` call.
- Updated the deferred-reconnect contract to require the new `wan_start_errno` declaration, immediate capture after `start_wan_with_remote_service_status()`, and its propagation into the three-argument L2TP merge helper. No production code change was required for this failure.
- The exact-head DHCPv6 IA regression on `973a5868e9446053a7aadda9df664a0ca1db20cf` passed the source checker and all GNU89 sanitizer-backed DHCPv6 policy tests. Recheck the WAN route workflow on this checker correction.

## 2026-12-29 — Fix DHCPv6 source checker declaration order

- The exact-head DHCPv6 IA workflow on `411591c30ae09fac641f94c3234c51eb1adba0ac` compiled and passed its first sanitizer-backed rate-limit policy test, then failed in `scripts/check_dhcp6c_ia_publication.py` with `NameError: update_ia is not defined`. The new T1 helper assertion had been inserted before the checker extracted the `update_ia()` function body.
- Move both helper-use and removed-division assertions directly after the function-body extraction. This is a checker-order defect, not a production or C regression failure; the IA C policy test had not yet run in that attempt.
- Current parent SHA was `5b9dfaa7c4318a9e0332efd875a008b6fd31c176`; re-trigger the DHCPv6 IA workflow on the correction and verify the complete GNU89 ASan/UBSan policy suite. The independent WAN L2TP checker correction was committed on the intervening parent.

## 2026-12-29 — Align WAN VLAN checker with L2TP errno handoff

- The exact-SHA WAN route workflow reached its static source checks and failed because `check_wan_vlan_setup.py` still searched for the former two-argument `merge_l2tp_server_start_status()` call. The production helper now receives `wan_start_errno`; updated the checker to assert capture-before-publish and the three-argument merge call.
- The sanitizer-backed `route_status_policy.c` compilation and execution had already passed earlier in this same workflow run. The failing step was the stale Python source assertion, not the C policy regression.

## 2026-12-29 — Prevent zero-delay DHCPv6 Renew from a short local T1

- `update_ia()` derived an omitted T1 with integer division (`duration / 2`). When only T2 was supplied by the server and the remaining preferred/valid lifetime was one second, the local T1 rounded down to zero. The IA timer was then armed with a zero delay, causing an immediate Renew despite the policy that a locally selected T1 must not be zero for a positive duration.
- Added `dhcp6c_ia_t1_from_duration()` to retain the half-duration ratio while flooring positive durations to one second, and routed the missing-T1 branch through it. Server-supplied T2 is unchanged.
- Added GNU89 policy coverage for zero/short durations and the one-second server-T2 scenario; extended the exact-source checker. Exact-head DHCPv6 IA Actions are required. No local MIPS firmware build or hardware validation is claimed.

## 2026-12-29 — Preserve raw errno through L2TP post-WAN startup

- The three WAN restart/reconnect entry points captured the WAN result as a raw `-1`, then aggregated detect-link status and invoked `merge_l2tp_server_start_status()`. That helper subsequently read L2TP NVRAM, optionally started `xl2tpd`, and logged failures before returning the original negative status; these operations could overwrite the WAN/selector/daemon errno.
- Capture WAN errno immediately at all three call sites. Inside the merge helper, capture selector and `safe_start_xl2tpd()` errno before diagnostics, then restore the errno belonging to the first negative stage selected by `route_status_l2tp_server_start_result()`. Missing errno falls back to `EIO`.
- Add pure policy regression coverage for WAN/selector/daemon precedence and errno-less negative returns. Extend the existing WAN source contract checker; its workflow already compiles `route_status_policy.c` with sanitizers and watches the relevant source/test/checker paths.
- Exact-head Actions will validate this change. No local compiler/firmware toolchain was available; hardware testing was not run.

## 2026-12-29 — Repair multiline errno source contracts

- The NVRAM reset checker reached its second assertion after the prior literal-newline correction, then failed because it compared a one-line helper expression against the intentionally wrapped call in `init_router()`. Normalize function whitespace before checking capture/diagnostic/restore ordering.
- The Process lifecycle checker likewise assumed the WAN errno capture and boot aggregation were adjacent. The production code logs the WAN failure between them, after saving errno. Split the contract into immediate capture, diagnostic, and errno-aware aggregation, and assert their order.

## 2026-12-29 — Update WAN route workflow for PID 1 errno handoff

- `wan-route-status.yml` still asserted the removed `rc_first_service_start_status(boot_services_status, wan_start_status)` call. Commit `54041d01580cca09c55b0d37d92c354c272605f0` changed that boundary to capture `wan_start_errno` and use `rc_service_start_status_with_errno()`. Updated the workflow contract to require immediate capture/normalization and reject the stale path.
- The previous exact-SHA WAN route run failed at the older source assertion; this correction lets the workflow validate the current call contract.

## 2026-12-29 — Align modem WAN checker with PID 1 errno normalization

- The XY-C1 source checker still required the old `rc_first_service_start_status()` aggregation at the `init_router()` WAN call site. That was stale after commit `54041d01580cca09c55b0d37d92c354c272605f0`, which correctly captures `wan_start_errno` and normalizes through `rc_service_start_status_with_errno()`. Updated the checker to assert the immediate capture, errno-aware aggregation, and absence of the old path.
- CI surfaced this checker-only failure; no WAN implementation failure was indicated by that assertion. Re-run the exact-head XY-C1 and WAN checks after this fix.

## 2026-12-29 — Preserve WAN startup errno at the PID 1 boot boundary

- `start_wan_internal()` deliberately preserves the first negative-operation errno and returns raw `-1`; `start_wan_with_remote_service_status()` forwards that result unchanged. The `init_router()` WAN boot call previously aggregated it with `rc_first_service_start_status()`, leaving an uninformative `-1` in the boot result and allowing its diagnostic/later startup work to overwrite the cause. Clear and snapshot errno immediately at the call site, then normalize with `rc_service_start_status_with_errno()` while retaining any earlier boot failure.
- Add a GNU89 regression for PID 1 WAN errno aggregation, plus source-contract assertions for the internal restoration, public wrapper and call-site capture in both process-lifecycle and boot-module checks.
- Local host execution and target firmware build remain unavailable from this session; exact-SHA Actions are the validation boundary. Hardware testing was not run.

## 2026-12-29 — Preserve logger startup errno at PID 1 boot boundary

- `start_logger()` deliberately returns raw `-1` with its saved `errno` when logger daemon startup or lifecycle-lock release fails. Both the immediate local-syslog and deferred remote-syslog branches in `init_router()` previously aggregated this value with `rc_first_service_start_status()`, leaving a raw `-1` in the boot result and allowing subsequent startup work to overwrite its cause. Capture each invocation's errno before follow-up work and normalize the status with `rc_service_start_status_with_errno()`, preserving any earlier boot error.
- Add a GNU89 regression for the PID 1 aggregation boundary and source-contract assertions for both logger call sites plus the logger lock-finish `-1/errno` contract. Existing Process lifecycle workflow already watches `rc.c`, `service_start_status.c` and the integration checker.
- Exact-source Actions validation is used because a local clone/toolchain remains unavailable. No firmware hardware test was performed.

## 2026-12-29 — Preserve raw errno from WAN-down daemon lifecycle stops

- A follow-up audit found two more raw-negative teardown paths that the generic WAN-down accumulator still missed. `stop_igmpproxy()` can return `-1` when releasing the IPTV proxy lifecycle lock fails; `stop_auth_kabinet()` delegates to service lifecycle shutdown and must also preserve a raw `-1` errno if the stop fails.
- Clear errno and capture each stop result immediately before status aggregation or logging. Keep the shared `first_failure_errno` so an earlier notification or daemon-stop failure remains primary over later teardown work.
- Add regression coverage that models IPTV lock-release failure followed by authenticator and IPv6 failures, then checks errno across internal restoration and the public wrapper diagnostic. Extend the teardown workflow to assert both operation/capture/aggregate orderings and test registration.
- `notify_pause_detect_internet()` is confirmed to normalize scan/signal failures to positive operation errors; it does not need the raw-`-1` accumulator. Local target firmware build not run; exact-head WAN teardown Actions are required.

## 2026-12-29 — Preserve static MAN errno across IPTV lifecycle-lock cleanup

- `start_igmpproxy()` can return `-1` when releasing the IPTV proxy lifecycle lock fails, with `errno` set to the release error. `man_up_internal_with_route_status()` previously aggregated and logged this negative status without capturing the raw errno; `launch_wanx()` then logged/updated `wanx_err` and continued IPv6 probing, so the caller could receive `-1` paired with stale errno. Preserve the first negative errno across MAN route, resolver, firewall and multicast operations, restore it after MAN diagnostics, and snapshot it again in `launch_wanx()` before its follow-up work.
- Add GNU89 regression coverage for both MAN and WANX diagnostic boundaries. Extend `check_modem_wan_start_status.py` to verify the lock-release negative-return contract, errno capture/restore ordering, and regression registration. Add the missing `net.c` trigger to USB modem identity workflow push/pull_request paths because its shared checker reads and asserts `net.c`.
- `nvram_finish_ioctl()` already preserves ioctl/close errno across `perror()`; no source change was required there.
- Local checkout is unavailable because GitHub DNS resolution failed; no local host test was run. Exact-head Actions on this commit are the validation boundary. Target firmware build and hardware tests were not run.

## 2026-12-29 — Preserve the first raw errno across all WAN-down cleanup stages

- The previous IPv6-only accumulator missed an earlier raw failure from `notify_rc_status("stop_vpn_client")`: the notification queue API returns `-1` with its saved errno. Later WAN6 and cleanup operations could become the aggregate status while overwriting that original errno. The static-IP address clear and its forced-interface-down fallback also call `ifconfig()`, which can return raw `-1` when socket creation or interface-name validation fails; ioctl failures are normalized to positive errno values.
- Generalize the accumulator to `first_failure_errno` outside the IPv6 build guard. Clear errno and capture the VPN notification failure, both WAN6 teardown paths, and both static-IP interface operations before later logging/cleanup. Restore the first raw errno at the internal return so the existing public wrapper can preserve it across its diagnostic.
- Add a regression where notification failure `ENOSPC` is followed by later IPv6 and interface failures and then by both internal/public diagnostics. Extend the WAN teardown source contract to verify operation → capture ordering and the new test registration.
- `route_del()`, static-route management, IPTV/authenticator stops, conntrack flushing and synchronous `eval()` return positive errno/status values, so they do not need the raw-`-1` accumulator. `notify_pause_detect_internet()` also converts its internal failures to positive operation errors.
- Local target firmware build not run; exact-head WAN teardown Actions are required.

## 2026-12-29 — Align DHCP renewal integration checker with errno policy helper

- Exact-head Process inventory and lifecycle run `52497695503` on `d811071cf9513d376cb09120d0490852b2f17757` failed at `scripts/check_process_lifecycle_integration.py:2886`. The checker still expected inline `errno = scan_error ? scan_error : EIO;`, but `chk_udhcpc()` now delegates normalization to `detect_wan_udhcpc_failure_errno(-1, scan_error)`, restores the captured value after logging, and returns `-1`.
- Replace the obsolete inline-errno assertion with an ordered contract for helper capture → diagnostic → errno restore → negative return, and retain references to the helper and its unit regression.
- Checker-only commit; independently verified the current source, policy and test. The XY-C1 build at this same SHA was still in progress when polled.

## 2026-12-29 — Repair USB removal errno checker whitespace

- Exact-head Firewall Startup and USB modem Actions for `3dba270e70913b0d055fb1274a7813d663df7ff8` failed in the shared WAN/modem source checker at line 2836. The production helper has normal C spacing (`saved_errno = scan_error ? scan_error : EIO;`, `errno = saved_errno;`, `return -1;`), but the checker had searched its whitespace-collapsed `compact()` view using whitespace-free tokens. This was a checker-only `ValueError`, after the earlier modem/QMI checks had passed.
- Align all USB process-removal errno/source-order tokens with the checker’s existing `compact()` representation, including the diagnostic call and return. Independently confirm the captured scan errno precedes publication, diagnostic, restore and negative return in current `usb_modem.c`.
- No firmware source behavior changed. Exact-head Actions for this checker repair must be inspected; the WAN route regression and WAN DHCP callback regression had passed on the prior SHA.

