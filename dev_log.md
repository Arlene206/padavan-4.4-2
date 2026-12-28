## 2026-12-28 — Keep WAN authentication active until interface teardown is confirmed

- Parent: `e7bc20c1c7362d7f4352a39e66ef6f7dea95c14b`. Review found `stop_wan_locked()` stopped `wpa_supplicant/wpa_cli` and `lanauth` before attempting the final checked `wan_teardown_ifdown_interfaces()`. On a later ifdown failure, the function aborted and resumed only the Internet monitor, leaving a WAN interface potentially active after its authentication daemons had been stopped.
- Moved both authentication stops after the complete managed-interface ifdown attempt, gated on `ifdown_status == 0`. When any interface remains uncertain, EAPOL and Kabinet daemons are preserved, the existing interface error controls the abort, and the monitor resumes. Successful ifdown still attempts both independent auth cleanups and propagates their first failure.
- Added a policy regression and exact source-order assertions to `.github/workflows/wan-teardown-stability.yml`. Exact-head WAN, process-lifecycle and firmware Actions are pending. No local build is available; no device validation is claimed.

---

## 2026-12-28 — Update lifecycle integration contract for radio-first auth teardown

- Parent: `b44991fb0f474b2f75b0f8a3f05602ec0a0043b8`. The Process lifecycle run on the previous checker checkpoint (#52203596754) reached the broad RC integration suite and found a stale boot-order assertion: it still required stopping 802.1X before the radio VIFs. Its shutdown sub-suite also required the old `stop_8021x_all()` call before radio teardown.
- Rewrote those source-contract assertions in `scripts/check_process_lifecycle_integration.py` to verify the current fail-closed invariant for both bands in boot rollback and PID 1 shutdown: stop VIFs first, stop 802.1X only inside the confirmed-radio-down gate, otherwise preserve the daemon and record `-ECANCELED`. The integration checker still verifies status aggregation and the MTD persistence gate.
- Production source is unchanged in this checker checkpoint. Process lifecycle exact-head rerun is required; on source SHA `87313a18e50129d6cc39074190478f366b335cc1`, the dedicated Wireless 802.1X boot rollback workflow #52203997658 and Wireless restart marker #52203997592 are PASS. XY-C1, Process inventory and other target Actions were still running/queued at last poll.

---

## 2026-12-28 — Preserve 802.1X through uncertain shutdown radio teardown

- Parent/source SHA: `87313a18e50129d6cc39074190478f366b335cc1`. A second concrete fail-open ordering defect was found in `shutdown_router()`: PID 1 previously called `stop_8021x_all()` before `stop_wifi_all_wl()` / `stop_wifi_all_rt()`. If any VIF teardown failed, a still-active AP could lose its 802.1X authenticator.
- Commit `87313a18e50129d6cc39074190478f366b335cc1` now stops each band's VIFs first, then stops only that band's authenticator after confirmed radio-down. On uncertain radio teardown it preserves the daemon, records `-ECANCELED`, logs the reason, and keeps the existing MTD persistence gate closed. Boot rollback and shutdown share the renamed confirmed-radio-down predicate.
- Added process-lifecycle source assertions for both shutdown bands and kept the GNU89 regression tied to the shared helper. Exact-head Process inventory, 802.1X regression and XY-C1 Actions are pending; no local firmware build or hardware shutdown test is claimed.

---

## 2026-12-28 — Align process-lifecycle gate with radio-first 802.1X rollback

- Parent: `f493ff63057788bf91f50f9e33cbea847efa8316`. The source fix in `a17cd09170f744dff875ab65577e95d336cbe1d7` passed the dedicated 802.1X policy executable, but the broad process-lifecycle workflow #52202724788 stopped at its older source checker.
- The stale checker required the former `if (auth_stop_status != 0)` branch and enumerated pre-change test names/output. Current policy intentionally returns a failed band shutdown first, then returns auth-stop failure only once radio shutdown is confirmed. Updated ordered source checks and synchronized the checker’s required C regression names and PASS banner with the actual test file.
- No production source changed in this checkpoint. Exact-head Process inventory / lifecycle Actions must pass before considering the boot rollback slice fully CI-validated. The dedicated 802.1X regression on `f493ff63057788bf91f50f9e33cbea847efa8316` is PASS (#52203316059); physical router L4 is not verified.

---

## 2026-12-28 — Normalize the 802.1X checker’s logged-message contract

- Parent: `7f384e65dc5e142b229f3531831903254b32d29b`. Exact Wireless restart marker run #52203153023 now PASS, including the updated radio-first rollback-precedence regression.
- Exact 802.1X run #52203152972 passed the GNU89/ASan/UBSan policy executable, and passed the gate/order assertions after the prior repair, but failed its final log assertion because the checker searched the whitespace-stripped C source for a message fragment that still contained spaces. The production log is present; this is another checker normalization defect, not missing logging.
- Adjusted only the checker’s expected fragment to match its own whitespace-compacted source representation. Re-run the exact-head 802.1X workflow after this checkpoint. XY-C1 validation and both wireless DBDC build jobs remain in progress on parent `7f384e65dc5e142b229f3531831903254b32d29b`.
- No local compiler/test or firmware result is claimed.

---

## 2026-12-28 — Align boot rollback regression with radio-first failure precedence

- Parent: `a17cd09170f744dff875ab65577e95d336cbe1d7`. Exact 802.1X boot rollback run #52202724820 compiled and passed its GNU89/ASan/UBSan policy executable, but the Python source checker rejected an over-specific contiguous branch string: production correctly logs an auth-stop error inside the allowed branch before its closing brace.
- Exact Wireless restart marker run #52202724773 failed its host preflight because `test_boot_auth_rollback_uses_confirmed_radio_stop_retry()` still expected the old authenticator-first error priority. The new boot contract intentionally preserves the failed band-down status when auth teardown is skipped; auth-stop error becomes primary only after band-down is confirmed.
- Adjusted the checker to verify the gate, auth-stop call and `-ECANCELED` alternate branch in order, without requiring them to be adjacent. Updated the restart-policy regression to assert radio-error precedence for failed band-down and auth-error precedence after confirmed shutdown.
- This commit is a test/checker correction only. Exact-head Actions must rerun; no local compiler/test or firmware L3 result is claimed.

---

## 2026-12-28 — Keep 802.1X running until boot radio teardown is confirmed

- Base main: `6225621bbff71ffaa5d3180dbb34655589a9cff8`. Audit evidence: `start_8021x_wl()` / `start_8021x_rt()` are invoked only after each main AP VIF is confirmed UP; the old boot failure path stopped the authenticator before attempting whole-band VIF shutdown, which could leave an active AP without its 802.1X daemon when radio teardown failed.
- Reordered both boot rollback paths in `start_services_once()`: stop and retry all band interfaces first; stop the authenticator only when the band-down result is confirmed. If shutdown remains uncertain, record `-ECANCELED`, explicitly keep the authenticator alive, and let the existing fatal rollback gate block the other band and all later services.
- Updated `wireless_auth_start_rollback_policy.h`, its GNU89 regression cases, and `check_wireless_auth_start_rollback.py` to assert the radio-before-auth invariant and radio-error precedence.
- Exact-head Actions for this source commit are pending. No local checkout is available, so no local compiler/test result is claimed. XY-C1 MIPS Build/TRX/artifact and physical-router L4 remain unverified.

---

## 2026-12-28 09:24 UTC+8 — Normalize DBDC peer-restore source contracts

- Base main: `ddc171e3e9a4e1931d055832fa2ecb55335004c8`; result: THIS COMMIT.
- Exact push failures traced to workflow-only whitespace assumptions: Wireless restart NVRAM marker #52201231813 (SHA `197179a044dc5b0bf03c5f0524ea864397f81915`, step 8) and Wireless radio state #52200532097 (SHA `1f09da88f2f18d4771773b56a89ec25c75b4d406`, step 6); the earlier radio-state run #52199687334 had the same assertion. Production legitimately places the `else` and `-ECANCELED` assignment on separate lines.
- Updated both `.github/workflows/wireless-restart-marker.yml` and `.github/workflows/wireless-radio-state.yml` to compact whitespace before checking the required cancellation branch. The semantic assertion is preserved; no product C or test source changed.
- No complete local checkout is available, so no local compile/test is claimed. Exact-head push Actions for THIS COMMIT are pending. Wireless DBDC production cross-build #52200622362 on SHA `8032fc25d233d9f2ad300f10ecb9e15106fd3575` was still in progress at the last check.

---

## 2026-12-27 — Order DBDC peer restore teardown safely

- Fixed the DBDC peer restore failure path so it stops the peer-band interfaces before stopping the 802.1X authenticator. If interface shutdown is uncertain, the initial authenticator stop is skipped and recorded as `-ECANCELED`; the fail-closed callback retries band shutdown before retrying auth teardown.
- Updated the `wireless_restart_policy.c` and `wireless_radio_policy.c` regressions to assert event ordering, skip semantics, first-error precedence, and fail-closed recovery. Updated the DBDC peer checker and its marker/radio-state workflow contracts.
- Related source commits: `4ffed43fd80414a941a852e4bf4a21f98196feb4` (peer fail-closed order), `1f09da88f2f18d4771773b56a89ec25c75b4d406` (peer restore order), `8032fc25d233d9f2ad300f10ecb9e15106fd3575` (test declaration correction). Checker/validator-only follow-ups include `f0b5f4227a92b1f5c70e5c2d59196822cb6ff248` and this session's commits before the handoff checkpoint.
- Exact Action status snapshot at the time of this note:
- 4ffed43fd80414a941a852e4bf4a21f98196feb4: iNIC signal lifecycle stability regression #52199687327 completed/success; Wireless restart NVRAM marker failure regression #52199687439 completed/success; AP/router mode checked-consumer regression #52199687392 completed/success; Wireless 802.1X boot rollback fail-closed regression #52199687397 completed/success; watchdog signal lifecycle stability regression #52199687389 completed/success; Process lifecycle inventory - 4ffed43fd80414a941a852e4bf4a21f98196feb4 #52199687490 completed/success; HTTPD Authentication and Security Regression #52199687446 completed/success; USB modem WDM/NDIS physical identity stability #52199687345 completed/success; Wireless radio state regression #52199687334 completed/failure; NVRAM transaction boundary audit #52199687469 completed/success; Process inventory and lifecycle fail-closed regression #52199687387 completed/success; Wireless DBDC production cross-build #52199687399 completed/success; XY-C1 Firmware Validation #52199687451 completed/success
- 8032fc25d233d9f2ad300f10ecb9e15106fd3575: XY-C1 Firmware Validation #52200622308 completed/success; NVRAM transaction boundary audit #52200622347 completed/success; AP/router mode checked-consumer regression #52200622322 completed/success; Wireless restart NVRAM marker failure regression #52200622343 completed/failure; Process lifecycle inventory - 8032fc25d233d9f2ad300f10ecb9e15106fd3575 #52200622312 completed/success; Wireless DBDC production cross-build #52200622362 in_progress/PENDING; HTTPD Authentication and Security Regression #52200622304 completed/success; Process inventory and lifecycle fail-closed regression #52200622306 completed/success
- f0b5f4227a92b1f5c70e5c2d59196822cb6ff248: Wireless restart NVRAM marker failure regression #52200794537 completed/failure; HTTPD Authentication and Security Regression #52200794530 completed/success
- 197179a044dc5b0bf03c5f0524ea864397f81915: GitHub Actions Workflow File Size Guard #52201231825 completed/success; Wireless restart NVRAM marker failure regression #52201231813 completed/failure; HTTPD Authentication and Security Regression #52201231803 completed/success; AI handoff documentation contract #52201231805 completed/success
- No local full firmware build or physical-router test is claimed. Firmware L3/L4 remain unverified.
---
## 2026-12-28 — Restore canonical AI handoff section headings

- Documentation checkpoint `617e5fbff9fc33d51043683593bd5d2047348d9f` passed seven exact-head host regressions, including MiniUPnP and 802.1x suites, but AI handoff docs #52195474600 failed because the handoff headings had been renamed from the validator's required `## Active task` and `## Verification boundary`.
- Restore both stable headings and retain the precise first-next-GPT-action section. This is a documentation-validator compatibility repair; no product source changed. Exact follow-up AI handoff run must be checked by SHA.
- Exact select descriptor #52195474562, SSDP header #52195474559, network/lease text #52195474581, options parser #52195474599, NFQUEUE/SSDP framing #52195474594, UDP datagram #52195474557, and 802.1x #52195474606 all PASS on the parent SHA. Firmware L3/L4 not claimed.
---
## 2026-12-28 — Repair PID 1 source-contract whitespace check

- Parent source commit: `87185e4ad369458a10cc7e5ffe471f100caf28e8`; checker correction: `dbe081e5c0bd05b2b01ad7b210b6b3f37f1dbe1d`.
- Exact PID 1 run #52194847393 failed after the GNU89/ASan/UBSan synchronous-wait and signal-policy binaries passed. The failure was a checker false negative: the assertion removed all whitespace from the policy header but retained spaces in the expected C prototype.
- Replaced the impossible compact-signature comparison with helper-body assertions for handler-error precedence, block-error precedence and unblock-status fallback. No product C file changed.
- Exact `dbe081e5` PID 1 emergency-shutdown grace wait #52195006073 passed every job step; HTTPD authentication/security #52195005986 also passed. No local compile/build or firmware L3/L4 is claimed.
- A bounded follow-up review of `start_services_once()`, shutdown stop aggregation and the target Linux 4.4 route insertion path found no further reproducible defect; next source focus is `net_wifi.c` runtime restart/reload and DBDC rollback.
---
## 2026-12-28 — Gate router startup on successful SIGUSR1 release

- Parent main: `10c7d79b46e8bd09ffd4b0dc57562a59603ea90b`; result: THIS COMMIT.
- `init_main_loop()` previously called `init_router()` before releasing SIGUSR1. If the final `control_signal(SIGUSR1, SIG_UNBLOCK)` failed, PID 1 only cleared `router_ready`; services already started remained running while restart/configuration/hotplug notifications were permanently ignored.
- The event handler only records a `sig_atomic_t` pending flag, and the main loop drains queued notifications only after router readiness. Move the release operation to immediately before the required-prerequisite gate. Pending signals remain represented by the flag until the normal event loop runs; an unblock error is merged into required `signal_status` and prevents all router service startup.
- Added `pid1_signal_usr1_unblock_status()`, GNU89 tests for unblock error and first-error preservation, and source-contract checks asserting the unblock/merge occur before `init_router()`.
- The parent SHA had eight exact-head push Actions PASS; this implementation must be validated by the exact-head PID 1 emergency-shutdown-wait Action. No local compile/test is claimed because no complete checkout is available.
---

## 2026-12-28 08:19 UTC+8 — Fix compact IPv6 service-type identifier

- Parent main: `292d7eb2cf99b72f140128d396f9316abe10f16d`; result: `f5fb9adb4eebfa7dd2aa558fa95d0cbee7a9951e`.
- Exact-292 IPv6 workflow #52193917276 passed all GNU89/ASan/UBSan policy tests and then failed at the compact disabled-branch selector because the checker had used `ipv6_issit` instead of the source variable `ipv6_is_sit`. Corrected both compact selector identifiers. No product source changed; exact-f5 rerun is pending.
---

## 2026-12-28 08:18 UTC+8 — Normalize all compact IPv6 branch tokens

- Parent main: `cecbe1d7ba83b841702e3352022202dda8d557d3`; result: THIS COMMIT.
- Exact-5f IPv6 service-type #52193701754 passed every GNU89/ASan/UBSan policy regression, then failed in the checker because its normalized function body was searched with an unnormalized conditional-branch token. The same whitespace mismatch remained in the new disabled/native branch selectors.
- Normalize both selector tokens to the whitespace-free form used by `ipoe_start_compact`. Together with the immediately preceding error-branch correction, all compact-body lookups now use compact tokens. No firmware source changed; exact-head IPv6 rerun is required.
---

## 2026-12-28 08:17 UTC+8 — Normalize the compact IPv6 error-branch token

- Parent main: `5f77627c08ad20e173883793455cbfe3e3305ef2`; result: THIS COMMIT.
- Exact-655 IPv6 service-type #52193541545 failed only after all GNU89/ASan/UBSan policy tests passed. The new source checker stripped whitespace from the function body but retained spaces in its `if (ipv6_type_status != 0)` search token, so the compact body could never contain that token.
- Exact-5f follow-up #52193701754 exposed the same remaining token. Normalize it to `if(ipv6_type_status!=0)`, consistent with the other compact source checks. No product source changed; exact-head IPv6 rerun is required.
---

## 2026-12-28 — Remove stale static-MAN MTU test-name assertion

- Parent main: `2731ea1ac8ecd9668c725dee03f84714e8431e9c`; result: THIS COMMIT.
- Exact-f15 WAN route workflow #52192626824 failed at its last source-check step. The preceding GNU89/ASan/UBSan tests and the native IPv6 gate checks passed. The checker already required the renamed IPv4/IPv6 regression `test_man_custom_mtu_failure_blocks_address_route_and_ipv6_setup()`, but a duplicate legacy assertion still required the removed `...address_and_route_setup()` name.
- Removed only the obsolete duplicate assertion; the current regression name plus address/route/IPv6 attempt-count assertions remain mandatory. No firmware source changed.
- Exact-head WAN route Actions are required after this checker correction; no local run is claimed.
---

## 2026-12-28 — Fail closed on unexpected BusyBox PID 1 waitpid errors

- Parent main: `f15ffaa2802f4511316f57acb3bcc44a7d2980b0`; result: THIS COMMIT.
- The BusyBox PID 1 exact-child `waitfor()` path only logged unexpected `waitpid()` errors and continued, while both opportunistic/global child-reap loops treated every nonpositive result as an empty queue. Errors other than `EINTR`/`ECHILD` could therefore silently leave child/action ownership uncertain.
- Added `init_waitpid_unexpected_error()` to classify successful results and normal `EINTR`/`ECHILD` separately from real failures. Exact-child wait failures and unexpected failures from either WNOHANG reaper now log and halt PID 1 rather than continuing with an untrusted reap state.
- Added GNU89 policy regression cases for stale errno after success, no-child, EINTR, ECHILD, EACCES and missing errno; expanded the BusyBox init source-contract checker. The existing `busybox-init-reap-queue` workflow compiles this test with `-Wall -Wextra -Werror` and ASan/UBSan.
- No complete checkout is available, so no local compile/test is claimed; exact-head GitHub Actions are required. Hardware L4 is not claimed.
---

## 2026-12-28 08:16 UTC+8 — Compact IPv6 source-body searches

- Parent main: `655da5367bd85f285d42984b92cb689af51f80ce`; result: `5f77627c08ad20e173883793455cbfe3e3305ef2`.
- Exact-655 IPv6 workflow exposed a whitespace-sensitive source lookup for the new IPoE MTU gate. The checker now searches a whitespace-compacted extracted function body; the exact-5f run exposed another unnormalized token fixed in cec, with remaining selector typos fixed in 292/f5.
---

## 2026-12-28 08:15 UTC+8 — Assert static IPoE native IPv6 MTU gating

- Parent main: `c853434e9ed7621c2745702454be809620b9fb15`; result: `655da5367bd85f285d42984b92cb689af51f80ce`.
- Added source-contract ordering checks for service-type read, disabled cleanup, native branch, PPP selector and physical MTU gate. Exact-655 IPv6 #52193541545 failed only at a fragile source-checker substring lookup after C policy tests passed.
---

## 2026-12-28 08:14 UTC+8 — Gate static IPoE native IPv6 on physical MTU readiness

- Parent main: `1649c1466eb0c3a9427d528fc0912b347577fa44`; result: `c853434e9ed7621c2745702454be809620b9fb15`.
- Static IPoE previously attempted native IPv6 after a failed physical custom-MTU operation. Save the MTU result and gate native physical IPv6; PPP IPv6 remains independent and disabled cleanup remains reachable. Added policy helper and GNU89 regression.
- Exact-c853 IPv6 #52193377188 failed only because the checker still expected the former combined service-type branch; preceding checked-read and IPv6 policy tests passed.
---

## 2026-12-28 08:07 UTC+8 — Gate static MAN native IPv6 on custom MTU success

- Parent main: `4afe26c7eb5179ebfc1e0f74c78df4b6abf8ff5b`; result: `f15ffaa2802f4511316f57acb3bcc44a7d2980b0`.
- Failed MAN custom MTU now suppresses physical native IPv6 while disabled cleanup and PPP remain independent. Exact-f15 WAN route #52192626824 failed only on the obsolete duplicate regression-name assertion removed in 1649.
---

## 2026-12-28 08:02 UTC+8 — Parse launch_wanx across conditional compilation branches

- Parent main: `40bb4a9d3580769e5cf581578924de8c2b99f3ca`; result: `4afe26c7eb5179ebfc1e0f74c78df4b6abf8ff5b`.
- Replaced the fragile brace-balancer call with the existing preprocessor-tolerant function extractor; exact WAN #52192011069 and HTTPD #52192011084 PASS.
---

## 2026-12-28 08:00 UTC+8 — Match WAN preflight checker to accumulated error publication

- Parent main: `227db51244426b66dc3c001dcac1d495b3fcfee4`; result: `40bb4a9d3580769e5cf581578924de8c2b99f3ca`.
- The source checker expected direct `return nvram_status`; production preserves the cause, republishes `wanx_err=1`, accumulates marker-write status and returns `launch_status`. Updated the source contract.
---

## 2026-12-28 07:59 UTC+8 — Republish MAN error marker on preflight abort

- Parent main: `db75cb37ce88c783b8d944d8f898469d8a2614c2`; result: `227db51244426b66dc3c001dcac1d495b3fcfee4`.
- Checked MAN MTU/snapshot failures previously returned after the reset cleared `wanx_err`; they now republish the marker and merge marker-write errors with the originating failure.
---

## 2026-12-28 07:58 UTC+8 — Align RWFS workflow to checked MTD errno

- Parent main: `ae0aed9a38deb01076ee54cea60024a5ebd41cfe`; result: `db75cb37ce88c783b8d944d8f898469d8a2614c2`.
- Updated duplicate storage-workflow expectations from literal ENODEV to `mtd_lookup_status`; exact USB #52191527093, workflow syntax #52191527022 and AI docs #52191527024 PASS.
---

## 2026-12-28 07:56 UTC+8 — Block static MAN IPv4 activation when custom MTU fails

- Parent main: `bc432e5f74ebdae1c7947f570d9cfe91260be0db`; result: `ae0aed9a38deb01076ee54cea60024a5ebd41cfe`.
- A failed configured MAN MTU now prevents static IPv4 address/default-route publication. Exact WAN DHCP callback #52191269587, WAN IPv4 connectivity #52191269229 and WAN sysfs #52191269114 PASS.
---



- Parent main: 485424e1aafe7bd30df7f6f7c56ca7e9d6ef4dd9; result: bc432e5f74ebdae1c7947f570d9cfe91260be0db.
- Runtime mode/NVRAM refresh failure could bypass the locked firewall+UPnP restart path while the generic protected-listener revocation left miniupnpd running. The boot-only UPnP allow flag also did not prevent a later AP-mode or unreadable-mode restart.
- Runtime protected-listener refresh now invokes the MiniUPnP lifecycle-locked stop when current router mode is unknown or AP; every UPnP start/update also requires a fresh checked read proving router mode. Invalid state fails closed, with errno and first-stop error propagation preserved.
- Added MiniUPnP mode-policy regressions for router/AP/invalid/read-error cases and extended check_upnp_firewall_restart.py to bind both runtime revoke and start authorization to production callers.
- Exact Firewall Startup #52190652864 PASS. Exact bc432 push Actions: 41/44 PASS; XY-C1 #52190652873, DBDC #52190652877 and USB storage #52190652824 remain IN_PROGRESS; no failed/cancelled run at checkpoint. Firmware L3 on bc432 and physical-router L4 are not yet verified. Product source changed; no local checkout/test execution claimed.
---

## 2026-12-27 — Make WAN gateway route setup idempotent on existing routes

- Parent main: `82d7641e87dc7d7a341d4bacf87f5882dbb3f427`; result: THIS COMMIT.
- Direct MAN/WAN/IPTV gateway route adapters propagated `EEXIST` even though the shared route policy defines an already-installed identical route as success. Repeated interface setup or DHCP retry could therefore report route setup failure while the requested gateway route was already present.
- Normalize only the affected route-add results with `route_status_idempotent_add()`; genuine errors such as `EACCES`, `EHOSTUNREACH` and `EIO` remain visible. Coverage includes MAN host/default/DNS, WAN host/default, static IPTV default and DHCP IPTV default routes.
- Added a GNU89 policy regression and extended `check_wan_manual_gateway.py` to bind the idempotence requirement to every production call site. Exact-head WAN route workflow required; no local C/Python run is claimed because no complete checkout is available.
---

## 2026-12-28 09:05 UTC+8 — Rebase detect_link PID-file readiness fix onto current main

- Parent main: 995cd354c1822c48a608f942d835c27dab99bdaa.
- notify_reset_detect_link() retried PID-file ENOENT after readiness validation, but notify_leds_detect_link() returned one-shot SIGHUP failure. A live monitor whose validated PID file was not yet published could miss front-LED refresh.
- Shared callback-based policy now retries only ENOENT after bounded process readiness, sends the same signal once, and preserves all other errors. SIGUSR1 reset and SIGHUP LED refresh both use the helper; GNU89/ASan tests and source contract cover both.
- Exact detect-link-signal-stability Action pending on this commit. No local shell/C, target L3 or physical L4 validation claimed.
---
## 2026-12-28 08:05 UTC+8 — Revert unconditional PID1 poll break that starved recovery-console lifecycle

- Parent main: 3f9f3a5a70de48513f20948ace04948dc713ed31.
- Rechecked the complete `init_main_loop()` state flow. The unconditional polling break introduced in cee runs before `pid1_signal_take_console_shell_reaped()` and before the available-console `run_shell()` branch. In persistent polling mode this prevents both initial recovery-shell startup and restart after the shell exits.
- The existing guarded break is deliberate: enter the outer WNOHANG poll when there is no console, a console shell child is outstanding, or wait-mask construction failed. When an interactive console is idle, continue through the reap notification/retry path and asynchronously start its shell; once its PID is tracked, the guard routes back to polling. Thus the no-handler path does not fall through to `sigsuspend`, while preserving recovery-console service.
- Restored `trunk/user/rc/src/init.c` and `scripts/check_pid1_signal_contract.py` to their exact pre-cee versions from 372a. The broad `check_dev_init_boot.py` failure on 3f9 was a stale-contract failure caused by the unconditional experiment; PID1 clock policy regression itself printed PASS.
- Aria2 process identity #52181990862, inventory #52181990846 and handoff validation #52181990827 were PASS on 3f9. Storage-hotplug #52181990848 and XY-C1 #52181990842 were still pending at last poll. Corrective exact-SHA Actions pending; no local shell, target runtime L3 or physical L4 claimed.
---
## 2026-12-28 07:45 UTC+8 — Align Aria2 delayed-launch fixture with selected FD9 identity

- Parent main: cee39850b09f3181d286f222f818750cc02e0e8f.
- Exact SHA 372a05c6 process-identity #52181373909 failed only because the contract script's test variable referred to aria2_process_identity.sh while new assertions incorrectly searched for storage_app_start_status.sh lines. Removed those misplaced cross-file assertions; the dedicated storage workflow executes that fixture directly.
- Exact SHA 372a05c6 storage-hotplug #52181373987 passed Aria2's isolated process-identity suite but failed delayed-launch readiness: this integration test substitutes aria_test_storage_pin() for production pinning and had not set aria_download_expected. FD9 was pinned to the sibling Downloads directory, but identity fallback looked under DIR_LINK/downloads. The fixture now records the selected DIR_DL1 as aria_download_expected, mirroring production pin selection.
- PID1 emergency-shutdown-wait workflow #52181553393 on parent cee39850 completed SUCCESS. Exact Aria2 follow-up Actions pending on this commit; no local test or router validation claimed.
---
## 2026-12-28 07:25 UTC+8 — Keep PID 1 reaping when SIGCHLD handler install fails with idle console

- Parent main: 372a05c6da9b6f301d49ea7e6c0735427a815d25.
- Found an integration gap in init_main_loop(): pid1_signal_reap_polling_required() correctly enabled permanent polling when SIGCHLD sigaction installation failed, but the event-wait loop broke into polling only when there was no console, a console child existed, or the wait mask failed. With an available idle console and a valid mask, PID 1 could enter sigsuspend even though no SIGCHLD handler could wake it; unrelated children could remain zombies indefinitely.
- Fix: unconditional polling-mode break before console-shell reap handling and sigsuspend. The existing outer path performs bounded waitpid(WNOHANG) drains and one-second sleeps; polling cannot silently degrade into an unwakeable sigsuspend.
- Source contract now requires that guard before console-shell reap handling and sigsuspend and forbids the prior conditional. Existing GNU89 sanitizer policy tests cover SIGCHLD install failure and persistent polling selection. Exact PID1 Actions pending on this commit; no local shell/C execution, router runtime L3 or physical L4 claimed.
---
## 2026-12-28 07:05 UTC+8 — Repair Aria2 FD9 CI contract and delayed-process fixture

- Parent main: 540016028c26798323615b652e51d7851dffd389.
- Exact process-identity Action #52180980666 failed because the source contract still expected the pre-split FD9 reassignment output marker. It now asserts both current markers: status UNKNOWN and stop UNKNOWN on independently injected races.
- Exact storage-hotplug Action #52180980619 passed all prior storage checks and the full Aria2 process-identity fixture cases, then failed in the later startup-status regression: the fake delayed aria2c procfs entry only created fd 7 despite the launcher inheriting fd 9. The new process identity check correctly classified that incomplete fixture UNKNOWN and blocked rollback. The fixture now captures fd 9's resolved target from the start-stop-daemon stub and creates /proc/123/fd/9 for the delayed daemon, matching the real inherited descriptor.
- Shell syntax passed in both failing Actions; the two specific source-contract/fixture failures above are the reasons for the red conclusions. Exact follow-up Actions pending; no local shell or target L3/L4 claims.
---
## 2026-12-28 06:45 UTC+8 — Isolate Aria2 FD9 race checks for status and stop

- Parent main: `721b5ceb1c9acd312615b77b8754ea359a20ee65`.
- The 721b process-identity run exposed two test-harness issues: the source-contract checker retained the old success-marker string, and the reassignment test called status before stop, so its one-shot race was consumed before stop's independent observation.
- Updated the source contract to require the new UNKNOWN markers. Split the test into independent reset-and-inject passes: one asserts process status returns UNKNOWN; the other injects the race inside `func_stop` and requires UNKNOWN, no signal, and an intact process fixture.
- Production behavior remains fail-closed: a descriptor that was correct at the initial observation but changes before the final observation is classified UNKNOWN (2), not a definite unrelated process.
- Exact follow-up Actions pending; no local shell, target runtime L3 or physical-router L4 claimed.
---
## 2026-12-28 06:30 UTC+8 — Keep Aria2 FD9 reassignment UNKNOWN during identity revalidation

- Parent main: `d8fad73557f0c03d4b7f87470c2f4bab57610c4a`.
- Exact process-identity Action #52180244704 on d8fad failed only at the injected FD9 reassignment case. The initial FD9 stat matched, then the fixture changed its procfs descriptor target before the final observation. Treating that changed observation as a definite non-match could misreport the live candidate as ABSENT.
- The final FD9 recheck now returns UNKNOWN (2) when the descriptor differs from the initially matching target. Regression requires `aria_process_state` and stop to return UNKNOWN, send no signal, and preserve the live fixture process. The same test is exercised by process-lifecycle #52180244626 and storage-hotplug #52180244692.
- Exact follow-up Actions pending; no local shell, router runtime L3 or physical L4 claimed.
---
## 2026-12-28 06:10 UTC+8 — Bind Aria2 daemon identity to pinned download-root FD 9

- Base main: `542ac619a769ecc30301ffa7a5eb5da072f49b5e`; result: THIS COMMIT.
- Confirmed gap in `trunk/user/aria2/aria.sh`: process identity verified the executable, start time, config-root fd 7 and required argv, but never verified that inherited download-root fd 9 referred to the service-selected managed download directory. A same-binary process could reuse the expected argv while pointing fd 9 elsewhere.
- Fix: derive the service-selected downloads directory (including the legacy removable-volume `Downloads` preference), compare its device/inode with `/proc/<pid>/fd/9`, recheck fd 9 during each identity observation, and verify the expected directory identity remains stable across the complete procfs scan.
- Regression extends `aria2_process_identity.sh` and `check_aria2_process_identity.py`: matching, wrong, unreadable and reassigned fd 9 cases, plus exact derivation of the removable-volume `Downloads` preference during separate status invocations; workflow covers shell syntax, source contract and lifecycle tests.
- Exact Aria2 process-identity push Action: pending at commit creation; inspect only a run whose `head_sha` equals this commit. No local shell execution (no complete checkout), no target firmware L3 and no physical-router L4 claimed.
---
## 2026-12-27 — Restore mandatory active-task handoff section

- Base main: `598e6df2db6f5a27100a67beac6e4000db73b82c`.
- Exact AI handoff workflow #52176608823 on 598e completed FAIL; job log identifies the sole failure: `SESSION_HANDOFF.md` is missing the exact required `## Active task` section. The docs checker intentionally enforces this heading alongside Current repository state, Verification boundary and Exact first action.
- Restored the section with the validated Aria2 path-confinement exact-SHA result and one explicitly marked suspected follow-up: check whether Aria2 process identity validates the live download-root FD 9 target as well as config-root FD 7. No source defect is declared until a host regression proves it.
- Updated exact CI state: Aria2 path-confinement #52176174030 completed PASS on 21bc through parallel make, configure/compile, nested output/traversal rejection and MIPS/uClibc link-check; process lifecycle #52176335021 and XY-C1 #52176335167 completed PASS on cfb; Shadowsocks lifecycle #52176334986 passed on cfb.
- Backup branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no backup mutation.
---
## 2026-12-27 — Record complete Shadowsocks TPROXY cleanup regression PASS

- Exact main source/test SHA: `cfb474cbe136abc24d0e3476e8e7f1f0c67e34c4`.
- Exact Shadowsocks lifecycle Action #52176334986 COMPLETED SUCCESS. All steps passed: shell syntax; full `start_status.sh` including the injected TPROXY fwmark rule, local route and ipset deletion failures plus successful cleanup; exact DNSMasq directive cleanup; bounded process lifecycle; lifecycle lock/action serialization; adblock config publication; shutdown ordering and ROMFS integration.
- Exact AI handoff Action #52176334993 and process inventory Action #52176334970 also completed SUCCESS on cfb.
- XY-C1 #52176335167 and process lifecycle #52176335021 were still in progress at the latest poll; record their final exact-head states separately. This commit changed only tests/docs, not production firmware inputs.
- Aria2 follow-up Action #52176174030 on SHA `21bc0e6` had passed source patch application and the parallel-make dependency regression; upstream configure/compile was in progress. Its firmware XY action was host-only with production Build/TRX/artifact correctly skipped for test/docs-only changes.
- The quoted-heredoc mock logger fix is the last test adjustment: its `IP_LOG` and `IPSET_LOG` printf format strings now use one backslash before `n`, so injected command logs have true line boundaries. No production Shadowsocks source changes in this follow-up. No local tests or physical router L4 claimed.
---
## 2026-12-27 — Fix newline formatting in Shadowsocks TPROXY fixture command logs

- Base main: `21bc0e6063ec499f9372cb0418e28158188001d5`; this main also includes the separate Aria2 parallel-build-order regression/doc update and is preserved as the parent.
- Exact Shadowsocks Action #52176054209 on `57a2444219b306107c043f5c52efb6893051622b`: all shell syntax and earlier startup/firewall regressions passed; the new test confirmed the injected ip-rule deletion status 71 was propagated, but then failed its command-log assertion.
- Root cause: the generated fixture is built from a single-quoted heredoc; its two logging helpers used `printf '%s\\n'`, so printf wrote the two characters backslash+n instead of terminating each logged command. The deletion was attempted; only the diagnostic log format was wrong.
- Corrected both `IP_LOG` and `IPSET_LOG` mock logger format strings to `printf '%s\n'`. No production source or TPROXY assertions changed. Exact-head Shadowsocks lifecycle workflow is pending.
- No local shell run because no complete checkout is available; no target runtime or physical router L4 claim.
---
## 2026-12-27 — Make aria2 parallel extraction ordering explicit

- Base main: 57a2444219b306107c043f5c52efb6893051622b; result: THIS COMMIT.
- Confirmed extract_test already depends on download_test. Added an explicit AWK regression assertion on the target graph.
- Ensured the aria2 workflow invokes parallel_build_order.sh and removed any duplicate `run:` key at the ordering step.
- Exact-head Actions are required. No local firmware or router L4 test is claimed.

---

## 2026-12-27 — Repair escaped backslashes in Shadowsocks TPROXY cleanup regression

- Base main: `cce4a69e18c9daabec788fa8a1c92fe81d5a93e2`; exact Shadowsocks workflow #52175761422 passed all shell syntax checks but failed `start_status.sh` at line 2372 with `\\: not found`.
- Root cause: the generated multi-line TPROXY regression block contained doubled backslashes at line continuations and in printf newline escapes. POSIX `/bin/sh` treated the doubled continuation as a literal command; failure happened before the new state-injection cases ran.
- Corrected only the inserted TPROXY regression block by collapsing each doubled backslash to one. Production `ss-rules` code from cce4 is unchanged.
- Earlier startup, firewall, routing, ipset staging/address and restore regressions all printed PASS before the malformed fixture was reached. The corrected complete test and downstream Shadowsocks lifecycle checks need a new exact-head Action. No local shell test: no complete checkout is available.
---
## 2026-12-27 — Propagate Shadowsocks TPROXY kernel-state cleanup failures

- Base main: `43ddf51bbafd8f3273bf95698f28e455a4b3940c`; source review of `trunk/user/shadowsocks/scripts/ss-rules:flush_r()` found ignored return statuses from `ip rule del fwmark 0x01/0x01 table 100`, local loopback route deletion and all ten SS-owned ipset deletions, although adjacent iptables and atomic include cleanup already propagated backend errors.
- A failed policy-rule/route deletion could leave stale fwmark-to-loopback routing while the cleanup caller believed the firewall fully dismantled; a busy/referenced ipset could also remain allocated with success reported.
- Fix: confirm exact live rule/route/set state, treat absent objects idempotently, validate absence after failed delete (to tolerate a concurrent cleanup), propagate persistent backend errors, and bound duplicate rule/route deletion to 32 attempts. Cleanup stops before publishing an empty include if any TPROXY object remains.
- Regression: expanded `trunk/user/shadowsocks/tests/start_status.sh` to inject rule, route and busy-ipset deletion errors, assert no empty include is published on failure, and confirm successful cleanup removes all three previously present objects.
- No full checkout exists for local shell execution. Exact-head Shadowsocks Actions are pending; no router runtime or physical L4 claim.
---
## 2026-12-27 — Make Aria2 source patch preparation recoverable after interruption

- Base main: `95443ee499c9e240836310b118038915778d8034`; task: make the Aria2 extraction recipe recover from a partially prepared upstream source tree.
- New defect: the first fail-fast fix stopped immediately on a failed required documentation patch, but that patch was still nested inside the source-directory-absent branch. After tar had created the directory, a failed patch or interrupted build caused retries to skip the patch permanently.
- Fix: keep tar extraction conditional, but always apply `disable-doc-test.patch` with the same idempotent forward-apply / reverse-dry-run verification used for `storage-path-confinement.patch`. `set -eu` continues to propagate failed archive/patch preparation.
- Regression: extended the existing make-driven test to simulate (1) failed documentation patch with a later successful storage patch, (2) retry on the already-extracted directory, and (3) idempotent verification of an already-applied patch. It invokes the actual `extract_test` target with deterministic fake tools.
- Prior exact-head Aria2 workflow #52174695013 on SHA `95443ee` passed source checkout, dependency setup, upstream download, patch application, and the package setup/regression step; configure/compile was still running. This new fix needs its own exact-SHA workflow. No local host build; no L3/L4 claim.
---
## 2026-12-27 — Fail closed when Aria2 source preparation patches fail

- Base main: `34b48536b4b0bcae0cd93d7d99bb6079a569edf0`; exact task: Aria2 package `extract_test` error propagation.
- Defect: the Makefile recipe used one compound shell command without fail-fast handling. A failed `disable-doc-test.patch` could be masked by a subsequent successful `storage-path-confinement.patch` invocation, reporting extraction success for an incorrectly prepared upstream tree.
- Fix: begin the real `extract_test` recipe with `set -eu`, so archive extraction and required patch failures stop the recipe. The idempotent storage patch remains allowed to succeed either through forward application or a successful reverse dry-run.
- Regression: extended `tests/parallel_build_order.sh` to execute the real Make target in a temporary package directory, with fake tar, a deliberately failing doc patch (exit 23), and a successful later storage patch. The test requires Make to return failure. The exact-head Aria2 path workflow must run this and the upstream build/path-confinement/MIPS smoke tests.
- No local host test/build was run because no complete checkout is available. Exact Actions for this source/test commit are pending; no L3/L4 claim.
---
## 2026-12-28 — Exact-head host validation of LAN DNS resolver fix

- Main source SHA: `4d33c54345cb68525323cc31bda157e9da22d77a` (`fix(rc): normalize LAN DNS before foreach`).
- Exact WAN DHCP callback workflow #52173463939 PASS on the same SHA. It covers DHCP interface rollback, static IPTV/config publication, DHCPv6 config, file-write status, PPP callback locking/publication, PPPoE-MWAN identity, detached startup rollback, DHCPv6 generation fencing, LAN DHCP callback status, and WAN publication/retry ordering.
- Exact 4d33 host validation also PASS: NVRAM transaction audit #52173464145; process inventory/lifecycle #52173463858; DNSMasq #52173463966; WAN route status #52173464142; firewall startup #52173463955; HTTPD #52173464005; 802.1x #52173464021; wireless radio #52173463870; LAN bridge settle #52173463873; plus the MiniUPnP, switch, Samba, detect_link/detect_internet, IPv6 and resolver regressions enumerated in SESSION_HANDOFF.md.
- Exact-source XY-C1 #52173463850 still had Build active and DBDC #52173464020 still had both board builds active at last poll. TRX/binary verification and artifact uploads remain pending; no current-tree L3 pass is claimed.
- Dogcom parser/CLI L2 remains PASS on exact SHA `1bef6e1` (#52172811333); no L4 physical router validation.
---
## 2026-12-27 — Fix LAN DHCP resolver foreach macro argument precedence

- Base main: 1bef6e18e09bf041b94fd1322d5fb50d99827469; result: THIS COMMIT.
- Exact 80f DBDC cross-build log #161320629402 emitted two net_lan.c:3651 diagnostics: `-Waddress` because address of lan_dns always evaluated true, and pointer/integer mismatch in the conditional expression.
- Root cause: foreach expands `&wordlist[strspn(wordlist, " ")]` without parenthesizing its macro argument. Passing `lan_dns ? lan_dns : ""` changes C operator binding; the expression becomes `&lan_dns ? lan_dns : ...`, making the address test always true and causing pointer/integer mismatch.
- Normalize a NULL DHCP lease DNS pointer to the empty string in a separate statement, then pass the simple `lan_dns` identifier to foreach. This preserves the existing empty-list behavior and lets the macro skip leading spaces correctly.
- Added source regression assertions in check_lan_dhcp_deconfig.py to require the NULL fallback before the foreach invocation and forbid passing the conditional expression directly.
- Exact SHA 1bef Dogcom host workflow #52172811333 PASS, including main.c/configparse.c patch application, compiler warning gate, four CLI invalid-path cases and DHCP/PPPoE blank/missing-value parser tests. Exact 1bef host checks Process inventory #52172811699, HTTPD #52172811346, 802.1x #52172811276, AI docs #52172811359 and listed MiniUPnP suites PASS.
- Exact 1bef XY-C1 #52172811298 and DBDC #52172811271 were still building at last poll; TRX and artifact checks remained pending. No L3 pass claimed.
- No local firmware build or physical router L4 validation claimed.

---
## 2026-12-28 05:16 UTC+8 — Make dogcom parser patch context minimal and propagate CI build failures

- Base main: `64657d732a1bf46999b25102aa07054eee6f8b43`; result: THIS COMMIT.
- Exact Dogcom Actions #52172473604 failed on `64657d732a1bf46999b25102aa07054eee6f8b43`: `patch` reported configparse Hunk #1 failure at line 49 and Hunk #2 success only with fuzz 2. The CLI check then failed because the package binary was absent, while the compiler/patch build step appeared green: `make | tee` hid make's nonzero exit without pipefail; the parser harness was skipped.
- Narrowed each configparse patch hunk to the exact three original tokenization lines, avoiding unrelated delimiter and neighboring-function context. Enabled `set -euo pipefail` across all three Dogcom workflow shell steps so package failures fail at their source.
- Added Dogcom to the whole-repository module table with the prior SHA 457 host PASS and the current parser/target validation gaps.
- L1: exact upstream tokenization blocks and patch hunk positions compared; no local checkout for L2. Exact-head Dogcom, XY-C1 and DBDC Actions on this commit are required. No L3/TRX/artifact or router L4 claim.
---
## 2026-12-27 — Fix dogcom config parser patch hunk structure

- Base main: 1d65a8398f87da55b46646b78d57e4a54574ef9f; result: THIS COMMIT.
- Exact SHA 855 Dogcom workflow #52171999189 and exact SHA 1d65 workflow #52172152042 both applied the main.c hunks, then failed configparse.c hunk #1 at line 49. The delimiter context was already corrected in 1d65, so this was an independent patch-format error.
- The DHCP hunk spans 8 old lines / 11 new lines, not 7/10. The PPPoE hunk spans 9 old lines / 12 new lines because upstream contains a blank line between the tokenization block and first key comparison. Corrected both headers and restored the blank context line; counted hunk lines and matched the upstream layout.
- Exact 1d65 XY-C1 #52172152074 and DBDC #52172152046 were still running but use the failing package patch; no dogcom MIPS pass is claimed from them.
- New exact-head Actions must validate patch application and parser regression modes.

---

## 2026-12-27 — Correct dogcom parser patch context escaping

- Base main: 855f04b79706231d988baff9e23fd24c817d4b43; result: THIS COMMIT.
- Review of the SHA 855 patch file showed the newly added `configparse.c` context lines escaped C delimiter strings one level too far: the patch contained doubled backslashes in the `\r\n` delimiter and four backslashes in the `\\x` delimiter, while pinned upstream uses one and two respectively. These would prevent the config parser hunks from matching.
- Corrected both context lines in both parser hunks. Exact text was compared against the fetched v1.6.2-pdv upstream source, and both unsafe tokenization blocks were confirmed present exactly twice.
- No source behavior changes beyond the intended parser guards; this is a patch-integrity fix. Exact 855 workflows were queued at the last poll and are not claimed as PASS.

---

## 2026-12-27 — Guard dogcom config parsing against blank and missing-value lines

- Base main: 2fa69be3cb2de51892eae555ee5faf73bb997db8; result: THIS COMMIT.
- Exact 80f firmware build logs warned that dogcom upstream `configparse.c` may use `value` uninitialized in both `read_d_config` and `read_p_config`. The shared tokenization used `strlen(key = strtok(...))`; an empty/whitespace line yields NULL and dereferences it, while a key without a following value left `value` uninitialized and passed it into later parsing branches.
- Extended the pinned-source patch to extract key and value explicitly, return success for blank lines, and reject value-less entries before any strcmp/strcpy/strtok/sscanf use. Existing unknown/malformed-line policy remains non-fatal because config_parse already ignores per-line return codes.
- Added `tests/configparse_empty_lines.c` with DHCP and PPPoE parser regressions, including blank/whitespace lines, comments, and recognized keys with missing values. The workflow compiles the test with `-Werror=uninitialized -Werror=maybe-uninitialized` and also rejects those warnings in full dogcom build logs.
- Exact 457 dogcom CLI workflow #52171229394 PASS; exact 2fa XY-C1 #52171523675 and DBDC #52171523639 production MIPS jobs were still in progress when this parser follow-up was prepared. The new package patch and tests require new exact-head Actions.

---

## 2026-12-27 — Trigger production firmware builds for dogcom package changes

- Base main: 457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e; result: THIS COMMIT.
- Exact 457 dogcom CLI workflow #52171229394 PASS: host package build completed without uninitialized/address warnings in dogcom main.c; four missing/invalid CLI path checks passed.
- Exact 457 Process inventory #52171229361, 802.1x #52171229327, workflow-size #52171229342, AI handoff #52171229428 and inspected MiniUPnP jobs PASS. HTTPD #52171229399 remained in progress at the last poll.
- Inspection showed neither XY-C1 nor DBDC production firmware workflow included `trunk/user/dogcom/**` in its push path filters; DBDC also has a pull_request filter. Added the package path to XY-C1 push and DBDC push+pull_request so the dogcom safety patch receives MIPS production build/TRX/artifact validation.
- Prior exact 80f production build is green: XY-C1 #52169373788 and both DBDC boards in #52169373805 passed Build, TRX/binary validation and artifact upload. Those builds predate dogcom patch 457; do not treat them as dogcom validation.
- No local MIPS build or physical router L4 is claimed.

---

## 2026-12-28 — Guard dogcom CLI path arguments against uninitialized pointers

- Base main: 553432975c2d84a0a89a9178529ede6bfe4a0687; result: THIS COMMIT.
- The successful 80f DBDC production build emitted compiler warnings in upstream dogcom v1.6.2-pdv main.c: comparing the mode array to NULL is always true, and file_path may be used uninitialized when -c is absent. Source also used realpath() output without checking for failure before strdup(), for both config and log path arguments.
- Added a local patch applied by trunk/user/dogcom/Makefile after archive extraction and before compilation. It initializes file_path to NULL, removes the ineffective mode-array pointer guards around -c/-l option parsing, checks realpath and strdup results, and validates mode[0] plus file_path before config_parse.
- Added a focused host GitHub Actions workflow that builds the patched package, rejects main.c uninitialized/address warnings, and exercises missing config, missing mode, nonexistent config path and nonexistent log path.
- Exact 553 Process lifecycle regression #52170578556 PASS. Exact 80f XY-C1 and both DBDC board workflows completed Build, TRX/binary verification and artifact upload PASS on 80f source SHA. This new dogcom patch itself has not yet been built; its exact-head workflow is the required validation.
- Local host build and physical router L4 are not claimed.

---

## 2026-12-28 — Align wireless publication capture source contract

- Base main: 3a1658db4d772cd55be0e68416c6ecbf0ff278ed; result: THIS COMMIT.
- Exact 3a1658 Process workflow #52170104127 failed at inline Python line 642. Prior assertions, including PID1/LAN bridge-up wrapper and L2TP caller aggregation, passed. Failure was the four wireless config capture+record source checks: checker expected operation_status = gen_ralink_config_2g/5g(...), but init_bridge() uses RC_BRIDGE_CAPTURE_STATUS(operation_status, gen_ralink_config_2g/5g(...)) followed by rc_bridge_init_record.
- Updated only the Process workflow assertion to require the actual capture macro plus matching operation record. A targeted mirror check against fetched net_lan.c confirmed all four expected call/record pairs exactly match their source counts.
- Exact 3a WAN route #52170104059 PASS; 802.1x, HTTPD, workflow-size guard, AI docs and all MiniUPnP workflows PASS. Exact 3a XY-C1 #52170104205 was host-only with Build/TRX/artifact steps SKIPPED because no firmware production input changed; do not count it as firmware PASS.
- Exact 80f XY-C1 #52169373788 and DBDC #52169373805 continued cross-building at last poll, with TRX and artifact-upload stages still pending. No firmware L3 pass claimed yet.
- PVID path audit found existing tests cover positive-to-negative errno conversion, first read-error precedence, and forcing WAN reconciliation on unknown PVID. rc_first_service_start_status keeps the first nonzero value; rc_notify_merge_action_result is intentionally sticky boolean marker policy and has positive/negative error tests. No source change indicated.
- No local firmware build or physical router L4 validation is claimed.

---

## 2026-12-28 — Align WAN and PID1 lifecycle source markers

- Base main: `c11c1894ae9fe6c4db71cbe07d55c02faf39a02c`; result: THIS COMMIT.
- Exact c11 WAN run #52169751444 passed prior WAN-PVID/bridge/topology executables and failed only in the inline source verifier at line 122: it still searched for a direct `operation_status = switch_config_vlan(0)` and a raw `phy_ports_wan_power(0)` cleanup call. Runtime now captures VLAN status through `RC_BRIDGE_CAPTURE_STATUS` and uses the errno-normalized `rc_bridge_init_switch_power_status`; both assertions now match actual source, with whitespace-compacted ordering checks.
- Exact 80f Process run #52169373669 passed earlier process/PID1 checks and failed at line 630 on the old direct bridge-up `ifconfig` marker. Updated it to require the `RC_BRIDGE_CAPTURE_STATUS` wrapper used by `init_bridge()`.
- Exact 80f Process inventory #52169373865 PASSed. Exact 80f XY-C1 #52169373788 and DBDC #52169373805 were still building; exact c11 XY-C1 #52169751269 was in progress. No build/TRX/artifact PASS is claimed yet.
- This is a checker-only slice; no C source changed and no physical router L4 is claimed.

---

## 2026-12-28 — Repair WAN route workflow block indentation

- Base main: `b2db586082516352b879aca82a8c7cff5fc4042c`; result: THIS COMMIT.
- Exact b2db WAN workflow run #52169604714 completed as failure with zero jobs; GitHub could not schedule the embedded workflow because the newly added Python `assert rc_bridge_init_operation_status(...)` line lost the ten-space indentation required inside the YAML literal block.
- Restored the assertion's indentation so it aligns with adjacent Python statements in the `python3 - <<'PY'` step. No source code changed.
- The policy expectation itself remains correct: bridge-mode callback errno is captured and normalized, and WAN restore uses `rc_bridge_init_switch_power_status`. The next exact-head run must parse and execute those assertions before this check is credited.
- The 80f macro-scope production fix is still awaiting exact-head XY-C1/DBDC Build/TRX/artifact verification; no L3 or router L4 success is claimed.

---

## 2026-12-28 — Align WAN route policy contracts with captured switch callbacks

- Base main: `80f172cafca549a02b2a09433c4af0977996db8e`; result: THIS COMMIT.
- Exact 832 WAN route #52168724325 passed its checked WAN-PVID, bridge membership, topology fail-closed and IPv6-gate compiled tests, then failed in the inline source checker at Python line 82. The checker expected the old direct callback return; production captures callback errno and returns `rc_bridge_init_operation_status(status, operation_errno)`. Its WAN-restore assertion likewise expected a raw `power_wan(1)` call while the helper now returns `rc_bridge_init_switch_power_status(power_wan, 1)`.
- Updated the WAN route workflow's source contracts to require the captured/normalized bridge-mode callback and normalized WAN restore helper. No production C changes in this slice.
- Main 80f contains the production fix for the f98 XY-C1/DBDC linker failure caused by the premature `#undef RC_BRIDGE_CAPTURE_STATUS`. Exact 80f XY-C1 #52169373788, DBDC #52169373805 and WAN route #52169373593 were still IN_PROGRESS at the last poll; LAN bridge #52169373750 PASSed. Exact-head statuses must be checked again after this workflow-only change.
- No local compiler or full firmware build is claimed; no hardware L4 result is claimed. Older SHA 549 artifacts do not validate this source.

---

## 2026-12-28 — Fix macro lifetime causing router link failures

- Base main: 1e3beb65b57d26a27ab7dfd43f134a2e7a346db0; result: THIS COMMIT.
- Exact f98 XY-C1 build #52168255691 and DBDC build #52168255669 failed in the RC link step with undefined references to RC_BRIDGE_CAPTURE_STATUS from switch_config_link and switch_config_storm. Root cause: the macro was defined before init_bridge(), but #undef'd after init_bridge() while additional switch_config_* functions later in net_lan.c were still wrapped with it. Those later invocations were compiled as unresolved function references.
- Removed that premature #undef so the block-local do/while macro remains in scope for the later switch configuration routines. Updated check_bridge_init_waits.py to assert the macro is not undefined before switch_config_link(), preventing a recurrence.
- This is a production compile/link defect, not a test-only or environmental failure. No local build was available; exact-SHA cross-builds must now verify the fix. Earlier SHA 549 firmware builds passed, but they predate the failing switch errno changes. No artifact from f98 or descendants is valid until the new same-SHA builds complete.
- No router hardware test is claimed.

---

## 2026-12-28 — Align PID1 Process workflow with switch errno wrappers

- Base main: `832ec35870d85c35103bc9088b5c17b2c22bd5b7`; result: THIS COMMIT.
- Exact f98 Process inventory #52168255489 passed procfs readers and identity checks, PID1 boot-gate checks, Optware lifecycle tests, RWFS UBI attach/mount policy, RWFS/Optware readiness integration, shared-library/RC integration and flash MTD visibility. It failed only at embedded source-contract step 132, Python stdin line 396: the workflow still expected a direct operation_status = switch_config_vlan(1) in init_bridge(). That call is intentionally wrapped in RC_BRIDGE_CAPTURE_STATUS.
- Updated the remaining related embedded Process workflow expectations: all three VLAN1 source/ordering markers, callback errno clear/capture/normalize counts and bridge-mode result, runtime VLAN0 apply marker, multiline WAN-quiesce cleanup helper, and WAN restore helper. Whitespace is compacted for the multiline callback contract.
- Exact f98 WAN route's final whitespace-marker failure is repaired in parent 832; its C-level WAN-PVID, bridge, topology and IPv6-gate checks passed. Exact f98 XY-C1 #52168255691 and DBDC #52168255669 were still building, with TRX/upload pending. NVRAM #52168255456 and HTTPD #52168255417 PASSed.
- No production source changes in this workflow-only slice; no new firmware artifact or hardware L4 result is claimed.

---

## 2026-12-28 — Make WAN restart source-order checks whitespace robust

- Base main: `f98e78484fd5bb0ec26989fc797d1475ac7db10c`; result: THIS COMMIT.
- Exact f98 WAN route #52168255440 passed checked WAN-PVID, bridge membership, VLAN topology fail-closed and IPv6 disable-gate executables, then failed only at `check_wan_vlan_setup.py:597`. The checker searched for the new helper call on a single line; the production call intentionally wraps arguments onto the next line. The source-order assertions now use whitespace-compacted function text, preserving the requirement that cleanup WAN re-quiesce occurs after a failed restore.
- Exact f98 LAN bridge #52168255499 PASSed. Process #52168255489, XY-C1 #52168255691, DBDC #52168255669 and NVRAM #52168255456 remained IN_PROGRESS at last poll; HTTPD #52168255417 completed PASS. Other finished f98 host regressions and AI docs passed.
- Earlier production-input SHA 549 firmware evidence is complete: XY-C1 Build/TRX/artifact upload PASS; DBDC both JCG builds, TRX/binary checks and artifact uploads PASS. No later SHA artifact is implied and no physical router test is claimed.

---

## 2026-12-28 — Normalize runtime VLAN WAN cleanup and switch-policy contracts

- Base main: `a158282880d1e6ec1bb935d1a2586bdf5f4c6134`; result: THIS COMMIT.
- Exact a158 bridge #52167934674 passed the GNU89/ASan/UBSan bridge policy executable but failed only at checker line 101: it still expected the direct `power_all(1)` call even though production normalizes callback results through `rc_bridge_init_switch_power_status()`. Updated both power-up and cleanup callback contracts.
- Exact a158 WAN route #52167934568 passed checked WAN-PVID sanitizer, bridge membership, VLAN topology fail-closed and IPv6 gate tests, then failed only at checker line 586 on the stale direct runtime VLAN call. Updated the assertion to require `RC_BRIDGE_CAPTURE_STATUS`; aligned WAN-restore policy expectation with the helper.
- Caller audit found the last cleanup retry in `restart_switch_config_vlan()` still called `phy_ports_wan_power(0)` directly. RTL8367 may return Linux-style `-EINVAL` for invalid selector input; route this best-effort fail-safe callback through `rc_bridge_init_switch_power_status()` so diagnostics preserve normalized errno without replacing the original VLAN/restore failure.
- Exact a158 AI docs, Wireless radio, Firewall Startup, HTTPD, Switch CLI, MiniUPnP suites, 802.1x and workflow-size guard PASS. Process inventory #52167934561 and XY-C1 #52167934525 remained IN_PROGRESS at last poll.
- Older exact production-input SHA `549050e971202a57b9bc327584ed430d42c82bfd` is now fully validated: XY-C1 #52166221221 passed Build, TRX and artifact upload; DBDC #52166221470 passed both board builds, TRX/binary checks and artifact uploads. This firmware evidence applies to SHA 549 only, not descendant changes. No physical router L4 result is claimed.

---

## 2026-12-28 — Finish switch errno caller source-contract alignment

- Base main: `c846bfe92f38f6a5d6b069310ddd1f99627aa2b1`; result: THIS COMMIT.
- Exact df1 LAN bridge #52167116160 failed at `check_bridge_init_waits.py:59`: the checker still expected direct `operation_status = phy_isolate_inic(0)`; updated it to require the errno-capture macro.
- Exact df1 Wireless radio #52167116002, Firewall Startup #52167116107 and WAN route #52167116041 had stale direct `switch_config_vlan(1)` source assertions. HTTPD security #52167115969 and Switch CLI #52167116078 expected the old direct runtime VLAN-restart assignment. Updated these contracts.
- WAN route's `check_wan_vlan_setup.py` rejected the new policy callback code because it expected direct return of `set_bridge_mode`; the policy now explicitly clears/captures errno and normalizes each callback result. The test now verifies all three errno-capture boundaries while retaining WAN quiesce, ordered VLAN rules, fail-fast and bridge-mode-last sequencing.
- AI handoff docs #52167115968 failed because the required `## Verification boundary` section was absent after an earlier handoff rewrite. Restored the complete cross-session structure and kept current/next task facts updated. Process inventory #52167116096 on df1 PASSed.
- Checker/doc-only slice; no production C source changed. Exact c846 and descendant Actions must validate all repairs. No local compiler, MIPS/TRX/artifact or L4 result is claimed.

---

## 2026-12-28 — Align Process and WAN VLAN source contracts with captured calls

- Base main: `df1f65c04c666e874c5db76dffe676e3ac825d16`; result: THIS COMMIT.
- Exact parent 549 Process inventory/lifecycle #52166221004 failed at embedded checker line 508 because the source selector required the literal substring `br_add_del_if(IFNAME_BR, IFNAME_LAN, 1);`. The production call is now wrapped in `RC_BRIDGE_CAPTURE_STATUS(...)`, so the close is `));`; the selector now matches the function call independently of the trailing semicolon. The following assertion still requires both matched lines to begin with the errno-capture macro.
- Exact parent 549 WAN route run #52166221033 passed the WAN early error-state contract and failed at `check_wan_vlan_setup.py:552`, which also expected a direct CPU VLAN2 assignment. Updated its source contract to require `RC_BRIDGE_CAPTURE_STATUS` while preserving the existing call/record/WAN-readiness ordering assertions.
- These are test/workflow source-contract corrections only; no production source changed. Exact df1 LAN bridge, Process inventory and Switch CLI Actions were QUEUED at last poll. No local test, firmware build/TRX/artifact or hardware result is claimed.

---

## 2026-12-28 — Normalize mixed switch backend errno conventions

- Base main: `549050e971202a57b9bc327584ed430d42c82bfd`; result: THIS COMMIT.
- Exact `549050e971202a57b9bc327584ed430d42c82bfd` bridge wait run #52166221182 passed the GNU89/ASan/UBSan bridge policy executable, EINTR wait executable, LAN restart stop-stage and AP-DHCP recovery, then failed only at `check_bridge_init_waits.py:425`: its dedicated CPU VLAN2 assertion still expected a direct assignment after the caller had been wrapped. Fixed the assertion.
- ABI audit found RTL8367 validation methods return Linux-style negative errno such as `-EINVAL`, while ioctl status paths use positive errno; MTK link validation also returns `-EINVAL`. The bridge normalizer previously handled `-1/errno` but collapsed explicit negative errno values to EIO.
- `rc_bridge_init_operation_status()` now distinguishes legacy `-1` with captured errno from explicit `-errno` values. Base/storm/link PHY operations, AP switch bridge mode, runtime iNIC isolation and VLAN restart callers now capture errno immediately. VLAN topology apply and WAN power reconcile/restore/re-quiesce helpers normalize every callback result at the boundary.
- Added GNU89 policy regression coverage for `-1/errno`, `-EINVAL`, stale-errno precedence and callback fail-fast ordering. Extended `check_bridge_init_waits.py` to verify RTL8367/MTK negative-errno producer contracts and all wrapped switch caller boundaries.
- No local compiler or hardware run is claimed. The exact-head bridge, Process, XY-C1 and DBDC Actions for this commit must validate the slice.

---

## 2026-12-28 — Normalize VLAN and wireless config errno at bridge callers

- Base main: `744ed7dbba06017b4b711cd07f21984165c16286`; result: THIS COMMIT.
- Exact `744ed7dbba06017b4b711cd07f21984165c16286` bridge wait regression #52165515478 PASSed. Process inventory/lifecycle #52165515466 failed only in its last embedded source-contract step (line 508): it still expected raw assignments for the two bridge LAN-member `br_add_del_if()` calls, despite production already using `RC_BRIDGE_CAPTURE_STATUS`. Updated that workflow assertion to require the macro.
- Caller trace found two additional mixed-status APIs inside `init_bridge()`: `create_vlan_iface_internal()` intentionally restores errno and returns its underlying `-1` on legacy helper failure; `gen_ralink_config()` returns `-1` with errno on config-generation failures. The caller previously recorded those negative sentinels without snapshotting errno.
- Wrapped all 5 VLAN provisioning calls (3 mandatory VLAN1 calls, optional MAC VLAN2, optional iNIC guest VLAN) and all 6 wireless config-generation/restore call expressions (two mutually exclusive board-layout branches plus the two restore calls) with `RC_BRIDGE_CAPTURE_STATUS`. Optional VLAN2 and wireless/iNIC operations remain excluded from the required bridge setup gate; VLAN2 still contributes only to WAN readiness. Updated `check_bridge_init_waits.py` to validate the actual callee return/errno contracts and exact capture counts.
- Checker-only and production caller changes are committed together in one complete Git tree. No local build or hardware test is claimed; exact-head bridge/Process/XY-C1 Actions must confirm the slice.

---

## 2026-12-28 — Repair bridge capture macro and PID1 integration checker contracts

- Base main: `d50913c2f51f35b1a533864751f657293920afe8`; result: THIS COMMIT.
- Exact d509 bridge workflow #52165291403 passed the GNU89 bridge policy, EINTR wait policy, LAN restart policy and AP-DHCP teardown tests, then the checker failed at line 83 because the newly added macro extractor searched for a literal backslash-n sequence rather than the actual C source newline/line-continuation boundary. Replaced escape-sensitive slicing with explicit `chr(10)` / `chr(92)` handling.
- Exact parent 0457 Process inventory/lifecycle run #52164936801 failed only in the final `check_process_lifecycle_integration.py` bridge-up ordering assertion: it still expected a raw `operation_status=ifconfig(IFNAME_BR,...)` assignment. Production `init_bridge()` intentionally uses `RC_BRIDGE_CAPTURE_STATUS` so the legacy `-1/errno` ABI is normalized before bridge-status recording. Updated the checker to require the wrapper call.
- The same 0457 Process run passed its lifecycle inventory, detached-exec tests, and preceding integration assertions; `check_rwfs_mount_integration.py` reported RWFS mount, Optware launch-result propagation and retry wiring PASS. Exact 0457 XY-C1 run #52164936838 also passed RC errno-helper include scope and RWFS/Optware integration, and had reached Build XY-C1 (still IN_PROGRESS at the last poll; TRX/artifact not yet verified).
- Checker-only changes; no production source changed. Exact-head bridge, Process and XY-C1 checks remain required. No local test, MIPS/TRX/artifact or hardware L4 result is claimed.

---

## 2026-12-28 — Align bridge wireless teardown checks with errno capture wrapper

- Base main: `0457c7159ade822cb3ab57490195dc1e9b28306f`; result: THIS COMMIT.
- Exact-main bridge run #52164936805 on `0457c7159ade822cb3ab57490195dc1e9b28306f` passed GNU89 bridge policy, shared EINTR wait, LAN restart stop-stage and AP-DHCP recovery tests, then failed at `scripts/check_bridge_init_waits.py:422`. The checker still expected direct `operation_status = ifconfig(...)` calls and a separate errno clear for the 5 GHz and 2.4 GHz temporary AP interface teardown paths.
- Production `init_bridge()` already invokes both teardown calls through `RC_BRIDGE_CAPTURE_STATUS`, which clears/captures errno, normalizes negative status and restores the normalized failure before the caller snapshots `radio_down_errno`. Updated the source contract to require the wrapper at both call sites and validate the macro's clear/capture/normalize/restore semantics.
- Exact 0457 AliyunDrive lifecycle run #52164936984 PASS, including the repaired PID1 source checker. Of 15 exact-head Actions, 11 completed PASS, the bridge workflow failed as above, and XY-C1 #52164936838, Process inventory #52164936801 and USB hotplug #52164936807 were still in progress at the last check.
- Checker-only change; no production C source changed. The exact-head bridge rerun and XY-C1 include-scope/RWFS-Optware integration remain required. No local test, MIPS/TRX/artifact or hardware L4 result is claimed.

---

## 2026-12-27 — Repair bridge and PID1 source checker integration

- Exact main `565e177b28c2624c3a2d6d01f83b6947ec48b833` Actions exposed two test-only defects in the prior checker update. LAN bridge wait run #52164483271 could not parse `scripts/check_bridge_init_waits.py` because capture-string concatenation had mismatched quotes. AliyunDrive lifecycle run #52164483289 passed its CLI and daemon regressions; its pre-mdev lock-policy shell tests emitted expected fail-closed diagnostics and printed PASS, but `check_dev_init_boot.py` then raised `NameError: bridge_policy_test is not defined`.
- Fixed both checker defects: parenthesized, valid Python concatenation for wrapped and direct expected-source strings; loaded `trunk/user/rc/src/tests/bridge_init_policy.c` before asserting the added test.
- These are checker issues, not bridge or AliyunDrive production failures. Recheck both workflows on the new exact SHA. No local compiler/test, MIPS firmware build, TRX artifact or router hardware result is claimed.

---

## 2026-12-27 — Remove duplicate service-start errno helper include

- XY-C1 run #52163639584 for parent ce044d263895069659a00309439e8ced0455a6db reached the service-start helper include-scope check after all preceding native policy regressions passed, then failed because net_lan.c had two direct service_start_status.h includes. One was already present before the loopback errno fix; the second was redundant.
- Removed only the redundant include, retaining the existing direct include used by both lifecycle helpers. XY-C1 RWFS integration and firmware build/TRX/artifact upload were skipped after the failed scope check; no firmware build result is claimed.
- The bridge errno wrapper slice was committed on the descendant 3c2c73f3f779fcc2d97da96621585625216ecd79. Its exact-head Actions need checking after this cleanup commit; this fixes the inherited parent include-policy blocker.

---

## 2026-12-27 — Normalize bridge setup legacy errno failures before aggregation

- Continued the PID 1 bridge setup audit and traced mixed legacy ABIs: ifconfig() and set_interface_hwaddr() can return -1 with errno; br_add_del_if_internal() can return -1 for socket/name/membership queries; br_set_stp()/br_set_fd() return the fput_int() status, which can be -1 with errno. init_bridge() had been recording these raw negatives in rc_bridge_init_status_t, then doing further setup/logging before returning the first status.
- Added rc_bridge_init_operation_status(), preserving existing zero and positive status values while translating only a negative status to its captured positive errno or EIO. A local RC_BRIDGE_CAPTURE_STATUS macro clears stale errno, invokes the operation, snapshots errno immediately, normalizes and restores the positive failure before rc_bridge_init_record(). Wrapped all 18 affected operations (9 ifconfig, 2 set_interface_hwaddr, 5 bridge membership, 1 STP and 1 forward-delay operation). The bridge-create EEXIST probe path now normalizes its final failure after preserving the idempotency check.
- Added bridge_init_policy.c unit coverage for zero/positive/negative normalization and the first-error record surviving later errno clobber. Extended check_dev_init_boot.py to require all 18 call sites use the capture macro and verify the bridge-create failure normalization.
- Parent exact SHA ce044d263895069659a00309439e8ced0455a6db was freshly pushed: all 32 Actions were queued at the last poll. Its result must be checked independently; the previous parent 48 had Crond lifecycle PASS and XY-C1 source validations through RWFS/Optware but the firmware build was still running at last poll.
- No local compiler/test, MIPS/TRX artifact or router hardware result is claimed.

---

## 2026-12-27 — Preserve loopback ifconfig errno in PID 1 startup status

- Audited the PID 1 loopback prerequisite and traced its callee ABI to trunk/user/shared/src/netutils.c: ifconfig() returns positive errno for ioctl failures, but can return -1 with the saved errno for socket or interface-name failures.
- init_loopback() previously logged and returned the raw -1; the logger could clobber errno, and PID 1 later retained only the sentinel through rc_first_service_start_status(). The caller now clears/captures errno immediately, normalizes the result through rc_service_start_failure_errno(), restores the normalized errno for diagnostics, and returns a positive status. route_add() errors remain positive errno-style and unchanged.
- Extended test_loopback_start_preserves_first_required_failure() with a raw -1/ENETDOWN case and simulated diagnostic errno clobber. Added check_dev_init_boot.py assertions for the production function's capture/normalization/logging order and the regression.
- Parent exact SHA 48d50cc8f4c726aea5bfc7749c54c28dcce8be38: Crond lifecycle #52163064046, AI docs #52163064048, MiniUPnP options #52163064091, UDP framing #52163064114, NFQUEUE #52163064071, network/lease input #52163064076, M-SEARCH #52163064086, 802.1x #52163064119 and HTTPD security #52163064066 PASS. XY-C1 #52163064068 had completed all source checks including RWFS/Optware integration and was still running the firmware build; TRX and artifact upload pending. Process inventory #52163064061 and MiniUPnP select #52163064018 were in progress at the last poll.
- This commit's exact-head Actions must be checked independently. No local compiler/test, MIPS/TRX artifact or hardware test is claimed.

---

## 2026-12-27 — Align Crond and RWFS Optware integration checkers with errno-aware PID1 callers

- Exact source SHA `b9a7a2e453840d3fa5acac070e91dbef9a6ff03e` exposed two checker-only failures after the MTD Optware PID1 errno fix. Crond lifecycle #52162452041 passed its GNU89/ASan/UBSan daemon, BusyBox child-wait, lifecycle-lock and crontab concurrency tests, then failed because a checker expected the multiline `crond_error = rc_service_start_failure_errno(...)` call to appear on one source line. XY-C1 #52162451821 passed its earlier checks through RWFS mount policy and errno helper-header validation, then failed because `check_rwfs_mount_integration.py` still expected the old one-variable Optware declaration and direct first-status merge.
- Updated both source checkers to normalize C whitespace and assert the new immediate errno capture, diagnostic and errno-aware aggregate order. No production-code rollback was made; the failures were stale source contracts.
- On exact b9 SHA, PID1 mdev #52162452141, Process inventory/lifecycle #52162451854, AI docs #52162451869, firewall startup #52162451738, MTD storage #52162451798, and other completed regression suites passed. Crond #52162452041 and XY-C1 #52162451821 failed as described; the XY-C1 firmware build, TRX verification and artifact upload were skipped because its source checker failed. A number of independent workflows were still in progress at the last poll.
- The checker-only repair SHA and its Actions must be verified independently. No local compiler/test, MIPS/TRX or hardware result is claimed.

---

## 2026-12-27 — Preserve MTD Optware worker errno in PID 1 boot status

- Caller trace confirmed a distinct errno-loss path: `start_rwfs_optware()` forwards the `-1` returned by `rwfs_optware_start_worker()`; pipe/fork/signal-mask launch failures restore their saved errno. PID 1 previously merged only the negative sentinel with `rc_first_service_start_status()`, so later boot work could erase the actual launch cause.
- The initial MTD Optware caller now clears errno, captures it immediately after the launch, includes the captured value in diagnostics, and merges through `rc_service_start_status_with_errno()`. Positive errno-style results remain authoritative; a `-1` without errno safely normalizes to EIO.
- Added `test_pid1_optware_start_errno_reaches_boot_status()` and extended `scripts/check_dev_init_boot.py` to verify the producer's `-1/errno` ABI, call-site capture/log/merge order, and first-error preservation.
- Exact parent `4d94904994ae38b579c0ceb225fcbac21e02067a` was created after fixing the stale Crond checker assertion from 9d run #52161611759. Its Crond lifecycle #52162215612, AI docs #52162215558 and nine other exact-head Actions were IN_PROGRESS at the last poll. Parent 9d Firewall Startup Stability #52161611871, PID1 mdev #52161611343, AI docs #52161611184, Process lifecycle #52161611358, Process inventory #52161611741 and USB hotplug #52161611927 PASSed. The current source SHA must be verified independently.
- No local compiler/test, MIPS/TRX, artifact upload or physical hardware result is claimed.

---

## 2026-12-27 — Align crond lifecycle checker with errno-aware PID1 caller

- Exact main SHA 9d79cc7b26325ea9b23a055f52ec0e01b6ca6bda Crond lifecycle run #52161611759 passed the GNU89/ASan/UBSan daemon policy, BusyBox child-wait policy, cross-process lifecycle-lock policy and crontab identity/concurrency regressions. Its final source checker failed at scripts/check_crond_lifecycle.py:361 because it still expected the old "(status=%d)" diagnostic after the PID1 crond caller had correctly changed to "(status=%d, errno=%d)".
- Updated the source checker to require the errno-bearing diagnostic and assert immediate errno capture, normalization, logging and errno-aware first-error aggregation order. This repairs test-contract drift; no production code changes are needed for this failure.
- Exact parent 9d push Actions: Firewall Startup Stability #52161611871 PASS; PID1 mdev #52161611343 PASS; AI handoff docs #52161611184 PASS; Process lifecycle inventory #52161611358 PASS. Process inventory #52161611741, XY-C1 #52161611859, Wireless DBDC #52161611774, USB hotplug #52161611927 and iNIC #52161611366 were IN_PROGRESS at last poll. Checker repair must be checked on its own exact commit SHA.
- No local test or build is claimed.

---

## 2026-12-27 — Preserve firewall restore errno independently during PID1 startup

- Caller-backed defect: `ipt_nat_default_with_snapshot()`, `ipt_filter_default_with_snapshot()` and `ip6t_filter_default_with_snapshot()` return `-1` with errno on rule-file/restore failures. `init_router()` previously invoked them sequentially and only later computed the WAN firewall failure status, so a later IPv4/IPv6 restore could overwrite the errno from an earlier failed operation.
- Updated PID 1 to clear errno before each restore, capture it immediately after the call, and normalize only negative results via `rc_service_start_failure_errno()` before invoking the next restore. Positive status-style failures remain untouched; the firewall policy and boot aggregate receive stable positive statuses.
- Added `test_firewall_restore_errno_is_captured_independently()` to the firewall policy regression, covering distinct saved errno values, later errno clobber, NAT-first failure precedence, IPv4/IPv6 filter failures, positive statuses and errno-less negative fallback.
- Extended `.github/workflows/firewall-startup-stability.yml` to assert all three immediate capture/normalization sequences and their ordering before the policy aggregator.
- Parent `f5b09b26b981a0f9d9c5f53d838579991587ed5b` exact push Actions: AI docs #52160758502, PID1 mdev #52160758612, detect_link #52160758514, AliyunDrive WebDAV #52160758504, Process inventory #52160758538 and all other completed suites PASS. XY-C1 #52160758768 was IN_PROGRESS at last poll; f5 changed only checker/workflow/docs, so a green host-only run is not MIPS/TRX evidence.
- No local compiler/test or hardware L4 run is available. This source change requires exact-head Firewall Startup Stability and XY-C1 checks; L3/L4 remain unclaimed.

---

## 2026-12-27 — Align compacted source assertions with LED/crond errno callers

- Exact 3b PID1 mdev #52160140967 and AliyunDrive WebDAV #52160141043 failed at `scripts/check_dev_init_boot.py:939`, not in production tests: `router_compact` is formed by splitting all whitespace, including spaces inside C string literals. Updated all four LED diagnostic checks and the new crond diagnostic check to compare the actual whitespace-free compacted literals.
- Exact 3b detect_link signal lifecycle #52160140784 and descendant a76 #52160447227 failed at inline workflow line 284 because it still required the old `int led_notify_status = notify_leds_detect_link();` declaration in the whole `rc.c` file. Updated the workflow assertion to the new declaration, explicit call assignment, immediate errno capture and errno-aware aggregate.
- On a76, AI handoff documentation #52160447292 PASS; PID1 mdev #52160446969 and XY-C1 #52160447113 QUEUED; Process inventory #52160447120 PENDING. The new checker-only commit must be checked by exact SHA; it does not independently alter production firmware inputs.
- No local test/build is claimed. The source checker mismatch did not establish a production code failure; it is being corrected here and will be re-run by the affected workflows.

---

## 2026-12-27 — Preserve crond restart errno in initial PID1 crontab activation

- Callee contract confirmed: `restart_crond()` can return `-1` with errno when lifecycle-lock acquisition fails or a fail-closed daemon-stop/start postcondition is not verified. Its `crond_lifecycle_lock_finish()` captures/restores the saved errno across lock release and diagnostics. Positive status-style configuration/timezone failures are also returned unchanged.
- The initial-crontab boot branch previously passed only `crond_status` to `rc_first_service_start_status()`, discarding the precise errno for negative failures. The caller now clears errno, invokes restart, captures errno immediately, normalizes diagnostics with `rc_service_start_failure_errno()`, and merges via `rc_service_start_status_with_errno()`.
- Added `test_pid1_crond_restart_errno_reaches_boot_status()` to the existing host status regression and added a source-order/ABI check in `scripts/check_dev_init_boot.py`. The checker already participates in the XY-C1 firmware gate; `rc.c` changes trigger a full target build.
- Parent `3b79d6ceaa9ce555f4ba97348af63c9fbb13eb54` Actions at last checkpoint: XY-C1 #52160141004 IN_PROGRESS, Process inventory #52160140674 QUEUED, Process lifecycle #52160140984 IN_PROGRESS, PID1 mdev #52160140967 QUEUED, AI docs #52160141188 QUEUED, detect_link signal lifecycle #52160140784 QUEUED; PID1 notification queue #52160140653 IN_PROGRESS.
- No local compiler/test or physical hardware L4 result is claimed. The new commit must pass same-SHA mdev, Process, documentation and full MIPS/TRX/upload checks before verification claims.

---

## 2026-12-27 — Preserve detect_link LED signal errno in PID1 boot result

- Caller trace: `notify_leds_detect_link()` returns `process_pidfile_signal(DL_PID_FILE, "detect_link", SIGHUP)` directly. The shared PID-file signal API returns `0` or `-1` with errno. `init_router()` previously passed that `-1` into `rc_first_service_start_status()`, losing the concrete signal/PID-file failure and allowing subsequent diagnostics to clobber errno.
- Updated the caller to clear errno before notification, capture it immediately, normalize the saved failure for diagnostics, and merge using `rc_service_start_status_with_errno()` after logging. Positive status-style results retain their numeric status; a negative launcher result retains captured errno.
- Updated all four duplicated `scripts/check_dev_init_boot.py` source-contract sections to enforce declaration, clear/capture order, diagnostic normalization, errno-aware first-error merge and removal of the obsolete direct aggregate. Added `test_pid1_initial_led_signal_errno_reaches_boot_status()` to the existing GNU89/ASan/UBSan service-start policy regression.
- Baseline exact Actions: `1000d6745c677b78b5e311b5c7be5720aa80aa31` PID1 mdev #52159618770 PASS and AI docs #52159618648 PASS. XY-C1 #52159618674 overall success, but its Build XY-C1, TRX verification and artifact upload steps were SKIPPED because no firmware production input changed; no L3 claim follows. On 88b, Process inventory #52159390051 subsequently PASSed; XY-C1 #52159389977 was still IN_PROGRESS at last poll.
- The current commit changes `rc.c` and therefore must trigger the full exact-source XY-C1 MIPS build, TRX verification and upload. No local compiler/test or hardware L4 result is claimed.

---

## 2026-12-27 — Fix PID1 mdev workflow include path for process inventory dependency

- Exact parent `88bca201dd7d605acb3214a6dacea69c70e55324` PID1 mdev security run #52159390056 compiled mdev config/regex/retry and device-node policy tests, then failed compiling `service_start_status.c`: `optional_daemon_policy.h` includes `process_inventory.h`, which resides in `trunk/user/shared/src`, but the test command only supplied `-I trunk/user/rc/src`.
- Added `-I trunk/user/shared/src` to that focused compile step, asserted it in the workflow's self-check, and tracked `process_inventory.h` in both push and pull-request path filters so changes to the dependency rerun this suite.
- Exact 88b Actions at the last poll: XY-C1 #52159389977 and Process inventory #52159390051 IN_PROGRESS; AI handoff docs #52159390022 PASS. WINS checker repair commit e04's XY-C1 #52159092873 failed during toolchain setup on repeated external HTTP 503 downloading `sys/queue.h`, before its source checker executed.
- This is a CI include-path correction, not a production source change. No current-head MIPS/TRX or physical hardware L4 PASS is claimed.

---

## 2026-12-27 — Align PID1 boot-init checker with checked SMP RPS/XPS discovery

- Exact parent `7b242c281bf50513dd9e08f2fec09950191b0508` Process inventory run #52158862263 failed at `scripts/check_dev_init_boot.py:822`: its SMP affinity contract still expected three status-aggregation calls. The RPS/XPS tri-state probe fix correctly adds two probe-error aggregation points, making five total (IRQ write, two interface-probe failures, RPS write, XPS write).
- Updated both duplicated boot-init integration-check blocks to require the two checked probes, the distinct present/known-absent/unknown result policy, EIO fallback, and the new regression case. The five-call count now matches production.
- Added `scripts/check_dev_init_boot.py` to the XY-C1 push path filter and `FIRMWARE_VALIDATION_CHECKERS`; a detector unit test now prevents regressions in that target-build gate.
- WINS checker repair commit `e04df01f5ae274eb955a7238bf0f8ee7b0b5ca73` XY-C1 #52159092873 was still IN_PROGRESS at this checkpoint. Parent `7b242c2` XY-C1 #52158862273 failed on the stale WINS assertion, while Process lifecycle inventory #52158862276, SMP affinity #52158862233 and AI docs #52158862310 PASSed.
- Historical XY-C1 and DBDC runs #52156804226/#52156804966 PASSed only on `02542541...`. No local test, current-head MIPS/TRX L3 or hardware L4 is claimed.

---

## 2026-12-27 — Align PID1 WINS checker with errno-aware aggregation and require target build

- Parent `3697b6d203a538f0af372bf5e45712dcaa108c21` XY-C1 run #52158167603 failed at `scripts/check_rc_boot_module_loads.py:114`: the checker still expected direct `rc_first_service_start_status()` aggregation for `wins_start_status`, while `init_router()` now captures `wins_start_errno` immediately and uses `rc_service_start_status_with_errno()`.
- Updated the boot-module checker to assert declaration, errno clear, immediate capture after `start_wins()`, diagnostic ordering, errno-aware aggregation, and absence of the obsolete direct aggregate.
- Added `scripts/check_rc_boot_module_loads.py` to `FIRMWARE_VALIDATION_CHECKERS`; the XY-C1 workflow already includes this path, so future checker edits now force a full MIPS target build instead of being treated as host-only. Added detector unit coverage for this guarantee.
- Parent `7b242c281bf50513dd9e08f2fec09950191b0508`: SMP affinity regression #52158862233 PASS and AI handoff docs #52158862310 PASS. XY-C1 #52158862273, Process inventory #52158862263 and Process lifecycle inventory #52158862276 were IN_PROGRESS when checkpointed; exact-head Actions for this commit pending.
- The earlier SMP test compile defect was fixed by `7b242c2`; no local run is claimed. XY-C1/DBDC on historical source SHA `02542541...` both subsequently PASSed, but do not verify descendants. No MIPS/TRX L3 or physical L4 is claimed until same-SHA build, TRX and artifact upload all pass.

---

## 2026-12-27 — Fix SMP affinity policy test's missing NULL definition

- Exact-head SMP workflow #52158593263 on `8a360f3a22894313709a4fa9c1ccca2eaad010d6` failed at GNU89 compilation before running its regression: `NULL` was undeclared in the invalid-output-pointer case. Added the standard `<stddef.h>` include; production code is unchanged.
- On `8a360f3`, AI handoff documentation #52158593290 PASS; XY-C1 #52158593226 and Process inventory #52158593182 were IN_PROGRESS at last check; Process lifecycle inventory #52158593266 was QUEUED.
- Independent XY-C1 failure on WINS parent `3697b6d203a538f0af372bf5e45712dcaa108c21`: #52158167603 failed at `scripts/check_rc_boot_module_loads.py:114` because its WINS caller assertion still expected direct `rc_first_service_start_status()` aggregation. Next fix must align the checker to errno capture and `rc_service_start_status_with_errno()`, and require a full target build when this checker changes.
- Older XY-C1 #52156804226 and Wireless DBDC #52156804966 have now both PASSed on exact older source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d`; no descendant claim is inferred. No local test or current-head MIPS/TRX result is claimed.

---

## 2026-12-27 — Preserve unknown netdevice-probe errors in SMP RPS/XPS setup

- Caller-backed defect: `set_cpu_affinity()` used `is_interface_exist()` before optional RPS/XPS queue writes. That boolean wrapper returns false for every failed `get_interface_flags()` call, so EACCES/EPERM/socket/ioctl failures were silently misclassified as absent interfaces and startup could report success with CPU queue affinity unconfigured.
- Added a checked probe policy: a successful flags query means present; only ENODEV/ENXIO means a known-absent optional netdevice; all other errors propagate, with errno-less failure normalized to EIO. Queue-file ENOENT remains independently optional. Both RPS and XPS loops continue attempting other interfaces while retaining the first non-optional failure.
- Added GNU89 host regression cases for present, ENODEV/ENXIO, EACCES/EPERM/EIO, missing errno, ENOENT and invalid output; added a source-order checker and focused ASan/UBSan workflow. Added `smp.c` and its policy header to the XY-C1 path filter and detector unit test, ensuring this CONFIG_SMP production source triggers firmware validation.
- Base main: `3697b6d203a538f0af372bf5e45712dcaa108c21`. Exact Actions for this atomic commit are pending publication and must be reconciled using its exact `head_sha`. On parent `3697b6d`, XY-C1 #52158167603, Process inventory #52158167239 and AI docs #52158166766 were QUEUED; PID1 mdev #52158167402 was IN_PROGRESS; PID1 notification #52158166783, Samba #52158167489 and AdGuardHome #52158166807 had PASSed. Parent `d0294d3` had all 12 exact-head Actions PASS.
- No local checkout/compiler run is available. This source change and regression do not constitute a completed MIPS firmware build or physical-router test; L3/L4 are NOT VERIFIED.

---

## 2026-12-27 — Preserve WINS startup errno in PID 1 boot aggregation

- Exact parent `d0294d323ea3972b42633dc7c6ace37ba752a2f7` has all 12 push Actions PASS, including Process inventory #52157548112 and AI handoff documentation #52157547963. XY-C1 Firmware Validation #52156804226 and Wireless DBDC build #52156804966 remain IN_PROGRESS on their own older source SHA; no result is inferred for this commit.
- `start_wins()` in `services_ex.c` returns `-1` with errno and preserves the final cause after transaction/lock cleanup. Its `APP_SMBD || APP_NMBD` PID1 caller previously passed only `-1` through `rc_first_service_start_status()`, losing the underlying errno from the aggregate.
- The caller now clears stale errno, captures WINS errno immediately, logs status/errno, and merges through `rc_service_start_status_with_errno()`; prior boot failures remain first.
- Added a regression for WINS `-1/ENOENT`, simulated diagnostic errno clobber, and a later failure. PID1 mdev now compiles/runs the service-start status test under GNU89 + ASan/UBSan, and the source checker verifies the caller/callee contract.
- No local compile, MIPS firmware/TRX or hardware validation is claimed; exact-head Actions for the resulting commit must be checked.

---

## 2026-12-27 — Align process-inventory watchdog contract with errno-aware startup

- Exact main source SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` failed Process inventory #52156804363 only at final integration step 130, after 129 prior steps passed (including the RC watchdog module-start policy regression). The checker still required the removed `probe_error` local and the obsolete direct `start_watchdog_cpu()` aggregation.
- Updated `scripts/check_process_lifecycle_integration.py` to assert the current loaded/absent/unknown status normalization, diagnostic-before-errno-restore order, positive status return, immediate caller errno capture, and `rc_service_start_status_with_errno()` aggregation. Production C is unchanged.
- AI handoff heading failure on the source SHA was repaired by `1bcec7732134cdac88cbf19c02de0e26ba0737c5`; all eight push Actions for that exact main SHA passed, including AI handoff #52157127283. USB hotplug #52156804952 passed. XY-C1 #52156804226 and Wireless DBDC #52156804966 were still running at the checkpoint.
- This checker/doc slice is committed as THIS COMMIT; exact-head Actions remain to be checked after publication. No local checkout or local test was available; no new firmware L3 or hardware L4 claim is made.

---

## 2026-12-27 — Restore required AI handoff heading after exact-check failure

- Exact SHA `02542541e529e9767cfddbf0cf044787ecd09e9d` watchdog signal lifecycle #52156805028 PASS, Firewall Startup Stability #52156804957 PASS, and workflow file-size guard #52156804926 PASS.
- AI handoff documentation #52156804937 failed because `SESSION_HANDOFF.md` used `## Active work and exact-SHA evidence`; `scripts/check_ai_handoff_docs.py` requires the literal `## Active task` heading. Renamed the section and updated the handoff's main SHA / exact-Action checkpoint.
- XY-C1 Firmware Validation #52156804226 remained IN_PROGRESS at the checkpoint; no L3 completion is inferred.
- Documentation-only repair; no product source changed. No local compile/test, MIPS firmware/TRX completion or hardware validation is claimed.

---

## 2026-12-27 — Normalize CPU watchdog module-start status and errno

- Follow-up audit located `start_watchdog_cpu()` in `services.c`. Its confirmed-ABSENT postcondition returned positive `EIO` but did not synchronize errno; config and UNKNOWN-probe failures already returned positive errno values with errno synchronized.
- Added a policy mapping: only probe state LOADED succeeds; ABSENT and invalid positive states normalize to `EIO`, and negative probe errors are bounded and normalized. The production wrapper restores errno after diagnostics for every failed postcondition.
- Replaced the direct boot-status aggregation with the common errno-aware helper and immediate errno capture. Positive status remains authoritative; capture also protects future negative-style failures.
- Added GNU89/sanitizer policy test cases and strengthened the watchdog workflow source contract. Exact-head Actions for the resulting commit must be checked.
- No local compile, full firmware/TRX or hardware validation is claimed.

---

## 2026-12-27 — Repair AdGuardHome source-checker syntax after central containment update

- Exact parent `01411f155278d3767023cb68e7ed6947c45026ac` AdGuardHome config security run #52155736055 failed before running the Python source contract: an orphan duplicate `require(... and` line caused `SyntaxError: '(' was never closed` at line 549.
- Removed only the incomplete duplicate line, leaving the complete RC restart-contract assertion intact. No product source changed.
- On the same exact parent, Shadowsocks lifecycle #52155736130 and HTTPD Authentication/Security #52155736138 passed. AdGuardHome's preceding shell lifecycle, redirect, argv, PID and startup regressions passed before its Python checker syntax error.
- The new commit's exact-head Actions must be checked; no local test, C compile, firmware/TRX or hardware result is claimed.

---

## 2026-12-27 — Rebuild the handoff document and restore section integrity

- The previous `cac04cd104df081a4c4c1b077651e6b8922c0d86` checker correction used stale section offsets while rewriting `SESSION_HANDOFF.md`, and the resulting blob had overlapping/truncated headings. This is a documentation-only defect; it does not affect the checker source change in that commit.
- Rebuilt `SESSION_HANDOFF.md` as a complete document with the required mandatory checkpoint wording, valid section order, current source/CI facts, and the next exact-SHA task. The checker correction remains pending its own CI.
- The earlier entry retained unexpanded template placeholders for two Action statuses. Those placeholders are not CI evidence; use exact-head runs for current verification.
- No local compile/test or firmware validation is claimed.

---
## 2026-12-27 — Align XY-C1 boot module checker with errno propagation

- The a4d5f93c... XY-C1 run #52152887009 failed at `scripts/check_rc_boot_module_loads.py:102`, a stale assertion that `detect_link_start_status` should still use `rc_first_service_start_status()`. The monitor callers intentionally use `rc_service_start_status_with_errno()` after capturing errno.
- Updated the module checker to demand the captured `detect_link_start_errno`/`detect_internet_start_errno` and errno-aware merges, retaining simple aggregation checks for dnsmasq and WINS.
- The a4d5f93c... mdev workflow #52152887434 failed later in `check_dev_init_boot.py` on old optional-script aggregator assertions. Concurrent commits `fe6e56de...` and `d4e664a...` removed those obsolete assertions; the preceding C tests passed.
- Exact a4d5f93c Process inventory #52152889223, detect_link #52152886989, detect_internet #52152887374 and USB hotplug #52152887187 are PASS. No firmware build/trx artifact or local validation is claimed.

---
## 2026-12-27 — PID 1 optional startup errno and mandatory handoff checkpoint

- `a4d5f93c7bcf16676c891d14310fe316e240cf77` fixes both optional PID 1 script callers: persistent `started_script.sh` and `/usr/bin/autostart.sh` now capture the `start_detached_script()` errno before logging and use errno-aware first-error aggregation. Added C policy coverage and exact source assertions.
- Exact-head `detect_internet signal lifecycle` Action #52152887374 PASS. At last poll, Process inventory #52152887369, XY-C1 #52152887009, detect_link #52152886989 and Wireless DBDC #52152887307 were QUEUED; USB hotplug #52152887187 was IN_PROGRESS. No Build/TRX/artifact PASS or local test result is claimed.
- The earlier `450d0ddb03ef70aff64cc301bda33d2a581b3f8f` AI handoff Action #52152385672 failed because the handoff omitted the validator-required end-of-session checkpoint. Its exact job log reported `current handoff does not require an end-of-session accuracy checkpoint`; this update restores the mandatory heading and sentence and must be checked on its own exact SHA.
- No local compiler, host regression, MIPS cross-build or physical router test was executed in this connector-only session.

---
## 2026-12-27 — Preserve PID 1 monitor launcher errno in boot status

- Caller-backed review found that `init_router()` captured `errno` after both `start_detect_link()` and `start_detect_internet(0)`, logged it, but merged only the returned status with `rc_first_service_start_status()`.
- Both helpers can return `-1` after exec/readiness failure while preserving positive errno through detached-daemon rollback. The old merge discarded the cause and recorded raw `-1`.
- Changed both call sites to `rc_service_start_status_with_errno()`; added regression coverage for captured ENOENT/EACCES, diagnostic errno clobber, first-failure precedence and EIO fallback; added exact-source assertions to `check_dev_init_boot.py`.
- Parent main: `4e6a44e460a418e69e31d4184512ba9b1ffea064`. Exact Actions pending; no local compile/test or target-build result is claimed.

---

## 2026-12-27 — Fix duplicate return type in FTP restart wrapper

- Current `main` introduced `int int restart_ftpd(void)` in the FTP restart errno commit `bdd54ad044e68b402b186d060975ebaa760bddcd`. This is invalid C and blocks compiling `services_stor.c`.
- Removed the duplicated `int` token only. The FTP restart errno-preservation logic is otherwise unchanged; this is a narrow syntax repair.
- Parent main: `769a59910e598972c241c9e897d56a824ce76edb`. Exact-SHA Actions and production cross-build are required; no local compile is claimed.

---
## 2026-12-27 — Restore MiniUPnP lock-acquisition errno after diagnostics

- Caller-backed review found six public MiniUPnP wrappers captured a positive lock errno, called `logmessage()`, then returned without restoring `errno`. The loss is observable: `start_services_once()` captures errno from `start_upnp()`, `stop_services_lan_wan()` records errno from `stop_upnp()`, and firmware-update shutdown also aggregates errno from `stop_upnp()`.
- Added `miniupnpd_lock_failure_restore_errno()` to normalize missing errors to EIO, restore errno, and return the authoritative positive status. Applied it to start, stop, WAN-interface check, firewall restart, update and restart public lifecycle APIs.
- Extended `miniupnpd_daemon_policy_test.c` to simulate logmessage clobbering errno (EBUSY → EBADF) and the missing-errno EIO fallback; extended `check_miniupnpd_lifecycle_lock.py` to verify capture → diagnostic → restore ordering in every public lock owner.
- Parent main SHA: `bdd54ad044e68b402b186d060975ebaa760bddcd`. Exact SHA Actions are pending; no local test/build result is claimed. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-27 — Align storage hotplug checks with restart errno preservation

- Exact `USB storage hotplug` Action #52150420493 on `4e57daaaed334794e46d0f018e68c7c81da87bfe` failed in the final workflow source checker because it still required `return errno ? errno : EIO;` after the four restart wrappers had been changed to capture, restore and return `lock_errno`. The job's earlier compiled and runtime regressions all passed.
- Updated `.github/workflows/storage-hotplug-stability.yml` to assert the required lock failure ordering: capture `lock_errno`, log, restore errno, then return `lock_errno`. This is a checker-only correction; no production source is changed in this slice.
- Accepted current production main baseline `06a5e57052664fdc7fa452e5763b6d58ada46189`, which also preserves Samba/MiniDLNA restart and Samba absence-probe errors through diagnostics and storage lock release. Its related storage errno regression passed; USB hotplug, Process umbrella, NVRAM audit and firmware/Wireless build Actions were still in progress when checked.
- Handoff heading repair `314dd7d646c6ce90fed08bf7b821bdb8c38875fb` passed AI documentation Action #52150765688. This correction's exact Actions must be checked on its own resulting SHA. No local build/test, MIPS/TRX or hardware validation is claimed here.

---
## 2026-12-27 — Preserve storage-daemon lock errors across diagnostics

- Confirmed a recurring public-wrapper defect: when storage-operation lock acquisition failed, several storage-daemon wrappers logged and returned without first saving/restoring `errno`. Because `logmessage()/syslog` can overwrite errno (documented in `service_start_status.h`), callers could lose the actual lock failure or receive a logger-induced code.
- Fixed the lock-failure paths in FTP/Samba/NFS stop/start/reload/restart, MiniDLNA restart, Firefly restart, Transmission restart and Aria restart. The original errno is captured before logging, normalized to EIO when absent, and restored before returning using the existing lifecycle helper.
- Extended `storage_service_stop_policy.c` with lock errno capture/clobber/restore cases and `check_storage_service_stop_errno.py` with exact source-order assertions for all ten wrappers. Existing final-daemon-state and fail-closed stop tests remain unchanged.
- Parent main SHA: `656d9827a337c7fd04a3dd350b9598e202a0dada`. Exact commit Actions are pending the next session's first check; no local test/build was claimed. No firmware or hardware verification is claimed for this storage slice.
- Next first task: query exact commit Actions, then inspect the `storage_start_applications()` lock-failure errno contract at the former line 7511 if current callers depend on it.

---

## 2026-12-27 — Exact-source firmware build and current Actions checkpoint

- Reconciled exact XY-C1 run #52146826359 for production commit `5dac71981e4ac616052ff455f113ebf9aafb078a`: job completed SUCCESS, including `Build XY-C1`, TRX output verification and artifact upload. This validates the SIGCHLD polling-fallback production fix through the repository's CI firmware build.
- Reconciled every push Action on exact main commit `632c1635920b4d0ad9e12b0e9eca8db4faf10ae4`: PID 1 notification queue, PID 1 mdev security, HTTPD security, 802.1x safety, all listed MiniUPnP parsing/framing/bounds regressions, handoff documentation and workflow-size guard all completed SUCCESS. XY-C1 validation also reported SUCCESS, but its build/TRX steps were skipped by change-based gating on this checker/documentation-only SHA.
- Live refs at checkpoint: `main=632c1635920b4d0ad9e12b0e9eca8db4faf10ae4`; immutable backup `backup/pre-plugin-overhaul-2026-11-14=72f4f157a084f8184b9597ca5bf334b8080e5807`.
- No new production defect was confirmed in the additional storage/DHCPv6/process-lifecycle inspection; no speculative code change was made. Next concrete task is to trace storage daemon stop/rollback follow-up authorization in `services_stor.c`, starting with Samba and MiniDLNA, then add tests/fix only if a real failure path is demonstrated.
- Physical router L4 remains NOT VERIFIED. No local build/test claim.

---

## 2026-12-27 — Align PID 1 and listener source checks with startup barriers

- Exact SHA `5dac71981e4ac616052ff455f113ebf9aafb078a` exposed two stale integration-check contracts. PID 1 notification queue #52146826265 passed its compiled policy and enqueue regressions but failed because its source checker still expected `stop_ttyd()` inside `start_services_once()`; production registers ttyd in the wildcard-listener stop group and runs fail-closed containment before starting services. Updated the checker to verify registry membership, saved-errno containment, fatal-before-start ordering, and the separately authorized/errno-aggregated ttyd launch.
- PID 1 mdev security #52146826301 passed the compiled policy and boot shell regressions but failed because its source checker still required SIGCHLD handler failure to merge into required startup status. Updated the contract to require polling fallback before the router gate and to ensure SIGCHLD status does not gate router startup.
- DNS Forwarder launch #52146826273 failed its stale assertion that stop occurred inside `start_services_once()`. Concurrent main commit `c93ef0321696181128ecc919d91c0c5ddc8b21ff` already aligned that checker with the shared pre-service protected-listener registry. Its exact-head DNS Forwarder run #52147377841 was QUEUED and HTTPD Security #52147377793 IN_PROGRESS at the last check.
- No production C changed in this checker slice. No local checkout/build/test claim. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-27 — Keep PID 1 router startup alive on SIGCHLD polling fallback

- Caller-backed review found `init_signals()` merged `sigchld_handler_status` into its required `first_status`. That return is merged into PID 1's required `signal_status`, which gates `init_router()`; a failed SIGCHLD handler therefore disabled all router startup despite the explicit persistent bounded child-reaping fallback.
- Removed only the SIGCHLD-to-required-status merge. Required shutdown/fatal, SIGPIPE, SIGUSR1 and SIGALRM setup failures remain unchanged. Extended the PID 1 policy regression to verify that failed handler installation selects polling and still permits async child tracking; strengthened the source checker to verify that the reaper status is excluded from both the required return and the router-init gate.
- Parent `cba1078178dac38ba3261d00c4e97bd06b52abbb` logs unreadable AP/router mode before UPnP containment. Exact MiniUPnP daemon lifecycle #52146738699, Process inventory #52146738675 and XY-C1 #52146738723 were queued at the last check.
- No local checkout/test/build claim. Exact-head Actions for this PID 1 change must be checked on its resulting SHA; firmware L3 and hardware L4 remain NOT VERIFIED.

---

## 2026-12-27 — Align VPN lifecycle checker with pre-service listener containment

- The exact-head VPN server lifecycle run #52145433223 on `321d411cdc1621681fda58071423a78c142bed3c` failed because `scripts/check_vpn_server_lifecycle.py` still required VPN stop/errno aggregation inside `start_services_once()`. Production now performs fail-closed VPN/WireGuard teardown through `services_prepare_boot_listener_policy()` before ordinary service startup.
- Replaced the stale assertion with source-contract checks for the guarded VPN/WireGuard stop registry, independent remote-group errno capture/logging, the existing AP-mode/all-groups policy regressions, and `init_router()` aborting before `start_services_once()`. No production C changed.
- Parent `285bc34915b44bbc581ffe675f0e968f2dee8707`: Firewall Startup Stability #52145793747 PASS; MiniUPnP daemon lifecycle signal #52145793741 PASS; MiniUPnP atomic configuration #52145793782 PASS. Process inventory #52145793773 and XY-C1 Firmware Validation #52145793762 were PENDING at last check. VPN and AI handoff documentation Actions for THIS COMMIT must be checked on its exact SHA.
- No complete local checkout or local tests/build were available; firmware L3 and hardware L4 remain NOT VERIFIED.

---

## 2026-12-27 — Restore mandatory pre-exhaustion handoff checkpoint wording

- Exact AI handoff documentation run #52140280036 on `8a33485fef5542136900d6325dc6e862db5b27b8` failed because `SESSION_HANDOFF.md` omitted the required phrase `Before context exhaustion`. The existing checkpoint sections and other mandatory checkpoint phrases were retained.
- Restored the required phrase in the handoff lead, explicitly tying it to a safe-slice commit, exact-SHA test evidence, and the next concrete task. No production source or tests changed.
- This documentation-only correction must be checked on its own exact SHA; do not count the parent Actions as validation of the new commit.

---

## 2026-12-27 — Correct whitespace-normalized APCLI source assertion

- Exact Wireless radio state run #52139722198 on `ac9a0c941f1d5962822958fd9a2b9a37294858f6` passed the radio/interface policy, EEPROM/LED argument, Ralink SKU publication, country-code, bridge-membership and guest-LAN status regressions. It failed only in `scripts/check_guest_lan_isolation_status.py:744`: the checker removed all whitespace from the function body, but its expected APCLI error-normalizer token still contained a space after the comma.
- Corrected only the expected compact token from `wireless_radio_command_error_status(wait_status, command_errno)` to `wireless_radio_command_error_status(wait_status,command_errno)`. Production APCLI errno normalization remains unchanged. Exact-head Wireless radio state Actions must rerun on THIS COMMIT.
- On parent SHA `ac9a0c941f1d5962822958fd9a2b9a37294858f6`, Process inventory #52139722132 was in progress and HTTPD Authentication/Security #52139722169 completed SUCCESS. No local test/build claim; firmware L3 and physical hardware L4 remain NOT VERIFIED.

---

## 2026-12-27 — Process inventory integration checker passes exact head

- The checker-only logger stop contract correction in eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276 passed the exact-head Process inventory workflow #52136705140.
- All 12 push workflows returned for eaa completed successfully; there were no failed or pending runs. Previous exact-head results remain: PID 1 notification #52136381304 and AI handoff docs #52136381220 passed on 38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb; Logger #52134666163 passed on 0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c; Crond #52135355028 passed on d20f33020451f6d255e9b90d9b6d2f92f8ed086c.
- The stale logger assertion is resolved. No source C change in eaa; no local checkout/build/test or firmware/hardware result is claimed. Next source slice: compare DBDC restart_wifi_wl() / restart_wifi_rt() rollback with the tested wireless restart policy and fix only a demonstrated caller/policy mismatch.

---

## 2026-12-27 — Align process-inventory integration checker with logger stop-specific finisher

- Exact-SHA Process inventory run #52136120486 on `6f98381226c7032a3053fc65ae8a168f95c2afc0` passed the process inventory consumers, daemon policies, shared-shell regressions and the first 129 checks, then failed only at step 130 (`Verify shared-library and RC integration boundaries`), `scripts/check_process_lifecycle_integration.py:5779`. The integration checker still expected `logger_lifecycle_lock_finish()` on `stop_syslogd()` and `stop_klogd()`; production intentionally uses `logger_lifecycle_stop_lock_finish()` to normalize the captured stop errno. Dedicated Logger tests/checker already cover this newer API.
- Updated the integration contract to verify each stop wrapper resets errno, invokes the unlocked stop, captures errno immediately, and calls the dedicated stop finisher; also checks the shared finisher normalizes via `rc_service_stop_failure_errno()` and releases the lifecycle lock. Production C unchanged; rerun Process inventory on this exact commit.
- Exact SHA `38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb`: PID 1 notification queue #52136381304 PASS; AI handoff docs #52136381220 PASS; all 11 push workflows returned for this SHA completed SUCCESS. Logger #52134666163 on `0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c` and Crond #52135355028 on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` also PASS on their exact repair SHAs. No local test/build claim.

---

## 2026-12-27 — Give PID 1 telnetd source checks a dedicated stop-finisher contract

- Exact-SHA PID 1 run #52135813182 on `ef0302af9ccb179d702a08b0ac94be4cb44d44a3` passed all GNU89/ASan policy tests, then failed the final Python integration checker because it still grouped `stop_telnetd()` with start/run wrappers and expected `telnetd_lifecycle_lock_finish()`. Public telnetd stop now intentionally clears errno, captures the stop result/errno, and calls `telnetd_stop_lifecycle_lock_finish()`; the dedicated telnetd checker already validates that contract.
- Removed only stop_telnetd from the PID 1 generic start/run loop and added explicit assertions for clear/call/capture/finish ordering, shared stop errno normalization, and lifecycle-lock release. Production code unchanged; the PID 1 workflow must rerun on this SHA.
- Process-inventory SSH checker repair landed as `6f98381226c7032a3053fc65ae8a168f95c2afc0`; its new exact run was queued at last check. Crond exact run #52135355028 and Logger exact run #52134666163 passed. The corrected handoff docs run on `44178d60a90f15cda21acff5467558701a97799f` was in progress at last poll. No local test claim.

---

## 2026-12-27 — Separate SSH stop contract in the process lifecycle source checker

- Exact-SHA Process inventory run #52135185771 on `91c034391e91fb1821d6610ccebc4249d9c70876` passed process-consumer inventory, daemon-policy checks, shared shell regressions and all earlier GNU89/ASan policy suites, then failed the SSH firewall policy checker at `scripts/check_sshd_firewall_status.py:303`. Its generic public-entry loop still required `sshd_lifecycle_lock_finish()` for `stop_sshd()`, but the production stop fix correctly uses `sshd_stop_lifecycle_lock_finish()`.
- Removed only `stop_sshd()` from the generic start/restart finisher loop. Added dedicated stop assertions for errno reset, stop call, immediate errno capture, dedicated finisher, shared errno normalizer and lifecycle-lock release. No production C change; process inventory workflow must rerun on this exact commit.
- The same outdated SSH expectation had separately failed PID 1 integration run #52134875323 and was corrected in `ef0302af9ccb179d702a08b0ac94be4cb44d44a3`. Exact Process inventory on 91c remained the only additional failing suite under investigation; no local test claim.

---

## 2026-12-27 — Restore mandatory handoff checkpoint sections after AI docs contract failure

- Exact-SHA AI handoff docs run #52135354981 on `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` failed because the compact handoff rewrite had omitted the mandatory end-of-session accuracy checkpoint and the validator-required section headings. The checker requires the handoff itself to contain `Mandatory handoff checkpoint` and `The checkpoint is mandatory; a document edit is conditional.`, plus the canonical current-state, active-task, verification-boundary and first-action sections.
- Restored those required sections and the checkpoint rule in `SESSION_HANDOFF.md`, retaining the accurate SHA/CI snapshot instead of weakening the validator. The exact-head docs workflow must rerun on this commit.
- On d20, Crond #52135355028 passed all seven build/source-contract steps; AI docs #52135354981 failed only the handoff checkpoint contract. PID 1 checker repair commit `ef0302af9ccb179d702a08b0ac94be4cb44d44a3` was queued for PID 1 #52135813182 and AI docs #52135813167 at last observation. No local checkout/test claim.

---

## 2026-12-27 — Align PID 1 integration contract with the SSH stop-specific lock finisher

- Exact-SHA PID 1 notification queue run #52134875323 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed the detached-worker, notification-batch, marker, enqueue, conntrack, optional-stop and SSH GNU89/ASan regressions, then failed only in the final Python integration checker. Its SSH stop assertion still required `sshd_lifecycle_lock_finish(lock_fd, status, "stop")`, but the production fix in the same SHA intentionally uses `sshd_stop_lifecycle_lock_finish()`.
- Updated the source-contract check to verify errno is cleared before `stop_sshd_unlocked()`, captured immediately after it, and passed into the dedicated finisher. It also verifies the finisher uses `rc_service_stop_failure_errno()` and lets lock-release failure replace only a successful stop. Production C is unchanged; rerun PID 1 Actions on this exact commit.
- On parent SHA `8536ab10583fb8533e174a17742288022f2c0f4e`, all compiled GNU89/ASan tests in this workflow passed; the only failed step was that stale integration assertion. PID 1 run #52135185987 on telnetd SHA `91c034391e91fb1821d6610ccebc4249d9c70876` was queued at last inspection. Crond checker correction at `d20f33020451f6d255e9b90d9b6d2f92f8ed086c` run #52135355028 and AI docs #52135354981 were pending/in progress; poll exact heads. No local test claim.

---

## 2026-12-27 — Scope crond legacy lock-finish checker to start and restart wrappers

- Exact-SHA Crond run #52134875060 on `8536ab10583fb8533e174a17742288022f2c0f4e` passed all three GNU89/ASan C regressions, the crontab identity/concurrency/symlink shell checks, then failed only in `scripts/check_crond_lifecycle.py:112`. Its generic wrapper loop still required `crond_lifecycle_lock_finish()` for `stop_crond()`, although production now correctly uses `crond_stop_lifecycle_lock_finish()`.
- The checker already has a dedicated stop-wrapper block that verifies errno reset, immediate stop result/errno capture, and the stop-specific finisher. Remove only `stop_crond()` from the older generic loop; retain start and restart wrapper checks. No production C change.
- Exact-SHA Process inventory #52134875215, SSH rollback #52134875454, networkmap #52134875233, infosvr #52134875476, and AI docs #52134875464 passed on the parent SHA. The crond checker correction triggers a fresh run; the parent crond failure remains recorded as a checker assertion, not a C failure. No local checkout/test claim.

---

## 2026-12-27 — Clear stale errno before telnetd stop and preserve it through lock release

- Caller-backed review found `stop_telnetd()` invoked `stop_telnetd_unlocked()` without clearing errno. Although `optional_daemon_stop_status()` captures and normalizes the command result, it could capture stale errno from an earlier operation; the shared lifecycle finisher then carried it through lock release.
- Public telnetd stop now clears errno before the stop/postcondition helper and uses a stop-specific finisher to preserve its normalized failure after lock release. A lock-release failure replaces only a successful stop; startup and manual-restart semantics are unchanged.
- Added GNU89 policy checks for success, operation errno, errno-less failure and positive shell wait status; the source checker verifies clear/capture/restore ordering. Exact-SHA telnetd Actions are pending; no local test claim.

---

## 2026-12-27 — Normalize public SSH stop errno across lifecycle lock release

- Caller-backed review found `stop_sshd()` still called `stop_sshd_unlocked()` without clearing errno. Its shared start/restart finisher preserves positive status or the ambient errno, so a stale errno could be reported after an errno-less stop failure, while an empty errno could escape without EIO.
- Added a stop-specific lock finisher that normalizes the captured operation result with `rc_service_stop_failure_errno()`, preserves that cause over lock-release cleanup, and lets lock-release failure replace only a successful stop. Public stop clears errno before invoking the operation. Existing start/restart finisher and restart's already-cleared stop phase are unchanged.
- Added GNU89 policy coverage for success, operation errno, errno-less failure and positive shell wait status, plus source-order assertions. Exact-SHA SSH Actions are pending; no local test claim.

---

## 2026-12-27 — Scope logger legacy finish checker to start wrappers

- Exact-SHA logger run #52134365978 on `9ed39602b2c1d699b7d28d0120e501ef519f7421` passed both GNU89/ASan policy binaries and the cross-process lock regression, then failed the Python source checker because its older generic loop still required `logger_lifecycle_lock_finish()` for syslogd/klogd stop wrappers.
- The stop wrappers now intentionally use `logger_lifecycle_stop_lock_finish()`; the checker already has a separate stop-specific contract block. Removed only the two stop wrappers from the legacy start/finish loop; start wrappers remain covered by the original assertion.
- This is a test-checker correction only. The logger Actions on the new exact SHA must rerun to verify the stop-specific assertions and firmware path contracts.

---

## 2026-12-27 — Normalize crond stop errno before inventory and lock cleanup

- Caller-backed review found both `stop_crond()` and the stop phase inside `restart_crond_unlocked()` invoked `kill_services()` without first clearing errno. A nonzero stop result with errno unset could inherit stale errno; the public lock finisher also accepted the raw status/errno pair without the shared EIO fallback.
- The public stop now clears errno, captures the operation result, and uses a stop-specific lock finisher based on `rc_service_stop_failure_errno()`; lock-release failure supersedes only a successful stop. The restart path also clears errno and normalizes the stop failure before its process inventory scan and diagnostics.
- Added GNU89 policy checks for success, real errno, errno-less failure and positive shell wait status; the source checker now verifies both public and restart capture ordering. Exact-SHA crond Actions are pending; no local test claim.

---

## 2026-12-27 — Normalize syslogd/klogd stop errno across logger lock cleanup

- Caller-backed review found the direct `stop_syslogd()` and `stop_klogd()` wrappers did not clear errno before `kill_services()`. Their shared finish helper only preserved a preexisting errno/status and did not normalize an errno-less failure, so stale errno or zero could escape after a nonzero stop result.
- Both wrappers now clear errno before the operation, capture it immediately afterward, and use a stop-specific lock-finisher that applies `rc_service_stop_failure_errno()`, preserves the normalized failure over lock-release logging, and lets lock-release failure replace only a successful stop. Start wrappers keep their existing status semantics.
- Extended the GNU89 logger policy regression for success, operation errno, errno-less failure and a positive shell wait status; updated the source-contract checker for capture-before-lock-release and restoration. Exact-SHA logger Actions are pending; no local test claim.

---

## 2026-12-27 — Preserve networkmap stop errno across lifecycle lock cleanup

- Caller-backed review found `stop_networkmap()` shared the infosvr stop-wrapper defect: it did not clear errno before `kill_services()`, then copied raw errno and returned after lifecycle-lock release. A stale errno could be mistaken for the stop result, while an errno-less failure could return without EIO.
- The wrapper now clears errno before invoking the stop, captures with shared `rc_service_stop_failure_errno()`, and restores normalized failure errno after lock cleanup; successful stop clears errno. Daemon stop and identity semantics are unchanged.
- Extended the GNU89 networkmap daemon policy regression and exact-source checker for success, real errno, EIO fallback and capture/restore ordering. The workflow already watches the shared status header. Exact-SHA Actions are pending; no local checkout claim.

---

## 2026-12-27 — Clear stale errno and normalize infosvr stop failure before lock release

- Caller-backed review of `stop_infosvr()` found two error-reporting gaps: unlike the sibling stop wrappers, it did not clear errno before `kill_services()`, so a stale errno could be mistaken for the stop result; it then copied raw errno, allowing a nonzero stop status with no errno to return without an explanatory errno.
- Added `infosvr_lifecycle_stop_errno()`: success returns zero, a real operation errno is kept, a positive errno-style status is used as fallback, and an errno-less negative failure becomes EIO. The public wrapper clears errno before stop, captures the normalized result before lock release, and restores it after cleanup. Successful stop clears errno.
- Extended the GNU89/ASan policy test and source checker with stale/missing errno, operation errno, positive status, success, and capture-before-release assertions. Exact-SHA infosvr Actions for this change are pending; no local test claim.

---

## 2026-12-27 — Align Samba errno regression with helper's errno-only contract

- Exact-SHA Samba run #52132857245 on `68a009c1e0594231e6af5f2caf77c1f41aa03e2e` passed the GNU89 builds and the earlier Samba policy binaries, then failed the added assertion expecting positive status `ETIMEDOUT` to override a nonzero operation errno `EACCES`.
- `rc_service_stop_failure_errno()` deliberately reports a nonzero operation errno when present; it is an errno normalizer, not a status-precedence helper. Corrected the regression to expect `EACCES`. The operation-error capture/restore across snapshot and lock cleanup remains covered.
- The Samba workflow must be re-run on the new exact SHA. AI handoff docs #52132857211, Process inventory #52132857198, HTTPD #52132857159, workflow size guard #52132857237, AP/router #52132857220, 802.1x #52132857224, and MiniUPnP option/network/select/NFQUEUE/M-SEARCH/UDP runs on 68a all PASS; NVRAM #52132857197 and XY-C1 #52132857254 were still in progress at last poll.

---

## 2026-12-27 — Correct the remaining Samba checker quote and assert positive status precedence

- Exact-SHA Samba run #52132485672 on `c455737e8b076291dad2dad8327c27d0b30d6c94` now parsed the Python checker but failed at the nmbd inventory-order assertion: the previous correction left an extra single quote after the function call, causing an unterminated string.
- Rewrote both nmbd and smbd ordering assertions with valid one-line Python expressions. Also extended the GNU89 errno policy test to verify that a positive operation status takes precedence over a stale errno, in addition to preserving a negative-status errno across both cleanup boundaries.
- Production C is unchanged in this correction. A fresh test-file-triggered Samba run will validate the corrected checker and policy regression together.

---

## 2026-12-27 — Compact stale handoff history below the enforced byte limit

- Exact-SHA AI handoff documentation run #52132193509 on `ee4ac936ec9e709c72531a32f15737da674580d6` failed because `SESSION_HANDOFF.md` had grown to 67,273 UTF-8 bytes, over the enforced 65,536-byte limit.
- Replaced repeated superseded checkpoints with one concise live handoff containing the mandatory cross-session contract, current main/backup identities, recent commit and exact-SHA Actions state, verification limits, and the next concrete action. Historical detail remains in `dev_log.md` and archived log parts.
- The compact handoff is approximately 6226 UTF-8 bytes; the new exact-SHA documentation workflow must confirm the size and contract.

---

## 2026-12-27 — Exercise Samba restart errno across both cleanup boundaries

- The Samba workflow checker syntax correction was committed at `8e1b3459694c350f8fdad39366e3406568d4b939`; that commit changed the workflow file itself but did not produce a Samba run in the observed push event set.
- Strengthened `test_stop_errno_survives_diagnostic_logging()` to capture a failing operation errno via `rc_service_stop_failure_errno()`, simulate both process-snapshot release and storage-lock release replacing it, and require the original operation errno to be restored afterward.
- This test-file change retriggers the Samba workflow so the corrected Python checker and production change can be checked together on a new exact SHA. No production code changed in this commit.

---

## 2026-12-27 — Repair Samba source-checker Python syntax

- Exact-SHA Samba share configuration run #52131991856 on `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840` reached the new source-contract step and failed before evaluating assertions: two newly added multiline `assert ... < restart.index(...)` expressions each had one extra closing parenthesis.
- Corrected both nmbd/smbd inventory-order assertions to single-line expressions. This is a test-harness syntax correction; the `restart_nmbd()` implementation and errno contract are unchanged. The corrected workflow must be re-run on its own exact SHA.

---

