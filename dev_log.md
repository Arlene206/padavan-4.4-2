## 2026-11-30 — Bound UDPXY HTTP send retries under signal storms

- The shared HTTP complete-send helper retried `EINTR` without a limit. A sustained signal storm could pin an HTTP worker indefinitely even after the status-page path was changed to use the helper.
- Permit eight consecutive interrupted sends, reset the budget after positive byte progress, and fail with the final `EINTR` when the budget is exhausted. This applies to status pages and short HTTP error/success responses.
- Extend the existing GNU89 ASan/UBSan test with nine injected interruptions and strengthen the status-page source contract. Exact Actions pending; no target runtime claim.

---

## 2026-11-30 — Remove stdio logging from UDPXY signal handlers

- Defect: `handle_quitsigs()` and `handle_sigchld()` called `TRACE(tmfprintf(...))` in asynchronous signal context. The logging path uses stdio/time formatting and is not async-signal-safe; a signal interrupting another logger call can deadlock or corrupt process state.
- Restrict both handlers to setting their existing `volatile sig_atomic_t` flags. Reaping and all diagnostics remain in normal event-loop context.
- Add a source-contract workflow that pins the flag assignments and forbids stdio, allocation, file and logging calls from either handler. Exact Actions pending; no target runtime claim.

---

## 2026-11-30 — Restore UDPXY errno after perror diagnostics

- Exact regression #46376595565 compiled the production utility and ran the injected close-error case, then failed its errno assertion: `perror("close")` changed the thread's `errno` before `save_buffer()` returned. The write-error diagnostic had the same preservation hazard.
- Restore the captured write/close errno immediately after each `perror()`, so callers receive the failure that determined the return value. Strengthen the source checker to pin both restoration points; the test already covers close EIO and write EACCES with a subsequent close EIO.
- Rerun the production-linked GNU89/Werror ASan/UBSan regression on the new exact SHA. Previous run failed at runtime; no PASS is carried forward.

---

## 2026-11-30 — Propagate UDPXY save_buffer close failures

- Defect: `save_buffer()` ignored the final `close()` result and returned the full byte count after a delayed writeback/storage error, reporting success even though file writeback failed.
- Check `close()` exactly once, report its error when all writes succeeded, and return failure. Preserve the original write errno when both write and close fail; do not retry ambiguous `close(EINTR)`.
- Add a GNU89/Werror ASan/UBSan regression linked against production `util.c` with injected write/close wrappers. It covers delayed close failure, primary write errno preservation and the success path. Exact-head Actions pending; no local build, MIPS firmware or router runtime result claimed.

---

## 2026-11-30 — Prevent UDPXY status-page heap disclosure and truncated HTTP replies

- Defects: `report_status()` cleared only `sizeof(bufsz)` bytes of its heap buffer, then sent `nlen` bytes even when `mk_status_page()` failed (which leaves the input capacity unchanged). A page-generation failure could therefore expose uninitialized heap contents. On success, the function used one `send()` and ignored short positive writes and `EINTR`, silently truncating the status page.
- Clear the full allocation, guard capacity arithmetic against overflow, reject failed/zero/over-capacity page results before sending any bytes, and use the existing complete-send policy used by other HTTP responses. Preserve socket mode restoration and propagate send errors.
- Extend the GNU89 HTTP-send policy regression with page-generation length gate boundaries and add an exact-source checker/workflow. Exact UDPXY/AI handoff/XY-C1 Actions pending; no router runtime claim.

---

## 2026-11-30 — Include errno definitions in UDPXY pid-file write fixture

- The rerun `#46375995443` progressed past the missing-link-symbol issue after test-only classifiers were added, then failed compilation because the fixture did not include `<errno.h>` for EAGAIN/EWOULDBLOCK/EPIPE/ECONNRESET. The test itself did not execute.
- Include the required system header and simplify the checker tokens to the function declarations actually present. Production code is unchanged in this test-only correction.
- A further exact-head workflow run is required before marking pid-file short-write completion verified.

---

## 2026-11-30 — Link UDPXY pid-file short-write test's utility error classifiers

- Exact workflow `#46375662449` on `16d03432341423d7ef1ddc52fa16b89e269bd243` failed before executing the test: `util.c:write_buf()` references the separately implemented `would_block()` and `no_fault()` predicates, which are not included in the focused translation-unit link.
- Add test-only implementations with the production error classifications (EAGAIN/EWOULDBLOCK and EPIPE/ECONNRESET) and pin their presence in the source checker. The actual `write_buf()` and `make_pidfile()` remain production code; the short-write fixture still drives the real filesystem through its syscall wrapper.
- Rerun the exact PID-file test after this correction; no pass is claimed for the earlier failed run.

---

## 2026-11-30 — Reject truncated UDPXY pid-file paths

- Defect: `set_pidfile()` returned success after `snprintf()` truncated a path to the caller's buffer, and then forcibly terminated the truncated path. A daemon could consequently lock/write a different unintended path instead of reporting insufficient capacity. A zero capacity could also underflow the final-byte write when assertions are disabled.
- Validate non-null arguments and nonzero capacity at runtime, then require the formatted length to fit completely before returning success. The destination remains safely terminated by `snprintf()`.
- Extend the pid-file policy regression and source checker to cover exact-fit, truncation, negative formatting results and zero capacity. Exact PID-file, AI handoff and XY-C1 Actions pending; no runtime result claimed.

---

## 2026-11-30 — Complete short writes when publishing UDPXY pid files

- Defect: `make_pidfile()` issued one `write()` for the PID string and treated any short positive write or EINTR as a fatal setup error, leaving a truncated pid-file after `ftruncate()`.
- Reuse the now-bounded `write_buf()` write-all path; it advances over short writes and caps consecutive EINTR. The caller still verifies that the entire PID string was written and reports failure otherwise.
- Add an integration regression that wraps the syscall to force a two-byte first write, then verifies `make_pidfile()` completes the remaining bytes and publishes the full PID. Exact PID-file, AI handoff and XY-C1 validations pending; no router runtime claim.

---

## 2026-11-30 — Close UDPXY pid-file descriptor zero on setup failure

- Defect: `make_pidfile()` closed its acquired lock descriptor on failure only when `fd > 0`. When the daemon starts with standard input already closed, `open()` can legitimately return descriptor 0; a later lock/truncate/write failure then leaves the pid-file descriptor and lock open while the caller handles the failure.
- Route the cleanup decision through a small policy that closes any acquired descriptor `fd >= 0` on error while retaining the descriptor on success to preserve the advisory lock.
- Add a GNU89/ASan/UBSan fd-zero boundary regression and a source checker tying the policy to `make_pidfile()`. Exact PID-file, AI handoff and XY-C1 Actions pending; no runtime result claimed.

---

## 2026-11-30 — Bound repeated EINTR retries in UDPXY utility I/O

- Four utility helpers (`save_buffer`, `txtf_read`, `write_buf` and `read_buf`) retried consecutive `EINTR` indefinitely. Repeated signals could pin these callers in a non-progress loop.
- Add a shared eight-consecutive-`EINTR` policy. Positive I/O progress resets the budget; unrelated errors reset it and fail immediately. Exhaustion returns the existing error form instead of spinning. Zero-byte writes now fail as `EIO` rather than repeatedly making no progress.
- Add a GNU89/ASan/UBSan policy regression plus a source contract pinning all four production call sites. Exact UDPXY utility, XY-C1 and handoff Actions pending; no local build or router runtime result claimed.

---

## 2026-11-30 UTC+8 — RAETH exact validation checkpoint b1f2111bee302d0a4ff22f5d334de630479c2443

- Production SHA: `b1f2111bee302d0a4ff22f5d334de630479c2443`.
- Main: `b1f2111bee302d0a4ff22f5d334de630479c2443`.
- RAETH: not found on first Actions page.
- AI handoff: in_progress (run #46374453109, b1f2111b).
- XY-C1: in_progress (run #46374452836, b1f2111b); firmware steps: Build XY-C1=pending; Verify TRX output=pending; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=pending.
- Failed selected jobs: none reported.
- LPRng XY-C1 #46371713291: `completed/success` on `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- Backup ref: `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-30 — Link UDPXY txtf_read regression against the real utility logger

- Exact UDPXY regression #46374307489 failed at link time before running the test: the focused fixture defined `tmfprintf()`, but `util.c` already provides the production implementation. This was a test-only duplicate-symbol error, not a production compiler or sanitizer finding.
- Remove the redundant fixture stub; retain the production `util.c` logger and the wrapped `read()` short-read sequence.
- Exact-head regression rerun required. The test remains unverified until the replacement run completes successfully.

---

## 2026-11-30 — Bound UDPXY text-file reads by remaining destination capacity

- Defect: `txtf_read()` reduced its remaining destination capacity after a short positive read but passed the original `maxlen - 1` to subsequent `read()` calls. A second short-read completion could therefore write past the caller's buffer.
- Fix the read request to use `left`, then add a deterministic short-read regression: the first read returns three bytes and the second must be limited to the four remaining bytes. The focused GNU89 ASan/UBSan link exercises the actual `util.c` implementation with only the read syscall wrapped; a source contract prevents recurrence.
- Exact UDPXY utility, AI handoff and XY-C1 validations are pending. No local compile, firmware build or target runtime result is claimed.

---

## 2026-11-30 UTC+8 — Record RAETH NAPI exact-SHA validation checkpoint

- Production source SHA: `da025189135b3b2682592dd20b5e693f414473fa`; main checkpoint: `da025189135b3b2682592dd20b5e693f414473fa`.
- RAETH workflow: not scheduled/not found.
- AI handoff workflow: completed/success (#46373579745, da025189).
- Production-source XY-C1: in_progress (#46373579772, da025189).
- LPRng production XY-C1 #46371713291: `completed/success` on `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- No pending result is described as PASS. Backup branch remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-30 — Bound UDPXY select/pselect interruption retries

- Both UDPXY server-loop variants retried every `EINTR` from `select()`/`pselect()` indefinitely. A sustained signal storm could starve timeout and request processing and keep the server loop alive without a bounded recovery path.
- Add one shared GNU89-compatible policy allowing eight consecutive interrupted waits, resetting the count after a nonnegative readiness result or a non-`EINTR` error. On exhaustion, both loops log the condition and fail closed with `ERR_INTERNAL`; descriptor validation and child-reaping order remain unchanged.
- Extend the existing ASan/UBSan policy binary and exact-source checker, and register the new production header in push/PR path filters. Exact UDPXY/umbrella/XY-C1 Actions pending; no target build or runtime result is claimed here.

---

## 2026-11-30 — Remove disabled BusyBox mktemp dependency from SmartDNS DNSMasq updates

- Defect: all three atomic DNSMasq publication/removal paths in `smartdns_dnsmasq_config.sh` invoked the external `mktemp` applet. This firmware intentionally disables BusyBox `mktemp`, so SmartDNS could fail while applying or restoring its resolver block even though its own config and INI staging already used the private mkdir allocator.
- Reuse `smartdns_temp_file_create()` / `smartdns_temp_file_cleanup()` for managed-block publication, managed-block removal and legacy exact-directive removal. The stage remains in a private 0700 sibling directory with a 0600 initial file; `cp -p` preserves the live DNSMasq mode, and final rename remains same-directory/atomic. Load the allocator before the dependent DNSMasq helper.
- Extend the real DNSMasq preservation test to replace `mktemp` with a failing shim and exercise all three operations, including user-directive preservation and staging cleanup. The source checker rejects any `mktemp` dependency in the helper. Exact DNSMasq workflow and any applicable XY-C1 checks are pending at commit creation; no local firmware or target result claimed.

---

## 2026-11-30 — Correct LPRng fallback-copy source checker

- Parent main: `fd44982ee8f3f95714a26be3f3b17f5eb1807e3c`.
- Exact LPRng workflow #46371713330 passed every GNU89/Werror/ASan/UBSan regression binary, including the new copy-stream suite, but the source checker expected two temporary-file allocations while the new ENOENT recovery branch correctly makes three.
- Correct the assertion to expect three allocations; retain explicit source-contract checks for the hard-link failure and ENOENT replacement branches.
- AI docs #46371713403 PASS. MiniUPnP select/UDP/NFQUEUE, 802.1x and Process inventory PASS. Exact LPRng rerun, NVRAM #46371713299 and XY-C1 #46371713291 pending; no firmware/L3 claim.

---

## 2026-11-30 — Repair LPRng hard-link fallback spool copies

- Parent main: `e9453aede79b7c3eee6801c3710ca2c3b85e232e`.
- `Make_temp_copy()` unlinked its temporary pathname before attempting a hard link. If linking failed, its fallback wrote to the now-unlinked inode and returned a nonexistent path; source read errors and zero-progress writes could also be mistaken for success.
- Recreate a named destination after failed hard-linking; copy through bounded-EINTR read and write-all helpers; fail closed and remove partial output on read/write/close errors.
- Regression injects short reads/writes, EINTR, source EIO after partial data, persistent EINTR and zero-progress writes. Checker pins the second named-temp allocation and production helper integration.
- LPRng host workflow and XY-C1 path filters cover this directory. Exact-head host/AI/XY-C1 validations pending; no local compile or firmware result claimed.
- p910nd checker correction `e9453ae`: p910nd #46370251590 and AI docs #46370251651 PASS; p910nd production XY-C1 #46370062102 Build/TRX/artifact PASS on `e6dd9cf`; NVRAM audit #46370062004 PASS.

---

## 2026-11-30 15:12 UTC+8 — Fix p910nd source-checker assertion ordering

- Parent main: e6dd9cf56e9afc2216f0ffd0a8f88773101a02fe.
- Exact p910nd #46370062000 completed the GNU89/Werror ASan/UBSan C regression successfully, then failed in Python with NameError because the newly added test-presence assertion referenced lock_tests before its assignment.
- Move the assertion directly after loading scripts/test_p910nd_sigpipe.c. Product C sources and runtime behavior unchanged. Exact p910nd rerun required; AI docs #46370062015 PASS on prior source.
- Firewall production XY-C1 #46368725984 and USB production XY-C1 #46368152659 both completed Build, TRX and artifact successfully on their respective exact product SHAs.

---

## 2026-11-30 15:09 UTC+8 — Fix p910nd bounded-EINTR helper compile failure

- Parent: 36de688942f213de3082b00b37e47eba46dd6f3a; p910nd run #46369815182 failed GNU89/Werror because the bounded select/accept paths referenced an undefined retry-progress helper.
- Add the missing inline counter-reset helper and clear accept interruption state after a successful accept, so one connection cannot consume the next connection's EINTR allowance. Source contract pins the reset.
- Exact retry/test and XY-C1 validations remain pending; no hardware result claimed.

---

## 2026-11-30 15:05 UTC+8 — Bound p910nd EINTR retries

- Parent main: a5a2c76aedc812c01d9c95e77e61da1a5671ded8.
- Cap consecutive EINTR at eight for read/write, bidirectional select and listener accept; retain non-EINTR network accept retries and reset after successful select/transient accept.
- Regression injects 8/9 read/write EINTR and checks recovery, errno, untouched buffers and retry reset; source contract pins select/accept. Exact p910nd GNU89/Werror/ASan/UBSan and XY-C1 checks pending.
- Firewall test correction a5a2c76: Firewall #46368984785 and HTTPD #46368984720 PASS; AI docs #46368984699 and Process #46368984725 PASS. NVRAM #46368984678 was pending; firewall-source XY-C1 #46368725984 remained at Build.

---

## 2026-11-30 14:56 UTC+8 — Correct firewall staging EINTR regression NUL constants

- Parent main SHA: `092f565cda466e01c2ade2ab7057babba1c10a9a`.
- Exact Firewall Startup Stability run #46368725791 failed at the shared firewall helper/hook compile step under `-std=gnu89 -Wall -Wextra -Werror`. Both new test assertions used the two-backslash C character constant `'\\0'`, which GCC correctly diagnosed as a multi-character constant.
- Exact HTTPD Authentication/Security run #46368725920 independently compiles the same shared hook test and failed at the same two source lines; all earlier HTTPD policy and source checks passed. These failures have the same single regression-fixture cause.
- Fix: use the correct single-backslash NUL character constant `'\0'` in both assertions; keep the read/write EINTR injection and staged-directory cleanup checks unchanged.
- On `092f565`, AI handoff #46368726144, MiniUPnP UDP #46368725931, select #46368725886, 802.1x #46368725818 and NFQUEUE #46368725807 PASS. Process inventory #46368726037 and #46368725811 remain pending. XY-C1 #46368725984 is at Build with TRX/artifact pending; no L3 claim.
- No local checkout/compiler is available in this connector-only session; exact-head reruns validate the corrected test.

---

## 2026-11-30 14:52 UTC+8 — Bound firewall hook staging EINTR retries

- Parent main SHA: `e06456b29a08258e0c8843742284bb99c56b8d92`.
- `firewall_hook_file_stage()` previously retried `read()` and private-stage `write()` indefinitely on consecutive EINTR results. A signal storm could keep firewall hook preparation running without a bound and delay firewall policy publication.
- The source helper now uses the shared RC eight-consecutive-EINTR retry policy independently for reads and writes; successful I/O progress resets the corresponding counter. Exhaustion keeps the syscall errno and removes the incomplete staged file.
- Expanded the existing injected-syscall regression: eight consecutive EINTR results recover on both paths; the ninth fails closed on read and write, preserves EINTR, and leaves the private stage directory empty.
- Firewall Startup Stability #46368152623 PASS on parent `e80dd0f`; its workflow already compiles/runs this regression with GNU89, Werror, ASan and UBSan. Added `firewall_hook_file.h` to the XY-C1 push path filter, which previously omitted this production dependency.
- USB metadata exact rerun #46368408370 and AI handoff #46368408264 PASS on checker descendant `a830a0f`. Parent XY-C1 #46368152659 for production SHA `e80dd0f` was still building. This slice's exact-head Firewall/AI/XY-C1 Actions remain pending; no local checkout/compiler, MIPS build, firmware/TRX or hardware result is claimed.

---

## 2026-11-30 14:43 UTC+8 — Update USB modem metadata source contract for extended reader

- Parent main SHA: `e80dd0fcf01133f81a914dfee60b9b3b0bd48c91`.
- Exact USB modem run #46368152823: GNU89/Werror/ASan/UBSan metadata regression binary PASS; the step `Verify WDM discovery, hotplug identity publication and NDIS matching` failed only because its inline source contract still searched the new `modem_node_file_read_identity_ex()` implementation under the compatibility wrapper name `modem_node_file_read_identity()`.
- Fix: the workflow contract now inspects the extended strict reader and parser directly, keeps the devnum compatibility-wrapper assertion, and explicitly checks preferred/non-preferred output plus reset-on-invalid-record tests.
- Exact AI handoff contract #46368152594 PASS on `e80dd0fc`. XY-C1 build #46368152659 was IN_PROGRESS at Build when last polled; this `rc` userspace source change is included in that target build.
- No firmware cross-build, physical modem, hub multi-device or live QMI claim is made until the exact run completes.
## 2026-11-30 14:40 UTC+8 — Fail closed on partial USB modem node metadata

- Parent main SHA: `2f17f8c2b5fb7610234179aba35cae8bcaf49575`.
- Defect: `find_modem_node()` used `fopen()/fgets()`, accepted a preferred/devnum prefix without requiring a complete `pref/devnum/portid` record, ignored stream/close failures, and could leave `devnum_out` populated by a candidate it later rejected.
- Fix: expose the validated preference bit from the existing no-follow, root-owner/mode/link-count checked metadata reader. Route legacy TTY and NDIS selection through that complete reader; malformed, truncated or unreadable candidates are skipped, manual index remains a hard pin, and outputs are written only after a valid candidate is selected.
- Regression: cover preferred=1, preferred=0 and invalid-record output reset under the existing GNU89/Werror/ASan/UBSan modem identity test. Extend the source contract to prohibit `fopen/fgets/sprintf` in the selector and require the strict reader.
- Validation: no local checkout/compiler is available in this connector-only session. Exact-head USB identity workflow and AI handoff Actions are pending; no physical multi-modem/hub or live QMI WAN result is claimed.
## 2026-11-30 14:30 UTC+8 — Align remaining RAETH resource-lifetime assertions

- Parent main SHA: `12603214f6bfa0bf630c139fa59c66604fc85384`.
- The NAPI site-count correction passed its dedicated RAETH workflow #46366406596 and AI handoff #46366406665 on `77ed2987`; the exact switch CLI rerun #46366652484 advanced through earlier checks then exposed another stale contract in `check_raeth_rx_ring_cleanup.py`.
- That final block still expected `unregister_netdev(pseudo_dev)` inside `ei_uninit()`, and expected `unregister_netdev(netdev)` directly inside `raether_remove()`. Both are intentionally absent after the RTNL fix.
- The checker now verifies `switch_np` release/reset in `ndo_uninit`, verifies the RTNL helper does not release the node early, and validates platform remove's helper → pseudo free → descriptor/QDMA/clock/MMIO teardown → primary free order.
- Checker-only change. Exact-head switch CLI, RAETH and AI handoff reruns pending; XY-C1 for production SHA `20a8025e` remains a separate cross-build gate.

## 2026-11-30 14:28 UTC+8 — Correct RAETH NAPI teardown branch count

- Parent main SHA: `77ed2987ff6e0c82249f860eb62b00786035c55b`.
- The corrected RAETH lifecycle workflow #46366406596 now PASSes on this exact SHA, including the new kernel-contract check. AI handoff docs #46366406665 also PASS.
- The switch CLI umbrella #46366406789 reaches only one remaining stale assertion in `check_raeth_rx_ring_cleanup.py`: the exact `ei_uninit()` source contains ten static `netif_napi_del()` call sites, not nine. The extra occurrence is the non-RSS NAPI fallback under `FE_INT_NAPI_RX_ONLY`'s outer else; these are mutually exclusive feature branches.
- Update both NAPI-count checks from nine to ten. No production source changes; exact-head switch CLI rerun pending.

## 2026-11-30 14:26 UTC+8 — Correct RAETH teardown checker call detection

- Parent main SHA: `20a8025eedd6e5ca2b290ecbefb65b4d1cdf2119`.
- The first exact RAETH run #46365914606 passed all three existing RX sanitizer regressions and the six-backend source contract; the new lifecycle check failed because its first substring assertion matched explanatory comment text.
- Exact switch CLI run #46365914659 failed only at the old `check_raeth_rx_ring_cleanup.py` expectation that pseudo unregister/free must remain inside `ei_uninit()`; that contract is now reversed to the platform-remove ordering.
- This follow-up strips C comments before checking for actual calls, and updates the existing RX teardown checker to require close → detach → pseudo unregister → primary unregister → pseudo free → primary free. The NAPI checker counts nine static deletion call sites because several are alternate compile-time branches.
- Exact-head RAETH, switch CLI and AI handoff reruns are pending. This is a checker-only commit; no firmware-source or hardware result is claimed.

## 2026-11-30 14:22 UTC+8 — Move RAETH pseudo-netdev teardown out of ndo_uninit

- Parent main SHA: `5088d2ef4aaa452e7ef7625d4cee39b8a0f7f07b`.
- Defect: Linux 4.4 `rollback_registered_many()` executes `ndo_uninit` with RTNL held. RAETH's `ei_uninit()` called `unregister_netdev(pseudo_dev)`, whose wrapper calls `rtnl_lock()` again, causing recursive RTNL deadlock on primary interface removal.
- Fix: platform remove now closes the primary interface and unregisters the pseudo then primary devices using `unregister_netdevice()` inside one explicit RTNL critical section. The pseudo pointer is detached before unregister; pseudo storage is freed after RTNL unlock. `ei_uninit()` no longer unregisters/frees another netdev.
- Regression: new source contract verifies the in-tree Linux 4.4 RTNL/ndo_uninit call contract and the required close/detach/unregister/free ordering. Added the check to the RAETH RX host workflow's push and PR path filters.
- Validation: exact-head RAETH GNU89/ASan/UBSan and AI documentation Actions are pending. No local kernel compile, MIPS/uClibc runtime or hardware L4 result is claimed.

## 2026-11-30 14:14 UTC+8 — Trigger XY-C1 for shared VPN lease headers

- The PPP lease retry fix in source commit `58121a2ed2c16770789bf3334624de46b871f2ca` changed `vpn_server_lease_policy.h` and its `rc_io_retry_policy.h` dependency. The XY-C1 firmware workflow's push and pull-request path filters tracked `vpn_server.c` but omitted both headers, so a header-only production change did not trigger target Build/TRX/artifact verification.
- Add both production headers to both path filters. The workflow file itself is already in the trigger paths, so this correction schedules a fresh exact-head XY-C1 run.
- The VPN host regression #46364509586 passed for the source fix; the prior test-only firmware run skipped the build, and no L3 result was available. The new production-source XY-C1 run is required.
- Exact-head AI handoff run #46364831943 and the new XY-C1 run triggered by THIS COMMIT remain pending.

## 2026-11-30 14:13 UTC+8 — Bring VPN roadmap below the handoff size limit

- Follow-up to `58121a2ed2c16770789bf3334624de46b871f2ca`: the first exact-head AI handoff contract failed because `REFACTOR_ROADMAP.md` was 131,200 bytes, 128 bytes above its 131,072-byte hard limit.
- This docs-only correction compresses the VPN module summary without dropping the bounded lease-write EINTR fix or its validation boundary.
- The VPN server lifecycle workflow #46364509586 passed on `58121a2`; the docs failure was isolated to the roadmap byte limit. Exact-head AI handoff validation for THIS COMMIT remains pending.
- No firmware source changed; this correction adds no new firmware/L3 claim.

## 2026-11-30 14:10 UTC+8 — Bound VPN server lease append EINTR retries

- Base main SHA: `0518538d167b484bc2637baba33d3a0b9587582d`; resulting SHA: THIS COMMIT (resolve from live main during the next recovery).
- Scope: `trunk/user/rc/src/vpn_server_lease_policy.h`, `trunk/user/rc/src/tests/vpn_server_lease_policy.c`, `.github/workflows/vpn-server-stability.yml`, and `scripts/check_vpn_server_lifecycle.py`.
- Defect: `vpn_server_lease_append_record()` retried `write()` indefinitely on consecutive EINTR results. A signal storm could keep the PPP lease publication callback spinning rather than returning a bounded error.
- Fix: use the shared eight-consecutive-EINTR policy; successful partial writes reset the retry budget. On exhaustion, return failure with the original EINTR status so the caller's existing append rollback runs.
- Regression: the lease-policy test injects three transient EINTR failures and checks successful publication, then injects more than the retry budget and verifies bounded failure without fsync. The VPN workflow now compiles/runs this previously unwired test under GNU89, Werror, ASan and UBSan; its source checker asserts the production retry order.
- Validation: no local repository checkout was available for a local compile. Exact-head VPN Actions and same-source XY-C1 Build/TRX/artifact verification are PENDING for THIS COMMIT. No MIPS firmware or hardware L4 result is claimed.

## 2026-11-29 — Preserve last-good GFWList on empty input

- Added an explicit nonempty-domain check after reading the complete GFWList source and before allocating a stage. An empty or entirely-invalid list now exits without replacing the previous DNSMasq domain list.
- The prior atomic publication path remains: exclusive private sibling stage directory, checked write/close/chmod, and same-directory rename. Error paths remove stage files and keep the last-good output.
- Static regression contracts assert the nonempty-input guard, input-before-stage ordering and atomic rename. Exact-head CI for the current SHA must complete before this slice is marked PASS.
- XY-C1 build/TRX/artifact status is tracked independently; no hardware L4 claim.

---

## 2026-11-30 — Require exact six-field mount inventory records

- Production commit `01ea0541dfa6664abf90d21d2b32a44975ce9ba5` changes `automount.sh:mount_from_device()` and `spindown.sh:spindown_mount_status()` from accepting `NF >= 6` to requiring exactly six `/proc/mounts` fields. Extra-field or truncated rows set inventory to UNKNOWN; privileged/destructive callers fail closed.
- Regressions add malformed extra-column records to both helper tests and an end-to-end spindown case proving no `hdparm` call occurs for UNKNOWN mount state.
- Test-only fixes: `39534fa7` corrected two double-backslash line continuations; `05fd377f` fixed an existing double-escaped newline in the positive mount fixture; `4ab71264` restores a valid six-field inventory after the new negative case before testing `hdparm` exit-status propagation. `0870a6ed` adds stage progress output.
- Exact-head USB storage #46357512620 PASS (48 steps) and Process inventory #46357512655 PASS on `4ab712649a5d91e82904b7bad5d4cb1c022d0cd7`. XY-C1 #46356887872 is still building production-source SHA `01ea0541dfa6664abf90d21d2b32a44975ce9ba5`; Build/TRX/artifact completion is not yet verified. No physical-router L4 claim.

---

## 2026-11-30 — Align SmartDNS startup rollback and handoff contracts

- DNSMasq #46355886091 on parent `d2b5c17849c088001a1a99d79cbc95401dcb17cf` passed the SmartDNS launch, process, firewall, DNSMasq, NVRAM and atomic-config shell regressions, then failed at the final source contract because `Start_smartdns()` now contains 11 rollback call sites (the additional branch handles failure to allocate the private config stage) while the checker still expected 10. The checker now asserts the eleventh call and pins the allocation-failure rollback branch.
- AI docs #46355886158 failed because the current handoff had lost the mandatory exact checkpoint heading/sentence. The required conditional-edit/no-op wording and end-of-session accuracy checkpoint are restored. Process fail-closed #46355886048 was IN_PROGRESS at last poll.
- Earlier same-source evidence on `d8cff1b8`: USB storage #46355644588 PASS and Process inventory #46355644641 PASS; XY-C1 #46355644575 remained IN_PROGRESS. No Build/TRX/artifact or hardware L4 claim is made.

---

## 2026-11-30 — Correct SmartDNS private-stage PID identity contract

- Production SHA `efbde876753cbcc4c9c0c0fb5d41a9242d9fbab8` removes the firmware-disabled BusyBox `mktemp` dependency from SmartDNS config, INI-state and Adblock staging using exclusive sibling directories (0700) and private stage files (0600); same-directory atomic rename and failure cleanup are retained.
- The allocator now uses shell PID plus a bounded attempt suffix to avoid concurrent name collisions (`d8cff1b83db62c14cd70a1a4109efb0526119ea3`). Its new source checker mistakenly asserted the old `tmp.$.` spelling rather than `tmp.$$.`; exact DNSMasq #46355644628 and Process fail-closed #46355644609 both reached and passed the preceding shell regressions before failing on that single assertion. Process inventory #46355644641 PASS.
- The checker assertion is corrected in this commit. Storage #46355644588 and XY-C1 #46355644575 were IN_PROGRESS on the failing parent SHA; no Build/TRX/artifact or physical-router L4 claim is made. Await exact-head reruns before closing L2/L3.

---

## 2026-11-30 — Reject DHCPv6 DUID generation without a usable hardware identity

- Parent main: `4505bfc4fd97e7b7179d8d5bede228018e99f851`; source/test/workflow changes are committed atomically as `9b5412af9300837cb90592c74150cc88bc27e0ba`.
- `gethwid()` previously returned zero both when `SIOCGIFCONF` failed and when no supported Ethernet/IEEE802 interface existed; `get_duid()` treated only negative lengths as failure, allowing a zero-length hardware identity to be wrapped in a persisted DUID. Enumeration errors are now preserved, empty inventories map to `ENODEV`, and DUID creation is rejected before construction/publication.
- Added a GNU89/Werror ASan/UBSan policy regression for positive, empty and failed hardware-identity results. Updated the staged shared-header compiler contract and DHCPv6/XY-C1 path filters.
- Exact DHCPv6 IA publication workflow #46353404347 and DHCPv6 script retry #46353404062 PASS; AI handoff #46353404400 PASS. XY-C1 #46353404129 is IN_PROGRESS on this exact SHA; Build/TRX/artifact and MIPS/router L3/L4 are not claimed.

---

## 2026-11-30 — Reject IGMPproxy startup without an upstream VIF

- Parent main: `acef1caec22e5a865b30e529e08a9107f9af6005`; the patch/apply and source-contract baseline passed exact IGMPproxy workflow #46352425112.
- `igmpProxyInit()` previously emitted an error if `upsvifcount` was zero but still initialized IGMP, routing state and timers, leaving a daemon that cannot forward multicast. It now checks `igmpproxy_has_upstream_vif()`, calls `disableMRouter()` and returns initialization failure before those stages.
- Added zero/positive upstream-count policy assertions and Python source-contract ordering checks. Exact IGMPproxy workflow #46353316448 and AI handoff workflow #46353316402 PASS on the repair commit; no target multicast routing or hardware validation is claimed.

---
## 2026-11-30 — Restore TLS verification and atomic cache publication for FRP release archive

- Parent main SHA: 079fefaa8632fda702853db36f2dd490f633c27c; FRP Makefile/helper/regression, source checker/workflow, XY-C1 build-input paths, module roadmap and handoff repair are one atomic main commit.
- FRP 0.60.0 MIPSel archive download previously used --no-check-certificate, disabling TLS certificate-chain verification, and wrote directly to the final cache. A failed partial transfer could leave a file accepted by the next run's existence check.
- The Makefile delegates to a host-side helper that requires HTTPS before cache use, retains Wget default CA verification and --https-only, preserves -t5 and the 20-second timeout, validates cached/new tar archives, downloads into a mode-0600 same-directory stage, and atomically renames only a complete archive. Cleanup traps remove failed partial stages.
- Fake-Wget regression covers partial-transfer cleanup/retry, valid-cache reuse, corrupt-cache replacement, successful-but-invalid archive rejection, symlink cache replacement without modifying its referent, HTTP downgrade and path-traversal rejection. Local disposable-copy shell syntax/fault injection PASS; no live network fetch or full firmware build is claimed.
- FRP workflow/source checker include helper and test; XY-C1 push filters track package Makefile and build helper. Exact FRP workflow, AI docs and same-SHA XY-C1 Build/TRX/artifact remain pending. No independent SHA-256 digest pin, transactional extraction directory, target runtime or hardware L4 result is claimed.

---

## 2026-11-30 — Correct Networkmap NBNS source-contract check after response correlation change

- Parent main SHA: 63736e7c264e18996d374a7b31c000fec9db2f6c; checker correction commit: 079fefaa8632fda702853db36f2dd490f633c27c.
- Networkmap policy binaries compiled under GNU89, -Wall/-Wextra/-Werror and ASan/UBSan and emitted UDP peer/header/name-bounds PASS markers, but exact run #46350776854 failed in the Python source checker with ValueError: substring not found. The implementation correctly replaced direct flags[0] inspection with networkmap_nbns_response_header_matches(); only the checker still searched for the removed expression.
- The source-order assertion now pins the new response-header predicate after peer matching. Exact Networkmap run #46351092763 PASS; Process inventory #46350776803 also PASS. XY-C1 #46350776889 remained IN_PROGRESS at Build XY-C1 when last checked.

---

## 2026-11-30 — Avoid disabled BusyBox mktemp applet for Dropbear key rotation

- Parent main SHA: fb6ea6100b1ec110d33c55f396d39fa0720dcbf9; correction commit: bb7a04e26bd98360f61349c55f24e873c0f03b60.
- Board BusyBox configuration disables CONFIG_MKTEMP. Replaced the Dropbear rotation staging mktemp -d call with a private parent plus bounded exclusive mkdir allocation attempts; Process checker pins both the disabled applet and implementation.
- Exact Process lifecycle regression #46350972560 and inventory #46350972512 PASS. Exact XY-C1 #46350972529 was IN_PROGRESS at Build XY-C1 when checked; hardware SSH L4 remains unverified.

---

## 2026-11-30 — Make Dropbear host-key rotation crash-recoverable

- Parent main SHA: e5cfd03202c61ff1b5b22bf418399dfac404b964; commit fb6ea6100b1ec110d33c55f396d39fa0720dcbf9 changed the Dropbear launcher, adversarial fixture and Process integration source contract.
- func_createkeys() generates and validates a full replacement set in a private staging directory before moving prior host keys. Manifest plus rotation_started / rotation_committed markers permit rollback after partial backup/publication and startup recovery of interrupted or committed transactions.
- Exact Process lifecycle regression #46350577837 and inventory #46350577799 PASS; same-SHA XY-C1 #46350577844 was in Build XY-C1 at last check. Live SSH and hardware L4 are not claimed.

---

## 2026-11-30 — Add NBNS query transaction-ID and response-opcode correlation

- Parent main SHA: bb7a04e26bd98360f61349c55f24e873c0f03b60; implementation commit: 63736e7c264e18996d374a7b31c000fec9db2f6c.
- Networkmap rejects NBNS responses whose transaction ID is not outbound query ID 0x8796 or whose opcode is not a response, even when source IP/port match. Datagram truncation and complete-name-record bounds remain enforced; policy regressions cover matching and mismatched headers.
- Process inventory #46350776803 PASS. The first exact Networkmap regression #46350776854 failed only in a stale checker substring lookup after policy binaries passed; checker correction and successful exact rerun are recorded above. Matching XY-C1 #46350776889 was IN_PROGRESS at Build XY-C1.

---
## 2026-11-30 — Correct Dropbear effective-UID lookup in storage regression

- Parent main SHA: `62fff5cc31aedfde25c9cf619800bd421d268601`; this correction changes Dropbear implementation, its adversarial regression and source contract, the module row, session handoff and root log atomically.
- Process lifecycle exact run #46346423448 exposed a genuine regression in the new Dropbear fixture: default daemon arguments could not be created. Reviewing the committed source showed both effective-owner commands had been transformed by JavaScript template interpolation from `/proc/$$` into the literal `/proc/$`; the production helper therefore always failed its UID lookup. The fixture correctly caught this.
- Replaced the broken procfs-derived owner lookup with `id -u`, explicitly rejecting empty/nonnumeric identity output before comparing directory and argument-file owners. BusyBox includes the `id` applet and its `-u` option.
- The fixture now includes the failure status in its diagnostic; symlink, dangling-link, FIFO and hard-link cases remain. The Process checker pins two `id -u` lookups and rejects the malformed `/proc/$` spelling.
- AI handoff checkpoint correction #62fff5 exact run #46346574770 PASS. Parent d69 MTD/USB regression suite and MTD-source XY-C1 Build/TRX/artifact #46344952721 PASS. Corrected Dropbear exact-head Process and XY-C1 checks are pending. No local shell or physical-router validation is claimed.

---

## 2026-11-30 — Restore the mandatory session handoff checkpoint

- Parent main SHA: `5084ec0a672c601ae8bc2fedbd38fc13dc698362`; this correction restores the required handoff checkpoint section and refreshes the exact validation facts in the handoff and root log.
- Exact AI handoff documentation run #46346423367 failed because the previous checkpoint rewrite removed the mandatory `## Mandatory handoff checkpoint` section and the required sentence `The checkpoint is mandatory; a document edit is conditional.`. The AI documentation validator explicitly enforces both.
- Restored the mandatory section verbatim with the required current-state, exact-head Actions, unresolved-blocker, validation-boundary and first-action inspection rule. This is a documentation-contract repair; no firmware or Dropbear source changed.
- Validation facts refreshed: d69 MTD/USB tests PASS; MTD product-source XY-C1 #46344952721 PASSed Build, TRX and artifact upload on SHA `0bcf948bd9299e1849e0e60a554f2e53da67ad56`. On 5084ec0, Process inventory and MiniUPnP/802.1x regressions PASS; Process lifecycle and XY-C1 remain IN_PROGRESS. AI handoff exact-head correction rerun is pending.
- No local test or physical-router L4 is claimed.

---

## 2026-11-30 — Harden Dropbear persistent SSH argument storage

- Parent main SHA: `d69fb8df8dc4522ac41ce34d7ecedd9fdba19045`; Dropbear script, lifecycle regression, Process source contract, module dashboard, session handoff and root log are one atomic slice in THIS COMMIT.
- Source review found that `func_storage_dir_prepare()` created the host-key directory as mode 0755 without owner validation, while `func_get_extra_args()` followed an unchecked `extra_args` path for both default-file creation and reading. A dangling symlink could redirect the privileged default write; symlink/FIFO/hard-link inputs were not explicitly rejected before argument consumption.
- The storage directory now must be owned by the launching effective UID and is restricted to mode 0700. Missing argument files are created under umask 077 with shell noclobber; existing paths must be regular, non-symlink, same-owner and singly-linked, then are restricted to mode 0600 before read.
- Extended the Dropbear lifecycle regression with regular/default compatibility and symlink, dangling-symlink, FIFO and hard-link fault fixtures; hostile cases assert that external targets/content/modes remain unchanged. Extended the Process integration checker to pin the source/test contract.
- Existing Process workflow path filters already include the production script, fixture and checker for both push and pull_request; XY-C1 already tracks `sshd.sh`. No workflow-trigger change was needed.
- Parent exact-SHA d69: MTD #46345458919, Process inventory #46345458955 and AI docs #46345458935 PASS; USB storage #46345458917 remained IN_PROGRESS. This slice's exact Process and XY-C1 checks are pending. No local test, target MIPS build, live SSH or hardware L4 result is claimed.

---

## 2026-11-30 — Preserve the legacy MTD backup regression marker

- Parent main SHA: `54d95861986278f7af998ec0813b995708ec70f1`; this is a test-fixture compatibility correction plus handoff, roadmap and log updates in one atomic commit.
- The MTD backup test was extended with a final-tar cleanup-failure/recovery scenario and renamed its terminal success message to `MTD storage backup cleanup failure and retry regression: PASS`. A separate USB hotplug workflow contains an established source contract that checks for the original literal `MTD storage backup failure and integrity regression`; its #46344952958 run passed all preceding hotplug/storage tests and failed only at this final source-contract assertion.
- Restored the original success marker at the end of the same fully completed test, immediately before the new cleanup-specific marker. Both messages are emitted only after the entire fixture passes, so neither falsely advertises partial success.
- On parent `54d95861`, MTD save+backup workflow #46345174714 PASS; AI docs #46345174681, MiniUPnP select #46345174732, UDP #46345174743, NFQUEUE #46345174762 and 802.1x #46345174690 PASS. The prior USB failure #46344952958 was solely a stale cross-workflow message assertion, not a product/runtime test failure.
- This test-only commit triggers new MTD and USB workflows; exact-SHA results are pending. XY-C1 #46344952721 remains IN_PROGRESS at Build XY-C1 with TRX/artifact pending for the MTD product-source ancestor.

---
## 2026-11-30 — Include MTD backup regression in pull-request path filters

- Parent main SHA: `0bcf948bd9299e1849e0e60a554f2e53da67ad56`; this one-file CI trigger correction and its handoff/roadmap/log status form one atomic documentation/CI commit.
- The prior MTD workflow update added `mtd_storage_backup_failure.sh` to the push path filter and executed it successfully, but the parallel `pull_request.paths` list still omitted that fixture. A PR editing only the backup test could therefore skip the workflow. Added the same path to the PR filter.
- Exact parent MTD run #46344952681 PASS for both save and backup regressions and source contract. AI docs #46344952875 and all triggered MiniUPnP, 802.1x, GPIO, HTTPD and Process checks PASS; USB hotplug #46344952958 and XY-C1 #46344952721 were still in progress. The same-SHA XY-C1 build, TRX and artifact steps had not started yet.
- The workflow path-filter correction itself triggers a new exact-SHA MTD workflow; its result is pending. No production source changed in this follow-up.

---
## 2026-11-30 — Propagate MTD backup plaintext-cleanup failures

- Parent main SHA: `4a195731f7d3417122ab5d8482df85406d9fdb24`; production backup status handling, injected cleanup/retry regression, source contract, existing MTD Actions workflow, module dashboard, handoff and root log form one atomic commit.
- `func_backup()` validated its compressed archive by decompressing to the plaintext tar path and checking `tar tf`, but ignored the final `rm -f "$tmp"` status and unconditionally returned 0. A filesystem cleanup error therefore left a plaintext copy of `/etc/storage` (inside the private 0700 work directory) while reporting the backup operation as fully successful.
- The verified-tar cleanup is now a checked postcondition: failure sets the established global `result=1`, logs the failed path and returns nonzero. The already validated `.bz2` backup remains available; the next invocation can remove the old tar and regenerate a clean backup.
- Extended `mtd_storage_backup_failure.sh` with an `rm` wrapper that allows `func_tarb()`'s initial `$tmp` cleanup and fails only the second `$tmp` removal, after backup integrity verification. The test requires exit status 1, confirms the compressed backup remains valid and the plaintext tar is the only residue, then retries and confirms cleanup succeeds.
- Extended the existing MTD save workflow to run both save retry and backup failure/integrity/cleanup regressions, and expanded the Python contract to pin the backup helper's nonzero status.
- Parent exact MTD save-retry + source contract #46344413835 PASS; AI docs #46344413891, MiniUPnP UDP #46344413922, NFQUEUE #46344413845, 802.1x #46344413858 and select #46344413837 PASS. TTYD XY-C1 #46343099111 PASS. MTD XY-C1 #46344246991 on source ancestor `e5e3c06f` remained IN_PROGRESS at Build.
- New backup regression and same-SHA XY-C1 Build/TRX/artifact pending. No local shell or physical storage test is claimed.

---
## 2026-11-30 — Correct MTD save source-contract assertions

- Parent main SHA: `e5e3c06fce191fa817bb0f643e38ab1084e33b80`; this atomic follow-up changes only the MTD checker and handoff, roadmap and root log.
- The first MTD checker follow-up contained contradictory assertions: it required `result=1` in `func_save()` and later prohibited `result=1` in the same function. Removed the stale prohibition. The contract now requires the global first-error state, final `return "$result"`, absence of a local-only `save_status`, and a unique per-process hash-temp suffix.
- The exact MTD shell/runtime rerun is pending on the corrected SHA. The previous exact runtime attempt #46344059589 established that the local-only status version failed the injected MTD-write regression; the production code now retains the established CLI global result.
- No local shell or physical flash test is claimed.

---
## 2026-11-30 — Preserve MTD CLI result while returning helper status

- Parent main SHA: `b8a84562180d73d5859e275e08ea54700eb5a7b6`; MTD helper correction, source contract, module status, handoff and root log are one atomic commit.
- Exact MTD workflow #46344059589 passed shell syntax but failed the existing injected write-failure regression: the first patch used only local `save_status`, while the command-line script exits through its existing global `result`. The exact job log reported `injected MTD failure unexpectedly succeeded`; this was a regression introduced by that patch, not proof that the pre-existing CLI path had lost its global result.
- Corrected `func_save()` to retain the established global first-error channel and explicitly `return "$result"` after cleanup, making the function's return status consistent with the CLI. Initial stale-file cleanup and unchanged-archive cleanup failures now also set the global status. Restored the PID suffix in the storage-hash staging pathname and pinned it in the checker.
- The dedicated MTD workflow reruns the existing flash-failure/next-save-retry/unchanged-save fixture and static contract on this exact commit; XY-C1 also watches the production script.
- Corrected exact MTD host workflow and XY-C1 Build/TRX/artifact are pending. No local shell or physical flash test is claimed.

---
## 2026-11-30 — Propagate MTD storage save failures through the CLI

- Parent main SHA: `8c24cdf7309af5199f5a4984ab648b60b2ff6927`; `func_save()` status handling, dedicated host workflow, source contract, persistence module row, handoff and root development log are one atomic commit.
- `trunk/user/scripts/files/sbin/mtd_storage.sh` already set the global `result=1` when `mtd_write` failed or the storage-hash checkpoint could not be published, but the function then ended with `rm -f "$tmp" "$tbz" "$hash_tmp"`. That successful cleanup replaced the real operation result with status 0. The `save)` CLI case invokes `func_save` as its final command, so a failed flash write could be reported to every caller as success.
- `func_save()` now owns a local `save_status`, returns early for stale-output cleanup or unchanged-archive cleanup failures, records write/hash-checkpoint/size/temporary-cleanup failures, and returns the accumulator after the cleanup attempt. It no longer relies on a global flag that is overwritten by a later command.
- The existing `trunk/user/scripts/tests/mtd_storage_save_retry.sh` injects a failed `mtd_write`, requires the `save` command to fail, then verifies a subsequent successful retry and no redundant write when the archive is unchanged. Added a dedicated Actions workflow and Python source/CLI status contract so this previously untriggered test executes on production changes.
- The XY-C1 firmware workflow already includes `mtd_storage.sh` as a production input; exact Build/TRX/artifact is required for this source change.
- Parent exact evidence: Redsocks #46343680221 and AI docs #46343680242 PASS on `8c24cdf7`; MiniUPnP UDP #46343680215, select #46343680230, NFQUEUE #46343680231 and 802.1x #46343680323 PASS. The prior ttyd XY-C1 #46343099111 was still building with TRX/artifact pending.
- New MTD host workflow and same-SHA XY-C1 are pending. No local shell/flash test or physical router storage write is claimed.

---
## 2026-11-30 — Repair Redsocks atomic-download regression fixture

- Parent main SHA: `e82986289e592fa255d77e9aad83e0ea3f6d7e38`; only the Redsocks download fault-injection test, source contract, module dashboard, handoff and root development log are changed in this atomic correction.
- Exact first run #46343548517 failed at `bash -n` before executing the tests. Its log identifies `scripts/tests/redsocks_lifecycle.sh:514`: an inline multiline `[[ ... ==` comparison was truncated when the fixture was assembled, leaving an invalid conditional. This was a regression-test construction error, not a production helper failure; the production download code was not exercised in that run.
- Replaced the malformed inline comparison with a separate expected-content file and `cmp -s`, fixed the shell fixture's `printf` newline escaping, and aligned the Python checker with the test's exact `partial country-zone cache suppressed the retry` diagnostic. The regression still requires first download partial-write + status 23, no published cache/staging residue, a second successful download, exact full content and no stage residue.
- Exact corrected-SHA Redsocks syntax/runtime/source-contract result is pending. No local shell test is claimed.

---
## 2026-11-30 — Publish Redsocks country-zone downloads atomically

- Parent main SHA: `da116f0f86743a45d120bcb10061b1a7b7b4b590`; the country-zone publication fix, injected download-failure/retry regression, source contract, module status, handoff and root development log are one atomic commit.
- `func_iptables()` used `wget -P` to write straight to the final `cn.zone`. A network failure after writing partial but nonempty content returned failure yet left that file behind; the next invocation treated `[ -s "$CNZONE_FILE" ]` as a cache hit and permanently skipped the retry, leaving an incomplete country bypass set.
- The download now writes to a unique same-directory `mktemp` file with `wget -O`, removes the stage on download/empty-output/publication failures, and publishes with `mv -f` only after a successful nonempty transfer. The storage save runs only after publication; the primary error status is preserved.
- Added an injected regression whose first download writes partial content then returns 23; it verifies no final cache or staging file remains. The next call succeeds, proves a second download occurred, and checks the complete cache content and stage cleanup. The Python checker requires the atomic staging/rename ordering and regression markers.
- Existing `.github/workflows/redsocks-lifecycle.yml` path filters and host Actions cover shell syntax, runtime regression and source contract. There is no Redsocks XY-C1 production path trigger.
- Parent exact evidence: ttyd Process/checked-NVRAM regression #46343098960 PASS, AI docs #46343098943 PASS, Process inventory #46343099026 PASS, MiniUPnP UDP #46343099041, select #46343099017, NFQUEUE #46343099014 and 802.1x #46343098933 PASS. TTYD XY-C1 #46343099111 remained IN_PROGRESS at Build; TRX/artifact pending.
- New exact-SHA Redsocks workflow pending. No local shell/BusyBox run or physical L4 is claimed.

---
## 2026-11-30 — Reject ttyd port zero after decimal normalization

- Parent main SHA: `3807d16db9ea767a8dda76a14927b74ebe957fd5`; the one-line production range fix, live module dashboard, handoff and root development log are one atomic commit.
- `ttyd_normalize_port()` removed leading zeroes and checked decimal syntax, width and `<= 65535`, but failed to require `>= 1`. Port `0` and zero-padded `00000` therefore passed validation even though the configured service port is documented by the script as 1–65535; passing zero asks the OS to choose an ephemeral port rather than the configured/listener port.
- Added the lower-bound guard after normalization. Existing `trunk/user/ttyd/tests/ttyd_lifecycle.sh` already exercises `0` and `00000` and verifies rejection before launch or NVRAM mutation; positive `00080` still normalizes to 80.
- Existing Process lifecycle workflow path filters include the ttyd source and test and its job runs the shell regression. Existing XY-C1 firmware path filters include `ttyd.sh`; exact-head Actions must verify both test and product build.
- Parent exact tests: infosvr source/ASan suite #46342800168 PASS, AI handoff #46342800173 PASS, Networkmap #46342459519 PASS; MiniUPnP UDP #46342800220, select #46342800159, NFQUEUE #46342800178 and 802.1x #46342800188 PASS. Ancestor p910nd #46341985986 and LPRng #46341408412 PASS.
- This commit's ttyd/Process/XY-C1 exact-SHA checks are pending. No local shell execution, firmware build or router runtime is claimed.

---
## 2026-11-30 — Correct infosvr dispatch checker after transaction-ID regression

- Parent main SHA: `1a9294e6cab31b57e54ff34d1045bf78096ebdee`; source-contract correction, roadmap, handoff and development-log update are one atomic commit.
- Exact infosvr run #46342670100 compiled and executed all GNU89/Werror ASan/UBSan tests successfully, including the updated aligned/unaligned GETINFO and GETINFO_MANU transaction-ID echoes. It then failed before RC source-contract validation because `check_infosvr_packets.py` still expected the previous console PASS message; the production output had already been renamed to describe transaction-ID correlation.
- Updated the source contract to require the new exact PASS message. No production source or test behavior changed in this correction. Trigger a fresh exact-SHA infosvr run and verify the rest of the suite.
- Exact AI docs #46342670084, Process #46342670147, 802.1x #46342670109, MiniUPnP UDP #46342670193, select #46342670154 and NFQUEUE #46342670292 PASS on parent. XY-C1 #46342670269 is still IN_PROGRESS before Build XY-C1; TRX/artifact pending.
- No local host compilation or firmware test is claimed.

---
## 2026-11-30 — Echo ASUS infosvr discovery transaction IDs in replies

- Parent main SHA: `0bf77ae4503decb7f00a37b53164cf039153f8f4`; the production response fix, GNU89 sanitizer dispatch regression, source-contract update, infosvr roadmap row, handoff and this log entry are one atomic main commit.
- `IBOX_COMM_PKT_HDR.Info` is the request transaction identifier. `process_packet()` correctly cleared its reused 512-byte response buffer and applied a read-only opcode allowlist, but it rebuilt only ServiceID, PacketType and OpCode. Every GETINFO / GETINFO_MANU response therefore carried Info=0 instead of correlating with the request. Existing dispatch coverage accidentally asserted this broken zero value.
- The response now copies `hdr->Info` into `hdr_res->Info` only after the GETINFO / GETINFO_MANU whitelist succeeds. Unsupported mutating opcodes still return without a response. The dispatcher test checks aligned and unaligned GETINFO transaction echo and a second distinct GETINFO_MANU identifier; the Python source contract pins the production assignment and its position after the whitelist.
- `.github/workflows/infosvr-packet-stability.yml` already path-filters the production file, dispatcher test and checker; the existing XY-C1 source path filter also covers `infosvr.c`, so no workflow changes were required.
- Exact parent status: Networkmap #46342459519 and AI handoff docs #46342459616 are IN_PROGRESS; parent XY-C1 #46342459552 is IN_PROGRESS before Build XY-C1. Ancestor p910nd #46341985986 and LPRng #46341408412 regressions PASS.
- New exact-SHA infosvr host/sanitizer/source-contract and XY-C1 Build/TRX/artifact checks are pending. No local compile or physical-router L4 is claimed.

---
## 2026-11-30 — Fix Networkmap DHCP lease helper's invalid void return

- Parent main SHA: 06d866fb4e6e2b1933cabfde961d552e4130d73d; production source, Networkmap checker, handoff and root log are committed atomically in THIS commit.
- lookup_dhcp_list() has a static void signature but returned an int ret when /tmp/dnsmasq.leases could not be opened. This is a C constraint violation and emits a compiler diagnostic; the value was never assigned and had no useful semantics.
- Replaced the expression return with a bare return, removed unused ret and i, and removed the unused IPv6 lease counter. Added a source contract verifying the missing-file early exit and rejecting value-return/dead-local regressions.
- Exact parent p910nd regression #46341985986 PASS; AI handoff docs #46341985978 PASS; NVRAM audit #46341985972 PASS. XY-C1 #46341985998 was still running Build XY-C1; TRX and artifact upload remained pending at last poll.
- No local compile or firmware validation is claimed; exact-head Networkmap CI is pending.

---

## 2026-11-30 — Require p910nd lock files to be owned and private

- Parent main SHA: `14a27188866996859a58273240ac6102f1c76e6f`; lock policy, production open/metadata checks, GNU89 sanitizer regression, Python source contract, PR path filter, handoff and log are committed atomically in THIS commit.
- `get_lock()` previously accepted any regular, single-link inode before taking a blocking `F_SETLKW` lock. It did not verify that the inode belonged to the daemon's effective UID or that it was not writable by group/other; an unrelated pre-created lock file could therefore be used to obstruct startup.
- The validator now requires regular-file type, one hard link, matching effective owner and no group/other write bits. Newly created files use 0600 regardless of process umask. Regression covers owner mismatch, group/other write permission, valid private files, hard links, directories, FIFOs and character devices.
- Exact-parent Actions PASS: LPRng #46341408412; AI docs #46341408498; Process inventory #46341408339; NVRAM audit #46341408391; MiniUPnP NFQUEUE #46341408411, select #46341408441, UDP #46341408457; 802.1x #46341408494. XY-C1 #46341408358 was still at Build XY-C1, with TRX/artifact pending at last poll.
- No local host build, firmware TRX or physical router test is claimed. Exact-SHA p910nd regression and source contract are pending.

---

## 2026-11-30 — Send LPRng ACKs as one binary byte without SIGPIPE

- Parent main SHA: `74748a68290a9ecada666b6607616eda5c8d2482`; production source, socket-send regression, source integration checker, handoff and log are committed atomically in THIS commit.
- `send_ack_packet()` used `strlen(buffertosend)` to size a protocol ACK. A valid zero/success byte is NUL, so that case silently emitted no bytes. The function also used `lpd_system_write` on a TCP socket, which can raise SIGPIPE and terminate the worker when the client has disconnected; the existing safe adapter `lpd_system_send` uses `MSG_NOSIGNAL`.
- Changed ACK delivery to one explicit `unsigned char` with `sizeof(ack_byte)` through `lpd_system_send`, rejecting null/negative socket handles. Added a regression asserting a zero ACK is transmitted as exactly one NUL byte, and pinned the production helper's byte length and no-SIGPIPE adapter in `check_lprng_sigchld.py`.
- Previous exact-head checks: UDPXY #46340655868 PASS; Process inventory #46340655849 PASS; MiniUPnP select #46340655845 PASS; 802.1x #46340655843 PASS; MiniUPnP NFQUEUE #46340655808 PASS; MiniUPnP UDP #46340655917 PASS; NVRAM transaction audit #46340655831 PASS; AI documentation #46340920303 PASS after restoring the full root development-log window. XY-C1 #46340655819 remained at Build XY-C1, with TRX/artifact pending at last poll.
- No local compile, firmware TRX or physical router test is claimed. Exact-SHA LPRng regression and XY-C1 final output checks are pending.

---

## 2026-11-30 — Restore the root development-log window and verify UDPXY RTP parsing

- Parent main SHA: `5b6d77b9a787ec7856eeabd9e81704ffea410cdd`. Restore the complete 57-record root log window from the immediately preceding history and prepend these two RTP records; no archive shard or index is changed.
- UDPXY exact-head workflow #46340655868 PASS on this parent: request parser GNU89/-Werror ASan/UBSan; RTP variable-header/padding GNU89/-Werror ASan/UBSan; HTTP complete-send regression; parser/firmware source contract. The first RTP run #46340387317 had exposed only a bad no-CSRC fixture (profile bytes at 14–15); follow-up #5b6d77b corrects the profile to 12–13 and the word count to 14–15.
- Additional exact-head checks PASS: Process inventory #46340655849, MiniUPnP select #46340655845, 802.1x #46340655843, MiniUPnP NFQUEUE #46340655808, and MiniUPnP UDP #46340655917.
- AI documentation workflow #46340655832 caught this task's accidental replacement of the full root `dev_log.md` history with a one-record file. This repair restores the complete prior window and records the RTP implementation and fixture correction here; a fresh AI validator run is expected on the repair commit.
- NVRAM audit #46340655831 remains IN_PROGRESS in raw ioctl/kernel API caller auditing after its host policy and lock regressions passed. XY-C1 #46340655819 remains IN_PROGRESS at Build XY-C1; production-input detection and atomic sys/queue installation passed, while TRX/artifact steps are pending.
- No local cross-build, firmware TRX or hardware router L4 is claimed. Next: validate the restored root-log/archive integrity, then check NVRAM and XY-C1 final steps.

---

## 2026-11-30 — Harden UDPXY RTP variable-header and padding parsing

- Parent main SHA: `35bb8ef17eb14fd67379adaf8b01ff54fb04e817`; RTP parser/header, incremental file-reader integration, GNU89 sanitizer regression, Python source contract and focused workflow are atomic in source commit `58166de6e56de6ac0fa9ff3e8427e215625556be`.
- RTP_hdrlen previously read extension length at fixed byte 14 regardless of CSRC count, although RFC 3550 places extension fields after the complete CSRC list. This misframed CSRC+extension packets. The signed-char length shift also invoked undefined behavior for high-bit bytes.
- RTP_process bounded header/padding arithmetic only when verify was enabled. RTP-to-TS file conversion disables payload verification, so malformed lengths could underflow the payload length. The parser now decodes unsigned network-order words, reports exact incomplete-header sizes, validates nonzero/in-range padding on every path, and preserves caller pointer/length on failure.
- read_rtp_file now fetches CSRC/extension fields incrementally; stream probing rejects a buffer with no payload byte after the header; maximum extension-prefix sizing includes all 15 CSRC slots.
- Added GNU89/-Werror ASan/UBSan tests for truncated fixed/CSRC/extension headers, CSRC+extension offsets, high-bit length words, audio profile prefix, valid padding, invalid zero/oversized/high-bit padding and verify-disabled malformed packets.
- Initial exact-head run #46340387317 compiled both parser and RTP test, then failed at RTP test line 69 because the test fixture placed the no-CSRC profile identifier at 14–15. The production code compiled; the dedicated fixture-only follow-up #5b6d77b corrected the profile/length layout. Exact-head full UDPXY suite later passed as #46340655868.
- Parent source checks on 8460e6f: Process #46339646354, inventory #46339646378, AI #46339646396, 802.1x #46339646402, MiniUPnP select #46339646341, UDP #46339646504 and NFQUEUE #46339646567 PASS. Later concurrent security commits 35bb8ef restored OpenVPN HTTPS certificate verification.
- No local host compile, firmware build/TRX or physical router L4 is claimed.

---

## 2026-11-29 — Restore TLS verification for OpenVPN source download

- Parent main SHA: `8460e6fbe56cc5cc81e74ec5c7f6174fb2976a9d`; OpenVPN package Makefile, shell regression, workflow path filters, handoff and dev log are committed atomically in THIS COMMIT.
- `trunk/user/openvpn/Makefile` fetched the upstream OpenVPN 2.5.10 release archive over HTTPS with wget's `--no-check-certificate`, disabling TLS certificate-chain verification and allowing a network attacker to impersonate the download host during firmware builds.
- Removed only `--no-check-certificate`; the same HTTPS release-tag URL, retry count, timeout and output path are preserved. Wget now verifies the certificate chain against the build host's configured trust.
- Extended the OpenVPN regression to reject the insecure flag, require the exact upstream HTTPS v2.5.10 release archive URL and pin the expected wget invocation. Added the package Makefile to both push and pull-request workflow path filters.
- This restores transport authentication but does not claim a separately pinned SHA-256 archive digest.
- Parent Dropbear exact checks: Process #46339646354 PASS, inventory #46339646378 PASS, AI docs #46339646396 PASS, MiniUPnP select #46339646341, UDP #46339646504, NFQUEUE #46339646567, and 802.1x #46339646402 all PASS. Parent XY-C1 #46339646453 was still at Build XY-C1; TRX and artifact upload were pending.
- No local shell run, package build or router L4 result is claimed. Next: verify the OpenVPN workflow on this exact SHA and re-check XY-C1 Build/TRX/artifact before another independent source fix.

---

## 2026-11-29 — Re-enable Dropbear upstream hardening probes

- Parent main SHA: `347b5ecefdc73902962a9b24ea372dd9f5e70e4e`; Dropbear package Makefile, lifecycle regression, process source contract, session handoff and dev log are committed atomically in THIS COMMIT.
- Dropbear 2025.87's firmware package explicitly passed `--disable-harden`, opting out of upstream configure-time compiler/linker hardening even though the upstream release defaults those feature probes on and detects what the build toolchain supports.
- Removed the single opt-out and documented why the default probes should remain enabled. All unrelated package configuration flags are unchanged; no target compiler flags were hardcoded, preserving upstream's cross-toolchain feature detection.
- Added a check to `dropbear_daemon_lifecycle.sh` and `scripts/check_process_lifecycle_integration.py` so either a future package opt-out or a missing regression guard fails the Process workflow.
- Parent #46339446604 UDPXY parser, #46339446647 AI docs, #46339446613 MiniUPnP select, #46339446653 UDP, #46339446542 NFQUEUE and #46339466611 802.1x passed. Parent Process inventory #46339446559 and NVRAM audit #46339446556 were in progress; XY-C1 #46339446577 was building with TRX/artifact pending. These are not results for this commit.
- No local cross-build or router L4 is claimed. Next: inspect exact-head Process and XY-C1 runs; require the full Build → TRX → artifact sequence before claiming firmware validation.

---

## 2026-11-30 — Anchor UDPXY GET parsing to the request-line start

- Parent main SHA: 1d044199f3eb537ed5d97843d7c717ba60e3ab6e; the production parser, GNU89 regression, Python source contract, handoff and development log are committed atomically in THIS COMMIT.
- get_request() previously searched the whole recv() buffer for "GET /", accepting a valid GET substring after arbitrary prefix bytes or leading whitespace. Such input is not a valid HTTP request line and should not be normalized into a relay command.
- Require "GET /" at offset zero while retaining length-bounded NUL detection and path extraction. Added regression for junk-prefixed GET, leading whitespace and unsupported POST; the existing request-parser workflow already covers these paths.
- At commit time the XUPnD checker follow-up Process run #46339278951 and AI docs #46339278950 were in progress; the prior source commit's USB storage #46339004648 and NVRAM #46339004623 both passed. The prior XY-C1 run #46339004523 was still building with TRX/artifact pending.
- No local test or hardware result is claimed. Next: inspect exact-head UDPXY parser Actions, the corrected Process umbrella and XY-C1 Build/TRX/artifact.

---

## 2026-11-30 — Normalize XUPnD selector checker whitespace

- Parent main SHA: f7fada6ac55537ed4a10db69bc774bc66e8fd0a0; this commit adjusts only the Python/workflow source assertions and refreshes the handoff/log.
- Exact Process run #46339004573 compiled and executed the XUPnD configuration regression successfully (step 87), including the new strict boolean cases. It then failed at step 104, scripts/check_process_lifecycle_integration.py line 562, because the checker expected the helper call to have no whitespace after the opening parenthesis while the production C call is split over two lines.
- Correct the integration checker by normalizing the C function-body whitespace before matching the call, and make the embedded workflow assertion match the normalized representation. Production source and regression behavior are unchanged.
- All other completed exact-SHA checks passed: Process inventory #46339004635, DNSMasq #46339004641, HTTPD #46339004620, WAN route #46339004606, MiniUPnP UDP/NFQUEUE/select #46339004598/#46339004530/#46339004528, 802.1x #46339004579, WAN DHCP #46339004575, AI docs #46339004560 and Firewall startup #46339004541. USB storage #46339004648, NVRAM #46339004623 and XY-C1 #46339004523 remained in progress at last check.
- No local compilation or physical hardware test is claimed. Next: verify the corrected exact-head Process umbrella, XY-C1 Build/TRX/artifact and the still-running independent checks.

---

## 2026-11-30 — Reject malformed XUPnD IPTV integration selector

- Parent main SHA: 7cebea5a6bbdf93965526e8bfa1341839400818f; the XUPnD selector parser, production fail-closed gate, GNU89 regression, source contracts, handoff and log are committed atomically in THIS COMMIT.
- The UI exposes xupnpd_udpxy as a strict 0/1 selector, but the generated-Lua path previously treated every value other than 1 as disabled. Corrupt stored values could therefore suppress the udpxy URL without reporting invalid configuration.
- Added a strict helper preserving the missing-key empty-string default and accepting only empty, 0 or 1; malformed values now return EINVAL and abort staging before the live XUPnD configuration pair is published. Regression covers valid values, malformed strings, NULL input and NULL output.
- Exact parent udhcpc regression #46338562053 PASS, including the scalar-width GNU89/Werror ASan/UBSan host test and Python source contract. Parent Process lifecycle #46338562263 and XY-C1 #46338562148 were still in progress at last check: completed Process XUPnD/AP subtests and firmware pre-build steps passed; XY-C1 Build was running while TRX/artifact upload remained pending. NVRAM audit #46338562161 was still in its raw ioctl/API caller audit.
- No local compilation or hardware test is claimed. Exact-head XUPnD Actions and final XY-C1 Build/TRX/artifact status remain pending on this commit.
- Next: verify the exact-head Process lifecycle regression and XY-C1 build outputs, then continue an independent source reliability/security fix.

---

## 2026-11-30 — Validate fixed-width scalar DHCPv4 option lengths

- Parent main SHA: `ff7d4810a1971f263e3f5c5888dc56d70f67cfee`; production `fill_envp()`, scalar-width policy, GNU89 regression, Python source contract, session handoff and dev log are committed atomically in THIS COMMIT.
- The DHCP option formatter `xmalloc_optname_optval()` consumes a value repeatedly in `option_type`-sized chunks, even for non-list options; its source contains an explicit TODO noting that repetition should only be allowed for `OPTION_LIST`. This left single-value DHCP fields vulnerable to malformed lengths being interpreted as multiple values or silently truncated.
- Added `udhcpc_fixed_width_scalar_option_is_well_formed()` and applied it to non-list `OPTION_IP`, `OPTION_U8`, `OPTION_U16`, `OPTION_U32` and `OPTION_S32` values using `dhcp_option_lengths[option_type]`. Malformed lengths are converted to `!invalid!` before generic conversion, while true lists and variable/custom formats retain their existing parsers.
- Added GNU89 regression coverage for valid 1/2/4-byte widths, absent/zero, short, overlong, mismatched widths and invalid NULL/zero-width arguments; extended the Python source contract to verify the production fail-closed ordering.
- Parent AP Process regression #46338253515 PASS; Process inventory #46338253439, AI docs #46338253469, MiniUPnP NFQUEUE/select/UDP #46338253522/#46338253401/#46338253395 and 802.1x #46338253470 PASS. Parent XY-C1 #46338253380 is marked success but Build XY-C1, TRX and artifact upload were SKIPPED, so no firmware L3 claim is made.
- No local compile or physical router test is available. Exact-head DHCP source/test workflow and firmware validation are pending at commit creation.
- Next: verify the scalar-width DHCP regression on this SHA and require an actual XY-C1 Build/TRX/artifact sequence rather than interpreting skipped steps as PASS.

---

## 2026-11-30 — Clear previous AP output before symlink fixture

- Parent main SHA: `64b567f6a83bb7cf2e442090e5319a554de10285`; AP shell regression, handoff and dev log are committed atomically in THIS COMMIT.
- Exact Process run #46337998047 on prior main `64b567f6a83bb7cf2e442090e5319a554de10285` passed the AP test's content publication, overwrite, mode-0600, empty-profile and allowlist cases, then failed at `ln -s "$TMP_DIR/protected" "$TMP_DIR/ap2g5g.txt"`.
- The test attempted to plant a symlink over the regular config file produced by its first publication case. The failure was test setup, not the publisher's symlink defense. Removed that test artifact before creating the link; subsequent assertions still require both target-content preservation and link persistence after rejection.
- The preceding test-only commit fixed double-backslash printf newline formats, which had caused the earlier invocation to abort before reaching symlink setup.
- No local shell or hardware validation is claimed. The parent XY-C1 run #46337998061 remained in progress with Build/TRX/artifact pending.
- Next: verify the exact Process umbrella on this test correction, then inspect XY-C1 Build/TRX/artifact and continue another independent source fix.

---

## 2026-11-30 — Correct AP relay fixture newline escapes

- Parent main SHA: `9960de11b7f0aeabcfd94b9a1ea3df887ec48dc3`; AP host regression fixture, session handoff and development log are committed atomically in THIS COMMIT.
- Process umbrella #46337673397 on `67f0f26c39eb8aef234d5a571ae80e9c26a0fc00` failed at `ap_script_lock_cleanup.sh`. Its printf formats had two backslashes before `n`, which emits a literal backslash-n instead of a line terminator; the first content comparison then aborted under `set -e`.
- The production AP publisher and empty-profile fix are already on main at `9960de11b7f0aeabcfd94b9a1ea3df887ec48dc3`. This commit changes only the faulty test fixture's printf formats to single-backslash newline escapes; all publisher security and process-presence assertions remain intact.
- DHCPv4 fixed-width IP-list regression #46337673322 and AI handoff contract #46337673490 PASS on predecessor `67f0f26c39eb8aef234d5a571ae80e9c26a0fc00`. Parent XY-C1 #46337854857 for source SHA `9960de11b7f0aeabcfd94b9a1ea3df887ec48dc3` remained in progress; Build/TRX/artifact not yet validated.
- No local shell execution or hardware L4 result is claimed. Next: verify the exact-head process umbrella and XY-C1 Build/TRX/artifact, then continue independent source work.

---

## 2026-11-30 10:31 CST (UTC+8) — Preserve empty AP relay profile semantics while filtering

- Parent main SHA: `67f0f26c39eb8aef234d5a571ae80e9c26a0fc00`.
- The first safe-publisher draft used `grep -v` as the content producer. A default/comment-only AP template has no matching entries, so grep returns status 1 even though an empty generated profile is valid; propagating that status would incorrectly abort AP startup.
- Switched both profile-filter producers to `awk '!/^#/ && !/^$/'`, which emits the same non-comment, non-empty lines but exits successfully for an empty profile. Added a host regression proving that comment-only input produces a mode-0600 empty config file.
- Exact parent checks: udhcpc #46337673322, DHCPv6 #46337673304, UDP #46337673301, NFQUEUE #46337673325, select #46337673315, WAN DHCP #46337673447, 802.1x #46337673337 and AI docs #46337673490 PASS. Parent Process umbrella #46337673397, Process inventory #46337673327, XY-C1 #46337673311, NVRAM #46337673599 and USB #46337673328 were pending at last observation.
- The initial AP publisher SHA `098dabb5` Actions remain in progress at Process AP monitor check and pre-build XY-C1; this follow-up supersedes it on latest main.
- No local shell run or physical AP/hardware L4 result is claimed. Exact-head Process and XY-C1 checks are pending.

---

## 2026-11-30 — Validate all fixed-width DHCPv4 IPv4 address lists

- Parent main SHA: `098dabb5cf1c59e1c4417afebf133abf350b0518`; production `fill_envp()`, shared policy, GNU89 regression, Python source contract, session handoff and development log are committed atomically in THIS COMMIT.
- The previous code rejected partial Router (option 3) and legacy Routes (option 33) tuples but did not apply the same check to `OPTION_IP | OPTION_LIST` options such as DNS (6), LPR (9), NIS (41), NTP (42) and WINS (44). The generic string formatter computes element counts by integer division, so a non-empty option with a trailing partial IPv4 address could be silently truncated and partially accepted.
- Generalized the helper to `udhcpc_fixed_width_option_list_is_well_formed()` and made the production path validate every `OPTION_LIST` whose encoded type is `OPTION_IP` or `OPTION_IP_PAIR`, requiring respectively 4- or 8-byte tuple alignment. Invalid lists use the existing fail-closed `!invalid!` event value.
- Renamed the focused regression and extended it with complete and partial DNS server arrays. The source contract now pins the generic option-list/type-driven guard and verifies invalid-sentinel handling precedes generic conversion.
- No local checkout or local compilation is available. Exact-head BusyBox regression/source-contract, AI handoff and XY-C1 Build/TRX/artifact checks are pending at commit creation. Parent main `098dabb5cf1c59e1c4417afebf133abf350b0518` had AI docs, HTTPD auth, MiniUPnP NFQUEUE/select/UDP, 802.1x and process-inventory PASS; process umbrella and XY-C1 were still pending before this product-source change.
- Next: inspect exact-head DHCP test and target-build Actions, repair any failures, then continue independent source work without waiting on pending jobs.

---

## 2026-11-30 10:24 CST (UTC+8) — Publish AP relay temporary configs without following /tmp symlinks

- Parent main SHA: `b79f1d1b41047bd4d25092d9fd14828608ec9690`.
- `ap_script.sh` wrote `/tmp/ap2g5g.txt` and the repeatedly refreshed `/tmp/ap2g5g` using direct truncating shell redirection. The script and detached monitor run with root privileges, while the predictable destinations reside in shared `/tmp`; an attacker-planted symlink could redirect the write.
- Added an allowlisted publisher for exactly these two config paths. Content is staged in a private `mktemp` file, chmodded 0600, and hard-linked into place only after no-follow/non-regular checks; exclusive `ln` refuses a path planted during publication. Both foreground script and generated background monitor use the same policy.
- Extended `ap_script_lock_cleanup.sh` to exercise production helper code for publication, replacement, permissions, command failure, outside-path rejection, directories, symlink target preservation and temporary-file cleanup. Extended Process source-contract assertions for both helper copies and removal of direct redirections.
- No local checkout/shell execution is available. Exact Process/XY-C1 Actions will validate shell/runtime behavior and target build. No physical AP/router L4 result is claimed.
- Next: inspect exact-head Process and XY-C1 Build/TRX/artifact outcomes; repair any failed test or checker assertion.

---

## 2026-11-30 10:12 CST (UTC+8) — Normalize whitespace in DHCPv4 subnet-mask source contract

- Parent main SHA: `f4ec8aab2fd0af1162cfa6eb4f910756d8adad29`.
- DHCPv4 subnet-mask policy regression on `f4ec8aab` compiled and passed GNU89/Werror with ASan/UBSan. Exact event-script workflow #46336930318 failed in `scripts/check_udhcpc_script_status.py:491` because the Python contract expected the function call on one line while the production C code wrapped the second argument onto the next line.
- Updated the checker to remove whitespace from the extracted validator before checking the length-aware lookup and explicit status-policy call. This keeps the contract semantic across harmless C formatting.
- Same product SHA: DHCPv6 Reply retry #46336930248, WAN DHCP callback #46336930250, AI docs #46336930258, MiniUPnP select #46336930385, NFQUEUE #46336930241, UDP #46336930264 and 802.1x #46336930305 PASS. NVRAM #46336930394, Process #46336930434, USB storage #46336930398 and XY-C1 #46336930259 were in progress at last poll; firmware Build/TRX/artifact not yet verified.
- The checker-only follow-up requires a fresh exact-head DHCP regression and AI docs result. No MIPS/hardware L4 result is claimed.
- Next: verify exact-head checker and continue another independent stability/security slice while unrelated Actions remain pending.

---

## 2026-11-30 — Reject zero-length DHCPv4 subnet-mask option

- Parent main SHA: `444d61ae5db6e06fc7f4fa74e4a5d85353118138`; DHCP client source, shared status policy, GNU89 regression, Python production-source contract, handoff and dev log are included atomically in THIS COMMIT.
- `udhcpc_subnet_mask_option_valid()` previously used `udhcp_get_option()`. That legacy API deliberately excludes zero-length options and returns NULL, so an empty-but-present DHCP subnet mask was accepted as if optional option 1 were absent. RFC 2132 §3.3 defines subnet-mask option 1 as exactly four octets.
- Switched to `udhcp_get_option_with_length()` and added explicit status/length policy: absent is allowed; present must be exactly one uint32; malformed lookup, empty and all non-four-byte lengths are rejected before the DHCP ACK can publish the lease.
- Added policy regressions for absent, valid, malformed, zero-length, short, overlong and inconsistent absent-length combinations; updated the checker to require the status-preserving API in the production validator.
- No local checkout or local compile is available. The focused exact-head DHCP regression/source contract and XY-C1 firmware checks are pending. Predecessor main `444d61ae5db6e06fc7f4fa74e4a5d85353118138` has AliDDNS #46336724366 PASS and AI docs #46336724352 PASS after correcting the CA/storage status fixture; process umbrella #46336724347 remained pending.
- Next: verify the new exact-SHA DHCP tests, check the process umbrella and predecessor XY-C1 Build/TRX/artifact state, and continue source work without waiting.

---

## 2026-11-30 09:58 CST (UTC+8) — Reset aggregate status between storage-path rejection and success fixtures

- Parent main SHA: `34d071cdf8c2d7a5155399d04ec04f7477a91876`.
- Exact AliDDNS run #46336456139 on the parent source passed shell syntax, signed API transport, public IPv4, WAN IPv6, DNS lifecycle, custom-script lifecycle, configuration fingerprint and CA bootstrap tests. It failed in `copyscripts_ca_status.sh` after the negative nested-path test because the fixture correctly set `copyscripts_seed_status=1` but did not reset it before testing successful directory creation and file seeding.
- Reset the aggregate flag before the subsequent success case and added an explicit zero-status assertion. This corrects the regression harness; production source from `34d071c` is unchanged.
- Exact AI docs #46336456152, MiniUPnP select #46336456103, Adbyby #46336456188, FRP #46336456130, 802.1x #46336456116, MiniUPnP UDP #46336456185, NFQUEUE #46336456178 and Process inventory #46336456296 passed. Process umbrella #46336456169 and XY-C1 product build #46336456141 were pending at the last poll.
- The new test-only commit must pass CA/bootstrap and full AliDDNS source contract on its exact SHA. XY-C1 remains tied to product SHA `34d071c`; no firmware or hardware L4 result is claimed.
- Next: inspect exact-head AliDDNS tests/checker and the product-SHA XY-C1 Build/TRX/artifact steps.

---

## 2026-11-30 09:52 CST (UTC+8) — Reject symlinked CA and storage directory parents before privileged creation

- Parent main SHA: `bb86f52239de722921652ffc49e711661ee285c1`.
- `copyscripts.sh` previously created the CA root with recursive `mkdir -p` and unpacked `certs.tgz` before validating directory components. A pre-existing symlink at the CA root or `certs` parent could redirect root extraction; checking only the final CA bundle did not close that path.
- Two persistent seed paths also used `mkdir -p` before the shared `seed_storage_file()` helper checked the `/etc/storage` root, allowing privileged mkdir effects through a symlinked root.
- Added a non-recursive trusted-child directory helper, CA root/certs preflight plus post-extraction revalidation, and direct-child-only `ensure_storage_subdir()`. Replaced the two recursive storage mkdir calls.
- Extended the CA bootstrap and CA/storage result tests for symlinked root and child directories, nested paths, pre-tar rejection and external-target preservation. Extended the AliDDNS source contract to pin directory checks and call ordering.
- Exact-head regression and XY-C1 Build/TRX/artifact results are PENDING until Actions run on this commit. No local shell run was possible in this environment; no MIPS firmware or physical router L4 is claimed.
- Next: inspect exact-head AliDDNS and XY-C1 Actions; repair any failed contract/test before another source slice.

---

## 2026-11-30 — Restore mandatory handoff accuracy checkpoint after p910nd slice

- Parent main SHA: `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`; this documentation/validation correction is THIS COMMIT.
- On parent `c570e9711f2d7a11cfb8f3bf3e7153621d3e39cc`, p910nd's transient TCP accept-error fix passed its exact GNU89/Werror ASan/UBSan and production source-contract workflow #46336016760.
- The exact-head AI handoff documentation workflow #46336016736 failed because the updated active-task section had accidentally removed the required `Mandatory handoff checkpoint` heading and conditional-edit marker. Restored those mandatory checkpoint requirements and updated the verification boundary to distinguish the p910nd PASS from still-pending XY-C1 Build/TRX/artifact validation.
- No source or test logic changes in this correction. No local checkout/compile, printer hardware, or L4 validation is claimed.
- Next: verify the handoff checker on this exact SHA, inspect XY-C1 run #46336016706 when it completes, and continue independent source work while it is pending.

---

## 2026-11-30 — Keep p910nd alive after transient TCP accept errors

- Parent main SHA: `66ba69eebd88c65a1fb8bf17c846011709cc01d9`; source, focused GNU89/Werror ASan/UBSan tests, source contract, build dependency, workflow path filter and handoff are committed atomically in THIS COMMIT.
- Linux `accept(2)` documents that already-pending TCP peer/network errors can be returned by `accept()` itself and should be treated like a retryable no-connection result. p910nd previously retried only `EINTR`; any listed peer/network error fell through the fatal listener cleanup path and terminated the long-running print daemon.
- Added `p910nd_accept_error_should_retry()` for `EINTR`, `ECONNABORTED`, `EAGAIN`/`EWOULDBLOCK` and the Linux TCP network-error set. Invalid listener/argument errors and descriptor/system resource exhaustion remain fatal instead of being retried.
- The production accept loop now retries only this explicit transient set. GNU89/Werror ASan/UBSan regression covers all retryable errors and representative fatal errors; the Python source contract requires the policy in the real accept loop. Firmware Makefile dependency and both push/PR workflow filters include the new header.
- No local checkout/local compile is available. Exact-head p910nd regression/source-contract and XY-C1 Build/TRX/artifact checks are pending; live printer/hardware L4 is NOT VERIFIED.
- Next: verify the p910nd workflow on this exact SHA, then continue another independent userland stability slice while any product build remains pending.

---

## 2026-11-30 09:29 CST (UTC+8) — Align DHCPv6 IA zero-lifetime source contract with remaining lease logic

- Parent main SHA: `95a3a99a2213b98a4a88f792611ae1fd31f30715`.
- Exact DHCPv6 IA publication #46335183715 failed at `scripts/check_dhcp6c_ia_publication.py:188`: its zero-lifetime assertion still named the old raw Reply lifetime guard. The production function now derives `remaining_vltime` from the preserved monotonic receipt timestamp and uses that remaining value to expire already-published state; this is the intended behavior introduced by the parent source commit.
- The same run completed all GNU89/Werror ASan/UBSan policy binaries successfully, including IA publication, IAID, PD SLA, config cleanup, option bounds, callback generation, timer traversal, required packet-info, libbb ancillary bounds and WAN interface-name regressions.
- Updated the single checker assertion to require `if (remaining_vltime == 0)`; no production source changed.
- Parent exact Actions: AI handoff #46335183700, DHCPv6 Reply script retry #46335183687, WAN DHCP callback #46335183673, udhcpc event script #46335183620 and Process inventory #46335183707 PASS. XY-C1 #46335183686, NVRAM #46335183658, USB storage #46335183649 and Process lifecycle #46335183690 were pending at last observation.
- Resulting commit: THIS COMMIT. Exact-SHA checker/host/firmware Actions pending; target build and hardware L4 are not yet verified.
- Next: verify this correction on exact main SHA; then inventory and port valid unmerged work from closed PR #1 directly to main without using its branch.

---

## 2026-11-30 — Correct final static-address result gate assertion in WAN callback checker

- Parent main SHA: 80b1fb7589fb4a45ab40e6589e40f9ebff36384a.
- Exact parent Actions: WAN route status #46333620951, USB modem identity #46333621007, Firewall Startup #46333620897, AI handoff #46333620902, MiniUPnP select #46333620874, NFQUEUE #46333620956, UDP #46333620935 and 802.1x #46333620915 PASS. WAN callback #46333620920 FAILs only because its embedded operation-gating marker expects an inline eval expression, while current production stores eval status, marks ownership on successful add, and gates that status with WAN6_NATIVE_CHECK(status,...). Process inventory #46333620910 and XY-C1 #46333621079 were in progress at last poll.
- Changed the callback check to assert WAN6_NATIVE_CHECK(status, "add native static IPv6 address") instead. No product source changed.
- Commit SHA PENDING; exact-SHA callback/XY-C1/process Actions pending.
- Identified a concrete candidate DHCPv6 bug: Reply retries after partial kernel failure or a failed callback repeatedly reset prefix update timestamp, valid-lifetime timer and IA T1/T2. Needs event-XID guard plus monotonic remaining-lifetime tests; not yet modified.
- Physical WAN/DHCPv6 L4 remains NOT VERIFIED.

---

## 2026-11-30 — Fix remaining whitespace and ownership-aware WAN IPv6 source assertions

- Parent main SHA: 37120b2b3aa307fc804b40f2c547033e78f723ef.
- Exact Actions for previous checker-only SHA: AI docs #46333180472, MiniUPnP NFQUEUE #46333180372, UDP #46333180360, select #46333180371 and 802.1x #46333180374 PASS. Shared checker consumers failed at a new route-delete exact-text assertion because the actual C source wraps eval() arguments over lines; it was a whitespace-fragile checker, not a product failure. WAN callback #46333180646 failed at its missed first native-op list still expecting direct route-add text. WAN route #46333180450 failed at a missed direct default-route assertion. USB modem #46333180438, Firewall #46333180541, Process regression #46333180387 and XY-C1 #46333180437 were blocked by the shared checker failure.
- XY-C1 Build, TRX and artifact upload were skipped after host checker failure. No build result is asserted.
- This slice normalizes whitespace in the checker route-delete argv contract, replaces the missed callback native direct-add operation assertions with ownership-aware route enum/note checks, and replaces WAN route direct-add source assertion with exactly three native ownership-note operations across static gateway, static default and DHCP fallback kinds.
- Product source unchanged. Candidate DHCPv6 lease/timer refresh on duplicate Reply retries remains unproven; trace first before changing.
- Resulting commit SHA: PENDING. Exact-SHA checker workflows and XY-C1 validation will be rechecked.
- Physical router WAN/DHCPv6 L4 remains NOT VERIFIED.

---

## 2026-11-30 — Align WAN IPv6 source contracts with ownership-aware native rollback

- Parent main SHA: faeeb4f34530545609e781c6150e97bfd5e70ca3.
- Exact parent Actions: native WAN IPv6 route rollback #46332657407 PASS; DHCPv6 IA publication #46332657295, DHCPv6 durability #46332657403, WAN IPv6 static DNS #46332657416, WAN 6rd #46332657293, IPv6 service type #46332657296, HTTPD auth/security #46332657350, MiniUPnP select #46332657291, UDP framing #46332657303, NFQUEUE #46332657277, 802.1x #46332657316, AI handoff #46332657448 and process lifecycle inventory #46332657691 PASS.
- Exact parent FAILs: WAN route status #46332657396, WAN DHCP callback #46332657325, Process inventory/lifecycle regression #46332657438 and XY-C1 validation #46332657455. Job logs show stale assertions in scripts/check_modem_wan_start_status.py and embedded WAN DHCP callback checks still required broad clear_if_route6/clear_if_neigh6/clear_if_addr6 rollback and direct WAN6_NATIVE_CHECK(eval route-add) wrappers. The production implementation intentionally replaced those with per-route success ownership plus exact cleanup. Thus these failures are stale source-contract tests, not a demonstrated firmware compile defect. XY-C1 Build/TRX/artifact steps did not run because host checks failed.
- Updated shared checker to require all three typed route-ownership adds and exact route-delete callback, assert no broad route/neighbor/address flush in native failure cleanup, and preserve rollback ordering before identity rollback. Updated WAN callback workflow's duplicate embedded assertions and added new policy header/test to WAN callback and WAN route push/PR filters and path-integrity tuple checks.
- Reviewed BusyBox DHCPv6 IA retry paths: IA_NA ownership prevents adopting a pre-existing address after EEXIST; IA_PD retry applies only to downstream targets lacking a published entry; failed IA prefix deletes remain tracked and have independent retry timers. No new defect was confirmed in that slice; do not duplicate the fixes.
- Checker-repair commit SHA: PENDING. Parent exact-SHA WAN callback/route/Process/XY-C1 failures remain historical FAILs; reruns at the new SHA are pending. NVRAM transaction boundary #46332657411 was in progress at the last poll.
- Physical WAN/DHCPv6 L4 remains NOT VERIFIED.

---

## 2026-11-30 08:56 CST (UTC+8) — Restrict native WAN IPv6 startup rollback to attempt-owned routes

- Parent main SHA: 610d17c4badcddff889dcdf338f03815eddc841a.
- Confirmed prior exact-SHA Actions: DNSMasq lifecycle #46332026744 PASS; AI handoff #46332026740, MiniUPnP select #46332026818, NFQUEUE #46332026741, UDP framing #46332026843 and 802.1x #46332026762 PASS. The last product-source XY-C1 build/TRX/artifact passed on 4e6e804709a59ab222909a11b0b862efcff1087e (#46330544680); later commits were test/checker/docs only.
- Call-path review: full_restart_wan() stops WAN before start_wan(); native stop calls wan6_down() after callback fencing. Boot-time start_wan() is the clean initial path. Inside wan6_up(), however, native failure handling used clear_if_route6() whenever the first route-add was attempted. That broad interface flush could delete routes not installed by this attempt (including RA/default routes) when a route add failed with EEXIST or a later setup step failed.
- Added typed ownership for native static gateway/default and DHCP fallback routes. A route is marked owned only after successful add; failure cleanup deletes only those exact routes, in reverse order, continues after independent delete errors, and retains failed state for retry. Static address rollback now deletes only the address added by this attempt; broad route/neighbor/address flushes were removed from native failure cleanup.
- Added GNU89 ASan/UBSan policy tests and a production integration checker; added a dedicated workflow and XY-C1 input path for the new production header.
- Resulting commit: THIS COMMIT. Exact-SHA WAN native route, WAN DHCP callback, AI handoff, related IPv6 and XY-C1 Build/TRX/artifact outcomes: pending.
- Physical router/DHCPv6 L4 remains NOT VERIFIED.

---

## 2026-11-30 12:04 CST (UTC+8) — Update final DNSMasq publisher rollback contract

- Parent main SHA: 51f48f84676f04c4747cea49a80083e5bac37e07.
- Exact DNSMasq run #46331753294 compiled and passed the staged-file regression, including the +18 injected rollback-fsync retry test; XUPnP contract, DHCP range conflict, static-host MAC/NVRAM, cross-process lock and private Inadyn publication tests also passed.
- The job then failed at embedded Python line 526: the final DNSMasq workflow contract still required the removed manual call dnsmasq_file_backup_restore(destinations[published]...). The production helper now captures each output's original present/absent state and restores the published prefix through dnsmasq_file_snapshot_set_restore_retry(), preserving snapshots when rollback remains incomplete.
- Updated the workflow contract to assert state initialization, retry helper use, published-prefix accounting and rollback snapshot preservation. No production source or host test changed.
- AI handoff #46331753192, MiniUPnP select #46331753256, UDP #46331753440, NFQUEUE #46331753253 and 802.1x #46331753237 PASS on parent SHA.
- Resulting commit: THIS COMMIT.
- Next: verify full DNSMasq workflow; then return to the cross-userland WAN IPv6 route/BusyBox callback issue.

---

## 2026-11-30 11:21 CST (UTC+8) — Stabilize DNSMasq publisher source contract

- Parent main SHA: f900669852375b8f9165791cb82d74154633a29f.
- Exact DNSMasq #46331516428 passed the compiled host-test stage (including the +18 injected rollback-fsync retry regression) but failed in the embedded daemon-start source contract at Python line 351.
- The new source contract selected the last textual occurrence of dnsmasq_file_publish_set_with_ops(), which is the public wrapper call site, not the helper definition. The parser consequently extracted the wrong body and the retry-helper assertion failed.
- Changed the workflow contract to check the stateful restore helper and published-prefix accounting in the header as a whole, avoiding fragile occurrence-position assumptions. C production source and regression fixture are unchanged.
- Exact SHA f900 AI #46331516486, 802.1x #46331516427, MiniUPnP NFQUEUE #46331516385, UDP #46331516487 and bounds #46331516380 PASS.
- Resulting commit: THIS COMMIT.
- Next: verify exact-head DNSMasq workflow completes; then return to WAN IPv6 route / BusyBox callback P1 work.

---

## 2026-11-30 11:02 CST (UTC+8) — Fix DNSMasq workflow function-name lookup

- Parent main SHA: 2686dc144227286a807658c38ed6abb404c0fd3b.
- Exact DNSMasq lifecycle #46331305980 failed in "Verify daemon start postconditions and RC exit status propagation" at embedded Python line 344. The failing expression called rindex("static inline int\\ndnsmasq_file_publish_set_with_ops("), which searched for literal backslash-n characters; the C helper has a real line break there.
- Changed the workflow lookup to rindex("dnsmasq_file_publish_set_with_ops("). The existing brace-aware function_body() then extracts the actual definition. Production source and host tests remain unchanged.
- Exact SHA 2686 AI handoff #46331306074, HTTPD #46331306017, 802.1x #46331306082, MiniUPnP select #46331305958, NFQUEUE #46331306156 and UDP #46331306079 PASS.
- Resulting commit: THIS COMMIT.
- Next: verify exact-head DNSMasq workflow; poll be69 XY-C1/NVRAM completion; then resume open WAN IPv6/BusyBox callback P1 work.

---

## 2026-11-30 10:19 CST (UTC+8) — Refresh stale DNSMasq rollback source contracts

- Parent main SHA: be69beb9607aad382a0efad3e386ca56220c7842.
- Confirmed the exact +18 rollback-fsync regression passes in the DNSMasq workflow on be69 (the job passed both SmartDNS saved-state checks and "Compile and run DNSMasq staged-file cleanup regression").
- The next DNSMasq workflow step failed in scripts/check_xupnpd_config_pair.py: it still required the old "while (published > 0)" / published-- / dnsmasq_file_backup_restore() rollback sequence. The production helper now uses per-member restore states and dnsmasq_file_snapshot_set_restore_retry(), so the checker was stale rather than the rollback test failing.
- The HTTPD umbrella failed in its broad DNSMasq check at an embedded assertion requiring "dnsmasq_file_backup_restore(destinations[published]" in dnsmasq_file.h. This is the same stale old-loop contract.
- Updated both checkers to assert original present/absent state initialization, retry wrapper usage, preserved snapshots on unresolved rollback, and the injected +18 fsync regression. No production logic or unit test changed here.
- Resulting commit: THIS COMMIT.
- Next: verify exact-head DNSMasq/HTTPD contracts and finish any pending workflows for the parent SHA before returning to cross-userland P1 work.

---

## 2026-11-30 10:03 CST (UTC+8) — Correct the publisher rollback fsync expectation to 18

- Parent main SHA: 6e7dc329b4d2fd4673f7fd1ada40f57376404cb6.
- Exact DNSMasq #46330833996 failed at the updated +16 assertion. Rechecked the actual production path: every successful dnsmasq_file_publish_internal() does one file fsync plus two parent-directory fsyncs, so two successful publishes consume 6 fsync calls, not 4. Three hard-link backup creations consume 6; first rollback of two published members consumes 4; retry of the pending member consumes 2. Correct expected delta is +18.
- Updated only the expected count to 18; production source unchanged.
- Exact SHA 6e7 AI handoff #46330834225, process inventory #46330834217, MiniUPnP NFQUEUE #46330833999, MiniUPnP UDP receive #46330834043, MiniUPnP select-FD #46330834215 and 802.1x event-loop #46330834023 PASS. DNSMasq #46330833996 failed at +16; HTTPD #46330834223 failed in its DNSMasq source-contract step; Process lifecycle #46330834216, NVRAM #46330834205 and XY-C1 #46330833984 were IN_PROGRESS at last poll.
- Resulting commit: THIS COMMIT.
- Next: verify exact +18 Actions and separately diagnose the HTTPD source-contract failure.

---

## 2026-11-30 09:44 CST (UTC+8) — Correct rollback fsync regression expectation

- Parent main SHA: 4e6e804709a59ab222909a11b0b862efcff1087e.
- Exact DNSMasq lifecycle #46330544666 and Process lifecycle regression #46330544641 both reached the GNU89/Werror/ASan/UBSan dnsmasq_file test and failed only at the assertion in dnsmasq_file.c:762.
- The test expected +14 fsync calls. Inspection of the helper shows three backup links cost 6 parent syncs, two successful staged publishes cost 4 (destination and stage parents), first rollback pass costs 4, and retry of the pending restored member costs 2; the correct total is +16. Changed only this test oracle.
- Production rollback-retry logic was exercised to this assertion; no test result is claimed until the corrected exact-SHA workflows pass.
- Exact 4e6 AI handoff #46330544636 and Process inventory #46330544662 PASS. XY-C1 #46330544680 production-input detection PASS / Build IN_PROGRESS; NVRAM audit #46330544777 IN_PROGRESS at last observation.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head DNSMasq and Process lifecycle runs; if green, return to cross-userland P1 reliability/security work.

---

## 2026-11-30 09:12 CST (UTC+8) — Retry generated-file publisher rollback sync failures

- Parent main SHA: 0ac4cbc0ae3e533587ef761a508b948154ffd7bc.
- Found that dnsmasq_file_publish_set_with_ops() still used dnsmasq_file_backup_restore() in its failure rollback path. That one-shot helper clears a consumed backup pathname even when the following directory fsync fails; the retry-state helper from the prior slice was only wired into the outer lifecycle snapshot, not this inner publisher.
- Added DNSMASQ_FILE_SNAPSHOT_SET_RESTORE_ATTEMPTS and dnsmasq_file_snapshot_set_restore_retry(). The publisher initializes each member's original-present/originally-absent state when taking backups, restores the published prefix with stateful retry, and cleans snapshots of unpublished members independently. On persistent rollback failure it preserves remaining backup paths and returns an error.
- Extended the existing three-output publication regression: after two successful renames, the injected second publish failure schedules EIO on the first rollback parent-directory fsync. The regression asserts the retry-only pass restores old contents and that fsync call count includes the extra pending-state sync. Added the workflow source contract for the integration.
- Parent exact SHA 0ac4cbc: DNSMasq #46329972786, AI handoff #46329972750, Process lifecycle #46329972613, Process inventory #46329972777 and NVRAM audit #46329972669 PASS. XY-C1 #46329972883 had production-input detection PASS but Build XY-C1 was still IN_PROGRESS at last poll. Other exact-head push workflows passed.
- No local checkout/MIPS toolchain; host regression and XY-C1 firmware verification will be established only by this commit's Actions.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head Actions; on pass, continue the next open P1 userland reliability/security task from REFACTOR_ROADMAP.md.

---

## 2026-11-30 08:51 CST (UTC+8) — Retry transient DNSMasq snapshot cleanup failures

- Parent main SHA: 7ce4693026d1ce365e77d0951b40bf4492f2aac9.
- Found a cleanup gap in the lifecycle-level three-output snapshot: the set discard helper preserved a pathname after unlink failure, but both snapshot setup failure and commit only made one pass before the stack-local snapshot went out of scope. This differed from the inner DHCP static-host publisher, which already makes a second cleanup pass while its path buffers remain live.
- Added an injectable snapshot-set discard adapter plus a two-pass retry helper. Both lifecycle snapshot setup cleanup and committed-snapshot cleanup now retry all remaining links once; already removed members become no-ops, and repeatedly failing members keep their original path for diagnostics/further caller recovery.
- Added host regression coverage for one-shot unlink EACCES (the second pass succeeds) and two consecutive failures (only the failing pathname remains and a later invocation can finish). The DNSMasq workflow checks both service call sites and the fixture contract.
- Fixed a malformed duplicate verification-boundary fragment in SESSION_HANDOFF.md while updating exact-SHA status. The required headings are now unique.
- No local checkout/toolchain is available; exact-head Actions will verify the GNU89/Werror/ASan/UBSan regression and XY-C1 build path. Persistent unlink failures after two immediate attempts are logged; this does not create a cross-invocation persistent cleanup queue.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head Actions, then complete only a concrete, reproducible gap in DNSMasq DHCP lease/output safety.

---

## 2026-11-30 08:23 CST (UTC+8) — Make three-file DNSMasq snapshot rollback retry-safe

- Parent main SHA: a9a04c065b38d645385bc13e67443772d5cf2666.
- Confirmed retry defect: dnsmasq_file_backup_restore() cleared a backup pathname after a successful rename even when the following directory fsync failed. A repeated three-output snapshot restore then treated that cleared path as an originally absent destination and unlinked already-restored output. The same repeated-unlink hazard applied to an originally absent destination whose first unlink had already succeeded.
- Added an explicit per-output restore state machine to dnsmasq_file_snapshot_set_create/restore(). It records original backup-vs-absent state and separates rename/unlink from pending directory-sync work; completed members are skipped on retry, and a post-rename error retains the path/state needed to retry only fsync.
- Wired the state array through the DNSMasq static-host lifecycle snapshot. Added a GNU89/Werror ASan/UBSan regression that injects a post-rename EIO, retries, and verifies both restored original files and a newly created formerly-absent path survive. Added source integration assertions to the existing DNSMasq workflow.
- No local checkout or MIPS toolchain is available in this session. Exact-head DNSMasq/AI handoff/Process/XY-C1 Actions are pending on THIS COMMIT; firmware L3 and router L4 are not inferred from earlier SHAs.
- Resulting commit: THIS COMMIT.
- Next: inspect exact-head Actions; after PASS, audit strict /tmp/dnsmasq.leases validation and DHCP lease/host output rollback. Roadmap global priority/status unchanged.

---

## 2026-11-29 — Preserve partial progress while restoring previous static ARP bindings

- Parent main SHA: 5153a741b5c3fb7a649fd7fad899c1b7b22e78db. dnsmasq_static_host_restore_previous() used arpbind_apply_ethers_snapshot(previous), whose all-or-nothing transaction deleted earlier successful restore additions and stopped issuing commands when a later old binding failed. That made rollback itself less complete.
- Added dnsmasq_static_arp_snapshot_restore(): prevalidates the entire saved snapshot, then tries every previous binding without deleting successful earlier restorations, returning the first error. New-generation ARP publication remains on the existing transactional apply/undo path.
- Added a fake-command regression where the middle restore fails: all three adds are attempted, the first and third successful additions are retained (no rollback deletes), and invalid snapshots still fail before side effects. Wired source-call-path assertions into dnsmasq-lifecycle.yml.
- On parent SHA 5153a74, manual resolver route #46326847319 and DNSMasq lifecycle #46326847317 PASS; AI docs #46326847391 failed only on the exact '## Current repository state' heading and this slice corrects it. Matching XY-C1 #46326847312 remained in progress at write time.

---
## 2026-11-29 — Repair manual LAN resolver rollback CI contracts

- Parent main SHA: daabe8d786bb6f46a1f23308c694f1332b2f982c. Exact route #46326593590 failed because the checker searched for a quote-terminated diagnostic phrase, but the C log string continues with status/path formatting. The assertions now search stable phrase prefixes in original source text.
- Exact DNSMasq lifecycle #46326467095 on source SHA 9ecc978 failed at inline Python line 180 because the source contract still expected the old dnsmasq_file_publish() call. It now requires dnsmasq_file_publish_with_rollback(), the unique recovery snapshot and recovery-status argument, and rejects the old call.
- Exact AI docs #46326593523 failed because SESSION_HANDOFF used '## Cross-session execution contract' instead of the validator-required '# Cross-session execution mandate'. Restored the exact required heading and updated verification records.
- Exact XY-C1 #46326593619 on daabe8 completed SUCCESS, but Build XY-C1/TRX/artifact steps were SKIPPED because this commit changed only checker/workflow/docs files. Product-source SHA 9ecc978 XY-C1 #46326467117 remained IN_PROGRESS at last check; no current L3 claim.

---
## 2026-11-29 — Correct resolver checker and restore mandatory handoff checkpoint

- Parent main SHA: 9ecc97824c72e0e6bcf940568ef8a3194ae20aac. Exact route #46326373549 failed because the checker removed all whitespace from the C function but still searched for spaced call arguments and diagnostic messages. The rollback-call token now uses the whitespace-free form, while message-order assertions inspect the original source body.
- AI handoff #46326373589 failed because SESSION_HANDOFF.md omitted the literal 'Mandatory handoff checkpoint' and '## Active task' section. Restored both required headings and the mandatory live-repository accuracy checkpoint. The AI validator remains unchanged.
- Recorded the newly landed 9ecc978 LAN DHCP deconfig fail-closed resolver gate; exact-head runs on that source commit were in progress at checkpoint.

---
## 2026-11-29 — Align manual LAN resolver checker with rollback publication

- Parent main SHA: cf480ad55f5a67a4c248d66342ed2f82bc91286e. The new rollback integration replaced the old dnsmasq_file_publish() call, but the route checker retained its earlier publish_resolver lookup for that removed call and would fail before reaching the new rollback assertions.
- Updated the checker anchor to require the exact dnsmasq_file_publish_with_rollback() invocation and its recovery-status arguments. This does not relax the source contract; it aligns the expected call with the new implementation.
- Exact-head manual resolver route workflow #46326305289 was IN_PROGRESS at this correction; recheck the result and require the corrected SHA's workflow to PASS.

---
## 2026-11-29 — Roll back manual LAN resolver after late publication failure

- Parent main SHA: 078ad763edcc5b21735c09b993e79c1e4e94dd14. lan_up_manual() previously used plain dnsmasq_file_publish(); a parent-directory fsync failure can be reported after rename has made the new resolver visible, so the caller returned an error without restoring the old /etc/resolv.conf.
- The call site now uses dnsmasq_file_publish_with_rollback() with a unique hard-link recovery snapshot, reports incomplete restore/cleanup and retains its recovery path. The source checker verifies this integration and the existing dnsmasq_file.c fixture covers a simulated post-rename error restoring the old file. DNSMasq lifecycle workflow compiles/runs that fixture.
- Closed the roadmap item 'atomic manual LAN resolver publication'. The existing route-failure gate remains first; if the gateway route cannot be installed, no resolver file is staged or published.
- On tree-equivalent parent dbe054d: WAN callback #46325986520 PASS, Process #46325986532 PASS and AI handoff #46325986551 PASS; matching XY-C1 #46325986518 was still IN_PROGRESS. Exact-SHA Actions for this source commit remain pending until workflows complete. No router L4 validation claimed.

---
## 2026-11-29 — Reject oversized datagrams in both NTP receive paths

- Parent main SHA: `69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8`. BusyBox `ntpd` peer and server receive paths now pass input `MSG_TRUNC`; the existing exact 48-/68-byte NTP message allowlist sees the original datagram length and rejects packets silently shortened by the receive buffer.
- Added a Linux datagram-socket regression covering the old unflagged `recvmsg()` behavior, full-length results with input `MSG_TRUNC` for both `recvmsg()` and `recv()`, and compatibility for valid 48-/68-byte packets. Local GNU89/Werror + ASan/UBSan compile/runtime PASS.
- Added an exact source-contract workflow and registered `ntpd.c` in XY-C1 production-input detection, with a detector unit test. Exact-head NTP/AI docs/XY-C1 Actions are pending at commit time; older XY-C1 #46321915967 PASS applies only to `40606b6`.
- Parent Process inventory #46324959835 PASS on `69c19bb204c4ec8094817bcd8b5f3ac7bf7f8ae8`. Physical router/L4 validation is not claimed.

---

## 2026-11-29 — Batch-rotate root development log after AI validator caught 124 records

- Parent main SHA: `531241306ad73c81fe0074664212eb73f74ad01d`; exact-head AI handoff run #46322173949 failed because root `dev_log.md` contained 124 dated entries, above the 119-record maximum. This catch-up rotation preserves the oldest 105 complete entries byte-for-byte in chronological order as `docs/dev-log/2026/11/part-046.md`, leaving the newest 19 prior entries plus this milestone (20 total) in the root.
- Archive source is pre-rotation root blob `9e23a7a3a50cb0f5505ab605de3302ddf64ad53e`; the archive index receives exact record count, date range, UTF-8 byte size and Git blob SHA. No record is discarded or rewritten. Product source is unchanged.
- Next: rerun the AI handoff contract on this new main SHA, inspect exact-source XY-C1 Build/TRX/artifact, then continue a concrete P1 userland stability/security fix.

---

## 2026-11-29 — Restore complete handoff contract after exact-SHA validator failures

- Parent main SHA: `abbec6da9391c98de3cf69b04e29fb5805bd5cdf`; this atomic documentation repair restores the exact cross-session phrase `one atomic main commit`, required `Before context exhaustion` rule, and the missing `## Active task` / `## Verification boundary` sections while retaining the checkpoint phrases validated by the prior failure.
- Exact SHA `abbec6d` AI handoff run #46322026211 failed because `SESSION_HANDOFF.md` lacked the literal `one atomic main commit` contract. The preceding SHA `40606b6` run #46321915878 failed because the checkpoint heading/sentence did not match the required literal contract. The validator is not weakened.
- NVRAM audit #46321572279 completed SUCCESS on `1dac746`; XY-C1 #46321915967 and Process inventory #46321916036 are tied to `40606b6` and require state inspection.
- Product source did not change in this milestone. Next: verify the AI validator on this exact SHA and inspect the matching XY-C1 Build/TRX/artifact steps, then resume the next concrete P1 userland fix.
 
---

## 2026-11-29 — Match the complete AI handoff checkpoint contract

- Parent SHA: `40606b6ad53e64a245df1ab7f53a189a6f189a31`; amended the handoff checkpoint to preserve both canonical phrases required by `scripts/check_ai_handoff_docs.py`: `Mandatory handoff checkpoint` and `The checkpoint is mandatory; a document edit is conditional.`, while keeping the explicit end-of-session checkpoint heading.
- Exact `f6d10ca` AI workflow #46321773095 still failed for this second exact wording mismatch; the generic heading had been replaced rather than retained and the required conditional-edit sentence was omitted. The prior wording correction was therefore incomplete. This change now satisfies both exact assertions.
- Exact `40606b6` XY-C1 run #46321915967 is in progress at the MIPS cross-build job; it was launched because the XY-C1 workflow file itself was changed, which the fail-safe detector correctly treats as requiring a full build. It now includes vsftpd production source paths for future fixes. Require Build, TRX and artifact upload all PASS.
- Next: verify exact-head AI handoff checker, finish the matching-source XY-C1 build and continue any independent pending userland slice.

---

## 2026-11-29 — Trigger XY-C1 builds for vsftpd production sources

- Parent main SHA: `f6d10ca73e76912cfb2ca9e3a6d5cd14f47e3b54`; extended the XY-C1 push path filter to cover `trunk/user/vsftpd/src/**` and added detector tests that distinguish firmware source/header inputs from host-only test fixtures.
- The previous matching-source XY-C1 failure #46320510005 on `781fd47` exposed the missing `<stddef.h>` dependency in `vsf_privsock_fd_policy.h`; this is corrected in `1dac746`. But XY-C1's source path filter did not include vsftpd, so the correcting commit could not receive a matching-source build. Changes to the XY-C1 workflow itself force the detector's full build path, so the current filter/test commit also initiates validation.
- On exact SHA `1dac746`: vsftpd #46321572307 PASS; 802.1x #46321572314 PASS; Process inventory #46321572347 PASS; MiniUPnP UDP #46321572325 PASS; NFQUEUE #46321572301 PASS; select bounds #46321572281 PASS. AI handoff #46321572285 FAIL was a missing exact heading/language in SESSION_HANDOFF, corrected in `f6d10ca`; confirm its rerun. NVRAM #46321572279 was still auditing raw userland ioctls/kernel callers.
- No XY-C1 Build/TRX/artifact result on `1dac746` yet. Require exact-SHA L3 evidence.
- Next: verify this workflow/test change starts a full XY-C1 Build and completes TRX/artifact; check the corrected AI handoff contract and NVRAM audit; then resume independent userland stability work.

---

## 2026-11-29 — Align handoff checkpoint wording with the documentation validator

- Parent SHA: `1dac74697dea701007d0d284cfd128a1790dcd57`; corrected the root `SESSION_HANDOFF.md` end-of-session checkpoint heading and mandatory live-state verification language to match the canonical bootstrap/protocol contract. No source behavior changed.
- Exact `1dac746` AI handoff run #46321572285 failed because the handoff used the generic heading `Mandatory handoff checkpoint` and did not include the required phrase `Mandatory end-of-session handoff checkpoint`. This was a documentation-contract mismatch, not an application test failure.
- Exact `1dac746` PASS: vsftpd #46321572307, 802.1x #46321572314, Process inventory #46321572347, MiniUPnP UDP #46321572325, NFQUEUE #46321572301 and select bounds #46321572281. NVRAM #46321572279 remained in the raw ioctl/kernel-caller audit step. XY-C1 was not triggered by the vsftpd-only source change because its path filter did not yet include vsftpd; old XY-C1 #46320510005 is a different SHA and its failed build must not be used as L3 evidence.
- Next: verify this handoff correction; add vsftpd source inputs to XY-C1's production-input path gate so standalone vsftpd fixes receive exact-source firmware compile validation, then inspect the latest build/TRX/artifact.

---

## 2026-11-29 — Make the vsftpd privilege-socket policy header self-contained

- Parent main SHA: `e4346a622d168025917fc246579e3e48c3dffc3c`; added `<stddef.h>` to the SCM_RIGHTS policy header, standalone-header compile fixture and updates to the existing vsftpd stability workflow/source contract.
- Previous XY-C1 build exposed a real include-order dependency: `vsf_privsock_fd_message_is_valid()` tests `message == NULL` and `control == NULL`, but the header included `errno.h` and `sys/socket.h` only. The firmware toolchain did not provide `NULL` transitively.
- Added a standalone GNU89/Werror translation unit that includes this header without prior standard includes, so missing direct dependencies are caught as a dedicated test.
- Separate 802.1x source-checker failure: C compile and ASan/UBSan runtime passed on #46321192664; only its checker used an ambiguous substring that matched a comment. Checker corrected in e434; exact-head workflow #46321407336 was queued at last observation.
- Parent #e434 Actions: 802.1x #46321407336 QUEUED; AI handoff #46321407348 QUEUED; MiniUPnP UDP #46321407325 IN_PROGRESS; select #46321407322 and NFQUEUE #46321407286 QUEUED. Earlier exact commit cc0f had NFQUEUE #46321192603, UDP #46321192541, select #46321192589, process inventory #46321192545 and AI handoff #46321192543 PASS; NVRAM #46321192567 was still running.
- Prior XY-C1 #46319862080 failure was the missing include fixed here. Require a fresh matching-source Build, Verify TRX and artifact upload before L3 PASS.
- Next: inspect this commit's vsftpd job and XY-C1 build, then continue any independent userland fix.

---

## 2026-11-29 — Correct 802.1x event-loop source-contract checker

- Parent main SHA: `cc0f0e6148e526a10b978b2819ea054b303a7b23`; this atomic commit fixes the new checker and updates handoff/log state.
- Exact workflow #46321192664 compiled production `eloop.c` with GNU89/Werror/ASan/UBSan and the runtime signal/FD regression printed PASS. Its final Python contract failed at the ordering check because the substring search matched `pselect()` in a comment, before the actual `res = pselect(...)` call.
- Narrowed the checker anchor to the actual call expression; no production-source change was needed for this failure.
- Independent known XY-C1 compile blocker: old exact-SHA #46319862080 failed at `vsf_privsock_fd_policy.h` because `NULL` was undeclared. Next fix is to include `<stddef.h>` in the policy header and re-run exact-source firmware validation.
- Parent #cc0f exact other checks: MiniUPnP NFQUEUE #46321192603 job PASS, UDP #46321192541 PASS, select bounds #46321192589 PASS. NVRAM #46321192567, Process inventory #46321192545 and AI handoff #46321192543 were still running at last observation.
- Next: validate this checker correction and fix the vsftpd public-header include blocker.

---

## 2026-11-29 — Defer 802.1x callbacks out of signal context and bound select descriptors

- Parent main SHA: `781fd47760a0de67e261eaea59cd4fe65a4d62df`; production `eloop.c`, GNU89 sanitizer fixture, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- The 802.1x `eloop_handle_signal()` previously called arbitrary user callbacks inside the POSIX signal handler. `SIGUSR1`/`SIGHUP` invoke `Handle_usr1()`, which parses configuration, allocates/frees memory, closes/reopens RADIUS sockets and frees station state. These are async-signal-unsafe operations.
- Replaced direct callback dispatch with a `sigaction()` handler that only sets a `volatile sig_atomic_t` flag. Pending callbacks are snapshotted and invoked from event-loop context. `pselect()` atomically swaps to the caller's signal mask while waiting, avoiding a lost wakeup between checking the flags and entering the wait.
- Bounded read-socket registration to `0 <= fd < FD_SETSIZE` and requires a non-NULL callback before allocation/registration, preventing invalid `FD_SET` use.
- Added GNU89/Werror ASan/UBSan coverage for descriptor bounds, invalid signals, deferred callback dispatch, and a child process delivering SIGUSR2 while the parent blocks in `pselect()`. Exact-head workflow pending.
- Parent `781fd47` exact Actions PASS: NFQUEUE #46320510093, MiniUPnP UDP #46320510006, MiniUPnP select #46320510120, event subscriber #46320510046, atomic config #46320510024, AI handoff #46320509978, process inventory #46320510285 and NVRAM #46320510023. XY-C1 #46320510005 remained at Build XY-C1 at last check; no TRX/artifact claim.
- Next: validate exact-head 802.1x event-loop regression and matching-source XY-C1 Build/TRX/artifact, then continue another cross-userland safety fix.

---

## 2026-11-29 — Bound optional MiniUPnP NFQUEUE packet parsing

- Parent main SHA: `ae823124344f565377c7edab8fd9a72211a5ad01`; NFQUEUE callback/netlink receive, IPv4/UDP policy, GNU89 regression, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- The experimental NFQUEUE callback read IPv4 protocol and UDP destination-port fields at fixed offsets before validating the captured packet size. It ignored IPv4 IHL/options, IP total length, fragment state and UDP length; short/malformed packets could cause out-of-bounds reads or invalid SSDP payload lengths.
- Added a byte-wise parser that bounds IPv4 version/IHL/total length, exact IPv4/UDP payload-length agreement, protocol, fragmentation, multicast destination, UDP header/length and destination port before exposing packet offsets. Source address/UDP source port reads now happen only after parser success.
- Changed NFQUEUE netlink receive to `recvmsg()`; drop truncated control/data messages and check `nfq_handle_packet()` failures. Invalid/short NFQUEUE packets with a valid packet header still receive the existing NF_ACCEPT verdict.
- Local GNU89/Werror ASan/UBSan fixture PASS: short-header sweep, options, IP/UDP boundaries, malformed lengths, wrong protocol/address/port, fragmentation and invalid arguments. Exact-head CI pending. Optional `ENABLE_NFQUEUE` target compilation and router runtime are not claimed.
- Parent `ae82312`: networkmap #46319861914, AI handoff #46319861888, Process inventory #46319861857 and NVRAM audit #46319861851 (including raw ioctl/kernel caller audit) PASS. XY-C1 #46319862080 reached Build XY-C1; TRX/artifact not yet started. MiniUPnP UDP regression #46319682115 PASS on ff64.
- Next: validate this exact-head NFQUEUE workflow and matching-source XY-C1 Build/TRX/artifact, then continue another cross-userland safety fix.

---

## 2026-11-29 — Reject truncated MiniUPnP UDP requests

- Parent main SHA: `faddc31b4614145db9cc12a55b3e8621078d2d4d`; NAT-PMP/PCP/SSDP source, regression, dedicated workflow, source contract, handoff and log update are THIS COMMIT.
- `ReceiveNATPMPOrPCPPacket()` previously logged `MSG_TRUNC`/`MSG_CTRUNC` but continued into ancillary parsing and returned a clipped positive payload; its fallback `recvfrom()` branch and SSDP's fixed 1,500-byte `recvfrom()` path could not reliably detect oversized datagrams. Truncated request prefixes therefore reached protocol parsers.
- Both code paths now use `recvmsg()` and reject incomplete payload/control data before NAT-PMP, PCP or SSDP parser dispatch. Validate the IPv6 `IPV6_PKTINFO` control header length before dereferencing it.
- Added GNU89/Werror ASan/UBSan tests for exact capacity, real oversized datagram `MSG_TRUNC`, real ancillary `MSG_CTRUNC`, negative syscall outcomes and invalid sizes/flags; local focused fixture PASS. Added a dedicated exact-main push/PR workflow and source/caller/path-filter assertions.
- Parent exact-head checks: vsftpd #46319038151 PASS, MiniUPnP select-boundary #46319038152 PASS, AI handoff #46319038179 PASS, Process inventory #46319038213 PASS. NVRAM audit #46319038156 remained IN_PROGRESS at raw ioctl/kernel caller review.
- XY-C1 #46318017092 SUCCESS is pinned to old SHA `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`, not this MiniUPnP source. Exact-source firmware L3 and router L4 are NOT VERIFIED.
- Next: validate this exact-head UDP workflow and matching-source XY-C1 Build/TRX/artifact; continue while the independent NVRAM audit is pending.

---

## 2026-11-29 — Retry interrupted vsftpd privilege-socket transfers

- Parent main SHA: `7efb604b50d0bc6e620c666c4b2b952b8f7f1cd5`; source, regression, source-contract and handoff update is THIS COMMIT.
- Both modern and legacy privilege-separated fd-transfer paths treated negative `sendmsg()`/`recvmsg()` as fatal. EINTR is transient for blocking one-byte transfers, so a signal could unnecessarily terminate a worker or privileged process.
- Added EINTR-only retry handling to both calls in both platform branches. Reset the receive control capacity/flags and sentinel fd before retries (or the legacy rights length and sentinel) to avoid stale ancillary state. EAGAIN and other errors remain fatal.
- Extended GNU89/Werror ASan/UBSan tests and source contracts for EINTR, EAGAIN, EIO, zero and successful returns; the source checker requires all four syscall retry loops.
- Parent `7efb604b`: vsftpd ancillary validation #46318752353 PASS, Process inventory #46318752396 PASS, MiniUPnP #46318752484 PASS, AI handoff #46318752350 PASS. NVRAM #46318752452 remained in raw ioctl audit. XY-C1 was not triggered for the vsftpd-only change; older #46318017092 remained in Build.
- Next: validate this exact-head EINTR retry slice; continue while the independent NVRAM audit is pending.

---

## 2026-11-29 — Validate vsftpd privilege-socket fd messages

- Parent main SHA: `1d15c3c97845f1d228d21760a14a6dfd6bd80cd9`; production source, regression, CI and handoff changes are THIS COMMIT.
- `vsf_sysutil_recv_fd()` accepted the first ancillary record without verifying that it was a complete `SOL_SOCKET/SCM_RIGHTS` control message for exactly one fd. It ignored `MSG_CTRUNC` and additional control headers, weakening validation at the privilege-separated process boundary.
- Added strict validation for exactly one SCM_RIGHTS descriptor, no truncation or extra headers, and the expected one-byte protocol marker. Request `MSG_CMSG_CLOEXEC` where supported so passed descriptors are not inherited across exec.
- Added GNU89/Werror ASan/UBSan tests for valid, missing, wrong-type, truncated, malformed-length and extra-header cases. Extended vsftpd push/PR filters and source-contract checks.
- No local checkout/compile is available; exact-head vsftpd test and production source contract are pending. Previous LPD #46318017105, reaper #46318017107, NVRAM #46318017160, MiniUPnP #46318017126 and handoff #46318017133 PASS on `1d15c3c`; XY-C1 #46318017092 remained at Build XY-C1 with TRX/artifact pending.
- Next: validate this exact-head vsftpd slice and same-SHA XY-C1 build artifacts.

---

## 2026-11-29 — Stop LPRng listener select busy-loop

- Parent main SHA: `76f7f36bdd7ad4fa74e86929b96d61d3543c8866`; source, policy, regression, checker and handoff update is THIS COMMIT.
- `lpd` previously ignored every negative listener `select()` result and immediately retried. Only `EINTR` is transient; errors such as `EBADF` otherwise produce an unbounded accept-loop CPU spin and leave the printer service unavailable.
- Added `lpd_select_error_should_retry()`; preserve retry on `EINTR`, capture and restore errno for all other failures, log the cause and exit nonzero. Keep the PID file for stale-instance detection: the shared PID/start-time reader recognizes the dead process, and startup's atomic pidfile rename replaces it safely.
- Added GNU89/Werror regression cases for EINTR, EBADF, EIO, zero errno, timeout and ready outcomes. Extended the process-lifecycle source contract and both push/PR workflow path filters for the new policy header.
- No local checkout/local compile is available. Exact-head LPD policy and source-contract Actions are pending.
- Previous p910nd regression #46317457799, process lifecycle #46317456627, NVRAM #46317456652, handoff docs #46317456738 and MiniUPnP #46317456600 all PASS on `76f7f36`. XY-C1 #46317456664 was still at Build XY-C1; TRX and artifact upload had not started. RAETH exact run #46317370262 PASS on `f872b3a`.
- Next: require this exact-head process-lifecycle regression PASS, then check same-SHA XY-C1 Build/TRX/artifact.

---

## 2026-11-29 — Quiesce p910nd source after hard read errors

- Parent main SHA: `f872b3a25911b9ee86dcc4af44f5fbeb01a64fe6`; this source/test/handoff update is THIS COMMIT.
- In bidirectional printing, `readBuffer()` marks a buffer `err=1` on hard read failures, but `prepBuffer()` still placed its input fd in `readfds`. A disconnected or failing printer endpoint could therefore be selected and read repeatedly while the opposite network-to-printer direction remained active, causing repeated errors/logging and a stuck return stream.
- Added `p910nd_buffer_wants_read()` to suppress read interest for invalid descriptors, hard-error buffers, EOF-latched buffers and full buffers. Transient EAGAIN/EWOULDBLOCK still remains eligible because it does not set the error flag. The network-write failure path's explicit switch to discard mode continues clearing the error flag, so printer output is drained rather than stalled.
- Added GNU89/Werror ASan/UBSan regression cases and source-checker assertions pinning policy use before `FD_SET`. Existing p910nd workflow paths cover the changes.
- No local checkout/local compile is available. Exact-head p910nd regression/source checker and XY-C1 Build/TRX/artifact verification are pending.
- On parent `4353b184`, RAETH RX target/mapped-length/NAPI-budget executables all PASS; source checker failed only because a comment anchor was backend-specific. That anchor was corrected in `f872b3a`; exact-head RAETH rerun is queued. d7 exact-head DHCP, handoff, Process, storage, NVRAM and other regression runs completed PASS; d7 XY-C1 Build remained in progress.
- Next: validate this p910nd slice on its exact SHA, then check the f872 RAETH checker rerun and same-SHA firmware artifacts.

---

## 2026-11-29 — Fix brittle RAETH NAPI source-checker anchor

- Parent main SHA: `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`; checker and handoff correction is THIS COMMIT.
- On exact SHA `4353b184cc2075d3ee3fd747d74e2ef56e4f0ec0`, all three GNU89/Werror ASan/UBSan executables passed: GE2 RX target, mapped RX length and NAPI budget.
- The six-backend source checker then failed because it anchored the count-order assertion on a prefetch comment present in HW-LRO/RSS code but absent in normal PDMA. This was a test-contract defect, not a compile or runtime-policy failure.
- Replaced that backend-specific comment anchor with the common `raeth_alloc_skb_data()` call, retaining the ordering requirement that the budget check and DDONE readiness check happen before work is counted and before RX replacement allocation.
- The corrected exact-head source checker and XY-C1 Build/TRX/artifact verification are pending on THIS COMMIT. No local build is claimed.
- d7 exact-head DHCP select policy, AI handoff, Process inventory, DHCP lease/DECLINE/RELEASE/ARP, MiniUPnP, udhcpc, USB storage and NVRAM checks completed PASS. d7 XY-C1 #46316682052 remained in progress at Build XY-C1, with TRX and artifact steps pending.
- Next: inspect the corrected RAETH workflow on THIS exact SHA and continue a distinct stability fix while XY-C1/NVRAM checks are pending.

---

## 2026-11-29 — Enforce NAPI RX budgets across RAETH receive backends

- Parent main SHA: `d7e77f9cc6db41af16a00d26586e2eb4f99640cf`; this source/test/workflow/handoff update is THIS COMMIT.
- Six receive loops in normal PDMA, HW-LRO and RSS rings 0–3 used post-increment in `rx_processed++ > budget`. That check allows one packet beyond the NAPI budget and increments the work count before checking descriptor readiness, so an empty ring can report phantom work.
- Added shared `raeth_rx_budget_exhausted()`; stop before consuming when the assigned budget is zero or the actual processed count reaches the budget, and increment only after confirming the RX descriptor is CPU-owned. Keep the existing allocation-failure path that returns a value forcing the outer poll wrapper to stay scheduled.
- Added GNU89/Werror ASan/UBSan cases for zero/negative budgets, budget one, exact 64-packet boundary and over-boundary inputs. Extended the existing six-function checker and RAETH RX workflow to test all receive backends.
- No local checkout or local compile is available. Exact-head RAETH RX host regression/source contract and XY-C1 Build/TRX/artifact are pending on THIS COMMIT.
- Parent d7 UDHCP select #46316682066 PASS, AI handoff #46316682023 PASS; Process, DHCP lease, DECLINE/RELEASE, ARP probe, MiniUPnP and udhcpc policy runs also PASS. Parent XY-C1 #46316682052 had not started the build; NVRAM #46316682092 and USB storage #46316682068 were still running.
- Next: require the exact-head RAETH RX workflow PASS and verify same-SHA XY-C1 Build/TRX/artifact.

---

## 2026-11-29 — Stop DHCP server busy-loop after fatal select failure

- Parent main SHA: `9e3a638ebde3d79a142a6cc76e6311ca0c1b66bf`; resulting source/test/documentation change is THIS COMMIT.
- Source review found that `udhcpd_main()` retried every non-`EINTR` `select()` failure after logging only a generic message. A permanently invalid descriptor could therefore cause an unbounded busy loop and prevent the DHCP self-pipe path from servicing SIGTERM.
- Preserve the existing `EINTR` behavior, but treat other negative select results as fatal: log the underlying errno, flush lease state, set a nonzero exit result, and use the existing PID-file cleanup path.
- Extended the GNU89 policy fixture for `EBADF`, `EIO`, zero errno, `EINTR`, timeout and ready results. The source checker requires lease persistence and nonzero exit before any attempt to read the self-pipe. Existing workflow path filters cover the production source and test; XY-C1 path detection already includes `dhcpd.c`.
- No local checkout or local compile is available. Exact-head UDHCP select/source-contract and XY-C1 Build/TRX/artifact validation are pending on THIS COMMIT.
- Parent exact-head detect-link #46316178368, AI docs #46316178357, MiniUPnP #46316178388 and Process inventory #46316178387 PASS; NVRAM #46316178383 was IN_PROGRESS at last check.
- Next: require exact-head UDHCP select PASS, then inspect the XY-C1 Build/TRX/artifact steps for this source SHA.

---

## 2026-11-29 — Repair stale callback reference in LED policy regression

- Exact-head detect-link run #46316004426 on `05fe7b4d9de33a66a49eb16a5742846da36ed671` failed while compiling `detect_link_notification_policy.c`: `test_negative_front_led_write_failure_is_preserved()` still referenced the removed `count_front_led_refresh` callback.
- The new status-carrying callback had already replaced that helper in the other tests. Updated this remaining test to pass the same callback/result structure and verify the callback count stays zero when NVRAM publication fails. Four preceding policy compilations/regressions passed before this failing step.
- No production code changed in this correction. GNU89 Werror + ASan/UBSan rerun and remaining exact-head workflows pending.

---

## 2026-11-29 — Propagate Ethernet PHY LED application errors

- `update_ether_leds()` previously returned `void` and ignored both PHY driver results. The MTK/RTL switch wrappers return nonzero errno values on device-open/ioctl/close failures, but the `leds_ether` RC command could still report success.
- The function now returns the first nonzero NVRAM/PHY status, preserves its errno, and attempts both LED writes on dual-LED boards. Single-LED boards return their PHY result; no-LED boards return success. Switch initialization remains explicitly best-effort.
- The `detect_link` Ethernet callback and shared publication policy now propagate callback status to the RC dispatcher. Added positive/negative callback-result unit tests and strengthened the exact workflow source contract to verify PHY result collection/error preservation. GNU89/Werror/ASan/UBSan and exact-head Actions pending; no hardware or L3 claim.

---

## 2026-11-29 — Restore cross-session mandate after handoff validator failure

- Exact-head AI handoff documentation run #46315117485 on `b977cbde97c16fcb952bc0558544138e561138ae` failed because the live `SESSION_HANDOFF.md` had lost the required literal heading `# Cross-session execution mandate`. The failure was documentation governance, not a source or regression failure.
- Restored the required cross-session execution mandate and all required handoff sections, and refreshed the first action and validation boundary with exact SHA results: WSD XML/reflection #46315117437 PASS, WSD TCP send #46315117450 PASS, HTTP framing #46315117499 PASS, MiniUPnP #46315117449 PASS, Process inventory #46315117426 PASS, NVRAM transaction audit #46315117492 PASS. XY-C1 #46315117424 remained in progress at Build XY-C1 with TRX/artifact pending.
- This is a focused repair for a real validator failure. Exact-head AI handoff rerun pending; no firmware L3/L4 claim for the WSD source SHA.
