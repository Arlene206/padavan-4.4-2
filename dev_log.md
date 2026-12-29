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

## 2026-12-29 — Distinguish WANX disabled and native IPv6 call positions

- Reviewing the full `launch_wanx()` body after the exact-head checker run uncovered another stale sequence assumption: the checker expected both `wan6_up()` calls after the IPv6 PPP-interface selector, but the source intentionally performs disabled-SIT teardown first, then queries the interface selector, then conditionally activates native physical IPv6. This meant the old two-call loop would fail after the newly corrected interface errno matcher.
- Split the assertions into explicit disabled-SIT cleanup and native activation call/capture pairs, and place the interface-selector check between them to protect the real source order.
- Checker-only change; source-order validation against current `net_wan.c` confirmed the sequence. Exact-head Actions remain required.

## 2026-12-29 — Separate WANX IPv6 type and interface errno matchers

- Exact-head USB modem, Firewall Startup and Process inventory checks for `348d38154c401c54b04b3f332806a1045c11382c` progressed past static MAN MTU/address checks and exposed the next copied matcher defect in `scripts/check_modem_wan_start_status.py`: the IPv6 PPP-interface selection assertion reused the transport-type capture token, so it searched for an `ipv6_type_status` capture after the actual `ipv6_if_status` call and failed with `ValueError` at line 1100.
- Add a distinct `wanx_ipv6_if_capture` token and assert the correct `ipv6_if_status` argument. Confirm both type and interface call/capture order against the current source body.
- No production source changed in this checker-only slice. Exact-head Actions for the next commit are the verification boundary.

## 2026-12-29 — Repair static MAN errno checker normalization

- Exact-head USB modem Actions for `de247447c22901f0f573f653b6cad51af169bec5` reached the MAN MTU source contract and failed because its `wanx` fragment uses `compact()` (collapse formatting whitespace to one space), while the errno call/capture matchers searched for whitespace-free tokens. This caused `ValueError: substring not found` at the MTU call lookup.
- Align those source matchers with the existing whitespace-collapsed representation and compute the final errno-restore and post-restore return offsets within that same function fragment.
- No production source changed in this checker-only commit. Exact-head Actions remain the verification boundary.

## 2026-12-29 — Fix WAN-up caller checker normalization

- Exact-head Firewall Startup and XY-C1 runs for `731e84e8692d1a1219d3828a5f167106531bfba1` exposed a stale assertion in `scripts/check_modem_wan_start_status.py`: the new WAN-up caller-order check searched a raw `wan_start` body for whitespace-stripped tokens such as `wan_up_status=...` and `errno=0;`. It failed at `wan_start.index(wan_up_call)` with `ValueError` before the later regression checks could finish.
- Normalize the caller body once through `compact_tokens()` before checking the WAN-up call, preceding errno clear, errno capture and first-status merge. Reuse that tokenized representation for the adjacent physical WAN checks.
- No production source changed in this checker-only commit. Exact-head Actions for this commit remain the verification boundary.

## 2026-12-29 — Align compacted WAN wrapper return tokens

- Exact-head Actions for `483bb50e4709929f497764deaebbe6416a49c6bf` found the next checker-only issue after fixing the compactor initialization: `wan_up_wrapper` was whitespace-stripped, but its exit assertion still searched for `return status;`, causing `ValueError: substring not found`. The newly added WAN teardown workflow had the same mismatch for `wan_down_wrapper`.
- Normalize both wrapper exit checks to the compact token `returnstatus;`. No firmware source behavior changes in this checker-only slice.
- The WAN IPv6 teardown source fix is in `41aa22dd03e3eb0a689ccf438f66f775c665e375`; its Actions were initially queued and are superseded for the latest full-tree check by this new commit.

## 2026-12-29 — Preserve WAN-down IPv6 errno through remaining teardown

- `wan6_down()` already restores its first failure errno, but the ordinary WAN-down callback continued through protocol/NVRAM reads, route and multicast cleanup, statistics clearing, post-down hooks and PPPoE-MWAN work after the IPv6 stage. The first negative IPv6 result remained the aggregate status while later operations and diagnostics overwrote errno; the public `wan_down()` wrapper then logged once more without restoring it.
- Capture the first raw `-1` errno from IPv6 transport detection or `wan6_down()` before later work, restore it at the internal return, and preserve it across the public wrapper diagnostic. The deferred full WAN stop path already has its own explicit IPv6 errno gate and remains unchanged.
- Add a GNU89 regression covering both transport-read and `wan6_down()` failures through subsequent teardown and the public diagnostic, plus source-order contracts in the WAN teardown workflow.
- Local target firmware build not run; exact-head WAN teardown Actions are the required validation.

## 2026-12-29 — Normalize WAN6 source checker token whitespace

- Exact-head `2252f500154a0a88c06ac55e4365ec0f7c4b414b` passed the WAN DHCP callback and WAN route status workflows after the split-declaration checker repair. Firewall Startup, USB modem and Process inventory reached the same modem checker but exposed a checker-internal mismatch: the WAN start function was whitespace-compacted to single spaces, while the aggregate-status matcher expected a no-space token string.
- Normalize the whole `start_wan` fragment with the existing `compact_tokens()` helper before matching both `wan6_up()` call sites, errno clears, errno captures and status merges. Keep the ordering assertions unchanged in meaning.
- This is a test-only correction; no firmware source changed in this slice. The new exact-head Actions must confirm the repaired checker. The separate `052efa3300b3263800c53fe33ed7772671c76856` source change added WAN-up IPv6 errno capture and its first-error regression; its exact-head Actions were queued/in progress at the last poll.

## 2026-12-29 — Align remaining WAN6 errno checkers with split declarations

- Exact-head bfaec workflow failures exposed three additional stale contracts after the first checker repair. Firewall Startup and USB modem stopped at the modem checker because `start_wan` is whitespace-compacted with single spaces while the new WAN6 call matcher incorrectly removed all whitespace. WAN route still expected the old inline declaration `int ipv6_status = wan6_up(...)` in static IPoE setup. WAN DHCP had three equivalent inline source assertions that still expected the declaration and call on one line.
- Update those matchers to check the current split declaration/call, retain two-call counts and preserve the errno-clear → `wan6_up` → errno-capture → status-merge order. No production source changes.
- bfaec exact-head results: HTTPD PASS, AI handoff PASS, 802.1x PASS, workflow size PASS and four MiniUPnP suites PASS; WAN DHCP, Firewall, USB modem and WAN route failed only at the identified source-contract assertions. Process inventory and XY-C1 were still running at the last poll. The new checker commit must be validated against exact-head Actions.
- Local firmware and full repository test suites were not run.

## 2026-12-29 — Repair WAN errno checker contracts after startup rollback changes

- Exact-head Process Lifecycle, USB modem and Firewall runs on `035966d386c84f29c518664859a0c248a73fb0d9` all reached `scripts/check_modem_wan_start_status.py:644` and failed because the whitespace-compacted source contains a space after the abort-helper opening parenthesis, but the expected concatenated string omitted it.
- WAN DHCP run `52493095550` reached the AP-client WISP startup assertions and failed because its compacted abort-helper call expected the same missing space. WAN route run `52492881867` failed because its MAN IPv6 checker still expected the old declaration-plus-call spelling after the source correctly split the declaration from the errno-capturing call.
- Update only the three stale checker contracts. Keep the IPv6 regression strict: it now explicitly verifies separate status declarations, both teardown/activation call sites, and their fail-closed ordering. No production code behavior changed in this checker-only slice.
- Local full-repository tests were not run. Exact-head Actions for this repair are the required next verification.

## 2026-12-29 — Repair mandatory end-of-session handoff checkpoint

- Exact AI handoff docs run #52482661648 on `b622ad561b4571841adf2ca0b45ac1e616137044` failed with `current handoff does not require an end-of-session accuracy checkpoint`.
- The source checker requires the literal handoff markers `Mandatory handoff checkpoint` and `The checkpoint is mandatory; a document edit is conditional.`, as well as a live repository state, verification boundary, and exact first action. Rewrote `SESSION_HANDOFF.md` to include the mandatory checkpoint rule, exact b622 workflow outcomes, pending CI, known earlier validation, current SHA, frozen-backup guard, and a concrete next action.
- Documentation-only repair; no production code or source test changes. Exact-head AI handoff docs rerun pending.

## 2026-12-29 — Preserve errno through guest AP fail-closed rollback diagnostics

- `wireless_guest_restart_fail_closed_with_context()` and `wireless_guest_init_bridge_fail_closed()` both run guest AP/interface rollback, reconcile guest LAN isolation, then derive `-EIO` from `wireless_guest_isolation_status_result()`. Each logs the first failed operation before returning the status but did not restore errno after the log. The rollback result remained fail-closed, but callers could observe stale errno.
- Store the final status in `result` and restore its corresponding errno via `wireless_radio_startup_failure_errno(0, result)` after the diagnostic in both functions. The existing first-failure reporting, rollback attempts, and fail-closed `-EIO` result are unchanged.
- Extend `check_wireless_radio_control_error.py` to verify both final diagnostics precede errno restoration and return. Exact-head Wireless validation pending; no firmware or physical-router build claim.

## 2026-12-29 — Preserve errno through wireless interface shutdown diagnostics

- `wireless_stop_interface_status()` returns negative errno-style status from either the interface-down probe or bridge-detach operation. It set `errno = -status`, emitted `logmessage()`, and returned without restoring errno; syslog/diagnostic work could therefore leave callers with stale errno even though the negative result retained the original cause.
- Restore `-status` after both the down-failure and bridge-detach diagnostics. The helper's idempotent ENODEV handling and status aggregation are unchanged.
- Extend `check_wireless_radio_control_error.py` to require post-log errno restoration before both negative returns. Exact-head Wireless Actions pending; no target-build claim.

## 2026-12-29 — Repair stale wireless checker contracts after WDS/802.1X errno changes

- Wireless radio-state run #52481678487 on exact `215b37b287fba74e755a40aba2dd29a862d42586` passed all preceding compilation and regression gates, then `check_wireless_radio_control_error.py` failed because its expected 802.1X log prefix retained spaces inside the C string literal, while the checker compacts the entire function with `"".join(body.split())`. Normalize the expected text to `802.1Xauthenticator%sstopincomplete`.
- Wireless restart-marker run #52481678293 on the same exact SHA passed restart preflight and C policy checks, then `check_wireless_wisp_identity.py` failed because it expected the pre-WDS-fix return expression `wireless_radio_status_merge(-snapshot_status, wireless_radio_startup_result(all_started))`. WDS startup now stores and merges the result, restores matching errno after cleanup, then returns it. Update the checker to require that new ordered contract in both WDS internal functions.
- No production C or C policy change in this commit. The exact logs confirm preceding C/policy compilation and tests passed; new exact-head Actions pending.

## 2026-12-29 — Preserve 802.1X startup errno after final RSSI operations

- `start_8021x_wl()` and `start_8021x_rt()` can fail to launch the authenticator, store that negative status in `start_status`, then continue with two RSSI `doSystem()` calls and diagnostics. Each later operation resets/overwrites ambient errno, but the functions finally return the original aggregated nonzero `start_status`, leaving the caller with a mismatched errno (often zero).
- Restore errno from the final aggregate result via the existing `wireless_radio_startup_failure_errno(0, start_status)` after both RSSI command results have been merged and before returning.
- Extend `check_wireless_radio_control_error.py` to assert both band functions restore errno after their final status merge. The same pure errno mapping already has GNU89 policy coverage from the WDS fix; exact-head Wireless workflow pending. No target-build claim.

## 2026-12-29 — Preserve errno through 802.1X authenticator stop diagnostics

- `wireless_stop_8021x_service()` determines a meaningful failure from `kill_services()`, a process-inventory scan, or the still-running authenticator. It set `errno` to the command errno, `EBUSY`, or scan error, then emitted `logmessage()` and returned without restoring the selected errno. `stop_8021x_wl()`, `stop_8021x_rt()`, and `stop_8021x_all()` depend on that errno.
- Add `wireless_restart_authenticator_stop_errno()` to centralize command/process/scan precedence, call it before diagnostics, then restore its result after logging. Existing stop postcondition mapping and absent-process idempotency are unchanged.
- Add GNU89 policy coverage for command-error precedence, still-running process, scan error, scan fallback EIO and positive command-status fallback. Extend the Wireless source checker to assert post-diagnostic errno restoration. Exact-head Wireless Actions pending; no target-build claim.

## 2026-12-29 — Correct WDS errno checker condition syntax

- Wireless radio-state run #52481064638 on exact `c8a5eed85b661480ef5eb07558dc45ecc80b190e` reached the final Python source checker after the WDS policy compile/run and all preceding radio gates passed. It failed at the WDS errno helper assertion because the checker searched for `ifsnapshot_status>0` rather than compacted C form `if(snapshot_status>0)`.
- Correct the missing parentheses in all three WDS helper condition matchers. This is checker-only; WDS production code and C policy fixture were not implicated. Exact-head rerun pending.

## 2026-12-29 — Fix Optware checker regression-fixture scope

- Storage run #52480664459 on exact `9c34e9f27cdf0418f646d95417c7d71f053b9e2a` passed both GNU89 compile/run policy steps and passed the Optware helper-header assertions, then failed at line 534 because the command errno cases were asserted against `test`, which loads `storage_service_stop_policy.c`. The cases live in `storage_optware_start_policy.c`.
- Add a distinct `optware_test` input and use it for the Optware worker-start and worker-stop policy marker loops. Checker-only repair; no source or C tests changed. Exact-head Storage rerun pending.

## 2026-12-29 — Preserve errno through WDS startup cleanup

- `start_wifi_wds_wl_internal()` and `start_wifi_wds_rt_internal()` select a stable negative RC result after WDS snapshot/startup failures, but their fail paths then call `wireless_startup_disable_interfaces()` and diagnostics before returning. Neither restored errno to match the final result; a snapshot `EACCES` could return `-EACCES` with stale errno, and aggregate `-EIO` could leak unrelated errno.
- Add `wireless_radio_startup_failure_errno()` and restore the selected primary snapshot errno (when present), otherwise the positive errno corresponding to the final result, after cleanup in both bands. Preserve cleanup status out-parameters and first-status result precedence.
- Add GNU89 policy cases and extend the Wireless radio-state source checker to require post-cleanup errno restoration in both functions. Exact-head Actions pending; no target-build claim.

## 2026-12-29 — Correct the remaining Optware helper checker scope

- Storage run #52480296380 on exact `27de9bd6a57fe765cba254d237c562bdd0ed68e8` passed both GNU89 policy compile/run steps, then failed at line 525 because the checker tested `storage_optware_start_command_errno()` against `policy`, which loads `storage_service_stop_policy.h`. The function is in `storage_optware_start_policy.h`, already loaded as `optware_policy`.
- Correct the assertion to inspect `optware_policy`. This is a checker-only repair; both C policy fixtures and production files were unchanged and passed the preceding workflow steps. New exact-head storage rerun pending.

## 2026-12-29 — Fix Optware checker policy-header scope

- The exact Storage daemon start/stop errno runs #52479766548 (`f0cf8f0`) and #52479910603 (`2acdcd6`) both compiled and ran the storage and Optware C policy binaries successfully, then failed at `assert "storage_optware_stop_result_errno(intresult)" in "".join(policy.split())`.
- Root cause: `policy` in `check_storage_service_stop_errno.py` is `storage_service_stop_policy.h`; `storage_optware_stop_result_errno()` is correctly declared in `storage_optware_start_policy.h`. The checker now loads `optware_policy` separately and asserts against that content. This is a test-only correction; production source and policy files are unchanged.
- Exact-head rerun pending after the checker scope correction. No local target firmware or physical-router verification claim.

## 2026-12-29 — Preserve AP-client startup errno through rollback diagnostics

- `start_wifi_apcli_wl_internal()` and `start_wifi_apcli_rt_internal()` set a normalized negative RC status for failed NVRAM snapshot/WISP bridge decisions, log the failure, then call `wireless_apcli_start_fail()`. That helper sampled ambient errno only on entry, after the caller's log could already overwrite it; rollback logs could also change it before return. The returned status and errno could therefore disagree.
- Add `wireless_apcli_start_failure_errno()`: preserve the positive/negative primary status first; use cleanup status only when startup itself succeeded; use captured errno for raw `-1` or no-status fallback. The rollback helper computes this before cleanup and restores it after its final diagnostic.
- Add GNU89 policy cases for primary-error precedence, cleanup-only failure, raw-`-1` fallback and missing-errno EIO. Extend `check_wireless_radio_control_error.py` to assert source ordering and regression cases. Exact-head Wireless radio-state Actions pending; no target-build claim.

## 2026-12-29 — Normalize worker-start diagnostic source matchers

- The worker-start source checker added in `f0cf8f0bb85cab12e0de5c5870daf993de641a04` compacts `rwfs_optware_start_worker()` with `"".join(...split())`; its two new diagnostic searches still contained spaces inside the expected C message literals. Apply the same normalization to both expected `logmessage()` prefixes so the checker compares like-for-like. This is a test-only correction; the production errno contract and GNU89 mapping cases remain unchanged.
- The preceding Storage daemon start/stop errno run #52479413889 for `9d4a070624681b39b714f3a869b86729d9f195b5` was still in progress at the last poll. Its result validates only the stop checker and predates the worker-start production change.

## 2026-12-29 — Preserve errno on Optware worker launch preflight failures

- `rwfs_optware_start_worker()` had two early `return -1` paths that did not establish errno: a still-open/unretired worker identity and failed/overlong command formatting. The command error path logged before returning, so both errno could be stale and the diagnostic could overwrite the actual formatting failure.
- Set `EBUSY` for an already-owned worker/pipe state. Add `storage_optware_start_command_errno()` to map snprintf errors to their captured positive errno or `EIO`, overlong commands to `E2BIG`, invalid capacity to `EINVAL`, and valid lengths to zero. Clear errno before `snprintf`, restore the mapped cause after the diagnostic, and return the existing `-1` API result. Extend the Optware GNU89 policy tests and storage source checker for all mappings and ordering.
- On `9d4a070624681b39b714f3a869b86729d9f195b5`, the second compacted-diagnostic matcher fix was committed; exact Storage daemon start/stop errno run #52479413889 was still in progress at the last poll. USB storage hotplug #52478968157 and Process fail-closed #52478968037 on `2c3ee` completed PASS; XY-C1 #52478967914 and Wireless DBDC #52478967895 remained in progress at that poll.

## 2026-12-29 — Normalize final MTD Optware diagnostic matcher

- The first repair (`5ce03b8`) normalized the early SIG_BLOCK diagnostic literal in `check_storage_service_stop_errno.py`, but the exact source-contract normalization removes all whitespace, including spaces inside C string literals. Static inspection found the subsequent final worker/group diagnostic prefix had the same mismatch and would fail next.
- Normalize the expected final-log prefix through the identical whitespace removal before searching the compacted function body. No production code or C policy fixture changed.
- The exact-head storage-stop run on `5ce03b8` was still in progress at inspection; the next exact SHA must pass the complete Python checker. This correction is not claimed PASS until its exact Actions result completes.

## 2026-12-29 — Fix compacted MTD Optware diagnostic matcher

- Exact `2c3ee005c5ad1e7fddedeb4928b7195fe51773a1` Storage daemon start/stop errno run #52478968145 compiled and ran both C policy tests successfully, then the Python checker failed because `common_body(...).split()` removed spaces inside the C diagnostic literal while the expected matcher retained them. Normalize the expected SIG_BLOCK diagnostic using the same whitespace removal; production code and C tests need no change.
- Exact SHA #52478968157 storage hotplug and #52478968037 process lifecycle were still in progress at last poll; process inventory #52478967931 and Router mode NVRAM #52478968136, WAN route #52478967808, workflow-size #52478967955 and AI handoff #52478968081 had passed. XY-C1, DBDC and NVRAM audit were still running.

## 2026-12-29 — Preserve MTD Optware worker-stop errno after logging

- `stop_rwfs_optware()` returned from its early `SIG_BLOCK` failure after `logmessage()` and emitted its final worker/group failure diagnostic before returning, without restoring the operation errno. A failed mask restore, wait, close, process probe or stop postcondition could therefore reach the caller paired with a diagnostic-induced errno.
- Capture a positive errno (falling back to `EIO`) for the early mask failure and restore it after logging. Add `storage_optware_stop_result_errno()` to map positive statuses unchanged, the fail-closed negative sentinel to `EIO`, and success to zero; restore the mapped error after the final stop diagnostic. Add GNU89 policy tests for zero/positive/negative mapping, extend the shared storage errno checker to assert both log/restore/return sequences, and trigger/compile the test in the dedicated storage-stop workflow.
- The broad storage-hotplug workflow already covers `common_ex.c`, the Optware policy header and test. Exact main at slice start was `8447e38e856edc373f79e01735edba587cedf98c`; Process lifecycle run #52478515848 and unrelated workflows were queued/in progress then. No PASS is claimed for this new change until its exact SHA completes.

## 2026-12-29 — Fix PID 1 LAN regression whitespace assertion

- Exact `453ca4b96ea7b907200ca3531cde3c87df741924` Process lifecycle run #52477874606 passed the newly updated LAN errno ordering contract, then failed one adjacent assertion requiring the text between `errno = 0;` and `start_lan()` to equal an empty string. The checker first normalizes the function with `" ".join(init_body.split())`, so the valid statement separator is one space. Strip that separator before testing emptiness; do not weaken the immediate-before-call condition.

## 2026-12-29 — Repair wireless diagnostic matcher and PID 1 LAN lifecycle contract

- Wireless radio state run #52477381204 on `65364afbb103b91cbb57d007c3def9a24bbf76c7` passed every C policy/sanitizer test and earlier source check, then failed because the new Python checker compacted the C function by removing whitespace but searched for its diagnostic using the original spaced text. Normalize the expected diagnostic before lookup; this was a checker defect, not a production failure.
- Process lifecycle run #52476802299 on `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` failed at an inline assertion expecting the old `int lan_start_status = start_lan(...)` call and errno-unaware aggregator. Replace the stale assertions with ordering checks matching the current PID 1 caller: clear/capture errno, normalize the negative status, log, restore errno, then aggregate with the errno-aware helper.
- Both repaired source-checker paths require new exact-SHA Actions PASS. The d092 XY-C1 and Wireless DBDC production cross-build were still in progress at last poll; their results do not validate the newer wireless source change.

## 2026-12-29 — Preserve wireless AP startup preflight errno after logging

- The 5GHz and 2.4GHz AP startup preflight routines already returned negative errno-style status values and assigned `errno` before logging, but their `logmessage()` calls could replace the thread-local errno before the caller received the failure. This affected mode selector, guest schedule, AP/router mode, iNIC enable gate and authentication-mode read aborts.
- Restore each checked positive error with `rc_service_lifecycle_restore_errno()` after its diagnostic and before returning the matching negative status. Extend `scripts/check_wireless_radio_control_error.py` to assert log/restore/return ordering for all eight preflight failures. Existing `wireless-radio-state.yml` already path-filters `net_wifi.c` and runs this checker plus the GNU89 radio policy regression suite; the shared helper's diagnostic-restore regression already exists in `tests/service_start_status.c`.
- Exact `d09260ecb80a51c4eb5d9b75eff45f7626c14a3b` Actions: watchdog signal lifecycle #52476802407 PASS (including NTP/service lifecycle and source checks); AI handoff docs #52476802343 PASS; DNSMasq lifecycle #52476802256 PASS; AP/router mode #52476802282 PASS; HTTPD Auth/Security #52476802308 PASS; HTTPD daemon lifecycle #52476802340 PASS; MiniUPnP M-SEARCH #52476802490, UDP framing #52476802353, NFQUEUE #52476802326, options parser #52476802297, network/lease #52476802378 and select bounds #52476802462 PASS; 802.1x #52476802385 and timezone NVRAM #52476802355 PASS. XY-C1 #52476802331, process inventory #52476802397/#52476802299, Wireless DBDC build #52476802301 and NVRAM audit #52476802336 were still running at the last poll.

## 2026-12-29 — Preserve watchdog NTP refresh errno across diagnostics

- `refresh_ntp()` returned NVRAM transaction-begin, NTP server snapshot, invalid server-pair and failed `kill_services()` statuses after `logmessage()` without restoring the original errno. This function is also the direct `ntpc_syncnow_main()` handler, so a caller could receive a nonzero result paired with a diagnostic-induced errno instead of the actual failed operation. The stop path also needs to normalize negative lifecycle result codes using the errno guaranteed by `kill_services()`.
- Restore the begin/read/resolve failure status after each diagnostic; capture and normalize the stop failure errno before logging; set errno on the defensive impossible-invalid-selector return; and preserve the `eval()` errno around the final synchronization diagnostic. Extend `scripts/check_watchdog_ntp_lifecycle.py` to assert all these source-order contracts. Its existing Actions workflow already runs this checker and all NTP/service lifecycle GNU89 sanitizer regressions.
- Baseline `f3907fe806ced60a2698852c76495f4d95e685b9` exact-head Actions completed PASS for AI handoff docs #52476196317, MiniUPnP options parser #52476196407, MiniUPnP select bounds #52476196413, M-SEARCH header bounds #52476196388, NFQUEUE SSDP framing #52476196352, 802.1x event loop #52476196320, UDP framing #52476196312, and MiniUPnP network/lease input safety #52476196387. These validate the previous baseline, not this new NTP caller fix.

## 2026-12-29 — Restore mandatory end-of-session handoff checkpoint contract

- Exact AI handoff run #52475932138 on `e7faa7ff5c30d560a4215e27bf3577a1690a14b1` passed the roadmap byte ceiling, then failed because the current `SESSION_HANDOFF.md` omitted the exact mandatory accuracy-checkpoint sentence and cross-session execution markers. Restore the requirement that every session inspects live state while handoff edits remain conditional; retain the one atomic main commit/CAS and before-context-exhaustion rules. The previous #52475739457 failure on `8272ca2` was the older roadmap-size error and is superseded by this separate contract failure.

## 2026-12-29 — Restore AI handoff documentation size budget

- Exact `a5a1481b923a222265fd33bd75d41432bfb7491e` AI handoff run #52474665117 failed because `REFACTOR_ROADMAP.md` was 131,283 UTF-8 bytes, 211 above its 131,072-byte ceiling. Consolidate the overlapping live-file/archive-preservation rules while retaining the single-copy/material-update-only policy, legacy archive/index/hash preservation and Git-history rule. Keep `ROADMAP_LIMIT` and archive integrity checks unchanged; inspect the full docs workflow on the exact repaired SHA.

## 2026-12-29 — Fix LAN bridge checker assertion NameError

- Exact `a5a1481b923a222265fd33bd75d41432bfb7491e` LAN bridge run #52474664483 passed all four GNU89/ASan/UBSan policy executables and `check_lan_restart_dhcp_stop_recovery.py`, then failed in `check_bridge_init_waits.py`: the newly added source-contract checks called undefined `require()` (NameError at line 732). Convert the four checks to the script's existing native `assert` style; revalidate the source contract on this commit's exact SHA.

## 2026-12-29 — Preserve LAN startup failure errno at the PID 1 caller

- `init_router()` called `start_lan()` without clearing/capturing errno, logged only its raw status, then aggregated through `rc_first_service_start_status()`. Unlike adjacent `start_detect_link()`/`start_detect_internet()` launch handling, negative errno-style LAN failures were not normalized with their operation-specific cause at the PID 1 boundary.
- Clear errno before the call, capture it immediately, normalize through `rc_service_start_status_with_errno()` (positive service statuses remain authoritative; negative failures use captured errno or EIO), include the normalized cause in the diagnostic, restore errno after `logmessage()`, and aggregate through the same first-error helper.
- Extend `scripts/check_bridge_init_waits.py` with a PID 1 caller-order contract and add `rc.c` to both push and pull-request filters of the LAN bridge workflow. Parent SHA `e2a34b30fd2f3402317522489a83292f5228bd8e` exact-head LAN bridge #52472895361, router-runtime NVRAM #52472895261, Process #52472895307/#52472895489, watchdog #52472895530, WAN route #52472895509, AP/router mode #52472895370, XY-C1 #52472895317, NVRAM audit #52472895385 and AI handoff #52472895538 were still queued/pending at the last poll; none validates this caller slice.

## 2026-12-29 — Restore errno at hard LAN service-start gates

- `start_lan()` returns early when bridge readiness is unverified, the LAN identity snapshot fails, or bridge address setup fails. These branches assigned a normalized status before `logmessage()` but did not restore it afterward, so the lifecycle caller could observe the logger's errno instead of the original startup cause.
- Restore the corresponding status after each diagnostic without changing the returned status or fail-closed behavior.
- Extend `scripts/check_bridge_init_waits.py` to enforce assignment → log → restore → return at all three gates. Existing LAN bridge workflow already triggers on `net_lan.c` and runs this checker. Parent SHA `8f434e4a7e85bc59581ace3b5e5ff650798a7e97` router-runtime NVRAM #52472731553, LAN bridge #52472731734, Process #52472731110/#52472731423, watchdog #52472731693, XY-C1 #52472731177, EEPROM #52472731521, WAN route #52472731771 and AI handoff #52472731468 were queued.

## 2026-12-29 — Preserve LAN NVRAM reset errno through PID 1 fatal startup gate

- `reset_lan_vars_status()` and `reset_lan_temp_status()` are called by `nvram_convert_misc_values()` during required early boot initialization. Their error branches logged and returned without restoring the checked status, and `init_router()` then logged the fatal WAN0 NVRAM setup failure once more before returning.
- Restore errno after the hardware-address read/publish and runtime address/mask diagnostics. The outer PID 1 gate now restores `nvram_setup_status` after its fatal log, preserving the primary cause end-to-end.
- Extend `scripts/check_router_runtime_nvram_reset.py` with source-order assertions for both LAN helper functions and the PID 1 fatal caller. Extend the workflow path filters to include `net_lan.c`; existing GNU89 policy regression remains the runtime test. Parent SHA `e659ab19ed381799f8a4645aca17cf58fceb7b24` LAN bridge #52472516310, Process #52472516076/#52472516244, watchdog #52472515964, XY-C1 #52472516128, WAN route #52472516301 and AI handoff #52472515951 were queued at last poll.

## 2026-12-29 — Preserve PID 1 loopback setup errno after diagnostics

- `init_router()` records `init_loopback()` failure in PID 1's boot-service status. The loopback ifconfig branch normalized the error and assigned errno before logging but returned without restoring it afterward. The route-add branch neither reset potentially stale errno nor restored the returned errno-style status after its diagnostic.
- Restore the normalized ifconfig status after logging. Clear errno before `route_add()`, then preserve its positive errno-style return after logging without changing the status returned to PID 1.
- Extend `scripts/check_bridge_init_waits.py` with source-order checks for both branches; `.github/workflows/lan-bridge-init-waits.yml` already triggers on `net_lan.c` and runs this checker. Parent `989a544c52fe8bca4d4a5a78109256d94852e80c` EEPROM #52472214365, XY-C1 #52472214139, Process #52472214185/#52472214449, watchdog #52472214851, AP/router-mode #52472214196/#52472214817, service lifecycle #52472214992, WAN route #52472214149 and AI handoff #52472214226 were queued/pending.

## 2026-12-29 — Preserve RWFS mount and teardown errno across diagnostics

- `mount_rwfs_partition()` and `umount_rwfs_partition()` returned errno-style statuses after diagnostics or cleanup without restoring the original status. Affected paths included the RWFS mount-policy read, MTD lookup, UBIFS mount, mountpoint inspection, Optware teardown, filesystem unmount, UBI attachment checks and incomplete detach.
- Restore the existing status after each log/cleanup operation before returning. Return values and the fail-closed storage-persistence gates are unchanged.
- Extend `scripts/check_eeprom_mtd_read_policy.py` with source-order assertions for all ten failure exits. Existing EEPROM/MTD workflow already triggers on `common_ex.c` and executes this checker. Parent SHA `9c013a8b9ea3d6e95db2a14b21920c875a608622` wireless-auth #52471792381, Process #52471792454/#52471792674, XY-C1 #52471792370, watchdog #52471792424 and AI handoff #52471792613 were queued/pending.

## 2026-12-29 — Preserve errno across fail-closed wireless 802.1X gates

- Both `start_8021x_wl()` and `start_8021x_rt()` explicitly assigned the primary readiness/read error to errno, logged it, then returned without restoring it. Syslog could overwrite the errno for PID 1's fail-closed startup caller.
- Restore the same status after diagnostics for seven exits per band: restart schedule, initial main-AP readiness, RSSI NVRAM reads, second interface readiness, main-AP race recheck, authentication mode read and bridge readiness. Existing rollback behavior and returned status remain unchanged.
- Extend `scripts/check_wireless_auth_start_rollback.py` to assert assignment → diagnostic → restore → return on all fourteen gates; the existing workflow already triggers on `net_wifi.c`. Parent SHA `78e7c18317fc13243aa21e9004f200f4d855e3d3` EEPROM #52471568178, router-mode #52471568529, AP-mode #52471568196, Process #52471568537, XY-C1 #52471568435, AI handoff #52471568199 and watchdog #52471568265 were queued at last poll.

## 2026-12-29 — Preserve factory EEPROM failure errno after diagnostics

- Five error exits in `get_eeprom_params()` assigned a captured status to errno, logged the failure and returned without restoring errno afterward: country-code NVRAM, regulatory/WPS NVRAM, iNIC EEPROM publication, firmware identity NVRAM and TXBF NVRAM. Syslog may overwrite errno, hiding the failure cause from startup diagnostics.
- Restore the existing status after each diagnostic. Extend `scripts/check_eeprom_mtd_read_policy.py` to assert assignment → log → restoration → return for all five exits; the existing EEPROM MTD workflow already runs this checker for `common_ex.c`.
- Parent `98599439ec58b4d2a9b4ec365ceeb7cb79c645d9` exact-head AP/router mode #52471329769, RC LED #52471329792, EEPROM #52471329701, MTD storage #52471329275, XY-C1 #52471329324, Process inventory #52471329762, Process fail-closed #52471329627, watchdog #52471329642, timezone #52471329184, AI handoff #52471329805 and runtime NVRAM #52471329784 were queued at last poll. New exact-head Actions are needed.

## 2026-12-29 — Preserve errno in checked WLAN NVRAM read helpers

- `rc_nvram_wlan_read_checked()` and `rc_nvram_wlan_read_int_checked()` normalized backend/read-parse failures to a status, logged the failure, and returned without restoring the primary errno. Syslog could replace the cause seen by the RC boot caller.
- Both helpers now set errno to the normalized status before logging and restore it immediately after the diagnostic. `scripts/check_router_mode_update.py` verifies assignment → log → restore → return for both paths; the existing router-mode workflow runs this checker for `rc.c`.
- Parent `3f9ea1187734f40ddab6c3ac8d83df4470e51f99` exact-head corrective RC errno Actions remained queued at last poll: timezone #52470941770, RC LED #52470941898, MTD #52470942177, XY-C1 #52470941831, Process inventory #52470941857, Process fail-closed #52470940684, watchdog #52470940666, AI handoff #52470941889 and router runtime NVRAM #52470940652. New exact-head runs must validate this follow-up.

## 2026-12-29 — Repair malformed RC errno follow-up and add executable source contracts

- Parent `0920c832c247662964ebd270b3a3847be1cd4206` contained accidental source edits that placed `errno = status` before its declaration, removed the semicolon from `rc_io_retry_progress()`, and changed the LED input guard to an invalid unbraced statement using an uninitialized status. The attempted `rc_errno_log_cases` checker also used declaration text as a diagnostic marker, so its ordering logic could not be valid.
- Restore the storage-time declarations and retry statement, preserve `EOVERFLOW` after the overflow diagnostic, restore the LED input-validation braces, and restore the checked LED failure status after its diagnostic.
- Replace the malformed checker block with a focused persisted-time overflow ordering assertion. Add an RC LED workflow assertion requiring status assignment before the diagnostic and restoration after it. New exact-SHA timezone, RC LED, MTD, Process, watchdog, AI handoff and XY-C1 Actions are required; parent run IDs #52470614623, #52470614569, #52470614667, #52470614728, #52470614853, #52470614456 and #52470614829 were queued at last poll.

## 2026-12-29 — Preserve remaining RC helper errno after logging

- A follow-on scan of RC translation-unit helpers found 3 additional error paths that set `errno`, called `logmessage()`, then returned the same captured status without restoring it: `storage_load_time` (status), `storage_load_time` (status), `rc_led_nvram_read_enabled` (status).
- Restore each captured errno immediately after its diagnostic and extend the existing RC source-contract checker to require assignment → log → restore → return in each affected helper. These checks run with the timezone/RC workflow because the source is `rc.c`.
- Parent `46358fc093bfe4fae07df6ad91ec317c658da08b`: 60 push Actions; 59 queued, 0 in progress, 0 completed at pre-commit poll.

## 2026-12-29 — Preserve RC startup timezone mapping errno after diagnostics

- `set_timezone()` set `errno = status` when `time_zone_x` mapping failed, then logged and returned without restoring the checked status. Syslog may overwrite errno before the startup or clock-notification caller receives the failure.
- Restore errno after the mapping diagnostic and extend `scripts/check_timezone_env.py` to require assignment-before-log and restore-before-return in `set_timezone()`. Mapping failure still returns the same status and skips environment/kernel timezone publication.
- Parent SHA `dea6c0f1272a99676c6b68e40be3cbb30ca38e27` timezone #52470137615, watchdog #52470137658, Process #52470137679/#52470137678, AI handoff #52470137692, XY-C1 #52470137792 and workflow-size guard #52470137754 were queued. New exact-head checks are required; physical-router L4 is NOT VERIFIED.

## 2026-12-29 — Preserve watchdog startup-wait errno after syslog

- `watchdog_start_probe_wait()` captured the checked `service_wait_seconds()` failure, assigned errno, logged it, and returned without restoring errno. Syslog can overwrite errno, so both initial and retry readiness paths in `start_watchdog()` could propagate the diagnostic's errno into rollback and the public lifecycle result.
- Restore errno immediately after the diagnostic. Add `scripts/check_watchdog_start_probe_errno.py` to verify assignment-before-log, restore-before-return, and both caller capture paths; add the checker to equal push/pull_request workflow filters and execute it in watchdog signal CI.
- Parent SHA `7dc84e03aaf81e4c8a81486a680139795b380101` exact-head timezone #52469366591, watchdog #52469366918, Process #52469366663/#52469366897, AI handoff #52469366627 and XY-C1 #52469366651 were queued at last observation. These do not validate this newer source commit. New exact-head Actions and same-SHA firmware Build/TRX/artifact are required; physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve timezone helper errno after diagnostics

- `setenv_tz()` and `setkernel_tz()` computed deterministic status values, assigned errno, logged the failure, then returned without restoring errno. Syslog may overwrite errno, so PID 1, watchdog and command callers could lose the actual checked NVRAM, environment-publication, clock-read or time-conversion failure.
- Restore `errno = status` immediately after each of the eight diagnostics (two in `setenv_tz`, six in `setkernel_tz`). Extend `scripts/check_timezone_env.py` to assert errno is set before each log and restored between log and return, including the kernel `settimeofday` failure branch. Timezone fallback, conversion, kernel-update and cache semantics are unchanged.
- Parent SHA `e65daefedfea7b7bd00525fe81cafc628e080266` had all 54 push workflows queued at the last full poll, including watchdog #52468817808, Process #52468817756, XY-C1 #52468817908 and AI handoff #52468817498. New exact-head timezone and firmware checks are required.

## 2026-12-29 — Preserve CPU watchdog config and module restart errno

- Both public CPU watchdog entry points logged a checked `watchdog_cpu` NVRAM-read failure and returned without restoring the status errno. `restart_watchdog_cpu()` also logged the result of the verified module-state transition without first setting errno to that status or restoring it afterward; the policy helper reports positive errno-style statuses but does not update the thread errno.
- Restore `config_status` after each configuration diagnostic. For module enable/disable postcondition failure, set errno to the returned status before the branch-specific diagnostic and restore it after logging. Extend the watchdog workflow's source contract to verify all three log → restore → return sequences plus module errno assignment before either diagnostic. Module state verification and fail-closed semantics are unchanged.
- Parent SHA `ee69c98db776e07c7576438d7d630ed7c4afbeb4` exact-SHA Actions were all queued at the last poll: watchdog signal, Process inventory/lifecycle, XY-C1 and AI handoff. New exact-head regression and firmware validation are required for this fix.

## 2026-12-29 — Preserve vlmcsd and iperf3 restart errno after wrapper diagnostics

- The optional-daemon restart callers `restart_vlmcsd()` and `restart_iperf3()` added their own configuration-unavailable log after `service_enabled_mode_status()` had already returned the checked failure. That second log could overwrite errno before returning `config_status`. Their unconfirmed previous-daemon-absence branches also assigned a normalized stop/inventory errno, logged and returned without restoring it.
- Restore the checked configuration errno after the config diagnostic and save/restore `failure_errno` after the stop-postcondition diagnostic. Extend the existing process-integration restart matrix to require both configuration and unconfirmed-stop log → restore → return orderings for Shadowsocks tunnel, vlmcsd and iperf3. Stop inventory and fail-closed start gating are unchanged.
- Parent SHA `3493edd17bd6a62f386c98889ace6ac17649a0ae` had exact-SHA Actions queued/pending for Shadowsocks #52468203673, Process #52468203800, XY-C1 #52468203862 and AI handoff #52468203860 at the last poll. New same-SHA checks are required for this fix.

## 2026-12-29 — Preserve legacy ss-tunnel lifecycle errno

- The compatibility-only `ss-tunnel` RC hooks still allowed diagnostics to overwrite meaningful error state. `ss_tunnel_script_status()` treated expected `ENOENT` as an inactive helper but left stale errno set; start/stop helper lookup failures and the missing-helper unsafe-stop branch logged then returned without restoring errno. `restart_ss_tunnel()` also logged a checked enable-config failure and an unconfirmed previous-daemon-absence failure before returning without restoring the primary cause.
- Clear errno when missing helper is the explicitly successful inactive case. Restore status/failure errno after each failure diagnostic in start, stop and restart. Extend the dedicated Shadowsocks lifecycle checker for the helper contract and all five failure-return orderings. No policy changed: an absent helper remains acceptable only when process inventory confirms no legacy daemon; UNKNOWN/RUNNING remains fail-closed.
- Parent SHA `58f1ddf9c7636b4153ef9ddc4ec441ea5a6e7dca` had Process #52467730110 and AI handoff #52467729702 pending; Shadowsocks #52467730206 and XY-C1 #52467730322 queued. Exact-head checks are required for this change.

## 2026-12-29 — Preserve ttyd restart configuration errno

- Follow-up inspection found `restart_ttyd()` wrapped the checked enable-setting failure in a second diagnostic, then returned `config_status` without restoring errno. The called `service_enabled_mode_status()` restored it correctly, but the additional `logmessage()` could clobber that errno again.
- Restore `config_status` after the restart-aborted log. Extend the process integration checker to require the configuration gate → log → errno restore → return order. No shell restart behavior or firewall authorization ordering changed.
- Parent SHA `9aa22e9f36f29c1c6c98087c2c41194b95da0216` had Actions not yet visible in the immediate exact-SHA run query; the preceding parent actions for LLTD/Process/XY-C1 had been queued. New exact-head Process and XY-C1 results are required.

## 2026-12-29 — Preserve ttyd startup transaction errno after logging

- `start_ttyd_with_mode()` captures the shell transaction failure errno and writes it back before logging, but returned `start_status` immediately after `logmessage()` without restoring it. The boot aggregator and public callers capture errno to preserve the primary start cause; syslog can clobber it.
- Restore `start_errno` after the diagnostic using `rc_service_lifecycle_restore_errno()`. Extend the process-integration checker to require errno capture → log → restore → return ordering. The shell-owned lock, detached process readiness and rollback logic remain unchanged.
- On parent SHA `ba751b91c4d7600fd100496e56c385dddf512bd0`, Process #52467472202, LLTD #52467472311, XY-C1 #52467472500 and Logger #52467472462 were queued; AI handoff #52467472039 was pending. New exact-head Process and XY-C1 checks are required. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve logger lifecycle-lock errno after diagnostics

- `start_logger()` and `stop_logger()` both returned a normalized lock-acquisition failure after logging it, but did not restore the captured `lock_status` after `logmessage()`. Since syslog may overwrite errno, callers could observe a different cause than the lifecycle lock failure.
- Restore errno after both diagnostics via `rc_service_lifecycle_restore_errno(lock_status)`. Extend the dedicated logger lifecycle checker to assert errno assignment → log → restore → return ordering for both public wrappers. The syslogd/klogd sub-wrappers do not log on lock-acquisition failure and already return their lock errno directly.
- On parent SHA `c13d68bc8bc3f14f3fe0f667d0f6b89e0e6713cb`, LLTD #52467358260, Process #52467358337, XY-C1 #52467358262, Crond #52467357749, Logger #52467358300 and AI handoff #52467357489 were queued. New exact-head LLTD, Process, Logger and XY-C1 checks are required for this fix. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve LLTD readiness and lifecycle-lock errno

- LLTD still had the same syslog errno-clobbering gap in three failure paths inside `start_lltd_enabled_unlocked()`: a non-retryable PID identity error for an already-running daemon, the existing-daemon PID publication timeout, and the post-launch readiness timeout before rollback. The three public wrappers `start_lltd()`, `stop_lltd()` and `restart_lltd()` also logged lock-acquisition errors and returned without restoring the captured lock errno.
- Restore `start_errno`, `ETIMEDOUT` or `lock_status` immediately after each diagnostic with `rc_service_lifecycle_restore_errno()`. Extend the process-integration source contract to verify the three PID-readiness paths and all three public lock-failure paths. Stop postcondition/rollback decisions and retry budgets are unchanged.
- On parent SHA `39ea6bf8db3ffe66c5814fb43a080ac823907467`, Crond lifecycle #52467100396, Logger #52467100624, XY-C1 #52467100712, AI handoff #52467100734 and LLTD #52467100811 were queued; Process inventory/lifecycle #52467100894 was pending; Infosvr #52467100390 was queued. New exact-head checks are required for this fix. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve crond timezone failure errno after logging

- `crond_prepare_timezone_unlocked()` correctly rejected a failed timezone setup and set `errno = status`, but returned after `logmessage()` without restoring the error. Syslog can clobber errno, and the crond public/boot callers use that errno when aggregating startup failure status.
- Restore the timezone status through `rc_service_lifecycle_restore_errno()` after the diagnostic. Strengthen the dedicated crond lifecycle checker to require the log → errno restore → return sequence; timezone failure still blocks startup.
- Parent SHA `953f4501df18840f5d21a4d9e796ee4b2f2b00f9` had Process #52466992141 pending, crond lifecycle #52466992054 queued, Logger #52466992257 queued, XY-C1 #52466992306 queued and AI handoff #52466992135 queued. New exact-head crond, Process and XY-C1 results are required. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve klogd readiness errno across diagnostics

- The klogd start postcondition path can attach to an already-running daemon while its PID is being published. When a non-retryable identity probe or readiness timeout occurs, the helper logged the captured `start_errno`/`ETIMEDOUT` and returned that error without restoring errno; syslog can replace the actual readiness cause.
- Restore the captured value after each diagnostic, including the post-launch timeout before rollback. The Process integration checker now asserts log → restore → existing-daemon return / rollback ordering for all three branches. No readiness thresholds or rollback decisions changed.
- Parent SHA `f0be6159bd31aed78128bce0459f4374b8dd0d9a` had Process #52466877968, klogd/Logger #52466878111, XY-C1 #52466878059, AI handoff #52466878255 and Infosvr #52466878201 queued; RStats #52466878006 was queued. New exact-head Actions are required. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve RStats lifecycle errno across syslog

- A caller-backed audit found RStats error paths that intentionally set `errno` before logging but returned without restoring it: non-retryable PID-identity verification failure for an already-running daemon, timeout while waiting for its published PID identity, and all four public lifecycle lock-acquisition failures (time notification, stop, start and restart).
- Restore the captured error with `rc_service_lifecycle_restore_errno()` after each diagnostic. Extend the process-integration checker to verify the failure-return ordering for all six paths. Existing RStats PID-file readiness policy and stop/restart inventory behavior remain unchanged.
- On parent SHA `000ade6212ae6abcc5f796f4ab28a7a6c0693978`, Process inventory/lifecycle #52466733061, XY-C1 #52466733231, AI handoff #52466733109 and RStats-specific regression #52466732909 were queued; Infosvr #52466732611 was pending. New exact-head Actions are required for this source change. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve checked service-selector errno after diagnostics

- The shared `service_enabled_mode_status()` helper translated checked NVRAM errors to a concrete status and assigned `errno = status`, but its rejection log could overwrite errno before return. This helper gates multiple optional-daemon starts/restarts, and downstream firmware-recovery/boot wrappers capture errno to preserve the primary configuration failure.
- Restore errno with the shared `rc_service_lifecycle_restore_errno(status)` helper immediately after logging. Extended the process-lifecycle integration checker to require the initial errno assignment and log → restore → return order; its existing GNU89 regression exercises the errno-restoration helper.
- On parent SHA `ba27ffd84538ff5c9f5d6cae4f159b5cb9976b0b`, Process inventory/lifecycle #52466515286, XY-C1 #52466514953, Infosvr #52466515134 and AI handoff #52466515168 were queued at last poll. New exact-head runs are required for this source fix. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Restore errno in all shared startup authorization gates

- Follow-up review found the same syslog errno-clobbering defect in three common fail-closed authorization gates: protected-listener, remote VPN-listener and UPnP startup checks. Each deliberately set `errno = status`, logged a rejection, then returned without restoring the status, unlike the corrected LAN bridge readiness gate.
- Restore the captured status after each diagnostic. Generalized the Process workflow source regression to require exactly two `errno = status;` assignments and log → restore → return ordering in all four shared gates (LAN, protected listener, remote listener and UPnP).
- Previous exact SHA `f8bdac52be4c810354d6869a6ebcbf206a051f65` had Infosvr packet/lifecycle #52466369419 IN_PROGRESS; Process #52466369788, XY-C1 #52466369874 and AI handoff #52466369833 were queued at last poll. New exact-head regressions are required for this follow-up. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Preserve LAN readiness errno across syslog diagnostics

- Found that `services_lan_bound_service_start_status()` assigned the bridge-readiness failure to `errno`, called `logmessage()`, and returned without restoring it. This helper is shared by LAN-bound service launchers whose callers capture errno as the specific readiness failure; syslog diagnostics must not overwrite that primary cause.
- Restore the computed readiness status to errno immediately after logging. Extended the existing Process inventory/lifecycle workflow's LAN startup source contract to require the log → errno restore → return order and exactly one pre-log plus one post-log assignment.
- On exact predecessor SHA `1b67d60e4831ad9b9b34d7f79c70a89f48707d1c`, XUPnPD restart/PID generation #52465838636, Process inventory/lifecycle #52465838422, NVRAM transaction audit #52465838471 and AI handoff #52465838587 all PASSed. XY-C1 #52465838584 had completed all host regressions and was at Build XY-C1; TRX verification and artifact upload remained pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Fail closed when XUPnPD cannot isolate its process group

- `lua_core_mainloop()` ignored `setsid()` failure but later unconditionally called `kill(0,SIGTERM)`. That syscall signals every process in the caller's process group; if session creation fails while the process is already a group leader, the group may include unrelated services.
- Added a positive-session-ID guard before event-loop setup. On failure, XUPnPD logs and runs shared Lua atexit, SSDP, listener and timer cleanup, then returns normally before the group-wide signal. The Lua startup script can still remove its PID file.
- Added GNU++98 policy regression and extended `scripts/check_xupnpd_restart_pidfile.py` to verify guard ordering, early cleanup and that failure cannot reach `kill(0,SIGTERM)`. Exact-head XUPnPD and XY-C1 Actions are pending.

## 2026-12-29 — Clear stale errno before the infosvr restart stop operation

- Found an errno-attribution gap in `restart_infosvr_unlocked()`: unlike `stop_infosvr()` and the neighboring crond/rstats/networkmap lifecycle paths, it invoked `stop_infosvr_unlocked()` without first clearing errno, then captured errno as though it belonged to that stop. A successful configuration/readiness probe could therefore leave an unrelated errno to be reported as the stop failure when the stop operation did not set errno.
- Clear errno immediately before the stop, then keep the existing full process inventory authoritative for whether a replacement daemon may start. Extend the infosvr source contract to require the reset/capture ordering and the lifecycle errno regression to prove a pre-existing EACCES is not reused (the missing operation errno normalizes to EIO).
- The existing exact-head Process inventory/lifecycle run #52464822282 PASSed on predecessor main SHA `5096111874d29ae23125e455494d30cbe7e29875`. XY-C1 #52464822190 on that predecessor was still building; its host tests, including RWFS/Optware, had passed, while Build XY-C1 was in progress. New exact-head Infosvr, Process and XY-C1 checks are required for this change. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 — Re-arm PID 1 Optware result polling across normal retry paths

- Found a concrete deferred-event liveness bug in `retry_rwfs_optware()`: the normal startup path consumed its one-shot five-second alarm and returned without rearming it when the child result was RUNNING/UNKNOWN, when exponential backoff had not expired, when process-group retirement failed, when protected-listener authorization was unavailable, or after attempting a relaunch. The revoke-worker path already rearmed on these outcomes, but normal startup did not.
- Re-arm the existing earliest-deadline-preserving result poll before every deferred normal-path return and after each worker relaunch. The worker's SIGALRM remains the fast-path completion notification; polling remains an independent recovery path if that notification is lost or consumed.
- Extended `scripts/check_rwfs_mount_integration.py` to assert a poll rearm for RUNNING, UNKNOWN, backoff, stop failure, authorization denial and relaunch outcomes. Exact-head Process and XY-C1 runs on the new production SHA are pending.
- XY-C1 run #52462359324 has now PASSed all host checks, Build XY-C1, TRX verification and artifact upload on exact production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; it does not validate later source changes. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 14:55 BJT — Align process-lifecycle workflow with recovery-shell signature

- Exact run #52462359505 on `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b` failed in the process inventory/lifecycle Python source contract after its compiled host tests: the embedded `c_function_body()` extractor still searched for `run_shell(int timeout, int nowait)`. Production `init.c` had already added the third `sigchld_handler_status` argument, so extraction stopped with `ValueError: substring not found`; production PID 1 code was not implicated.
- Updated the one remaining workflow selector to the stable prefix `run_shell(int timeout, int nowait,`, matching the updated standalone PID 1/timezone checkers. No production source changed.
- On prior exact main SHA `b69f8322623c0ecb47d934504c5253205d761abc`, PID 1 emergency shutdown #52463019059, AI handoff documentation #52463019098, HTTPD security #52463019085, MiniUPnP safety #52463019094/#52463019095/#52463019050, and 802.1x #52463019071 all completed PASS.
- XY-C1 firmware run #52462359324 is still IN_PROGRESS on older production SHA `21809c1a0d6c2b72981c3a9200c17fa7bbb76a9b`; this is not yet current-main L3 evidence.

## 2026-12-29 14:42 BJT — Sync emergency shutdown checker and handoff checkpoint contract

- Exact-head PID 1 emergency shutdown run #52462738463 on `7bf916f2e12eec6aadb4064e205780ec0298b1d7` passed the compiled policy tests, then failed because `scripts/check_pid1_emergency_shutdown_wait.py` still extracted `run_shell(int timeout, int nowait)`. Production has the additional `sigchld_handler_status` argument; updated the selector to the signature prefix.
- AI handoff documentation run #52462738508 failed because the current handoff lacked the exact sentence `The checkpoint is mandatory; a document edit is conditional.`; added the required checkpoint clause.
- These are checker/handoff-only updates. Exact-new-head PID 1 and AI handoff Actions remain PENDING until observed.

## 2026-12-29 — Correct PID 1 mask-restore source contract

- PID 1 emergency-shutdown run #52462557186 on `a3273d4db9032801fe7e53d4041bc9584923cf6d` passed both compiled GNU89/Werror/ASan/UBSan host tests, then failed in `scripts/check_pid1_signal_contract.py`: the checker searched for a full `return pid1_sync_child_wait_with(...)` expression starting at the callee token, which is inside rather than before the return expression. The predecessor run #52462272714 had exposed an earlier stale expectation that mask-restore failure must synchronously wait and return -1.
- The checker now validates the actual split: after restore failure the exact console PID remains tracked, global polling/reap-pending flags are set, and no exact-child blocking wait occurs in that branch; the explicit synchronous wait result is retained only after the async parent branch, for the nowait-disabled fallback. It also verifies mask-preparation failure disables async mode before fork.
- Exact-new-head PID1 emergency-shutdown and documentation Actions are pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-29 14:28 BJT — Correct PID 1 parent-wait and HTTPD recovery-shell contracts

- PID 1 emergency shutdown run #52462272714 on the preceding SHA `f5df2bf4cfc3b0f9db237ce464d5f8c592fa07cb` failed in the static checker at `parent_error_return`: it searched for `return -1` after the successful parent's synchronous `pid1_sync_child_wait_with()`. Production correctly returns the sync-wait result when `nowait == 0`; the `return -1` belongs to the earlier `fork()` error case. The checker now verifies the actual parent return expression and ordering.
- HTTPD's embedded PID 1 contract still expected a two-argument `run_shell()` call although production supplies `sigchld_handler_status` as argument three. Updated that assertion to the exact three-argument call.
- Handoff workflow on SHA `f5df2bf` also failed because the record lacked the required literal `Before context exhaustion`; restored it.
- New exact-head Actions are pending and will be inspected after this atomic commit.

## 2026-12-28 — Align PID 1 boot source checker with tracked console supervision

- Exact-head PID 1 mdev run #52461997338 on `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57` passed all compiled host regressions, including the new PID 1 policy test under GNU89/Werror/ASan/UBSan, then failed in `scripts/check_dev_init_boot.py` because its duplicated source-contract blocks still expected the old two-argument `run_shell()` signature and required the removed synchronous wait-mask fallback. This was a stale checker, not a compiler or runtime regression.
- Updated all three repeated PID 1 contract blocks to verify the three-argument child-supervision interface, conditional SIGCHLD masking, asynchronous launch under normal-context polling, and tracked-PID handling after mask-restore failure. The four signature extraction sites and main/recovery launch assertions are now consistent. Exact-head rerun pending.

## 2026-12-29 14:12 BJT — Sync PID 1 and timezone source contracts with recovery-shell signature

- Exact-head PID 1 emergency shutdown run #52461993649 and timezone environment run #52461993671 on `0cbb62be40bd0002f5a5fc4305ef6b4ed6fe9d57` both failed before reaching their substantive assertions: each checker searched for `run_shell(int timeout, int nowait)`, while the production function now accepts the third `sigchld_handler_status` argument. The failure was a stale source-extraction signature, not a compiler/runtime regression.
- Updated both source checkers to locate `run_shell(int timeout, int nowait,` so extraction remains valid if the status argument's exact name changes. Existing caller contracts and checks inside the extracted function are unchanged. Exact-new-head Actions are PENDING.

## 2026-12-28 — Keep PID 1 recovery console under global child polling

- When SIGCHLD handler installation failed and queued-work mask construction also failed, PID 1's interactive recovery fallback called `run_shell(0, 0)`. That exact-child synchronous wait did not drain unrelated daemon exits while the recovery shell remained open, so those children could stay zombies for the entire session.
- The wait-mask failure path now launches a tracked asynchronous console child whenever the SIGCHLD handler or PID 1's polling fallback can supervise it. With no handler, the PID is registered before returning to the normal-context `waitpid(-1, WNOHANG)` drain and no unnecessary SIGCHLD mask is attempted. With a working handler, the mask still closes the fork/publication race; if mask preparation fails, the shell falls back to synchronous exact-child supervision, and if restoration fails after publication, the tracked PID is retained for global polling rather than blocking on that child alone.
- Added GNU89 policy coverage and strengthened the PID 1 source contract for the mask gate, both console launch paths, and restoration-failure behavior. Exact-head PID 1 Actions and same-source XY-C1 validation are pending.

## 2026-12-29 14:06 BJT — Keep Internet endpoints and Router/AP mode in one NVRAM generation

- Found a mixed-generation race in `detect_internet.c`: six probe endpoints and `di_poll_mode` were read in one NVRAM transaction, but `get_ap_mode_status()` read `wan_route_x` afterward under a separate lock. A concurrent Router/AP switch could combine endpoint settings from one generation with WAN-availability semantics from another.
- Moved the checked `wan_route_x` read and canonical `rc_ap_mode_read_status()` decode into the same transaction as endpoint/poll-mode reads. A mode-read failure discards the complete candidate; a missing selector preserves the legacy router-mode default. Added host regressions for coherent AP-mode publication, failed mode-read cleanup and missing-key fallback, plus static source/workflow checks.
- Exact-SHA Actions remain PENDING until observed. Host-only verification; no MIPS L3 build/TRX or physical-router L4 claim.

## 2026-12-28 — Align final storage phase-flag contract with combined declaration

- Exact-head USB storage run #52455710419 on `b34cb6bd7de686895cc3e71203d5f0a20c2df802` completed all 67 steps; 66 passed and the last source contract failed at line 4189. Production correctly declares `int storage_apps_stopped = 0, storage_eject_attempted = 0;`, but a duplicate lower checker block still searched for two independent semicolon-terminated assignments. The earlier checker block already uses the correct whitespace-tolerant combined-declaration regex. Reused that semantic check against the extracted production eject body; call ordering and phase-gated snapshot-transfer assertions remain unchanged. No product/runtime source changed. Exact-new-head storage and docs Actions pending.

## 2026-12-28 — Fix final storage checker policy binding

- Exact-head USB storage run #52455181633 on `5cfa7814679449e60f078114d4056801956964f3` passed all 65 preceding compiled and source-order regression steps, including the normalized snapshot-transfer contract. Its final Python check failed with `NameError: storage_stop_policy is not defined` at line 4090. The checker already loads the exact `storage_service_stop_policy.h` into `policy` and its regression fixture into `storage_start_test`; changed the assertion to use that existing binding. No firmware/runtime source changed. Exact-new-head USB storage and documentation Actions are pending.

## 2026-12-28 — Normalize storage snapshot-transfer source assertion

- Exact-head USB storage run #52454556599 on `07f05c5f66faa65317ea9657f7545442bb3b8e13` passed the production regressions and caller-graph checks, then failed in the final `check_storage_safe_remove.py` contract. The only failing condition required the snapshot-transfer call to appear on one physical source line, but `services_stor.c` correctly wraps the function arguments across lines. Replaced that whitespace-sensitive literal with a regex that accepts formatting while still pinning both phase arguments. No product source or runtime regression failed; exact-head rerun is pending.

## 2026-12-28 — Finish storage safe-remove checker newline repair

- Read-back of the first checker correction commit `06f0005c831b023589dade939bab145e1ff1a514` found that the malformed source assertion still had a literal escaped newline after the boolean `and`, outside its quoted string. That backslash continuation remained invalid Python syntax even after the snapshot guard itself was changed to a regex. Replaced the stray escape with a real source newline inside the enclosing `require(...)` call. No product source changes; exact-head verification is pending.

## 2026-12-28 — Repair storage safe-remove checker Python syntax

- Exact-head USB storage run #52453704389 on `983bb1dd78a3e2b91a3363e6a7809507cda8d20a` passed all preceding regression and lock-boundary steps, then failed before the final source contract could execute: `scripts/check_storage_safe_remove.py` contained a malformed literal at the snapshot-transfer assertion. Replaced the brittle multiline string check with a whitespace-tolerant regular expression matching the production `snapshot_out` gate. Production source is unchanged; exact-head rerun is pending.

## 2026-12-28 — Correct pending XY-C1 status in handoff

- The prior checkpoint overstated XY-C1 run #52453255768 as PASS. The last observed exact-head result was `IN_PROGRESS`; target build/TRX/artifact completion was not verified. Corrected the handoff and verification boundary so the next session must poll the exact run rather than rely on an unsupported claim.

## 2026-12-28 — Cover successful-no-op whole-disk ADD during partitioned rollback

- The automount path may return success for a whole-disk ADD without mounting the raw disk when a partition table is present. The production restore callback already re-reads the mount/swap inventory and turns this silent no-op into EIO; the disk restore policy must still attempt each independently active child partition and preserve that first error.
- Added a focused GNU89 policy regression which models that exact zero-status/no-active-target result for the whole disk, confirms both child partitions are attempted, and verifies rollback remains failed with EIO rather than falsely claiming complete restoration. The first exact-head run caught a test-double bookkeeping bug: its raw-device callback incremented the call count without consuming the expected-device slot. The callback now validates and consumes the `sda` entry before the child callbacks; exact-head rerun is pending. No firmware behavior changed.

## 2026-12-28 — Restore required atomic-main-commit phrase in handoff checkpoint

- Exact-head AI handoff docs run #52452615391 on `6928ad6e30ce9226bc993299105f130b2ae83b37` failed because the current handoff no longer contained the validator-required phrase `one atomic main commit`, even though it described blobs, a complete tree, and an expected-SHA update.
- Restored the exact protocol phrase and refreshed the handoff with the actual 6928 head, current exact-head workflow states, the two completed checker corrections, and a concrete raw whole-disk restore follow-up. No product source changed.

## 2026-12-28 — Align snapshot transfer source contract with phase-gated ownership

- The production eject path transfers the pre-eject inventory only when both phase flags confirm that storage apps stopped and an eject attempt began: `storage_safe_remove_snapshot_transfer_allowed(storage_apps_stopped, storage_eject_attempted)`. The previous source checker rejected an obsolete `snapshot_out && eject_status` condition even though the implementation correctly no longer gates ownership transfer on complete eject success.
- Replaced that stale negative assertion with checks for the actual multiline transfer guard and both phase arguments. No product source changed; exact-head storage CI is running on the preceding checker fix and will be re-triggered by this atomic correction.

## 2026-12-28 — Fix combined phase-flag declaration assertion in storage checker

- Storage hotplug workflow #52451899383 on `de90212dc7548738a4ebeef850900b724a8acd66` passed 65 regression steps, then failed the final storage source checker because it required the literal `storage_apps_stopped = 0;`.
- Production initializes both phase flags in one valid declaration: `int storage_apps_stopped = 0, storage_eject_attempted = 0;`. Updated the checker to validate that declaration using a whitespace-tolerant regular expression. This is a test-contract correction, not a production-code change; exact-head rerun pending.

## 2026-12-28 — Restore mandatory Active task section in current handoff

- The exact-head handoff validator failed on both `fcc37d61a001324a4a86e2077d98e439382830e6` (#52451733027) and `de90212dc7548738a4ebeef850900b724a8acd66` (#52451899385) because the current `SESSION_HANDOFF.md` checkpoint lacked its required `## Active task` section.
- Restored the required section and refreshed the checkpoint with the current commit chain, exact-head PASS/PENDING/FAIL states, and the first verification action. This is a CI contract repair; a fresh exact-head handoff PASS is still required.

## 2026-12-28 — Queue storage application startup after successful firmware rollback

- A successful partial-eject rollback can legitimately skip every mdev ADD when all pre-eject mounts/swaps survived. The restore helper therefore returned success without emitting on_hotplug_mass_storage; PID 1 never set usb_hotplug_ms, so on_deferred_hotplug_dev()/try_start_stor_apps() was not awakened and storage daemons that safe-remove had stopped remained offline.
- After the complete fresh inventory is restored, now queue the existing on_hotplug_mass_storage event through the same retry-capable notifier used by mdev ADD. PID 1 sets the normal deferred marker and schedules its alarm; try_start_stor_apps() then serializes startup under storage_operation_lock and handles Optware using the established path. Notification is gated on successful restoration; failed restoration preserves its original errno and does not start services against uncertain mounts.
- Added GNU89/Werror/ASan/UBSan policy tests for both successful restore notification with no ADD and suppression after restore failure, plus an exact source contract. Exact-head Actions pending.

## 2026-12-28 — Correct storage safe-remove source contract after partial-eject fix

- The exact-SHA USB storage workflow for `36056def7c492b9078d09584ef236ad66d891cff` passed the first 65 steps, including new snapshot-transfer and retained-target policy tests, then failed because an older source assertion still searched for the removed `if (snapshot_out && eject_status)` gate. Updated that original ordering assertion to require the verified stop/eject phase flags and the new unconditional-after-eject snapshot transfer. Product code was not implicated by this failure; rerun pending.

## 2026-12-28 — Retarget VPN server stop contract to shared service implementation

- Exact SHA 36056def7c492b9078d09584ef236ad66d891cff VPN server lifecycle Actions completed all 39 VPN policy/runtime checks, then failed the source contract because it still extracted service-stop behavior from the public stop_services() wrapper.
- The implementation is now in stop_services_internal(int stopall, int stop_usb_printer), which preserves VPN stop status, first errno and return status. Retargeted all three checker assertions to that implementation. No product-source change; rerun pending.

## 2026-12-28 — Preserve and safely restore partial firmware storage ejects

- Confirmed a rollback gap: firmware preparation retained the pre-eject disk snapshot only when every per-device unmount, fallback unmount and final mount-inventory check succeeded. Any partial/unknown eject freed that snapshot and left storage-backed services stopped even though earlier targets might already have been detached.
- Return the snapshot after storage applications have stopped and the eject attempt has begun, regardless of the eject postcondition. On firmware-preparation failure, replay the snapshot through the existing storage ADD path. The ADD callback now checks fresh mount/swap state first and skips targets that survived the partial eject; without this guard, automount would force-unmount an already-owned target before remounting it.
- Added GNU89 policy regressions for snapshot-transfer gating and for restoring only previously active targets that are currently absent, plus source contracts tying the rollback decision to production callers. Exact-main Actions are pending at this commit; no target MIPS L3 or router L4 claim.

## 2026-12-28 — Retarget process lifecycle IAPP stop contract to shared stop body

- Exact bdcd760774544b83fa75aad86bf0c12b25e31cad Process Lifecycle Actions passed the product tests through the final LAN/L2TP checks, then failed one stale workflow assertion: it extracted IAPP shutdown from the public stop_services(int stopall) wrapper. The printer transaction refactor moved all stop calls into stop_services_internal(int stopall, int stop_usb_printer), leaving the public function as a forwarding wrapper.
- Updated the final remaining process-workflow extractor to the shared implementation so the stop_ralink_iappd_script() check examines the actual code. No product source change.

## 2026-12-28 — Correct process-lifecycle firmware stop entrypoint contract

- Rerunning the cancelled 2759 process-lifecycle workflow exposed one final stale firmware source assertion: flash_firmware() now invokes stop_services_without_usb_printer(0), but the checker still required service_stop_status = stop_services(0). All earlier process-lifecycle checks in that run passed.
- Updated both the firmware stop call assertion and its sequence-order locator to the printer-excluded stop entrypoint. No product-source change.

## 2026-12-28 — Refresh firmware-abort restore regression names in storage checker

- Exact ccef5e605a2fe6f3453d9f9505244cea0b8ab57b USB storage workflow ran all product-policy regressions successfully, including the new whole-device-plus-partitions and first-error cases, then failed the source contract because it still required the superseded test name test_all_partitions_are_attempted_and_first_error_is_preserved.
- Updated the source contract to require both current tests: test_whole_device_and_partitions_are_restored_when_all_were_active and test_all_restore_targets_are_attempted_and_first_error_is_preserved. No production-source change.

## 2026-12-28 — Match firmware rollback contract to five actual post-eject abort paths

- Exact eabb02de536145f6dfe2ff6c67dbdea84939c81f storage Actions passed the new C inventory and mountpoint policy test, but scripts/check_storage_safe_remove.py still required six post-eject return paths.
- The current flash_firmware() body has five post-eject failure exits (IPTV stop, misc stop, storage persistence, settling wait, and flash command), and all five call firmware_update_restore_storage_devices(storage_snapshot) exactly once. Updated the stale expected count from six to five while retaining the one-to-one count assertion.

## 2026-12-28 — Fix firewall workflow boundary after service-stop refactor

- Exact eabb HTTP-independent Firewall Startup Actions failed because the boot-start checker ended its start_services_once() slice at the prefix "\nint\nstop_services". That prefix now matched stop_services_internal() first, so the "no stop calls during startup" assertion accidentally scanned the full service-stop implementation.
- Changed the boundary to the exact stop_services_internal() definition. This keeps the checker scoped to the startup implementation and excludes the separate stop implementation it was intended to ignore. No product-source change.

## 2026-12-28 — Update HTTPD workflow's Optware post-hook unmount contract

- Exact eabb02de536145f6dfe2ff6c67dbdea84939c81f HTTPD Actions failed on an obsolete source assertion requiring every rmdir(entry->mountpoint) to follow the C umount call. The new safe path intentionally removes the mountpoint directory immediately when the Optware hook has already detached /opt, and only calls umount when a fresh inventory confirms the original device still owns the path.
- Updated the embedded workflow checks to verify both valid branches: hook-detached paths skip the second umount, retained mounts are unmounted then rmdir'd, and unverified/foreign ownership remains fail-closed. No production source change.

## 2026-12-28 — Avoid duplicate Optware /opt unmount and verify mount ownership after hooks

- Confirmed an integration defect in both firmware safe-remove and physical hotplug eject: opt-umount.sh owns and performs the /opt unmount (including its retry), then the C callers unconditionally issue a second umount(entry->mountpoint). A successful /opt teardown therefore turns into a spurious EINVAL and makes the storage operation report failure.
- Added a fresh, complete /proc/mounts post-hook check. If the exact original device still owns the mountpoint, C performs the unmount; if the hook already detached it, C skips the duplicate syscall; if another device owns the same path or the inventory is incomplete, it fails closed without unmounting a foreign mount. Applied to both per-disk firmware removal and physical eject.
- Added policy regression for retained, detached, foreign, overlaid and invalid mount ownership states, plus source contracts covering complete inventory validation and both call sites. Exact-head GNU89/Werror/ASan/UBSan Actions pending.

## 2026-12-28 — Migrate process-lifecycle service stop extractors

- Exact e555 process-lifecycle Actions failed after the product regressions passed: check_process_lifecycle_integration.py still extracted four service stop groups from the public stop_services(int stopall) wrapper. The refactor moved the full checked sequence into stop_services_internal(int stopall, int stop_usb_printer), with the public wrapper only forwarding arguments.
- Retargeted all four Ralink IAPP, AliDDNS, SQM and service-stop-order source checks to the shared implementation. This is a test-contract-only change; exact-head rerun pending.

## 2026-12-28 — Include transactional printer stop in XY-C1 firmware contract

- The XY-C1 firmware notification checker had the remaining pre-flash stop list but did not include usb_stop_status = stop_usb_printer_spoolers_with_rollback(). The actual code captures its errno independently between MiniUPnPd and printer-excluded generic services; exact 4b00c4b XY-C1 failed the old count/list contract after the previous API migration.
- Added the transactional printer stop to the ordered stop-call expectations. No product-source change.

## 2026-12-28 — Include transactional USB printer stop in firmware errno contract

- The process-lifecycle source contract still expected six explicit firmware stop-result captures. The firmware path now has seven: VPN client/server, VPN lifecycle lock release, MiniUPnPd, transactional USB printer group, printer-excluded generic service group and PPPoE relay. The previous count caused check_optional_app_start_status.py to fail after its earlier stale service-body fixes.
- Updated the assertion and documented the actual stop inventory. No product-source change.

## 2026-12-28 — Verify successful firmware-abort ADDs against live storage state

- Found a concrete false-success path after the whole-disk/partition restore fix: mdev_sd_main()/mdev_mmc_main() deliberately return success without mounting a whole disk when it has child partitions. storage_hotplug_restore_one_device() previously treated any zero ADD status as a completed restore, so it could report success while the formerly mounted whole-device target remained inactive.
- Successful ADDs now require a fresh complete disk inventory to show that exact device as mounted or active swap. A whole disk absent from partition rows but present in the disk inventory is treated as inactive; malformed/unknown inventory fails closed. The normal child-partition restore loop still runs and preserves earlier errors.
- Added a policy regression for active, inactive, and invalid fresh-state results, plus a source contract proving the production callback invokes the fresh probe. GNU89/Werror/ASan/UBSan Actions are triggered by this commit; not yet verified.

## 2026-12-28 — Finish migration of storage and firmware stop contracts

- Exact storage regression for 2b3a284b failed after its C regression passed because a second, later section of check_storage_safe_remove.py still extracted the public stop_services() wrapper and expected p910nd/IPTV aggregation there. The implementation lives in stop_services_internal(); the firmware path intentionally uses stop_services_without_usb_printer(0).
- Updated the remaining storage checker assertions and the corresponding XY-C1 firmware notification checker (including Ralink IAPP ordering and firmware call expectations) to the shared internal function / printer-excluded entry point. Ordinary shutdown still uses the public wrapper.
- These are test-contract corrections only; exact-head Actions for the resulting commit remain pending.

## 2026-12-28 — Update optional-app shutdown checker for printer-excluded firmware stop

- The DNS Forwarder and Ralink IAPP source checks also extracted the public stop_services() wrapper instead of stop_services_internal(). The firmware abort assertion still expected stop_services(0), although the printer transaction now uses stop_services_without_usb_printer(0).
- Retargeted both checks to the actual shared stop body and updated the firmware caller assertion. Ordinary shutdown continues to use the public stop_services() API.
- Exact SHA 829844ba failed the process-lifecycle regression in check_optional_app_start_status.py on the stale DNS Forwarder source extraction; independent process tests before that checker passed. Exact-head rerun pending.

## 2026-12-28 — Retarget service-stop contracts to shared implementation

- The printer transaction refactor intentionally moved the service body into stop_services_internal(stopall, stop_usb_printer), leaving public stop_services() as a thin ABI wrapper. Two source contracts still extracted the wrapper and therefore missed first-errno aggregation and Shadowsocks stop order.
- Retargeted the storage safe-remove and firmware-update notification checkers to the shared internal implementation. No product source changed.
- Exact-source SHA 829844baef69806bf786dd87caf06c915cb2f96c: storage hotplug #52447092813 and XY-C1 #52447092822 failed on these stale source contracts; HTTPD and AI handoff/docs failed on separately repaired assertions/size and pass on a4c4ffb849ab13ac6d9f36c6df0f723a2b7477a0. Other failures/pending checks are being handled independently.
## 2026-12-29 — WAN startup errno boundary
- Fixed `launch_wanx()` so negative DHCP/ZCIP startup errno is captured immediately and survives IPv6 transport/interface probes, both IPv6 activation paths, and subsequent diagnostics; restore the first errno before returning a negative launch status.
- Added a regression case in `modem_wan_start_policy.c` and static source-order checks in `check_modem_wan_start_status.py`.
- Commit: `bb0908592a4fb7952ce63db364276d89931e9a82`; exact-SHA Actions: FAIL: at least one exact-SHA push workflow concluded failure.
- Firmware cross-build not run locally. NVRAM close-diagnostic follow-up in recent history: not found in recent 18 commits; keep it as an explicit review item.
