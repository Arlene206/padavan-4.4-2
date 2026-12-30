## 2026-12-29 — Align USB printer startup errno contract after source review

- The first p910nd errno commit `a06872570c2cfb02ebd6fce115df4d96ba0ccebe` correctly normalizes the launcher wait status and retains the first errno. While the matching storage-hotplug workflow was still QUEUED (#52676924886), re-reading its inline checker found one remaining index assertion that searched for the removed `rc_first_service_start_status()` hook aggregation instead of the new recorder. This was caught before that source-contract step ran; no failure is claimed for that queued job.
- Updated the hook-order assertion to follow `record_usb_printer_start_status()` and aligned the continuation indentation for all six recorder calls. No runtime behavior changed in this follow-up; the new exact-head storage workflow must exercise the corrected contract.

---

## 2026-12-29 — Normalize p910nd launch wait status and preserve first printer startup error

- `start_p910nd()` previously passed raw positive `eval()` child-exit status into the USB-printer lifecycle wrapper. Its enclosing multi-device startup continued after failures but only retained the first status; later checks could overwrite `errno` before `usb_printer_lifecycle_finish()` captured it.
- The p910nd launcher now clears/captures errno and maps failed eval wait status through `rc_service_eval_failure_errno()`. The printer startup aggregate records the first status and matching errno at the failure site, then restores that errno after all independent devices/daemons have been attempted.
- Extended the existing USB storage hotplug workflow source contract to enforce the eval normalization order and first-error/errno retention. Exact-head Actions provide the required host regression; no local MIPS build or router hardware test is claimed.

---

## 2026-12-29 — Fix PID 1 AliyunDrive compact-source matcher

- Exact SHA `65d843cdaa8de41fa5077ebb4a0259dabd5f4bdf` PID 1 run #52675662753 failed in the new source assertion at embedded Python line 580 with `ValueError: substring not found`. The checker compacts the C function using `"".join(start_body.split())`, which removes whitespace inside quoted service-name literals as well as formatting; the expected selector and protected-listener strings incorrectly retained the space in `AliyunDrive WebDAV`.
- Corrected both expected compact strings to `AliyunDriveWebDAV`. Verified locally against the fetched production `start_aldriver()` body that selector → config rejection → disabled gate → protected-listener check → errno clear → captured eval → errno normalization occurs in order.
- Workflow/checker-only correction; no production C changed. The preceding PID 1 queue compile/runtime regressions all passed; failure was isolated to the final source-contract step. Process inventory/fail-closed run #52675333538 (job `163016295547`) remained IN_PROGRESS at last inspection. New exact-head Actions are required; no local firmware build or hardware validation is claimed.

---

## 2026-12-29 — Align PID 1 AliyunDrive launcher source contract

- PID 1 notification-queue run #52674980875 on SHA `5e4c51598958786cc0ee8a88893ff14845615a64` failed its final embedded Python contract: the generic service-launcher branch expected `return eval(...)` from `start_aldriver()`. Production correctly captures eval and maps the child wait status through `rc_service_eval_failure_errno()`.
- Added a dedicated AliyunDrive branch asserting selector/config read → disabled gate → protected-listener check → errno clear → captured eval → shared eval-status normalization. Other service launchers retain their existing direct-return contract.
- On exact SHA `05e23c53013a4c570e44fd7758fb8d1bfe56c5b0`, AliyunDrive lifecycle #52675333592, HTTPD #52675333513, AI handoff #52675333567, Service ESRCH #52675333638, and the listed MiniUPnP/802.1x checks passed. Process inventory/fail-closed #52675333538 was in progress at last inspection.
- This is a workflow-contract-only correction. No production source changed; a fresh exact-head notification-queue run must verify it.

---

## 2026-12-29 — Align LLTD and AliyunDrive launcher status contracts

- Exact SHA `5e4c51598958786cc0ee8a88893ff14845615a64` AliyunDrive lifecycle #52674980835 failed at its final source/RC checker because the script still required raw `return eval(...,"start")`. The source correctly normalizes the captured eval result; the contract now requires errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Corrected the Process lifecycle LLTD tuple: `start_lltd_unlocked()` is a selector/config wrapper; `start_lltd_enabled_unlocked()` contains the actual `eval("/bin/lld2d")` and its eval-status errno normalizer.
- On the 5e exact SHA, Process inventory/fail-closed #52674980785 was `in_progress` and Process inventory #52674980734 was `queued`; neither is claimed as PASS. New exact-head Actions are required.
- No production C source changed in this checker correction. No local binary or firmware build is claimed.

---

## 2026-12-29 — Normalize AliyunDrive WebDAV launch eval status

- `firmware_update_start_aldriver()` converts a positive `start_aldriver()` result to `errno` when the callee has not set errno. The prior implementation returned raw `eval()` wait status, so child exit 17 could become errno 17 (EEXIST).
- `start_aldriver()` now clears errno immediately before launch, captures the eval status, and returns `rc_service_eval_failure_errno(start_status, errno)`; enable-mode and protected-listener gates are unchanged.
- Extended `check_process_lifecycle_integration.py` to assert the source order. Existing shared `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits mapping to EIO and captured ENOENT.
- Commit `4fd4a27435fbb92864d94d50523f16cea97a2d02` WAN DHCP callback #52674480234, MiniUPnP NFQUEUE #52674480248 and 802.1x #52674480264 are PASS; Process inventory/fail-closed #52674480278 remained IN_PROGRESS when inspected. New exact-head Actions required.

---

## 2026-12-29 — Align ZCIP and rstats launch source contracts

- Exact SHA `3705372561034da3193b75244f2f54299ea5edc2` WAN DHCP callback #52674132662 failed at the inline source contract that still required raw eval returns from `start_zcip_viptv()` and `start_zcip_wan()`. Those wrappers were already normalized in `99fa0be5000cb87707c7cb98efd21464242c88b9`; updated the workflow to verify errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Process inventory/fail-closed #52674132644 was still running when inspected. Its source checker tuple searched for `eval("/sbin/rstats")` in `start_rstats_unlocked()`, which is only a wrapper; the actual eval resides in `start_rstats_enabled_unlocked()` and uses `rc_service_eval_failure_errno()`. Corrected the checked function boundary; no production source changes in this slice.
- Exact SHA 370 WAN route #52674132676, AI handoff #52674132705, and WAN teardown #52674132785 were PASS. Process and DHCP regressions require new exact-SHA runs to verify the two stale matcher corrections.

---

## 2026-12-29 — Normalize detached IPTV and PPPoE launcher statuses

- Caller audit found raw eval child-exit statuses from msd_lite/udpxy, XUPnP, IGMP proxy and PPPoE relay launchers flowed into detached-daemon confirmation helpers. Those helpers preserve a failed launcher status; callers use errno-style positive codes, so child exit 17 could be reported as EEXIST instead of EIO.
- Normalized eval results at each launch boundary with `rc_service_eval_failure_errno()`. XUPnP's alternate `system("/usr/bin/xupnpd &")` path now uses `rc_service_system_command_status()` rather than returning the shell wait status as an errno.
- Extended `check_process_lifecycle_integration.py` to assert normalize-before-confirm ordering for both IPTV proxy variants, IGMP proxy, both XUPnP launch branches, and PPPoE relay. Existing `service_start_status.c` regressions cover positive eval/system wait statuses and captured syscall errno.
- The preceding detect_wan checker correction `8249eecbbf90d4c0f2203452909e4f0d96002846` had nine exact-SHA Actions queued/in-progress at last inspection. No new local test binary or firmware build is claimed.

---

## 2026-12-29 — Align detect_wan launcher source-contract regression

- Exact-head WAN route run #52673442852 for `99fa0be5000cb87707c7cb98efd21464242c88b9` failed at `scripts/check_wan_detect_wan_status.py`. The source checker still required the removed `launch_errno > 0 ? launch_errno : EIO` conditional, but the production implementation now correctly calls `rc_service_eval_failure_errno(launch_status, launch_errno)` and assigns the normalized result to `startup_status`.
- Updated the regression assertion to require the eval-specific normalizer and returned startup status. No production source changed in this checker-only correction.
- Process lifecycle #52673443108 and AI handoff #52673442926 passed; XY-C1 #52673442826 remained in progress at the last query. The new SHA needs its own exact-head Actions.

---

## 2026-12-29 — Normalize detect_wan and ZCIP eval launch statuses

- Audit of remaining `net_wan.c` eval sites found `start_detect_wan_with_readiness()` recorded EIO in `startup_errno` but still returned the raw positive eval child status via `startup_status`; callers later interpret positive statuses as errno-style failures.
- `start_zcip_wan()` and `start_zcip_viptv()` also directly returned positive eval wait statuses through WAN and IPTV start callers. All three entry points now clear errno, capture eval, and normalize via `rc_service_eval_failure_errno()` before returning.
- `check_modem_wan_start_status.py` now asserts detect_wan capture/normalization and errno reset → eval → normalization for both ZCIP wrappers. Existing `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits and captured errno; no local binary was built.
- Earlier WAN teardown/up hook corrections are in `550955f0aec6fd1d4c466b349388ba7ebf50d1cc` and `6f85d0036c99d3467c1026d83066133a929a9f84`. Exact-SHA Actions for this new commit are required.

---

## 2026-12-29 — Normalize WAN-up optional hook eval statuses

- The startup mirror of the teardown defect was confirmed by tracing `wan_up_internal_with_route_status()` into `start_wan_internal()`: post-up and PPPoE-MWAN `detect.sh` hook positive `eval()` statuses flowed into `wan_start_status`, then downstream errno normalization could misreport child exit 17 as errno 17.
- Added errno reset / eval-specific normalization before startup status aggregation for both optional hooks. Extended `check_modem_wan_start_status.py` to enforce the reset → eval → `rc_service_eval_failure_errno()` ordering. The existing shared helper regression covers positive exit-code and captured-errno mappings.
- New source/checker SHA needs exact-head Actions; the preceding WAN-down slice is in commit `550955f0aec6fd1d4c466b349388ba7ebf50d1cc`. Process lifecycle's prior stale launcher matcher was corrected in `7dfebbed884da9d3b56ad77e9ce269d64905e92d`.

---

## 2026-12-29 — Align telnetd launcher integration contract

- Exact-head Process inventory/lifecycle Action #52672196957 failed at `scripts/check_process_lifecycle_integration.py:5132`. Its assertion searched for `rc_service_start_failure_errno()` after `eval("telnetd")`, but production correctly normalized the eval return through `rc_service_eval_failure_errno()`; the generic start helper belongs to later readiness waits.
- Corrected the checker to require the eval-specific normalizer at the launch site. This changes only the test contract; source behavior is unchanged. Exact-head Process lifecycle Actions must confirm the correction.

---

## 2026-12-29 — Normalize WAN-down optional hook eval statuses

- Caller trace confirmed two raw `eval()` calls in `wan_down_internal()` (custom post-WAN down hook and PPPoE-MWAN `detect.sh`) flow into status aggregation; `stop_wan_locked()` passes the returned positive status to `wan_teardown_first_error_errno()`, which treats positive values as errno. A normal child exit 17 can be surfaced incorrectly as errno 17.
- Added errno reset and `rc_service_eval_failure_errno()` normalization around both hooks before aggregation. Extended `wan_teardown_policy.c` for child-exit→EIO, captured ENOENT and first-error precedence; `check_modem_wan_start_status.py` now enforces both source-order contracts.
- Prior route-cache workflow matcher correction `d21f4499900331c451306df900aaec0e9a7f916a` triggered WAN run #52672564172, which was QUEUED at the last query. This new source/test/checker SHA requires its own exact-head Actions.

---

## 2026-12-29 — Align WAN route-cache workflow contract

- Exact-head WAN route Action #52672196702 failed at “Verify route result propagation and cleanup ordering”, embedded Python line 371: `.github/workflows/wan-route-status.yml` still asserted the obsolete raw `return eval("ip", "route", "flush", "cache")` source shape. The new production helper had correctly captured eval and normalized its status; this is a stale source-contract assertion, not a failure of the new behavior.
- Updated the inline workflow contract to require errno clear → captured eval → `rc_service_eval_failure_errno()`, and prohibit a raw eval return. The route-policy test step precedes this assertion and remains separately observable in the run log.
- No production source changed in this workflow-contract correction. A new exact-head run is required to verify the corrected gate.

---

## 2026-12-29 — Normalize global IPv4 route-cache eval status

- Caller audit found `flush_route_caches()` was the only remaining raw IPv4 route cleanup `eval()` callback in the RC source. The WAN restart route policy preserves the positive child exit status, then `wan_start_abort_with_error_state()` passed that value to `rc_service_start_status_errno()` as though it were an errno.
- Updated `flush_route_caches()` to clear errno, capture the eval result, and return `rc_service_eval_failure_errno(command_status, errno)`.
- Extended `wan_route_flush_policy.c` with a cache-callback regression for positive child exit 17 → EIO, captured ENOENT preservation, continued cache cleanup, and first-error precedence. Extended `check_modem_wan_start_status.py` to enforce the source ordering. The shared helper's existing unit test covers its positive exit / syscall errno mapping.
- Exact parent `2585c7ad00ec250ce78dfea643163b689166e565` had ten selected push Actions completed PASS. The new source/test/checker commit still requires exact-SHA Actions. No local test binary, firmware build, artifact or hardware test is claimed.

---

## 2026-12-29 — Align IPv4 route cleanup checker contracts

- Exact-head investigation on `ed36bc14d0229329c82194efab99a76e088c6e4e` identified stale source matchers as the common cause of five failures: USB modem #52670825724, firewall #52670825766, process lifecycle #52670825769, XY-C1 #52670825688, and HTTPD #52670825737. The C/runtime policy regressions reached before these assertions passed; the old checks still required `return eval(...)` after `clear_if_route4()` had been correctly normalized.
- Updated `scripts/check_modem_wan_start_status.py` and the inline source contract in `.github/workflows/httpd-security.yml` to assert errno clear → captured eval → shared errno normalization ordering and reject raw eval returns.
- Restored the validator-required `## Active task` handoff section. Exact `ef33686847d10c751955ff38992ba21aae2f1770` AI handoff run #52671243300 had failed because the preceding handoff edit removed that literal heading.
- Immediate post-commit diff review caught that the expanded HTTPD inline Python assertions had lost the surrounding YAML heredoc indentation. Corrected the block indentation in this follow-up; the exact-SHA workflow must still validate it.
- No production C source changed in this checker/documentation correction. No local tests or firmware build were available; exact-SHA Actions for the resulting commit must confirm all corrections.

---

## 2026-12-29 — Normalize LAN IPv4 route cleanup eval result

- Fixed `clear_if_route4()` in `trunk/user/rc/src/net.c`: clear errno before eval, retain the raw child wait result locally, then return `rc_service_eval_failure_errno(command_status, errno)`. The LAN restart caller passes this result to `lan_restart_stop_errno()`, so leaving the wait status unnormalized could expose values such as 256 as errno.
- Extended `scripts/check_ipv6_service_type_status.py` to assert clear-errno → eval → normalization ordering. The shared helper regression already exercises positive wait statuses and captured errno.
- Source commit: `ed36bc14d0229329c82194efab99a76e088c6e4e`. Exact-head Actions runs `52670825737` and `52670825724` were observed failed, but their first causal steps were not yet established. No local compile, firmware artifact, or router hardware test is claimed.
- Next: inspect both exact-head failure logs, then trace all `flush_route_caches()` callers before changing any additional eval path.

---

## 2026-12-29 — WAN6 / RC launcher validation checkpoint

- Parent main SHA: `b7d205e548b8944d46a1b33bed69d5d6b73f8905`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Live source markers: SIT eval sites=8, native route eval sites=0, DHCPv6 normalized=false, runtime regression invoked=false, helper header count=1. These are source observations, not CI PASS.
- Exact-head Actions and current first task are recorded in `SESSION_HANDOFF.md`; re-query any pending run.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — RC errno / WAN6 exact-head checkpoint

- Parent main SHA: `b43757f4ba640fe8d1d5f1270f99908be65c7d57`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source marker state: native=not confirmed, sit=present, dhcp6c=not confirmed, runtime=not confirmed, nativeChecker=not confirmed, sitChecker=not confirmed. These source observations are not an Actions PASS.
- Exact-head workflows and their current statuses are recorded in `SESSION_HANDOFF.md`; re-query pending runs.
- Next action: Inspect the failed exact-head workflow(s) first: #52666070816 USB modem WDM/NDIS physical identity stability; #52666070847 Firewall Startup Stability Regression; #52666070780 Process inventory and lifecycle fail-closed regression; #52666070943 XY-C1 Firmware Validation. Read failed job logs, fix the originating source/test contract, and commit atomically.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — Continued RC errno and WAN6 lifecycle hardening

- Parent main SHA at this checkpoint: `453704673561110eaab2c8a3fc5110b8c990299f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source tasks carried forward include the MTD Optware revoke-worker timeout, launcher errno normalization (Telnetd/watchdog/OpenVPN/HTTPD/802.1X/RPL2TP), and LLTD/RStats source-checker reconciliation. Current branch recent commit list and exact-head Actions are captured in `SESSION_HANDOFF.md`.
- WAN6 eval/wait-status work detection: SIT=not yet confirmed, native route=not yet confirmed, DHCPv6=not yet confirmed, runtime regression=not yet confirmed. Verify actual source and Actions before treating any pending part as complete.
- No physical-router validation was performed; hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — Refresh the mandatory cross-session handoff checkpoint

- Updated `SESSION_HANDOFF.md` after completing the PPP eval caller audit and landing its RPL2TP errno fix. Added the required cross-session mandate and exact next PID 1 / Optware first action.
- Recorded the exact failure causes from the RPL2TP/PPP checker and process-lifecycle checker runs, plus their correction SHAs and observed Actions state. The process-lifecycle follow-up is still in progress; this documentation checkpoint does not upgrade it to PASS.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no local firmware build, artifact validation, or router hardware test is claimed.

---

## 2026-12-29 — Normalize 802.1X launcher wait status before errno mapping

- Committed `40a28de5668ac16b192d354b9a4e384bd9dfcfaa` (`fix(wireless): normalize 802.1X eval wait status`).
- Fixed both `start_8021x_wl` and `start_8021x_rt`: `eval()` child exit statuses no longer flow through the generic status/errno normalizer; the shared eval-specific helper maps positive child exits to `EIO` and preserves captured syscall errno.
- Added a wireless runtime regression for exit statuses 1/17/127/255, success with stale errno, and preservation of `ENOENT`; the source checker now enforces call ordering for both callers.
- Exact-head Actions state is recorded in `SESSION_HANDOFF.md`. Pending jobs must be rechecked; no local firmware build or physical-router test is claimed.

---

## 2026-12-29 — Mandatory checkpoint contract and active validation refresh

- The AI handoff validator requires the `Mandatory handoff checkpoint` heading and the exact sentence `The checkpoint is mandatory; a document edit is conditional.` The current handoff lacked both, so added the mandatory verification/materiality rule.
- Refreshed the source/CI baseline through `c02d275` and the checker correction `35e8873`. Telnetd run #52656022304 compiled and passed its GNU89 ASAN/UBSAN regression but failed on a stale checker token; #35e8873 updates both references, with exact rerun #52656416424 queued at last poll.
- XY-C1 run #52656022297 on `c02d275` remained in progress at last poll. Next task remains the unfinished caller-backed PID 1/Optware state-machine audit in `common_ex.c` and `init.c`; no defect is claimed before reproducing one.

---
## 2026-12-29 — Fix telnetd lifecycle source checker after eval errno correction

- Exact-head Telnetd lifecycle run #52656022304: its GNU89 ASAN/UBSAN cross-process lock regression passed; the source checker failed at the order assertion for `start_telnetd_unlocked()` because it still searched for `rc_service_start_failure_errno()` after the launcher had correctly switched to `rc_service_eval_failure_errno()` in commit `c02d275`.
- Updated both launcher-specific checker references; the ordering assertions remain unchanged. The production startup/rollback code and lock regression are untouched.

---
## 2026-12-29 — Advance the handoff head to the verified documentation checkpoint

- Updated `SESSION_HANDOFF.md` to name the then-live parent `789975f0211c51f1250d4dd4d8350a9c5a626a1c`; this metadata-only follow-up advances that recorded head to `04b2ecbcd8c07e247bce0513bc1a5430c979275d`.
- Exact product-source XY-C1 run #52653785000 remains IN_PROGRESS on `84ac015`: Build active, TRX verification and artifact upload pending. The latest handoff contract run #52654749736 for `04b2ecb` was QUEUED at the last poll.

---
## 2026-12-29 — Complete NVRAM audit and refine exact firmware validation boundary

- Exact source descendant `2bd0c9f30200ab6c8ad52f186d7265e02409669c`: NVRAM transaction boundary audit #52654244741 completed PASS, including raw userland ioctl/kernel NVRAM API caller review.
- XY-C1 run #52654244951 on `2bd0c9f` completed SUCCESS as host-only validation; the firmware input detector passed and Build/TRX/artifact steps were skipped because this descendant changed tests/logs only. Do not count this as firmware L3.
- Product-source XY-C1 run #52653785000 on `84ac015` remained IN_PROGRESS at last poll: Build active, TRX verification and artifact upload pending. This run validates the same production source tree as current `main`.
- Interim handoff commit `789975f0211c51f1250d4dd4d8350a9c5a626a1c` triggered AI handoff contract run #52654644799, IN_PROGRESS at last poll.

---
## 2026-12-29 — Watchdog shared-latch regression and checkpoint

- Current head: `2bd0c9f30200ab6c8ad52f186d7265e02409669c`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Production fix `84ac015368e512f1b7ad8ccd74225bba7330bf5a` shares the per-band wireless reload-marker retry latch between manual cache refresh and timer reconciliation. Added a regression for failed manual clear/readback followed by timer invalidation.
- Checker follow-ups: `74271e19ae7c93bda75662e5d890e288c0f5a196` fixed the manual retry-gate matcher; `65da645089ac53b323eb5d108426b461b7f43cbb` fixed the two remaining scheduler assertions that referenced the old local latch. Current test extension `2bd0c9f30200ab6c8ad52f186d7265e02409669c` covers successful-write/readback-error and invalid-marker cases.
- Exact current-head Actions observed PASS: watchdog #52654244654, process lifecycle #52654244655, AI handoff #52654244832, 802.1x #52654244826, HTTPD #52654244776, AP/router #52654244693, and the listed MiniUPnP regressions. NVRAM transaction audit #52654244741 was still in progress; XY-C1 #52654244951 was host-only with Build/TRX/artifact steps skipped.
- Product-source XY-C1 #52653785000 on `84ac015` was still building; TRX verification and artifact upload were pending. Hardware L4 remains unverified. See `SESSION_HANDOFF.md` for exact next actions and prior checker-failure history.

---
## 2026-12-29 — Cover malformed readback values in the shared wireless retry latch

- Extended the watchdog GNU89 regression around `watchdog_wireless_reload_marker_retry_pending_after_write()`: a successful write must not leave deferred work even when readback would fail, while an invalid checked marker (2 or -1) must remain UNKNOWN and retain the retry latch.
- This exercises the edge conditions of the shared manual/timer pending state and touches a path-filtered test file so the corrected scheduler source-order contract is exercised by a fresh exact-head watchdog Action.
## 2026-12-29 — Finish scheduler assertions after sharing the wireless reload latch

- Exact-head watchdog run #52653868624 passed all GNU89/ASAN/UBSAN policy tests, then the source-order checker stopped at the two remaining scheduler assertions that still named the former function-local `reload_reset_pending` array. Production now uses the file-scope `watchdog_wireless_reload_reset_pending` shared with manual refresh.
- Updated those two assertions to the shared-state symbol; the checker now verifies the pending gate and reset against the same state written by `watchdog_update_wireless_cache()`. No production source changed in this correction.
## 2026-12-29 — Align watchdog source-order checker with shared retry decision

- Static review of the just-created shared pending-latch commit found one stale assertion in the inline watchdog workflow: the manual-refresh source check still searched for the previous `write_allows_cache_reset()` call after the source path had moved to `retry_pending_after_write()`.
- Updated only that source-order matcher. The assertion still verifies the sequence from the temporary marker write through checked readback, retry-latch decision, and cache publication.
## 2026-12-29 — Share failed manual reload-marker clears with scheduler cache reconciliation

- Found a remaining split-state bug after the timer-side pending latch was added: `watchdog_update_wireless_cache()` could fail both the NVRAM clear and its immediate readback, return with the old `svcStatus` cache, and leave the marker's committed state unknowable. Its pending latch was not shared with `watchdog_wireless_band_timecheck()`, so a later timer read of zero could miss the already-consumed marker and never invalidate stale radio/guest cache entries.
- Moved the per-band pending bit to shared watchdog state. A manual clear whose readback is nonzero or UNKNOWN now sets that latch before returning; the next scheduled pass retains it across read errors and consumes it only after a valid read, invalidating both caches even when the marker is already zero. A fresh manual snapshot after a confirmed clear resets the latch.
- Added a GNU89 policy regression for failed manual clear/readback followed by a later checked-zero scheduler read, and source-order checks proving that manual and scheduled paths use the same state. Production source and regression tests are included in one atomic commit.

---
## 2026-12-29 — Match AP-client reconnect command wrapper in lifecycle contract

- Exact-head Wireless regression #52651873009 passed the radio publication, guest schedule and 802.1X checks, then the AP-client reconnect contract failed at the source-order assertion searching for `doSystem("iwpriv")` inside `reconnect_apcli()`.
- The reconnect path intentionally centralizes iwpriv calls in `wireless_apcli_reconnect_command_status()` so it can capture `doSystem()` errno immediately and merge the result with prior command/wait failures. Updated both duplicate assertions to require that wrapper after the absent-interface gate; production source is unchanged.
## 2026-12-29 — Match AP-client interface errno restoration through lifecycle helper

- Exact-head Wireless regression #52651571662 passed the radio, guest-schedule and 802.1X checks, then failed at the inline assertion requiring a direct `errno = -interface_status` assignment. `reconnect_apcli()` intentionally restores the normalized interface cause through `rc_service_lifecycle_restore_errno(-interface_status)` before returning `interface_status`; updated the checker to assert that actual contract.
- The preceding helper-parser change was not the cause of this failure: the current `net_wifi.c` has one `reconnect_apcli()` definition signature. Restored the original local parser and kept this correction limited to the errno assertion.
## 2026-12-29 — Make AP-client wait merge assertion multiline-safe

- The next exact-head wireless run passed the re-enable matcher and reached the wait-status source-order assertion, which still searched for the entire helper invocation on one line. Production C formats the helper call across multiple lines; changed the assertion to anchor on the helper call prefix after the saved wait errno. The ordering check still requires wait merge before re-enable.
  
---

## 2026-12-29 — Fix AP-client re-enable source matcher escaping

- The corrected wireless CI block reached the new re-enable assertion, then failed because its Python literal searched for backslash-plus-`n` and backslash-plus-`t` text instead of actual source newlines and tabs. Replaced the brittle multi-line literal with a search for the unique `"ApCliEnable", 1` operation after the wait-status merge. The runtime ordering assertion remains unchanged.
  
---

## 2026-12-29 — Update wireless CI contract for errno-preserving AP-client reconnect

- Exact-head Wireless radio state regression #52650115450 reached the embedded AP-client reconnect source assertions after the wireless policy binary, CLI, config, bridge and guest-isolation checks had passed. It still required the old direct `doSystem()` / `wireless_radio_restart_status()` pattern and old wait-status merge.
- Updated the workflow contract to require the new errno-snapshotting command wrapper, all six platform-specific command call sites, first-error wait merge, and unconditional re-enable ordering. No firmware logic changed in this checker-only follow-up.
  
---

## 2026-12-29 — Keep AP-client command wrapper declarations explicit

- A source review immediately after the AP-client command errno patch found that extracting the reconnect body had retained the original function's return-type token ahead of the new helper and omitted the reconnect function's own explicit `int`. Corrected both declarations and added a source-contract check so the GNU89 cross-build fails at the checker boundary if either type is lost.
  
---

## 2026-12-29 — Preserve AP-client reconnect command and wait errno

- A follow-up source trace showed that `reconnect_apcli()` still passed raw `doSystem()` results through `wireless_radio_restart_status()`, which collapses both a system-call `-1/errno` failure and an encoded command failure to generic `-EIO`. The settling-wait branch likewise discarded its exact errno. The general `wireless_radio_command_error_status()` policy already had the correct mapping but was not connected to this caller.
- Added first-error command/wait merge policies with regressions, routed every AP-client `iwpriv` command through an errno-snapshotting wrapper, preserved disable/wait/re-enable attempts, and restored errno after diagnostics. The earlier helper-contract correction remains separate: `rc_service_start_first_negative_errno()` keeps its established raw `-1`-only semantics while the WAN caller uses `rc_service_start_first_failure_errno()`.
  
---

## 2026-12-29 — Separate normalized-error errno capture from raw -1 helper contract

- The first AP-client caller update passed its dedicated AP-client regression, but exact-SHA Process lifecycle testing exposed an existing compatibility contract: `rc_service_start_first_negative_errno()` is deliberately raw `-1/errno`-only because negative `-errno` results already carry their cause in the returned status. Its existing regression correctly rejected broadening that helper.
- Restored that established helper behavior and added a separate `rc_service_start_first_failure_errno()` for APIs that use either `-errno` or `-1/errno`. AP-client reconnect uses the new helper; tests exercise normalized errors, raw `-1`, positive-first precedence, stale errno and missing-errno fallback. Fixed the AP-client source checker to compare whitespace-normalized source and aligned the handoff's verification heading with the documentation contract.
  
---

## 2026-12-29 — Preserve AP-client reconnect negative errno at WAN startup boundary

- `reconnect_apcli()` can return normalized `-errno` from an AP-client interface probe or mode snapshot. `start_wan_internal()` previously aggregated that negative result without saving its cause before logging and continuing later WAN setup, so the final errno side channel could be stale.
- Extended `rc_service_start_first_negative_errno()` to preserve both `-errno` and raw `-1/errno` results, immediately capture the reconnect result before diagnostics, and added a regression for stale errno, first-failure precedence and the raw `-1` fallback. Added an AP-client caller-order contract assertion.
  
---

## 2026-12-29 — Match handoff contract section names and commit rule

- The corrected checkpoint wording passed its first required check but the next exact AI handoff run #52648000740 exposed further required literal markers: lowercase `one atomic main commit` and the canonical `Active task` / `Exact first action for the next GPT` headings. Updated the handoff without changing repository execution policy or product code.
  
---

## 2026-12-29 — Restore mandatory handoff accuracy checkpoint

- The exact-head AI handoff contract run #52647831336 rejected the refreshed handoff because it omitted the mandatory end-of-session accuracy checkpoint statement. Restored the contract-required checkpoint wording; no source/runtime behavior changed.
  
---

## 2026-12-29 — Align network-sysctl checker with saved-error abort publication

- The WAN route Actions run passed the updated VLAN/bridge abort contract and reached `check_network_sysctl_status.py`, where one remaining assertion still required the TCP SYN-cookie error publisher to be returned directly.
- The runtime now stores the publisher result, restores the first raw-sysctl errno only after remote-service error publication, and returns the stored status. Updated the checker to enforce this sequence; no firmware source changed in this follow-up.
  
---

## 2026-12-29 — Keep NDIS final-errno assertion anchored at the WAN return boundary

- The Process lifecycle run compiled and executed `service_start_status.c` successfully, then failed in `check_modem_wan_start_status.py`: it used the first occurrence of the WAN errno-restore statement. The SYN-cookie fail-closed branch now has an earlier, correctly scoped restore after its error-marker publication, so the old checker compared that branch against the later NDIS status publication.
- Changed the assertion to locate the final restore with `rindex`, retaining the required ordering after remote-service status publication and before the outer WAN return. This is a checker-only correction; the first-error runtime behavior is unchanged.
  
---

## 2026-12-29 — Align WAN VLAN source contract with errno-preserving abort

- The WAN route regression suite found that `check_wan_vlan_setup.py` still required the TCP SYN-cookie failure branch to return the error-marker helper directly. The source now stores the published status, restores the original raw-sysctl errno after marker publication, and then returns it.
- Updated the checker to enforce the new ordering and the guarded restoration rather than the obsolete direct-return shape. The exact-SHA WAN run for the initial caller fix failed only at this stale assertion; its preceding policy compilation and WAN tests passed. The next exact-SHA run will validate the corrected checker and the errno-policy follow-up.
  
---

## 2026-12-29 — Preserve the first errno across independent sysctl writes

- The WAN startup caller can only snapshot errno after `set_igmp_mld_version()` / `set_tcp_syncookies()` returns, but those helpers attempt multiple independent sysctl writes and preserve only the first status. A later failed write could overwrite errno from the first raw `-1`, so caller-side capture alone was insufficient.
- `rc_network_sysctl_apply()` now clears stale errno for each callback and restores the errno paired with the first `-1` after all independent writes have been attempted. A missing errno becomes `EIO`; a prior positive status remains authoritative. Added regression coverage and source-checker assertions.
- Exact-SHA WAN route CI is running for the preceding caller-side capture commit; this follow-up will trigger the same suite against the policy change.
  
---

## 2026-12-29 — Preserve the first errno from WAN startup sysctls

- `set_tcp_syncookies()`, `set_nf_conntrack()`, and `set_igmp_mld_version()` can propagate raw `-1` failures from low-level sysctl writers. WAN startup previously folded those statuses into its aggregate only after logging, so a diagnostic or later operation could overwrite the initiating errno before the final status was returned.
- Clear stale errno before each operation and snapshot its first negative errno immediately on return. The mandatory SYN-cookie abort path now restores that saved errno after error-state publication. Added a focused regression and source-order assertions; exact-SHA CI validation follows the atomic commit.
- No hardware/device test was available through the repository connector.
  
---

## 2026-12-29 — Align Optware workflow contracts with checked mount inventory

- The exact-main USB storage run `#52641826903` passed the earlier automount assertion but failed in the embedded source-contract test at its stale `mountpoint -q /opt` token lookup.
- `opt-start.sh`, `opt-umount.sh`, and the internal MTD branch of `opt-mount.sh` already use the shared complete-`/proc/mounts` reader under the Optware lifecycle lock. The source checks now assert that lock ordering, the explicit mounted/absent split, unmounted host-link recovery, and checked service-hook ordering instead of requiring the removed boolean mount probe.
- Verified the updated contract against the current three shell sources before committing. The rerun result for this correction is pending.

---

## 2026-12-29 — Align storage workflow's mount-inventory assertion with expanded regression

- The USB storage hotplug workflow's full caller-graph check still expected the old test success message `Automount mount ownership inventory rejects unterminated rows: PASS`.
- The automount regression had already been expanded to cover malformed six-field metadata, genuine blank rows and unterminated snapshots, and its success message changed to `Automount mount ownership rejects malformed, blank and unterminated rows: PASS`. Updated the embedded workflow assertion to match the actual test contract; no production script behavior changed.
- The exact-main USB storage run `#52641007660` failed at this stale message assertion after the preceding storage test steps. The source/test parser fix remains in place; rerun the storage workflow on this checker-only correction.

---

## 2026-12-29 — Reject blank rows in the automount swap inventory

- The automount `automount_swap_status()` parser also skipped zero-field rows in `/proc/swaps`. On a malformed snapshot, this could leave an unrelated valid row intact while treating the target swap device as absent and allowing `swapon`.
- Blank rows now make the full inventory UNKNOWN, matching the disk spindown swap parser. Added a regression with a required header, blank row, and unrelated valid device, and pinned the contract in the storage source checker.

---

## 2026-12-29 — Preserve the original automount inventory terminator

- The first BusyBox 1.24.2 run after strict whole-table validation failed its first valid-owner test: `mount_from_device` returned UNKNOWN (3) for a normal six-field row ending in one newline. The captured inventory already preserved its original final newline via a sentinel, but the parser then used `printf '%s\\n'`, appending a second newline and synthesizing a blank AWK record.
- Changed the parser pipe to `printf '%s'` so AWK consumes the exact captured bytes, retained blank-row rejection for genuinely empty records, added a dedicated double-newline regression, and made the source checker enforce that no newline is appended after command substitution.

---

## 2026-12-29 — Treat blank /proc/swaps rows as an incomplete disk-use inventory

- `spindown_swap_status()` validated the required header and each nonempty five-column row, but skipped blank rows. A malformed or interrupted swap snapshot containing a blank record could therefore still be accepted as a complete inventory and authorize disk spindown.
- Blank rows now set the parser's UNKNOWN flag. Added a regression for an otherwise valid header followed by a blank row and a static assertion in the storage checker. A normal header-only `/proc/swaps` inventory remains valid when there are no active swap devices.

---

## 2026-12-29 — Reject malformed records in the disk spindown mount inventory

- `spindown_mount_status()` used a six-field count to reject truncated/extra-column rows, but did not validate the four text fields or numeric dump/pass fields. A malformed six-column record on an unrelated mount could be accepted as part of a complete snapshot and allow `hdparm` to stop a disk.
- The parser now rejects blank rows, missing mount fields, and nonnumeric dump/pass metadata as UNKNOWN. Regressions cover malformed dump/pass columns on unrelated mounts and a blank row; the storage source checker locks the same validation to the test.

---

## 2026-12-29 — Reject malformed six-column automount inventory rows

- The USB automount `mount_from_device()` parser rejected truncated and extra-column rows, but accepted malformed six-column records because it validated only `NF == 6`. Invalid dump/pass metadata on an unrelated mount row could therefore be ignored while the parser returned `owned` or `absent` for the requested mountpoint.
- Tightened the whole-snapshot parser to require nonempty source, mountpoint, filesystem and options fields plus numeric dump/pass columns; blank rows now also invalidate the inventory. UNKNOWN continues to map to status 3, never to mount ownership or absence.
- Added regression cases where a valid matching mount row coexists with an unrelated malformed dump/pass record, and extended `scripts/check_storage_safe_remove.py` to enforce the full parser contract.

---

## 2026-12-29 — Wire shutdown MTD persistence fail-closed regression into Process CI

- Reviewed `shutdown_router()`, the reboot/halt/power-off policy helper, RWFS UBI teardown, LAN stop postconditions, and the existing storage-eject status path. The production MTD gate already requires verified service/LAN/WAN/logger/auth/radio/Optware/RWFS/eject/custom-hook completion; power-off cannot pass the helper with zero-initialized stop statuses.
- Found a validation gap: `storage_persistence_policy.c` covered reboot, halt, power-off, and every individual stop-status failure, but the owning Process workflow did not compile/run it or trigger on its header/test paths.
- Added the GNU89/Werror/ASan/UBSan policy regression to both push and pull-request Process runs, added both paths to both filters, and extended the Process source checker to lock the helper matrix, complete shutdown MTD gate, and test/workflow wiring together.
- No firmware C source change was required; this closes the regression-integration gap, not a newly discovered runtime defect. Exact-head Actions are pending after commit; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-29 — Validate every field in the Optware mount inventory

- The shared `optware_lifecycle_mount_state()` parser previously accepted any six-field row as structurally valid as long as its mountpoint field was nonempty. Unlike the exact-owner matcher beside it, it did not validate the device, filesystem type, options, or numeric dump/pass columns. A malformed six-field unrelated row could therefore still yield a false `absent` result.
- Tightened the complete-inventory predicate to require all six fields and numeric dump/pass values. Expanded the shell regression with malformed six-field dump/pass records and extended the source checker to keep those validations coupled to the tests.

---

## 2026-12-29 — Require verified /opt mount state before startup and bind setup

- The same lossy `mountpoint -q /opt` check remained in `opt-start.sh` and `opt-mount.sh`. The former silently treated inventory errors as “not mounted” and returned success without starting services; the latter could attempt another bind mount when it could not prove that `/opt` was absent.
- Both callers now use the existing tri-state `optware_lifecycle_mount_state()`: `opt-start.sh` starts hooks only for an explicit `mounted` result; `opt-mount.sh` skips an already-mounted target and creates a bind mount only for explicit `absent`. Unreadable, malformed, duplicate, or unexpected results fail closed, preserving the lifecycle lock cleanup path.
- Extended `scripts/check_optware_lifecycle_lock.py` to enforce both caller gates. The existing shell regression covers mounted, absent, empty, malformed, duplicate, and unreadable mount inventories.

---

## 2026-12-29 — Keep UNKNOWN /opt mount inventory from authorizing teardown

- The Optware teardown dispatcher used `if ! mountpoint -q /opt` to select its already-unmounted recovery path. That collapses every nonzero result—including a missing/failing applet or an unreadable mount inventory—into “not mounted”, even though the same lifecycle library already provides a tested tri-state `optware_lifecycle_mount_state()`.
- Changed `trunk/user/optware/opt-umount.sh` to use the complete `/proc/mounts` inventory. Only an explicit `absent` state may run interrupted host-link recovery; `mounted` proceeds to exact device/mountpoint ownership verification; unreadable, malformed, duplicate, or unexpected states now abort teardown and preserve storage.
- Extended `scripts/check_optware_lifecycle_lock.py` to lock this tri-state integration in place. Existing `optware_lifecycle_lock.sh` regression already covers mounted, absent, empty, malformed, duplicate, and unreadable inventories.

---

## 2026-12-29 — Repair Process lifecycle checker drift and verify the exact validation matrix

- Fixed the TPROXY source-order checker normalization mismatch in `scripts/check_process_lifecycle_integration.py` (`a077b8ad77e25c1d400b69e934ae400259cdc71f`): the compact prefix and full body now both remove whitespace, so the compared offsets describe the same string.
- Updated the LAN/boot startup section of `.github/workflows/process-lifecycle-regression.yml` (`6eb4d41db5bb73dc63ad29b37880c28b3a01089e`) to match the current verified TPROXY load path: `module_smart_load_verified("xt_TPROXY", NULL)`, immediate errno capture, and `rc_service_start_status_with_errno()`. The previous embedded check still expected the retired `system("modprobe xt_TPROXY")` call and over-counted shell-command status conversions.
- Exact-main Process lifecycle regression #52637477854 completed SUCCESS; all other push-triggered workflows attached to `6eb4d41` also completed SUCCESS.
- Firmware source validation remains anchored at `5332908561765145c21e16b046a56da310aad905`; its exact-source descendant `b95424f` passed module-load preflight #52635633039, XY-C1 Build/TRX/artifact upload #52635633261, and both DBDC build/TRX/artifact jobs #52635633041. No firmware C source changed in the three later checker/documentation commits.
- A caller-backed scan of `init_router()` and `shutdown_router()` did not establish an additional source defect; the next distinct review is the shutdown/storage-persistence gate listed in `SESSION_HANDOFF.md`. Physical L4 remains unverified.

---

## 2026-12-30 — Match TPROXY boot checker to verified module loader

- Exact-main Process inventory/lifecycle run `#52636727342` reached the LAN startup integration step and failed because the workflow still required `system("modprobe xt_TPROXY")` inside `start_services_once()`.
- The actual source uses `module_smart_load_verified("xt_TPROXY", NULL)`, captures its errno, and merges it with `rc_service_start_status_with_errno()`; the old checker also over-counted `rc_service_system_command_status()` calls after this safer loader replaced the shell command.
- Updated the regression to require the verified loader, errno capture and status aggregation, while retaining explicit checks for the two remaining iappd system commands. No firmware C source changed.

---

## 2026-12-30 — Compare TPROXY ordering offsets using whitespace-free normalization

- The exact-main Process inventory/lifecycle regression run `#52635992516` failed at the TPROXY aggregate-order assertion after all preceding checks passed.
- `iappd_boot_compact` removes all whitespace with `"".join(...split())`, but the compact-prefix offset had been counted with `" ".join(...split())`. That offset measured a different string, so it could exceed the actual compact aggregate position even though the source order is correct.
- Use the same whitespace-free normalization for both strings. This changes only the checker; rerun the exact-SHA Process lifecycle workflow to verify the correction.

---

## 2026-12-29 — Compare TPROXY source offsets in the same normalized string

- The Process Inventory/Lifecycle run `#52635299007` reached the IAPP/TPROXY integration checker after the process-inventory, bounded-wait and other lifecycle checks passed. It failed because the checker compared an offset from whitespace-compacted source against an offset from the unmodified source; the TPROXY aggregate itself was correctly ordered after its log call.
- Now computes the log-call end offset from the same compacted prefix before comparing it with the compacted aggregate position. This repairs the test contract rather than changing production code.
- Exact-head process-lifecycle Actions must pass on the resulting SHA. The b954 XY-C1 and DBDC firmware builds are separate and remain in progress.

---

## 2026-12-29 — Trigger module preflight when its boot checker changes

- The dedicated RC hardware module-load workflow checked the verified loader and its regression, but its push/pull-request path filters omitted `scripts/check_rc_boot_module_loads.py`. A checker-only correction could therefore bypass the workflow that owns that contract.
- Added the checker script to both event filters. The XY-C1 and Wireless DBDC workflows already watch this checker; this closes the dedicated host-regression trigger gap as well.
- No firmware source changed. The dedicated module-preflight workflow must be inspected on the resulting exact SHA.

---

## 2026-12-29 — Refresh XY-C1 boot checker for guarded module-probe errors

- The XY-C1 exact-head run on `dd60723d` built no firmware: it failed in `scripts/check_rc_boot_module_loads.py`, which still asserted the removed `return -loaded;` implementation. The updated shared loader now routes negative probe values through `rc_module_probe_error_errno()`.
- Updated the checker to require both use of the guarded helper and its explicit `INT_MIN` to `EIO` mapping. Combined with the preceding modem/WAN checker fix, the module policy source contract is now consistent across the dedicated regression, firewall and firmware checks.
- The DBDC cross-build on `dd60723d` was still active at last poll; XY-C1 must be rerun on a SHA containing this checker correction.

---

## 2026-12-29 — Refresh module-probe contracts after INT_MIN hardening

- Exact-head module regression failed at the source-contract check because it required a standalone `return EIO` statement, but the correct helper uses a conditional return expression. Firewall Startup Stability and Process Lifecycle Regression also exposed an older modem/WAN contract that still required `return -loaded;`.
- Updated both checkers to assert the actual guarded conversion `probe_status == INT_MIN ? EIO : -probe_status` and to require load-policy callsites to use the helper. The underlying GNU89/ASan/UBSan regression binaries and the main service-status regression had already passed; these were stale source assertions, not C test failures.
- New exact-head Actions runs will verify the checker corrections; earlier failures remain recorded as failures on their original commits.

---

## 2026-12-29 — Update module policy checker for guarded errno conversion

- The new INT_MIN safety helper correctly replaced the direct `-loaded` conversions in both load and unload paths, but the module-policy workflow still asserted the old loader line. Updated the workflow contract to require the guarded conversion helper.
- This keeps the source-level test aligned with the new four-path regression coverage. No firmware source changed in this checker correction.

---

## 2026-12-29 — Keep DBDC build triggers aligned with the module-probe policy

- The INT_MIN module-probe hardening touches the shared RC wireless module policy header and regression source. XY-C1 already watches both paths, but DBDC watched only the boot-module checker, so a future policy-only change could skip the DBDC build.
- Added the policy header and its regression test to both DBDC push and pull-request path filters. XY-C1 also watches the DBDC workflow definition, so these related workflow changes keep both target gates scheduled from the same commit SHA.
- CI trigger-only update; it does not change firmware code.

---

## 2026-12-29 — Guard module-probe errno conversion against INT_MIN

- Both verified module load and unload policies converted any negative probe result with `-loaded`. A callback returning `INT_MIN` (outside the valid negative-errno range) triggers signed integer overflow, rather than failing closed. The adjacent watchdog module policy already guards this exact boundary.
- Added a shared conversion helper mapping `INT_MIN` to `EIO` and retaining normal negative-errno translation. Added initial and postcondition regression cases for load and unload, and updated the workflow source contract to require all four conversions to use the guarded helper.
- Host regression uses GNU89 with ASan/UBSan; target firmware gates are checked separately for the resulting exact SHA.

---

## 2026-12-29 — Correct regex escaping in the refreshed IAPP/TPROXY checker

- A review of the newly committed source checker found that JavaScript patch-string escaping had doubled the Python raw-regex backslashes. This would have made the updated process-lifecycle check fail to match valid comma/whitespace-separated C arguments.
- Reduced the regex escapes to their intended single-backslash form before accepting the checker change. The production sources are unchanged; exact-head Actions remain the executable verification.

---

## 2026-12-29 — Refresh IAPP/TPROXY lifecycle integration contract

- The exact-head process-lifecycle workflow on 0a947e259d4b failed in `scripts/check_process_lifecycle_integration.py`, not in C compilation or runtime tests. Its source checker still expected the TPROXY step to execute `system("modprobe xt_TPROXY")` and carry a wait status.
- The implementation now uses `module_smart_load_verified("xt_TPROXY", NULL)`, captures the errno from the verified probe, logs the load/postcondition failure and aggregates the first start error with `rc_service_start_status_with_errno()`. Updated the checker to assert the verified-loader ordering and errno-aware aggregation while retaining the system-command checks for the IAPP restart and post-start test.
- No production C code changed in this correction. The process-lifecycle workflow must pass on the new commit; XY-C1/DBDC firmware runs on 0a947e2 remain separate source-SHA validation.

---

## 2026-12-29 — Run both target firmware gates when boot-module checker changes

- The XY-C1 workflow already includes `scripts/check_rc_boot_module_loads.py` in its push paths. The Wireless DBDC workflow did not, so a checker-only update could leave DBDC artifacts on an earlier commit even though the boot-module validation contract changed.
- Added the checker to both DBDC push and pull-request path filters, and made the XY-C1 gate trigger when the DBDC workflow definition changes. This keeps the two target firmware validation gates aligned on the same source SHA when the checker/path contract is updated.
- This is CI trigger wiring only; firmware build evidence must still be read from the resulting exact-head runs.

---

## 2026-12-29 — Fix boot-module checker errno assertion escaping

- Corrected the Python source-contract literal so it compares against the actual newline/tab sequence inside the verified-loader wrapper instead of a literal backslash sequence.
- No production code changed. Exact-head XY-C1 validation will exercise the corrected checker.

---

## 2026-12-29 — Align XY-C1 boot-module checker with shared verified loader

- The exact-head XY-C1 run for 43ae1c6c failed at `scripts/check_rc_boot_module_loads.py`, before firmware compilation. Its first assertion still expected the old inline `rc_module_load_verified(...)` in `rc.c`; the implementation had already moved that adapter to `common_ex.c` and routes both boot and wireless callers through `module_smart_load_verified()`.
- Updated the checker to follow the actual shared loader boundary, prototype and errno propagation; it now verifies hyphen-to-underscore normalization is applied to module-presence, refcount and parameter sysfs path builders, while preserving checks for checked boot-module callsites and result aggregation.
- The firmware build did not run on 43ae1c6c because the host contract step failed. A new exact-head XY-C1 action is required; L3 is still not verified.

---

## 2026-12-29 — Correct C null-character literals in module-name regression

- The first exact-head module workflow exposed an over-escaped '\\0' in the new normalizer and its invalid-input assertions; GNU89 -Werror correctly rejected these as multi-character constants before tests ran.
- Corrected all six literals to the C null-character '\0' form. This is a compile-only regression fix; normalization semantics are unchanged. Re-running the exact-SHA module, firmware and source contracts.

---

## 2026-12-29 — Normalize modprobe aliases before sysfs module probes

- Found production callers loading "sdhci-pltfm" and "mt7621-sd". modprobe accepts hyphen/underscore aliases, while the kernel exposes the canonical underscore spelling below /sys/module. The verified loader previously probed the literal hyphenated path and could report EIO even after a successful load.
- Added a bounded, validated module-name normalizer and applied it to module-presence, module-refcount and parameter sysfs paths. The modprobe argument remains unchanged. Added GNU89 regression cases for both real hyphenated boot modules, underscore preservation, invalid input and output truncation; the workflow source contract enforces use by all sysfs path builders.
- Exact-head RC module regression and XY-C1 firmware Actions are required for validation; no runtime hardware claim is made.

---

## 2026-12-29 — Verify halt-time hardware NAT module unload postconditions

- The halt-only hardware NAT teardown previously called the legacy boolean unload helper and discarded its result. That helper treated unreadable module refcounts like absence, so PID 1 could not distinguish an already-absent module from an unverified unload or a still-loaded module.
- Routed the halt call through the shared tri-state rc_module_unload_verified() policy and the sysfs loaded-state probe. The wrapper preserves the first precise status in errno; shutdown logs an unverified result but continues the halt path. The legacy helper remains available for compatibility.
- Extended the module-load workflow source contract to require wrapper wiring, errno propagation and the actual halt callsite, and to assert the existing busy/pre/post-probe-error regression cases. Exact-head module Actions are the validation gate; no firmware build or hardware test is claimed.

---

## 2026-12-29 — Gate WAN side effects and LED refreshes on current PHY samples

- Confirmed that `detect_link` could reuse a previously known WAN link value after a later PHY read failed. Product commits `3bb0fd4a4b46877d06f03e62180bcea23ba2750e`, `caf9f0c2e302ea8bcae814592942ce123b6e65ed`, `a0a45a6ed4367548714816d348bd6307cdf28a8e` and `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` now gate WAN callbacks, AP aggregation, WAN-dependent LAN LEDs, and SIGHUP LED refreshes; AP/router mode changes force a new sample. Regressions cover stale-cache failures and LED mode gating.
- Exact fb detect-link #52628349328 PASS. HTTPD #52628349146, USB storage #52628349236, NVRAM #52628349230, process inventory #52628349148, WAN IPv4 #52628349225 and AP/router #52628349235 PASS. RC LED checker had a stale signature/test-file reference on fb (#52628349201); updated the workflow and verified RC LED #52628951769 PASS on a603. Exact a603 workflow-size #52628951729, AI handoff #52628951876 and HTTPD #52628951813 PASS.
- Product SHA fb XY-C1 #52628349185 and Wireless DBDC #52628349283 were still running at checkpoint. L3 remains PENDING until same-SHA XY-C1 build, TRX verification and artifact upload pass; hardware L4 NOT VERIFIED.

---
## 2026-12-29 — Restore the required handoff exhaustion checkpoint phrase

- Exact main push SHA `e7f48830f7fba7719a38a0a834015688176f772b` AI handoff run #52625113051 failed after passing the roadmap-size limit: `SESSION_HANDOFF.md` lacked the exact required `Before context exhaustion` phrase checked by `scripts/check_ai_handoff_docs.py`. This was a documentation-contract assertion, not a product-code/test failure.
- Restored the required execution wording in the live handoff opening paragraph and recorded the exact e7 failure. No product source, tests, firmware inputs or runtime behavior changed. Exact-head AI handoff validation for THIS COMMIT: PENDING; the seven other e7 push workflows passed.

---
## 2026-12-29 — Repair handoff documentation size regression

- Exact docs SHA `f16ad7e169515a28581093591fa07c23b4a0c826` AI handoff run #52624523005 failed at `scripts/check_ai_handoff_docs.py`: `REFACTOR_ROADMAP.md` was 132,556 bytes, above the 131,072-byte hard limit. This was a documentation-size regression, not a code/test failure. The other seven exact-head workflows (MiniUPnP SSDP/select/UDP/NFQUEUE/options, 802.1x and network/lease) passed.
- Compacted three completed historical roadmap summaries while preserving their product SHA, regression and firmware evidence. No routine snapshot archive was created; no product source or tests changed. The new exact-head AI handoff result is required before closing this repair.

---

## 2026-12-29 — Exact XY-C1 L3 build and current-main Actions verified

- Current product tree SHA `f136062044c0036fb9c47c73511f474293c11923` passed XY-C1 run #52621553025: Build XY-C1, TRX verification and artifact upload all succeeded. Artifact #18187921158 is `XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923`, 13,070,264 bytes, not expired, digest `sha256:eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`.
- The product tree contains the IPv6 snapshot-before-global-flush correction and the storage whole-device restore correction. Current main `870824e58fc564b4aa91f738094b1a521f78154f` differs from f136 only in `SESSION_HANDOFF.md`, `dev_log.md`, and the wireless source checker; no product C/source changed after the successful firmware build.
- Exact 870 main push Actions 10/10 PASS: Wireless #52622285280, AI handoff #52622285358, HTTPD #52622285331, 802.1x #52622285371, MiniUPnP network/lease #52622285334, UDP #52622285336, select #52622285270, SSDP #52622285379, NFQUEUE #52622285475, and options #52622285496. L3 build/TRX/artifact is verified for this unchanged product tree; physical-router L4 remains NOT VERIFIED.
- Read-only audit of the remaining detect_internet signal dispatch and WAN pause notifier found no demonstrable defect; no speculative source change was made.

---

## 2026-12-30 — Align APCLI raw errno regression source markers

- Exact SHA `050c51a4a977fb3ca46193f01d50e134429e8314` Wireless #52622023073 passed MLME ordering and APCLI cleanup aggregate checks, then failed at `scripts/check_wireless_radio_control_error.py:513`. The checker expected positive equality expressions for `wireless_apcli_cleanup_interface_operation_status()` cases; the C regression intentionally places the negated expected-result comparisons inside its failure predicate: `(-1,EACCES) != -EACCES`, `(-1,ENODEV) != 0`, and `(-1,0) != -EIO`. Corrected the three source markers; no runtime or test logic changed.
- Exact 050 PASS: AI handoff #52622023401, 802.1x #52622023142, MiniUPnP options #52622023244, NFQUEUE #52622023203, network/lease #52622023155, select #52622023033, UDP #52622023099 and SSDP #52622023079. HTTPD #52622023100 was still running. Wireless needs exact-head rerun.

---

## 2026-12-30 — Correct APCLI errno regression checker polarity

- Exact SHA `282160acfd4dc479bd9ab57d2bfcbd41c06641c1` Wireless #52621697549 passed the updated MLME publish/failure-order contract, then failed at `scripts/check_wireless_radio_control_error.py:490`. The checker expected `==` fragments for `wireless_radio_startup_result_with_status(0,-ENODEV)` and `wireless_radio_startup_failure_errno(0,-ENODEV)`, but the actual C test intentionally writes these as `!=` conditions whose truth indicates regression failure. Corrected the checker to match the source exactly; production and test logic unchanged.
- Exact 282 PASS: AI handoff #52621697484, HTTPD #52621697384, 802.1x #52621697591 and MiniUPnP network/lease #52621697634, options #52621697577, UDP #52621697558, NFQUEUE #52621697575, select #52621697554 and SSDP #52621697494.

---

## 2026-12-30 — Generalize wireless MLME early-failure source contract

- Exact SHA `1efab18b1a7653d3b5c9deb150de0db216fe81f3` Wireless #52621209990 passed the guest/M2U and AP/802.1X checks, then failed in `scripts/check_wireless_radio_control_error.py` line 369. The checker expected the 2.4-GHz compact direct-return spelling for both bands, but the 5-GHz production function has a braced failure block returning `wireless_radio_startup_result_with_status(all_started, cleanup_status)`. Updated the contract to assert common behavior—sticky MLME status publication, failure gate, early return before main-AP bring-up—without requiring identical formatting/cleanup handling. No production C or test source changed.
- Concurrent f136062 checker updates align XY-C1/WAN-route snapshot-before-flush contracts; those exact-head Actions were queued/in progress and remain to be verified.

## 2026-12-29 — Fix PID 1 AliyunDrive compact-source matcher

- Exact SHA `65d843cdaa8de41fa5077ebb4a0259dabd5f4bdf` PID 1 run #52675662753 failed in the new source assertion at embedded Python line 580 with `ValueError: substring not found`. The checker compacts the C function using `"".join(start_body.split())`, which removes whitespace inside quoted service-name literals as well as formatting; the expected selector and protected-listener strings incorrectly retained the space in `AliyunDrive WebDAV`.
- Corrected both expected compact strings to `AliyunDriveWebDAV`. Verified locally against the fetched production `start_aldriver()` body that selector → config rejection → disabled gate → protected-listener check → errno clear → captured eval → errno normalization occurs in order.
- Workflow/checker-only correction; no production C changed. The preceding PID 1 queue compile/runtime regressions all passed; failure was isolated to the final source-contract step. Process inventory/fail-closed run #52675333538 (job `163016295547`) remained IN_PROGRESS at last inspection. New exact-head Actions are required; no local firmware build or hardware validation is claimed.

---

## 2026-12-29 — Align PID 1 AliyunDrive launcher source contract

- PID 1 notification-queue run #52674980875 on SHA `5e4c51598958786cc0ee8a88893ff14845615a64` failed its final embedded Python contract: the generic service-launcher branch expected `return eval(...)` from `start_aldriver()`. Production correctly captures eval and maps the child wait status through `rc_service_eval_failure_errno()`.
- Added a dedicated AliyunDrive branch asserting selector/config read → disabled gate → protected-listener check → errno clear → captured eval → shared eval-status normalization. Other service launchers retain their existing direct-return contract.
- On exact SHA `05e23c53013a4c570e44fd7758fb8d1bfe56c5b0`, AliyunDrive lifecycle #52675333592, HTTPD #52675333513, AI handoff #52675333567, Service ESRCH #52675333638, and the listed MiniUPnP/802.1x checks passed. Process inventory/fail-closed #52675333538 was in progress at last inspection.
- This is a workflow-contract-only correction. No production source changed; a fresh exact-head notification-queue run must verify it.

---

## 2026-12-29 — Align LLTD and AliyunDrive launcher status contracts

- Exact SHA `5e4c51598958786cc0ee8a88893ff14845615a64` AliyunDrive lifecycle #52674980835 failed at its final source/RC checker because the script still required raw `return eval(...,"start")`. The source correctly normalizes the captured eval result; the contract now requires errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Corrected the Process lifecycle LLTD tuple: `start_lltd_unlocked()` is a selector/config wrapper; `start_lltd_enabled_unlocked()` contains the actual `eval("/bin/lld2d")` and its eval-status errno normalizer.
- On the 5e exact SHA, Process inventory/fail-closed #52674980785 was `in_progress` and Process inventory #52674980734 was `queued`; neither is claimed as PASS. New exact-head Actions are required.
- No production C source changed in this checker correction. No local binary or firmware build is claimed.

---

## 2026-12-29 — Normalize AliyunDrive WebDAV launch eval status

- `firmware_update_start_aldriver()` converts a positive `start_aldriver()` result to `errno` when the callee has not set errno. The prior implementation returned raw `eval()` wait status, so child exit 17 could become errno 17 (EEXIST).
- `start_aldriver()` now clears errno immediately before launch, captures the eval status, and returns `rc_service_eval_failure_errno(start_status, errno)`; enable-mode and protected-listener gates are unchanged.
- Extended `check_process_lifecycle_integration.py` to assert the source order. Existing shared `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits mapping to EIO and captured ENOENT.
- Commit `4fd4a27435fbb92864d94d50523f16cea97a2d02` WAN DHCP callback #52674480234, MiniUPnP NFQUEUE #52674480248 and 802.1x #52674480264 are PASS; Process inventory/fail-closed #52674480278 remained IN_PROGRESS when inspected. New exact-head Actions required.

---

## 2026-12-29 — Align ZCIP and rstats launch source contracts

- Exact SHA `3705372561034da3193b75244f2f54299ea5edc2` WAN DHCP callback #52674132662 failed at the inline source contract that still required raw eval returns from `start_zcip_viptv()` and `start_zcip_wan()`. Those wrappers were already normalized in `99fa0be5000cb87707c7cb98efd21464242c88b9`; updated the workflow to verify errno clear → captured eval → `rc_service_eval_failure_errno()`.
- Process inventory/fail-closed #52674132644 was still running when inspected. Its source checker tuple searched for `eval("/sbin/rstats")` in `start_rstats_unlocked()`, which is only a wrapper; the actual eval resides in `start_rstats_enabled_unlocked()` and uses `rc_service_eval_failure_errno()`. Corrected the checked function boundary; no production source changes in this slice.
- Exact SHA 370 WAN route #52674132676, AI handoff #52674132705, and WAN teardown #52674132785 were PASS. Process and DHCP regressions require new exact-SHA runs to verify the two stale matcher corrections.

---

## 2026-12-29 — Normalize detached IPTV and PPPoE launcher statuses

- Caller audit found raw eval child-exit statuses from msd_lite/udpxy, XUPnP, IGMP proxy and PPPoE relay launchers flowed into detached-daemon confirmation helpers. Those helpers preserve a failed launcher status; callers use errno-style positive codes, so child exit 17 could be reported as EEXIST instead of EIO.
- Normalized eval results at each launch boundary with `rc_service_eval_failure_errno()`. XUPnP's alternate `system("/usr/bin/xupnpd &")` path now uses `rc_service_system_command_status()` rather than returning the shell wait status as an errno.
- Extended `check_process_lifecycle_integration.py` to assert normalize-before-confirm ordering for both IPTV proxy variants, IGMP proxy, both XUPnP launch branches, and PPPoE relay. Existing `service_start_status.c` regressions cover positive eval/system wait statuses and captured syscall errno.
- The preceding detect_wan checker correction `8249eecbbf90d4c0f2203452909e4f0d96002846` had nine exact-SHA Actions queued/in-progress at last inspection. No new local test binary or firmware build is claimed.

---

## 2026-12-29 — Align detect_wan launcher source-contract regression

- Exact-head WAN route run #52673442852 for `99fa0be5000cb87707c7cb98efd21464242c88b9` failed at `scripts/check_wan_detect_wan_status.py`. The source checker still required the removed `launch_errno > 0 ? launch_errno : EIO` conditional, but the production implementation now correctly calls `rc_service_eval_failure_errno(launch_status, launch_errno)` and assigns the normalized result to `startup_status`.
- Updated the regression assertion to require the eval-specific normalizer and returned startup status. No production source changed in this checker-only correction.
- Process lifecycle #52673443108 and AI handoff #52673442926 passed; XY-C1 #52673442826 remained in progress at the last query. The new SHA needs its own exact-head Actions.

---

## 2026-12-29 — Normalize detect_wan and ZCIP eval launch statuses

- Audit of remaining `net_wan.c` eval sites found `start_detect_wan_with_readiness()` recorded EIO in `startup_errno` but still returned the raw positive eval child status via `startup_status`; callers later interpret positive statuses as errno-style failures.
- `start_zcip_wan()` and `start_zcip_viptv()` also directly returned positive eval wait statuses through WAN and IPTV start callers. All three entry points now clear errno, capture eval, and normalize via `rc_service_eval_failure_errno()` before returning.
- `check_modem_wan_start_status.py` now asserts detect_wan capture/normalization and errno reset → eval → normalization for both ZCIP wrappers. Existing `service_start_status.c::test_eval_child_exit_status_is_not_errno` covers positive child exits and captured errno; no local binary was built.
- Earlier WAN teardown/up hook corrections are in `550955f0aec6fd1d4c466b349388ba7ebf50d1cc` and `6f85d0036c99d3467c1026d83066133a929a9f84`. Exact-SHA Actions for this new commit are required.

---

## 2026-12-29 — Normalize WAN-up optional hook eval statuses

- The startup mirror of the teardown defect was confirmed by tracing `wan_up_internal_with_route_status()` into `start_wan_internal()`: post-up and PPPoE-MWAN `detect.sh` hook positive `eval()` statuses flowed into `wan_start_status`, then downstream errno normalization could misreport child exit 17 as errno 17.
- Added errno reset / eval-specific normalization before startup status aggregation for both optional hooks. Extended `check_modem_wan_start_status.py` to enforce the reset → eval → `rc_service_eval_failure_errno()` ordering. The existing shared helper regression covers positive exit-code and captured-errno mappings.
- New source/checker SHA needs exact-head Actions; the preceding WAN-down slice is in commit `550955f0aec6fd1d4c466b349388ba7ebf50d1cc`. Process lifecycle's prior stale launcher matcher was corrected in `7dfebbed884da9d3b56ad77e9ce269d64905e92d`.

---

## 2026-12-29 — Align telnetd launcher integration contract

- Exact-head Process inventory/lifecycle Action #52672196957 failed at `scripts/check_process_lifecycle_integration.py:5132`. Its assertion searched for `rc_service_start_failure_errno()` after `eval("telnetd")`, but production correctly normalized the eval return through `rc_service_eval_failure_errno()`; the generic start helper belongs to later readiness waits.
- Corrected the checker to require the eval-specific normalizer at the launch site. This changes only the test contract; source behavior is unchanged. Exact-head Process lifecycle Actions must confirm the correction.

---

## 2026-12-29 — Normalize WAN-down optional hook eval statuses

- Caller trace confirmed two raw `eval()` calls in `wan_down_internal()` (custom post-WAN down hook and PPPoE-MWAN `detect.sh`) flow into status aggregation; `stop_wan_locked()` passes the returned positive status to `wan_teardown_first_error_errno()`, which treats positive values as errno. A normal child exit 17 can be surfaced incorrectly as errno 17.
- Added errno reset and `rc_service_eval_failure_errno()` normalization around both hooks before aggregation. Extended `wan_teardown_policy.c` for child-exit→EIO, captured ENOENT and first-error precedence; `check_modem_wan_start_status.py` now enforces both source-order contracts.
- Prior route-cache workflow matcher correction `d21f4499900331c451306df900aaec0e9a7f916a` triggered WAN run #52672564172, which was QUEUED at the last query. This new source/test/checker SHA requires its own exact-head Actions.

---

## 2026-12-29 — Align WAN route-cache workflow contract

- Exact-head WAN route Action #52672196702 failed at “Verify route result propagation and cleanup ordering”, embedded Python line 371: `.github/workflows/wan-route-status.yml` still asserted the obsolete raw `return eval("ip", "route", "flush", "cache")` source shape. The new production helper had correctly captured eval and normalized its status; this is a stale source-contract assertion, not a failure of the new behavior.
- Updated the inline workflow contract to require errno clear → captured eval → `rc_service_eval_failure_errno()`, and prohibit a raw eval return. The route-policy test step precedes this assertion and remains separately observable in the run log.
- No production source changed in this workflow-contract correction. A new exact-head run is required to verify the corrected gate.

---

## 2026-12-29 — Normalize global IPv4 route-cache eval status

- Caller audit found `flush_route_caches()` was the only remaining raw IPv4 route cleanup `eval()` callback in the RC source. The WAN restart route policy preserves the positive child exit status, then `wan_start_abort_with_error_state()` passed that value to `rc_service_start_status_errno()` as though it were an errno.
- Updated `flush_route_caches()` to clear errno, capture the eval result, and return `rc_service_eval_failure_errno(command_status, errno)`.
- Extended `wan_route_flush_policy.c` with a cache-callback regression for positive child exit 17 → EIO, captured ENOENT preservation, continued cache cleanup, and first-error precedence. Extended `check_modem_wan_start_status.py` to enforce the source ordering. The shared helper's existing unit test covers its positive exit / syscall errno mapping.
- Exact parent `2585c7ad00ec250ce78dfea643163b689166e565` had ten selected push Actions completed PASS. The new source/test/checker commit still requires exact-SHA Actions. No local test binary, firmware build, artifact or hardware test is claimed.

---

## 2026-12-29 — Align IPv4 route cleanup checker contracts

- Exact-head investigation on `ed36bc14d0229329c82194efab99a76e088c6e4e` identified stale source matchers as the common cause of five failures: USB modem #52670825724, firewall #52670825766, process lifecycle #52670825769, XY-C1 #52670825688, and HTTPD #52670825737. The C/runtime policy regressions reached before these assertions passed; the old checks still required `return eval(...)` after `clear_if_route4()` had been correctly normalized.
- Updated `scripts/check_modem_wan_start_status.py` and the inline source contract in `.github/workflows/httpd-security.yml` to assert errno clear → captured eval → shared errno normalization ordering and reject raw eval returns.
- Restored the validator-required `## Active task` handoff section. Exact `ef33686847d10c751955ff38992ba21aae2f1770` AI handoff run #52671243300 had failed because the preceding handoff edit removed that literal heading.
- Immediate post-commit diff review caught that the expanded HTTPD inline Python assertions had lost the surrounding YAML heredoc indentation. Corrected the block indentation in this follow-up; the exact-SHA workflow must still validate it.
- No production C source changed in this checker/documentation correction. No local tests or firmware build were available; exact-SHA Actions for the resulting commit must confirm all corrections.

---

## 2026-12-29 — Normalize LAN IPv4 route cleanup eval result

- Fixed `clear_if_route4()` in `trunk/user/rc/src/net.c`: clear errno before eval, retain the raw child wait result locally, then return `rc_service_eval_failure_errno(command_status, errno)`. The LAN restart caller passes this result to `lan_restart_stop_errno()`, so leaving the wait status unnormalized could expose values such as 256 as errno.
- Extended `scripts/check_ipv6_service_type_status.py` to assert clear-errno → eval → normalization ordering. The shared helper regression already exercises positive wait statuses and captured errno.
- Source commit: `ed36bc14d0229329c82194efab99a76e088c6e4e`. Exact-head Actions runs `52670825737` and `52670825724` were observed failed, but their first causal steps were not yet established. No local compile, firmware artifact, or router hardware test is claimed.
- Next: inspect both exact-head failure logs, then trace all `flush_route_caches()` callers before changing any additional eval path.

---

## 2026-12-29 — WAN6 / RC launcher validation checkpoint

- Parent main SHA: `b7d205e548b8944d46a1b33bed69d5d6b73f8905`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Live source markers: SIT eval sites=8, native route eval sites=0, DHCPv6 normalized=false, runtime regression invoked=false, helper header count=1. These are source observations, not CI PASS.
- Exact-head Actions and current first task are recorded in `SESSION_HANDOFF.md`; re-query any pending run.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — RC errno / WAN6 exact-head checkpoint

- Parent main SHA: `b43757f4ba640fe8d1d5f1270f99908be65c7d57`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source marker state: native=not confirmed, sit=present, dhcp6c=not confirmed, runtime=not confirmed, nativeChecker=not confirmed, sitChecker=not confirmed. These source observations are not an Actions PASS.
- Exact-head workflows and their current statuses are recorded in `SESSION_HANDOFF.md`; re-query pending runs.
- Next action: Inspect the failed exact-head workflow(s) first: #52666070816 USB modem WDM/NDIS physical identity stability; #52666070847 Firewall Startup Stability Regression; #52666070780 Process inventory and lifecycle fail-closed regression; #52666070943 XY-C1 Firmware Validation. Read failed job logs, fix the originating source/test contract, and commit atomically.
- Hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — Continued RC errno and WAN6 lifecycle hardening

- Parent main SHA at this checkpoint: `453704673561110eaab2c8a3fc5110b8c990299f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Source tasks carried forward include the MTD Optware revoke-worker timeout, launcher errno normalization (Telnetd/watchdog/OpenVPN/HTTPD/802.1X/RPL2TP), and LLTD/RStats source-checker reconciliation. Current branch recent commit list and exact-head Actions are captured in `SESSION_HANDOFF.md`.
- WAN6 eval/wait-status work detection: SIT=not yet confirmed, native route=not yet confirmed, DHCPv6=not yet confirmed, runtime regression=not yet confirmed. Verify actual source and Actions before treating any pending part as complete.
- No physical-router validation was performed; hardware L4 remains NOT VERIFIED.

---

## 2026-12-29 — Refresh the mandatory cross-session handoff checkpoint

- Updated `SESSION_HANDOFF.md` after completing the PPP eval caller audit and landing its RPL2TP errno fix. Added the required cross-session mandate and exact next PID 1 / Optware first action.
- Recorded the exact failure causes from the RPL2TP/PPP checker and process-lifecycle checker runs, plus their correction SHAs and observed Actions state. The process-lifecycle follow-up is still in progress; this documentation checkpoint does not upgrade it to PASS.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no local firmware build, artifact validation, or router hardware test is claimed.

---

## 2026-12-29 — Normalize 802.1X launcher wait status before errno mapping

- Committed `40a28de5668ac16b192d354b9a4e384bd9dfcfaa` (`fix(wireless): normalize 802.1X eval wait status`).
- Fixed both `start_8021x_wl` and `start_8021x_rt`: `eval()` child exit statuses no longer flow through the generic status/errno normalizer; the shared eval-specific helper maps positive child exits to `EIO` and preserves captured syscall errno.
- Added a wireless runtime regression for exit statuses 1/17/127/255, success with stale errno, and preservation of `ENOENT`; the source checker now enforces call ordering for both callers.
- Exact-head Actions state is recorded in `SESSION_HANDOFF.md`. Pending jobs must be rechecked; no local firmware build or physical-router test is claimed.

---

## 2026-12-29 — Mandatory checkpoint contract and active validation refresh

- The AI handoff validator requires the `Mandatory handoff checkpoint` heading and the exact sentence `The checkpoint is mandatory; a document edit is conditional.` The current handoff lacked both, so added the mandatory verification/materiality rule.
- Refreshed the source/CI baseline through `c02d275` and the checker correction `35e8873`. Telnetd run #52656022304 compiled and passed its GNU89 ASAN/UBSAN regression but failed on a stale checker token; #35e8873 updates both references, with exact rerun #52656416424 queued at last poll.
- XY-C1 run #52656022297 on `c02d275` remained in progress at last poll. Next task remains the unfinished caller-backed PID 1/Optware state-machine audit in `common_ex.c` and `init.c`; no defect is claimed before reproducing one.

---
## 2026-12-29 — Fix telnetd lifecycle source checker after eval errno correction

- Exact-head Telnetd lifecycle run #52656022304: its GNU89 ASAN/UBSAN cross-process lock regression passed; the source checker failed at the order assertion for `start_telnetd_unlocked()` because it still searched for `rc_service_start_failure_errno()` after the launcher had correctly switched to `rc_service_eval_failure_errno()` in commit `c02d275`.
- Updated both launcher-specific checker references; the ordering assertions remain unchanged. The production startup/rollback code and lock regression are untouched.

---
## 2026-12-29 — Advance the handoff head to the verified documentation checkpoint

- Updated `SESSION_HANDOFF.md` to name the then-live parent `789975f0211c51f1250d4dd4d8350a9c5a626a1c`; this metadata-only follow-up advances that recorded head to `04b2ecbcd8c07e247bce0513bc1a5430c979275d`.
- Exact product-source XY-C1 run #52653785000 remains IN_PROGRESS on `84ac015`: Build active, TRX verification and artifact upload pending. The latest handoff contract run #52654749736 for `04b2ecb` was QUEUED at the last poll.

---
## 2026-12-29 — Complete NVRAM audit and refine exact firmware validation boundary

- Exact source descendant `2bd0c9f30200ab6c8ad52f186d7265e02409669c`: NVRAM transaction boundary audit #52654244741 completed PASS, including raw userland ioctl/kernel NVRAM API caller review.
- XY-C1 run #52654244951 on `2bd0c9f` completed SUCCESS as host-only validation; the firmware input detector passed and Build/TRX/artifact steps were skipped because this descendant changed tests/logs only. Do not count this as firmware L3.
- Product-source XY-C1 run #52653785000 on `84ac015` remained IN_PROGRESS at last poll: Build active, TRX verification and artifact upload pending. This run validates the same production source tree as current `main`.
- Interim handoff commit `789975f0211c51f1250d4dd4d8350a9c5a626a1c` triggered AI handoff contract run #52654644799, IN_PROGRESS at last poll.

---
## 2026-12-29 — Watchdog shared-latch regression and checkpoint

- Current head: `2bd0c9f30200ab6c8ad52f186d7265e02409669c`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Production fix `84ac015368e512f1b7ad8ccd74225bba7330bf5a` shares the per-band wireless reload-marker retry latch between manual cache refresh and timer reconciliation. Added a regression for failed manual clear/readback followed by timer invalidation.
- Checker follow-ups: `74271e19ae7c93bda75662e5d890e288c0f5a196` fixed the manual retry-gate matcher; `65da645089ac53b323eb5d108426b461b7f43cbb` fixed the two remaining scheduler assertions that referenced the old local latch. Current test extension `2bd0c9f30200ab6c8ad52f186d7265e02409669c` covers successful-write/readback-error and invalid-marker cases.
- Exact current-head Actions observed PASS: watchdog #52654244654, process lifecycle #52654244655, AI handoff #52654244832, 802.1x #52654244826, HTTPD #52654244776, AP/router #52654244693, and the listed MiniUPnP regressions. NVRAM transaction audit #52654244741 was still in progress; XY-C1 #52654244951 was host-only with Build/TRX/artifact steps skipped.
- Product-source XY-C1 #52653785000 on `84ac015` was still building; TRX verification and artifact upload were pending. Hardware L4 remains unverified. See `SESSION_HANDOFF.md` for exact next actions and prior checker-failure history.

---
## 2026-12-29 — Cover malformed readback values in the shared wireless retry latch

- Extended the watchdog GNU89 regression around `watchdog_wireless_reload_marker_retry_pending_after_write()`: a successful write must not leave deferred work even when readback would fail, while an invalid checked marker (2 or -1) must remain UNKNOWN and retain the retry latch.
- This exercises the edge conditions of the shared manual/timer pending state and touches a path-filtered test file so the corrected scheduler source-order contract is exercised by a fresh exact-head watchdog Action.
## 2026-12-29 — Finish scheduler assertions after sharing the wireless reload latch

- Exact-head watchdog run #52653868624 passed all GNU89/ASAN/UBSAN policy tests, then the source-order checker stopped at the two remaining scheduler assertions that still named the former function-local `reload_reset_pending` array. Production now uses the file-scope `watchdog_wireless_reload_reset_pending` shared with manual refresh.
- Updated those two assertions to the shared-state symbol; the checker now verifies the pending gate and reset against the same state written by `watchdog_update_wireless_cache()`. No production source changed in this correction.
## 2026-12-29 — Align watchdog source-order checker with shared retry decision

- Static review of the just-created shared pending-latch commit found one stale assertion in the inline watchdog workflow: the manual-refresh source check still searched for the previous `write_allows_cache_reset()` call after the source path had moved to `retry_pending_after_write()`.
- Updated only that source-order matcher. The assertion still verifies the sequence from the temporary marker write through checked readback, retry-latch decision, and cache publication.
## 2026-12-29 — Share failed manual reload-marker clears with scheduler cache reconciliation

- Found a remaining split-state bug after the timer-side pending latch was added: `watchdog_update_wireless_cache()` could fail both the NVRAM clear and its immediate readback, return with the old `svcStatus` cache, and leave the marker's committed state unknowable. Its pending latch was not shared with `watchdog_wireless_band_timecheck()`, so a later timer read of zero could miss the already-consumed marker and never invalidate stale radio/guest cache entries.
- Moved the per-band pending bit to shared watchdog state. A manual clear whose readback is nonzero or UNKNOWN now sets that latch before returning; the next scheduled pass retains it across read errors and consumes it only after a valid read, invalidating both caches even when the marker is already zero. A fresh manual snapshot after a confirmed clear resets the latch.
- Added a GNU89 policy regression for failed manual clear/readback followed by a later checked-zero scheduler read, and source-order checks proving that manual and scheduled paths use the same state. Production source and regression tests are included in one atomic commit.

---
## 2026-12-29 — Match AP-client reconnect command wrapper in lifecycle contract

- Exact-head Wireless regression #52651873009 passed the radio publication, guest schedule and 802.1X checks, then the AP-client reconnect contract failed at the source-order assertion searching for `doSystem("iwpriv")` inside `reconnect_apcli()`.
- The reconnect path intentionally centralizes iwpriv calls in `wireless_apcli_reconnect_command_status()` so it can capture `doSystem()` errno immediately and merge the result with prior command/wait failures. Updated both duplicate assertions to require that wrapper after the absent-interface gate; production source is unchanged.
## 2026-12-29 — Match AP-client interface errno restoration through lifecycle helper

- Exact-head Wireless regression #52651571662 passed the radio, guest-schedule and 802.1X checks, then failed at the inline assertion requiring a direct `errno = -interface_status` assignment. `reconnect_apcli()` intentionally restores the normalized interface cause through `rc_service_lifecycle_restore_errno(-interface_status)` before returning `interface_status`; updated the checker to assert that actual contract.
- The preceding helper-parser change was not the cause of this failure: the current `net_wifi.c` has one `reconnect_apcli()` definition signature. Restored the original local parser and kept this correction limited to the errno assertion.
## 2026-12-29 — Make AP-client wait merge assertion multiline-safe

- The next exact-head wireless run passed the re-enable matcher and reached the wait-status source-order assertion, which still searched for the entire helper invocation on one line. Production C formats the helper call across multiple lines; changed the assertion to anchor on the helper call prefix after the saved wait errno. The ordering check still requires wait merge before re-enable.
  
---

## 2026-12-29 — Fix AP-client re-enable source matcher escaping

- The corrected wireless CI block reached the new re-enable assertion, then failed because its Python literal searched for backslash-plus-`n` and backslash-plus-`t` text instead of actual source newlines and tabs. Replaced the brittle multi-line literal with a search for the unique `"ApCliEnable", 1` operation after the wait-status merge. The runtime ordering assertion remains unchanged.
  
---

## 2026-12-29 — Update wireless CI contract for errno-preserving AP-client reconnect

- Exact-head Wireless radio state regression #52650115450 reached the embedded AP-client reconnect source assertions after the wireless policy binary, CLI, config, bridge and guest-isolation checks had passed. It still required the old direct `doSystem()` / `wireless_radio_restart_status()` pattern and old wait-status merge.
- Updated the workflow contract to require the new errno-snapshotting command wrapper, all six platform-specific command call sites, first-error wait merge, and unconditional re-enable ordering. No firmware logic changed in this checker-only follow-up.
  
---

## 2026-12-29 — Keep AP-client command wrapper declarations explicit

- A source review immediately after the AP-client command errno patch found that extracting the reconnect body had retained the original function's return-type token ahead of the new helper and omitted the reconnect function's own explicit `int`. Corrected both declarations and added a source-contract check so the GNU89 cross-build fails at the checker boundary if either type is lost.
  
---

## 2026-12-29 — Preserve AP-client reconnect command and wait errno

- A follow-up source trace showed that `reconnect_apcli()` still passed raw `doSystem()` results through `wireless_radio_restart_status()`, which collapses both a system-call `-1/errno` failure and an encoded command failure to generic `-EIO`. The settling-wait branch likewise discarded its exact errno. The general `wireless_radio_command_error_status()` policy already had the correct mapping but was not connected to this caller.
- Added first-error command/wait merge policies with regressions, routed every AP-client `iwpriv` command through an errno-snapshotting wrapper, preserved disable/wait/re-enable attempts, and restored errno after diagnostics. The earlier helper-contract correction remains separate: `rc_service_start_first_negative_errno()` keeps its established raw `-1`-only semantics while the WAN caller uses `rc_service_start_first_failure_errno()`.
  
---

## 2026-12-29 — Separate normalized-error errno capture from raw -1 helper contract

- The first AP-client caller update passed its dedicated AP-client regression, but exact-SHA Process lifecycle testing exposed an existing compatibility contract: `rc_service_start_first_negative_errno()` is deliberately raw `-1/errno`-only because negative `-errno` results already carry their cause in the returned status. Its existing regression correctly rejected broadening that helper.
- Restored that established helper behavior and added a separate `rc_service_start_first_failure_errno()` for APIs that use either `-errno` or `-1/errno`. AP-client reconnect uses the new helper; tests exercise normalized errors, raw `-1`, positive-first precedence, stale errno and missing-errno fallback. Fixed the AP-client source checker to compare whitespace-normalized source and aligned the handoff's verification heading with the documentation contract.
  
---

## 2026-12-29 — Preserve AP-client reconnect negative errno at WAN startup boundary

- `reconnect_apcli()` can return normalized `-errno` from an AP-client interface probe or mode snapshot. `start_wan_internal()` previously aggregated that negative result without saving its cause before logging and continuing later WAN setup, so the final errno side channel could be stale.
- Extended `rc_service_start_first_negative_errno()` to preserve both `-errno` and raw `-1/errno` results, immediately capture the reconnect result before diagnostics, and added a regression for stale errno, first-failure precedence and the raw `-1` fallback. Added an AP-client caller-order contract assertion.
  
---

## 2026-12-29 — Match handoff contract section names and commit rule

- The corrected checkpoint wording passed its first required check but the next exact AI handoff run #52648000740 exposed further required literal markers: lowercase `one atomic main commit` and the canonical `Active task` / `Exact first action for the next GPT` headings. Updated the handoff without changing repository execution policy or product code.
  
---

## 2026-12-29 — Restore mandatory handoff accuracy checkpoint

- The exact-head AI handoff contract run #52647831336 rejected the refreshed handoff because it omitted the mandatory end-of-session accuracy checkpoint statement. Restored the contract-required checkpoint wording; no source/runtime behavior changed.
  
---

## 2026-12-29 — Align network-sysctl checker with saved-error abort publication

- The WAN route Actions run passed the updated VLAN/bridge abort contract and reached `check_network_sysctl_status.py`, where one remaining assertion still required the TCP SYN-cookie error publisher to be returned directly.
- The runtime now stores the publisher result, restores the first raw-sysctl errno only after remote-service error publication, and returns the stored status. Updated the checker to enforce this sequence; no firmware source changed in this follow-up.
  
---

## 2026-12-29 — Keep NDIS final-errno assertion anchored at the WAN return boundary

- The Process lifecycle run compiled and executed `service_start_status.c` successfully, then failed in `check_modem_wan_start_status.py`: it used the first occurrence of the WAN errno-restore statement. The SYN-cookie fail-closed branch now has an earlier, correctly scoped restore after its error-marker publication, so the old checker compared that branch against the later NDIS status publication.
- Changed the assertion to locate the final restore with `rindex`, retaining the required ordering after remote-service status publication and before the outer WAN return. This is a checker-only correction; the first-error runtime behavior is unchanged.
  
---

## 2026-12-29 — Align WAN VLAN source contract with errno-preserving abort

- The WAN route regression suite found that `check_wan_vlan_setup.py` still required the TCP SYN-cookie failure branch to return the error-marker helper directly. The source now stores the published status, restores the original raw-sysctl errno after marker publication, and then returns it.
- Updated the checker to enforce the new ordering and the guarded restoration rather than the obsolete direct-return shape. The exact-SHA WAN run for the initial caller fix failed only at this stale assertion; its preceding policy compilation and WAN tests passed. The next exact-SHA run will validate the corrected checker and the errno-policy follow-up.
  
---

## 2026-12-29 — Preserve the first errno across independent sysctl writes

- The WAN startup caller can only snapshot errno after `set_igmp_mld_version()` / `set_tcp_syncookies()` returns, but those helpers attempt multiple independent sysctl writes and preserve only the first status. A later failed write could overwrite errno from the first raw `-1`, so caller-side capture alone was insufficient.
- `rc_network_sysctl_apply()` now clears stale errno for each callback and restores the errno paired with the first `-1` after all independent writes have been attempted. A missing errno becomes `EIO`; a prior positive status remains authoritative. Added regression coverage and source-checker assertions.
- Exact-SHA WAN route CI is running for the preceding caller-side capture commit; this follow-up will trigger the same suite against the policy change.
  
---

## 2026-12-29 — Preserve the first errno from WAN startup sysctls

- `set_tcp_syncookies()`, `set_nf_conntrack()`, and `set_igmp_mld_version()` can propagate raw `-1` failures from low-level sysctl writers. WAN startup previously folded those statuses into its aggregate only after logging, so a diagnostic or later operation could overwrite the initiating errno before the final status was returned.
- Clear stale errno before each operation and snapshot its first negative errno immediately on return. The mandatory SYN-cookie abort path now restores that saved errno after error-state publication. Added a focused regression and source-order assertions; exact-SHA CI validation follows the atomic commit.
- No hardware/device test was available through the repository connector.
  
---

## 2026-12-29 — Align Optware workflow contracts with checked mount inventory

- The exact-main USB storage run `#52641826903` passed the earlier automount assertion but failed in the embedded source-contract test at its stale `mountpoint -q /opt` token lookup.
- `opt-start.sh`, `opt-umount.sh`, and the internal MTD branch of `opt-mount.sh` already use the shared complete-`/proc/mounts` reader under the Optware lifecycle lock. The source checks now assert that lock ordering, the explicit mounted/absent split, unmounted host-link recovery, and checked service-hook ordering instead of requiring the removed boolean mount probe.
- Verified the updated contract against the current three shell sources before committing. The rerun result for this correction is pending.

---

## 2026-12-29 — Align storage workflow's mount-inventory assertion with expanded regression

- The USB storage hotplug workflow's full caller-graph check still expected the old test success message `Automount mount ownership inventory rejects unterminated rows: PASS`.
- The automount regression had already been expanded to cover malformed six-field metadata, genuine blank rows and unterminated snapshots, and its success message changed to `Automount mount ownership rejects malformed, blank and unterminated rows: PASS`. Updated the embedded workflow assertion to match the actual test contract; no production script behavior changed.
- The exact-main USB storage run `#52641007660` failed at this stale message assertion after the preceding storage test steps. The source/test parser fix remains in place; rerun the storage workflow on this checker-only correction.

---

## 2026-12-29 — Reject blank rows in the automount swap inventory

- The automount `automount_swap_status()` parser also skipped zero-field rows in `/proc/swaps`. On a malformed snapshot, this could leave an unrelated valid row intact while treating the target swap device as absent and allowing `swapon`.
- Blank rows now make the full inventory UNKNOWN, matching the disk spindown swap parser. Added a regression with a required header, blank row, and unrelated valid device, and pinned the contract in the storage source checker.

---

## 2026-12-29 — Preserve the original automount inventory terminator

- The first BusyBox 1.24.2 run after strict whole-table validation failed its first valid-owner test: `mount_from_device` returned UNKNOWN (3) for a normal six-field row ending in one newline. The captured inventory already preserved its original final newline via a sentinel, but the parser then used `printf '%s\\n'`, appending a second newline and synthesizing a blank AWK record.
- Changed the parser pipe to `printf '%s'` so AWK consumes the exact captured bytes, retained blank-row rejection for genuinely empty records, added a dedicated double-newline regression, and made the source checker enforce that no newline is appended after command substitution.

---

## 2026-12-29 — Treat blank /proc/swaps rows as an incomplete disk-use inventory

- `spindown_swap_status()` validated the required header and each nonempty five-column row, but skipped blank rows. A malformed or interrupted swap snapshot containing a blank record could therefore still be accepted as a complete inventory and authorize disk spindown.
- Blank rows now set the parser's UNKNOWN flag. Added a regression for an otherwise valid header followed by a blank row and a static assertion in the storage checker. A normal header-only `/proc/swaps` inventory remains valid when there are no active swap devices.

---

## 2026-12-29 — Reject malformed records in the disk spindown mount inventory

- `spindown_mount_status()` used a six-field count to reject truncated/extra-column rows, but did not validate the four text fields or numeric dump/pass fields. A malformed six-column record on an unrelated mount could be accepted as part of a complete snapshot and allow `hdparm` to stop a disk.
- The parser now rejects blank rows, missing mount fields, and nonnumeric dump/pass metadata as UNKNOWN. Regressions cover malformed dump/pass columns on unrelated mounts and a blank row; the storage source checker locks the same validation to the test.

---

## 2026-12-29 — Reject malformed six-column automount inventory rows

- The USB automount `mount_from_device()` parser rejected truncated and extra-column rows, but accepted malformed six-column records because it validated only `NF == 6`. Invalid dump/pass metadata on an unrelated mount row could therefore be ignored while the parser returned `owned` or `absent` for the requested mountpoint.
- Tightened the whole-snapshot parser to require nonempty source, mountpoint, filesystem and options fields plus numeric dump/pass columns; blank rows now also invalidate the inventory. UNKNOWN continues to map to status 3, never to mount ownership or absence.
- Added regression cases where a valid matching mount row coexists with an unrelated malformed dump/pass record, and extended `scripts/check_storage_safe_remove.py` to enforce the full parser contract.

---

## 2026-12-29 — Wire shutdown MTD persistence fail-closed regression into Process CI

- Reviewed `shutdown_router()`, the reboot/halt/power-off policy helper, RWFS UBI teardown, LAN stop postconditions, and the existing storage-eject status path. The production MTD gate already requires verified service/LAN/WAN/logger/auth/radio/Optware/RWFS/eject/custom-hook completion; power-off cannot pass the helper with zero-initialized stop statuses.
- Found a validation gap: `storage_persistence_policy.c` covered reboot, halt, power-off, and every individual stop-status failure, but the owning Process workflow did not compile/run it or trigger on its header/test paths.
- Added the GNU89/Werror/ASan/UBSan policy regression to both push and pull-request Process runs, added both paths to both filters, and extended the Process source checker to lock the helper matrix, complete shutdown MTD gate, and test/workflow wiring together.
- No firmware C source change was required; this closes the regression-integration gap, not a newly discovered runtime defect. Exact-head Actions are pending after commit; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-29 — Validate every field in the Optware mount inventory

- The shared `optware_lifecycle_mount_state()` parser previously accepted any six-field row as structurally valid as long as its mountpoint field was nonempty. Unlike the exact-owner matcher beside it, it did not validate the device, filesystem type, options, or numeric dump/pass columns. A malformed six-field unrelated row could therefore still yield a false `absent` result.
- Tightened the complete-inventory predicate to require all six fields and numeric dump/pass values. Expanded the shell regression with malformed six-field dump/pass records and extended the source checker to keep those validations coupled to the tests.

---

## 2026-12-29 — Require verified /opt mount state before startup and bind setup

- The same lossy `mountpoint -q /opt` check remained in `opt-start.sh` and `opt-mount.sh`. The former silently treated inventory errors as “not mounted” and returned success without starting services; the latter could attempt another bind mount when it could not prove that `/opt` was absent.
- Both callers now use the existing tri-state `optware_lifecycle_mount_state()`: `opt-start.sh` starts hooks only for an explicit `mounted` result; `opt-mount.sh` skips an already-mounted target and creates a bind mount only for explicit `absent`. Unreadable, malformed, duplicate, or unexpected results fail closed, preserving the lifecycle lock cleanup path.
- Extended `scripts/check_optware_lifecycle_lock.py` to enforce both caller gates. The existing shell regression covers mounted, absent, empty, malformed, duplicate, and unreadable mount inventories.

---

## 2026-12-29 — Keep UNKNOWN /opt mount inventory from authorizing teardown

- The Optware teardown dispatcher used `if ! mountpoint -q /opt` to select its already-unmounted recovery path. That collapses every nonzero result—including a missing/failing applet or an unreadable mount inventory—into “not mounted”, even though the same lifecycle library already provides a tested tri-state `optware_lifecycle_mount_state()`.
- Changed `trunk/user/optware/opt-umount.sh` to use the complete `/proc/mounts` inventory. Only an explicit `absent` state may run interrupted host-link recovery; `mounted` proceeds to exact device/mountpoint ownership verification; unreadable, malformed, duplicate, or unexpected states now abort teardown and preserve storage.
- Extended `scripts/check_optware_lifecycle_lock.py` to lock this tri-state integration in place. Existing `optware_lifecycle_lock.sh` regression already covers mounted, absent, empty, malformed, duplicate, and unreadable inventories.

---

## 2026-12-29 — Repair Process lifecycle checker drift and verify the exact validation matrix

- Fixed the TPROXY source-order checker normalization mismatch in `scripts/check_process_lifecycle_integration.py` (`a077b8ad77e25c1d400b69e934ae400259cdc71f`): the compact prefix and full body now both remove whitespace, so the compared offsets describe the same string.
- Updated the LAN/boot startup section of `.github/workflows/process-lifecycle-regression.yml` (`6eb4d41db5bb73dc63ad29b37880c28b3a01089e`) to match the current verified TPROXY load path: `module_smart_load_verified("xt_TPROXY", NULL)`, immediate errno capture, and `rc_service_start_status_with_errno()`. The previous embedded check still expected the retired `system("modprobe xt_TPROXY")` call and over-counted shell-command status conversions.
- Exact-main Process lifecycle regression #52637477854 completed SUCCESS; all other push-triggered workflows attached to `6eb4d41` also completed SUCCESS.
- Firmware source validation remains anchored at `5332908561765145c21e16b046a56da310aad905`; its exact-source descendant `b95424f` passed module-load preflight #52635633039, XY-C1 Build/TRX/artifact upload #52635633261, and both DBDC build/TRX/artifact jobs #52635633041. No firmware C source changed in the three later checker/documentation commits.
- A caller-backed scan of `init_router()` and `shutdown_router()` did not establish an additional source defect; the next distinct review is the shutdown/storage-persistence gate listed in `SESSION_HANDOFF.md`. Physical L4 remains unverified.

---

## 2026-12-30 — Match TPROXY boot checker to verified module loader

- Exact-main Process inventory/lifecycle run `#52636727342` reached the LAN startup integration step and failed because the workflow still required `system("modprobe xt_TPROXY")` inside `start_services_once()`.
- The actual source uses `module_smart_load_verified("xt_TPROXY", NULL)`, captures its errno, and merges it with `rc_service_start_status_with_errno()`; the old checker also over-counted `rc_service_system_command_status()` calls after this safer loader replaced the shell command.
- Updated the regression to require the verified loader, errno capture and status aggregation, while retaining explicit checks for the two remaining iappd system commands. No firmware C source changed.

---

## 2026-12-30 — Compare TPROXY ordering offsets using whitespace-free normalization

- The exact-main Process inventory/lifecycle regression run `#52635992516` failed at the TPROXY aggregate-order assertion after all preceding checks passed.
- `iappd_boot_compact` removes all whitespace with `"".join(...split())`, but the compact-prefix offset had been counted with `" ".join(...split())`. That offset measured a different string, so it could exceed the actual compact aggregate position even though the source order is correct.
- Use the same whitespace-free normalization for both strings. This changes only the checker; rerun the exact-SHA Process lifecycle workflow to verify the correction.

---

## 2026-12-29 — Compare TPROXY source offsets in the same normalized string

- The Process Inventory/Lifecycle run `#52635299007` reached the IAPP/TPROXY integration checker after the process-inventory, bounded-wait and other lifecycle checks passed. It failed because the checker compared an offset from whitespace-compacted source against an offset from the unmodified source; the TPROXY aggregate itself was correctly ordered after its log call.
- Now computes the log-call end offset from the same compacted prefix before comparing it with the compacted aggregate position. This repairs the test contract rather than changing production code.
- Exact-head process-lifecycle Actions must pass on the resulting SHA. The b954 XY-C1 and DBDC firmware builds are separate and remain in progress.

---

## 2026-12-29 — Trigger module preflight when its boot checker changes

- The dedicated RC hardware module-load workflow checked the verified loader and its regression, but its push/pull-request path filters omitted `scripts/check_rc_boot_module_loads.py`. A checker-only correction could therefore bypass the workflow that owns that contract.
- Added the checker script to both event filters. The XY-C1 and Wireless DBDC workflows already watch this checker; this closes the dedicated host-regression trigger gap as well.
- No firmware source changed. The dedicated module-preflight workflow must be inspected on the resulting exact SHA.

---

## 2026-12-29 — Refresh XY-C1 boot checker for guarded module-probe errors

- The XY-C1 exact-head run on `dd60723d` built no firmware: it failed in `scripts/check_rc_boot_module_loads.py`, which still asserted the removed `return -loaded;` implementation. The updated shared loader now routes negative probe values through `rc_module_probe_error_errno()`.
- Updated the checker to require both use of the guarded helper and its explicit `INT_MIN` to `EIO` mapping. Combined with the preceding modem/WAN checker fix, the module policy source contract is now consistent across the dedicated regression, firewall and firmware checks.
- The DBDC cross-build on `dd60723d` was still active at last poll; XY-C1 must be rerun on a SHA containing this checker correction.

---

## 2026-12-29 — Refresh module-probe contracts after INT_MIN hardening

- Exact-head module regression failed at the source-contract check because it required a standalone `return EIO` statement, but the correct helper uses a conditional return expression. Firewall Startup Stability and Process Lifecycle Regression also exposed an older modem/WAN contract that still required `return -loaded;`.
- Updated both checkers to assert the actual guarded conversion `probe_status == INT_MIN ? EIO : -probe_status` and to require load-policy callsites to use the helper. The underlying GNU89/ASan/UBSan regression binaries and the main service-status regression had already passed; these were stale source assertions, not C test failures.
- New exact-head Actions runs will verify the checker corrections; earlier failures remain recorded as failures on their original commits.

---

## 2026-12-29 — Update module policy checker for guarded errno conversion

- The new INT_MIN safety helper correctly replaced the direct `-loaded` conversions in both load and unload paths, but the module-policy workflow still asserted the old loader line. Updated the workflow contract to require the guarded conversion helper.
- This keeps the source-level test aligned with the new four-path regression coverage. No firmware source changed in this checker correction.

---

## 2026-12-29 — Keep DBDC build triggers aligned with the module-probe policy

- The INT_MIN module-probe hardening touches the shared RC wireless module policy header and regression source. XY-C1 already watches both paths, but DBDC watched only the boot-module checker, so a future policy-only change could skip the DBDC build.
- Added the policy header and its regression test to both DBDC push and pull-request path filters. XY-C1 also watches the DBDC workflow definition, so these related workflow changes keep both target gates scheduled from the same commit SHA.
- CI trigger-only update; it does not change firmware code.

---

## 2026-12-29 — Guard module-probe errno conversion against INT_MIN

- Both verified module load and unload policies converted any negative probe result with `-loaded`. A callback returning `INT_MIN` (outside the valid negative-errno range) triggers signed integer overflow, rather than failing closed. The adjacent watchdog module policy already guards this exact boundary.
- Added a shared conversion helper mapping `INT_MIN` to `EIO` and retaining normal negative-errno translation. Added initial and postcondition regression cases for load and unload, and updated the workflow source contract to require all four conversions to use the guarded helper.
- Host regression uses GNU89 with ASan/UBSan; target firmware gates are checked separately for the resulting exact SHA.

---

## 2026-12-29 — Correct regex escaping in the refreshed IAPP/TPROXY checker

- A review of the newly committed source checker found that JavaScript patch-string escaping had doubled the Python raw-regex backslashes. This would have made the updated process-lifecycle check fail to match valid comma/whitespace-separated C arguments.
- Reduced the regex escapes to their intended single-backslash form before accepting the checker change. The production sources are unchanged; exact-head Actions remain the executable verification.

---

## 2026-12-29 — Refresh IAPP/TPROXY lifecycle integration contract

- The exact-head process-lifecycle workflow on 0a947e259d4b failed in `scripts/check_process_lifecycle_integration.py`, not in C compilation or runtime tests. Its source checker still expected the TPROXY step to execute `system("modprobe xt_TPROXY")` and carry a wait status.
- The implementation now uses `module_smart_load_verified("xt_TPROXY", NULL)`, captures the errno from the verified probe, logs the load/postcondition failure and aggregates the first start error with `rc_service_start_status_with_errno()`. Updated the checker to assert the verified-loader ordering and errno-aware aggregation while retaining the system-command checks for the IAPP restart and post-start test.
- No production C code changed in this correction. The process-lifecycle workflow must pass on the new commit; XY-C1/DBDC firmware runs on 0a947e2 remain separate source-SHA validation.

---

## 2026-12-29 — Run both target firmware gates when boot-module checker changes

- The XY-C1 workflow already includes `scripts/check_rc_boot_module_loads.py` in its push paths. The Wireless DBDC workflow did not, so a checker-only update could leave DBDC artifacts on an earlier commit even though the boot-module validation contract changed.
- Added the checker to both DBDC push and pull-request path filters, and made the XY-C1 gate trigger when the DBDC workflow definition changes. This keeps the two target firmware validation gates aligned on the same source SHA when the checker/path contract is updated.
- This is CI trigger wiring only; firmware build evidence must still be read from the resulting exact-head runs.

---

## 2026-12-29 — Fix boot-module checker errno assertion escaping

- Corrected the Python source-contract literal so it compares against the actual newline/tab sequence inside the verified-loader wrapper instead of a literal backslash sequence.
- No production code changed. Exact-head XY-C1 validation will exercise the corrected checker.

---

## 2026-12-29 — Align XY-C1 boot-module checker with shared verified loader

- The exact-head XY-C1 run for 43ae1c6c failed at `scripts/check_rc_boot_module_loads.py`, before firmware compilation. Its first assertion still expected the old inline `rc_module_load_verified(...)` in `rc.c`; the implementation had already moved that adapter to `common_ex.c` and routes both boot and wireless callers through `module_smart_load_verified()`.
- Updated the checker to follow the actual shared loader boundary, prototype and errno propagation; it now verifies hyphen-to-underscore normalization is applied to module-presence, refcount and parameter sysfs path builders, while preserving checks for checked boot-module callsites and result aggregation.
- The firmware build did not run on 43ae1c6c because the host contract step failed. A new exact-head XY-C1 action is required; L3 is still not verified.

---

## 2026-12-29 — Correct C null-character literals in module-name regression

- The first exact-head module workflow exposed an over-escaped '\\0' in the new normalizer and its invalid-input assertions; GNU89 -Werror correctly rejected these as multi-character constants before tests ran.
- Corrected all six literals to the C null-character '\0' form. This is a compile-only regression fix; normalization semantics are unchanged. Re-running the exact-SHA module, firmware and source contracts.

---

## 2026-12-29 — Normalize modprobe aliases before sysfs module probes

- Found production callers loading "sdhci-pltfm" and "mt7621-sd". modprobe accepts hyphen/underscore aliases, while the kernel exposes the canonical underscore spelling below /sys/module. The verified loader previously probed the literal hyphenated path and could report EIO even after a successful load.
- Added a bounded, validated module-name normalizer and applied it to module-presence, module-refcount and parameter sysfs paths. The modprobe argument remains unchanged. Added GNU89 regression cases for both real hyphenated boot modules, underscore preservation, invalid input and output truncation; the workflow source contract enforces use by all sysfs path builders.
- Exact-head RC module regression and XY-C1 firmware Actions are required for validation; no runtime hardware claim is made.

---

## 2026-12-29 — Verify halt-time hardware NAT module unload postconditions

- The halt-only hardware NAT teardown previously called the legacy boolean unload helper and discarded its result. That helper treated unreadable module refcounts like absence, so PID 1 could not distinguish an already-absent module from an unverified unload or a still-loaded module.
- Routed the halt call through the shared tri-state rc_module_unload_verified() policy and the sysfs loaded-state probe. The wrapper preserves the first precise status in errno; shutdown logs an unverified result but continues the halt path. The legacy helper remains available for compatibility.
- Extended the module-load workflow source contract to require wrapper wiring, errno propagation and the actual halt callsite, and to assert the existing busy/pre/post-probe-error regression cases. Exact-head module Actions are the validation gate; no firmware build or hardware test is claimed.

---

## 2026-12-29 — Gate WAN side effects and LED refreshes on current PHY samples

- Confirmed that `detect_link` could reuse a previously known WAN link value after a later PHY read failed. Product commits `3bb0fd4a4b46877d06f03e62180bcea23ba2750e`, `caf9f0c2e302ea8bcae814592942ce123b6e65ed`, `a0a45a6ed4367548714816d348bd6307cdf28a8e` and `fb7e875bb4496f1ce25a3c05655c0d304ba4784b` now gate WAN callbacks, AP aggregation, WAN-dependent LAN LEDs, and SIGHUP LED refreshes; AP/router mode changes force a new sample. Regressions cover stale-cache failures and LED mode gating.
- Exact fb detect-link #52628349328 PASS. HTTPD #52628349146, USB storage #52628349236, NVRAM #52628349230, process inventory #52628349148, WAN IPv4 #52628349225 and AP/router #52628349235 PASS. RC LED checker had a stale signature/test-file reference on fb (#52628349201); updated the workflow and verified RC LED #52628951769 PASS on a603. Exact a603 workflow-size #52628951729, AI handoff #52628951876 and HTTPD #52628951813 PASS.
- Product SHA fb XY-C1 #52628349185 and Wireless DBDC #52628349283 were still running at checkpoint. L3 remains PENDING until same-SHA XY-C1 build, TRX verification and artifact upload pass; hardware L4 NOT VERIFIED.

---
## 2026-12-29 — Restore the required handoff exhaustion checkpoint phrase

- Exact main push SHA `e7f48830f7fba7719a38a0a834015688176f772b` AI handoff run #52625113051 failed after passing the roadmap-size limit: `SESSION_HANDOFF.md` lacked the exact required `Before context exhaustion` phrase checked by `scripts/check_ai_handoff_docs.py`. This was a documentation-contract assertion, not a product-code/test failure.
- Restored the required execution wording in the live handoff opening paragraph and recorded the exact e7 failure. No product source, tests, firmware inputs or runtime behavior changed. Exact-head AI handoff validation for THIS COMMIT: PENDING; the seven other e7 push workflows passed.

---
## 2026-12-29 — Repair handoff documentation size regression

- Exact docs SHA `f16ad7e169515a28581093591fa07c23b4a0c826` AI handoff run #52624523005 failed at `scripts/check_ai_handoff_docs.py`: `REFACTOR_ROADMAP.md` was 132,556 bytes, above the 131,072-byte hard limit. This was a documentation-size regression, not a code/test failure. The other seven exact-head workflows (MiniUPnP SSDP/select/UDP/NFQUEUE/options, 802.1x and network/lease) passed.
- Compacted three completed historical roadmap summaries while preserving their product SHA, regression and firmware evidence. No routine snapshot archive was created; no product source or tests changed. The new exact-head AI handoff result is required before closing this repair.

---

## 2026-12-29 — Exact XY-C1 L3 build and current-main Actions verified

- Current product tree SHA `f136062044c0036fb9c47c73511f474293c11923` passed XY-C1 run #52621553025: Build XY-C1, TRX verification and artifact upload all succeeded. Artifact #18187921158 is `XY-C1-firmware-f136062044c0036fb9c47c73511f474293c11923`, 13,070,264 bytes, not expired, digest `sha256:eda837c434607e7a1430b4c8868c971d0943319cded2b390f23572374069df6b`.
- The product tree contains the IPv6 snapshot-before-global-flush correction and the storage whole-device restore correction. Current main `870824e58fc564b4aa91f738094b1a521f78154f` differs from f136 only in `SESSION_HANDOFF.md`, `dev_log.md`, and the wireless source checker; no product C/source changed after the successful firmware build.
- Exact 870 main push Actions 10/10 PASS: Wireless #52622285280, AI handoff #52622285358, HTTPD #52622285331, 802.1x #52622285371, MiniUPnP network/lease #52622285334, UDP #52622285336, select #52622285270, SSDP #52622285379, NFQUEUE #52622285475, and options #52622285496. L3 build/TRX/artifact is verified for this unchanged product tree; physical-router L4 remains NOT VERIFIED.
- Read-only audit of the remaining detect_internet signal dispatch and WAN pause notifier found no demonstrable defect; no speculative source change was made.

---

## 2026-12-30 — Align APCLI raw errno regression source markers

- Exact SHA `050c51a4a977fb3ca46193f01d50e134429e8314` Wireless #52622023073 passed MLME ordering and APCLI cleanup aggregate checks, then failed at `scripts/check_wireless_radio_control_error.py:513`. The checker expected positive equality expressions for `wireless_apcli_cleanup_interface_operation_status()` cases; the C regression intentionally places the negated expected-result comparisons inside its failure predicate: `(-1,EACCES) != -EACCES`, `(-1,ENODEV) != 0`, and `(-1,0) != -EIO`. Corrected the three source markers; no runtime or test logic changed.
- Exact 050 PASS: AI handoff #52622023401, 802.1x #52622023142, MiniUPnP options #52622023244, NFQUEUE #52622023203, network/lease #52622023155, select #52622023033, UDP #52622023099 and SSDP #52622023079. HTTPD #52622023100 was still running. Wireless needs exact-head rerun.

---

## 2026-12-30 — Correct APCLI errno regression checker polarity

- Exact SHA `282160acfd4dc479bd9ab57d2bfcbd41c06641c1` Wireless #52621697549 passed the updated MLME publish/failure-order contract, then failed at `scripts/check_wireless_radio_control_error.py:490`. The checker expected `==` fragments for `wireless_radio_startup_result_with_status(0,-ENODEV)` and `wireless_radio_startup_failure_errno(0,-ENODEV)`, but the actual C test intentionally writes these as `!=` conditions whose truth indicates regression failure. Corrected the checker to match the source exactly; production and test logic unchanged.
- Exact 282 PASS: AI handoff #52621697484, HTTPD #52621697384, 802.1x #52621697591 and MiniUPnP network/lease #52621697634, options #52621697577, UDP #52621697558, NFQUEUE #52621697575, select #52621697554 and SSDP #52621697494.

---

## 2026-12-30 — Generalize wireless MLME early-failure source contract

- Exact SHA `1efab18b1a7653d3b5c9deb150de0db216fe81f3` Wireless #52621209990 passed the guest/M2U and AP/802.1X checks, then failed in `scripts/check_wireless_radio_control_error.py` line 369. The checker expected the 2.4-GHz compact direct-return spelling for both bands, but the 5-GHz production function has a braced failure block returning `wireless_radio_startup_result_with_status(all_started, cleanup_status)`. Updated the contract to assert common behavior—sticky MLME status publication, failure gate, early return before main-AP bring-up—without requiring identical formatting/cleanup handling. No production C or test source changed.
- Concurrent f136062 checker updates align XY-C1/WAN-route snapshot-before-flush contracts; those exact-head Actions were queued/in progress and remain to be verified.

