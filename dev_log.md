## 2026-12-09 — Reconcile RADIUS retry timer across queue mutations

- `Radius_client_get_id()` prunes queued requests whose 8-bit identifier is being reused. It previously left the shared retry timeout registered; if the last request was removed, the next new request could schedule a duplicate callback. The `queue_changed` path now rebuilds/cancels the timer before returning the identifier.
- A second queue invariant was missing in `Radius_client_list_add()`: new requests were only arming a timer when the queue was empty. If an existing request had a 30-second exponential-backoff deadline, a newly added request's one-second first retry could be delayed until that older deadline. This commit rebuilds the one shared timer after adding to a nonempty queue and after capacity eviction, selecting the earliest remaining `next_try`.
- The existing rescheduler is fail-closed: failure to cancel/register the rebuilt timeout flushes unserviceable requests; `Radius_client_send()` does not transmit the newly added packet when list insertion returns failure.
- Added a GNU89/`-Werror`/ASan/UBSan timer-policy fixture for shortening an existing backoff timeout to a new request's one-second deadline, and production source-check assertions for queue insertion → timer reschedule → initial send order.
- On parent `56cf6af9d0099ec3a463b140542029559ee14e87`, exact 802.1x #48423429631 and NVRAM #48423429539 PASS; XY-C1 #48423429684 was still in progress at last poll. On parent `ea43eb2a3b116414e2d6d047d24ba3ee47ef4a94`, all C compile/runtime fixtures passed but 802.1x #48423781367 failed at checker line 413 on a stale expected test-footer string; this commit corrects it. AI handoff, Process inventory, MiniUPnP and HTTPD passed on that parent; XY-C1 #48423781465 and NVRAM #48423781188 remained in progress at last poll.
- Exact new-main 802.1x and XY-C1 workflows are required before this source slice can be marked validated. No physical-router L4 result is claimed.

---

## 2026-12-09 — Preserve the one-second retry grace after RADIUS failover

- Post-pass review found a pacing regression in the per-BSS queue reconciliation: the old server-switch code reset the affected request's `next_try` to `first_try + 1s` but then registered a fresh timer for one full second. With deadline-based rescheduling, an old `first_try` could make that deadline expired and trigger an immediate retransmission.
- Reset the affected BSS deadline from one captured switch-time snapshot (`now + RADIUS_CLIENT_FIRST_WAIT`). Other BSS deadlines remain untouched; the shared timer still selects the earliest deadline across all BSS queues.
- Added a GNU89/Werror/ASan/UBSan policy regression for switch-relative deadlines and source-checker assertions that reject the stale first-try calculation.
- Parent exact 802.1x workflow #48422810322 on `9534521cbc2a143446ac8c89099de373bb06d077` PASS (all C fixtures and source checker). Parent XY-C1 #48422810124 and NVRAM #48422810156 were IN_PROGRESS at last inspection; exact new-SHA workflows must be checked. No physical-router L4 validation is claimed.

---

## 2026-12-09 — Correct RADIUS server-switch test label and single-server init call

- Exact 802.1x run #48422551360 on `98f52bb7abdd229016873c6e6b8789bdc9315e53` passed every GNU89/`-Werror`/ASan/UBSan compile and runtime fixture, including the new per-BSS queue policy; final source checker failed only because one assertion still expected the previous test output string.
- The same diff review found the non-MULTIPLE_RADIUS `Radius_client_init_auth()` call had not been updated for the new `apidx` parameter. Added zero for this single-queue build and explicit source-checker assertions for both MULTIPLE_RADIUS and non-MULTIPLE_RADIUS init paths.
- No production behavior changed in the checker; the call-site correction is required for the non-MULTIPLE_RADIUS build. Exact-SHA Actions must verify both build configuration and source checker.

---

## 2026-12-09 — Scope RADIUS server failover queue changes per BSS

- Confirmed a MULTIPLE_RADIUS collateral-loss defect: `Radius_change_server()` globally flushed all pending requests when one BSS switched to a server with a different shared secret. When the secret stayed unchanged, it reset retry counters/deadlines for requests from every BSS.
- Added `radius_client_server_queue_action()` and C regression cases for KEEP on other BSSs, DROP on the target BSS after secret change, RESET on the target BSS when the secret is unchanged, and legacy whole-queue behavior without MULTIPLE_RADIUS.
- Added `Radius_client_reconcile_server_queue()`: it uses each request's existing `ApIdx`, updates only the matching BSS in MULTIPLE_RADIUS, maintains queue count and station identifiers on removal, preserves other BSS deadlines, and reschedules the single shared timer from the resulting queue. Timer rebuild failure retains the fail-safe global flush.
- Updated all server-change call sites to pass the relevant BSS index (or zero in the single-server build), and extended the source checker to verify BSS routing and config reload ordering. Both reload paths clear RADIUS queued pointers before freeing the old configuration.
- Existing server-switch workflow compiles/runs the expanded policy fixture with GNU89/Werror/ASan/UBSan; exact current-SHA Actions result is pending. No firmware or router validation is claimed for this source slice.

---

## 2026-12-09 — Fix firewall and RADIUS checker source-order assumptions

- On exact main SHA `689380fbe75be606a253976777cfc57689d74c9e`, Firewall Startup #48421371161 failed before C tests because the checker compared the token positions in reverse: in `if(include_mac_filter(...))`, the `if(` gate precedes the function name. Corrected the assertion to match source order.
- On the same SHA, 802.1x run #48421371156 compiled and ran every GNU89/Werror/ASan/UBSan regression successfully, then failed only in the source checker because the policy definition has `static inline int` and the function name on separate lines. Corrected the body locator to search for the function name.
- Neither failure indicates a production C regression; both workflows stopped in Python contract-check code. This commit changes only checkers and handoff logs; exact next-SHA workflows must be checked.
- XY-C1 run #48420610418 for the RADIUS source SHA `e75fb791842b6e62a1c0e69b2a23733f95f49de7` remained in progress at the last poll. The earlier production SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` has L3 CI success.

---

## 2026-12-09 — Correct firewall MAC caller locator offset

- Exact Firewall Startup #48421043489 on `09794f159a3a4a701f6764d587834409af4aae41` reached the MAC-builder integration assertion and failed because `index("if(include_mac_filter(", mac_call)` searched after the function-name token, while the `if(` prefix occurs immediately before that token. The Python checker failed before compilation; no C regressions ran.
- Corrected the locator to find the `if(include_mac_filter(` prefix first, then locate the call name from that position. The source preflight confirms both IPv4 and IPv6 builders contain the expected MAC and URL schedule-abort paths, and IPv4 contains the separate Lightweight Filter path.
- This is still a checker-only repair. Exact Firewall Startup run after push must pass the checker and every later test step.

---

## 2026-12-09 — Update RADIUS retry test source-checker expectation

- Exact 802.1x workflow #48420610486 on source SHA `e75fb791842b6e62a1c0e69b2a23733f95f49de7` compiled and ran all GNU89/`-Werror`/ASan/UBSan tests successfully, including the expanded RADIUS retry timer tests. It failed only in the last Python source-checker step because the checker expected the old output label after the test had been renamed.
- Updated the checker to expect the actual new label. The timer source, policy and tests are unchanged by this correction; verify exact-SHA workflow after push.

---

## 2026-12-09 — Normalize firewall checker token after compacting whitespace

- Exact Firewall Startup #48419936463 on `f0aa82fef1e9d0028c9b2109490717cd1ba35e33` advanced past the first policy/test path assertion and failed at the MAC emitter source check: its whitespace compaction joins `goto failed` as `gotofailed`, but the assertion expected a space. No C compile/runtime test ran on that SHA.
- Updated the expected compact token; a preflight over the real `firewall_ex.c` verified all 55 intended URL/MAC/Lightweight Filter reader and caller markers exist, including the IPv4/IPv6 abort gates. This is checker-only; exact push workflow still required.
- XY-C1 Firmware Validation #48418371925 for source SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` completed successfully: Build XY-C1, TRX output verification and artifact upload all PASS. This is L3 CI evidence, not physical router L4.

---

## 2026-12-09 — Keep one RADIUS retransmission timer across response callbacks

- Confirmed an event-loop timer ownership race: `Radius_client_receive()` removed a matching request from the retransmission list before calling the handler, but the already-registered global retry timeout stayed active. Callback-driven sends or a subsequent station request could then observe an empty queue and schedule a second timeout; after the queue refilled, two callbacks could service the same list.
- Added `radius_client_retry_timer_reschedule_with()` with injected cancel/register operations. `Radius_client_receive()` now replaces all old retry timeouts from the final queue after either an accepted response or a requeued unaccepted response. The helper computes the earliest remaining `next_try`, schedules no timeout for an empty queue, and flushes pending requests if a new timer cannot be registered.
- Extended the existing retry-policy C fixture with injected registry tests for collapsing old + callback-created timers to exactly one, clearing timers for an empty queue, preserving cancel/register failures, and rejecting invalid callback inputs. Extended `check_rtdot1x_eloop_safety.py` to assert the production binding and both response exit paths. Existing workflow compiles the test with GNU89/Werror/ASan/UBSan and runs the checker.
- This is a source change. Exact 802.1x Actions result must be confirmed for the new main SHA; no test or workflow PASS is claimed yet. No firmware/TRX or physical-router validation was performed.

---

## 2026-12-09 — Correct firewall schedule checker integration

- Exact Firewall Startup run #48419576487 on `0286b7be930a14adca31b513020545a56dac62b0` failed at its first Python assertion because the test looked for `firewall_schedule_is_active` in `firewall_nvram_match_policy.h` rather than `firewall_filter_policy.h`; all later compile/runtime steps were skipped. This was a checker-only failure, not a production C regression.
- Corrected the checker to read the actual schedule policy and test files, assert their validation/copy APIs are exercised, and simplify oversized MAC-schedule source guards. This follow-up does not change production C behavior; exact-SHA Firewall Startup must be rerun.
- Exact 0286 companion checks passed: AI handoff #48419576470, 802.1x #48419576579, MiniUPnP UDP #48419576542, NFQUEUE #48419576570, text-input #48419576528, SSDP header #48419576689, options parser #48419576419, select descriptor #48419576541 and HTTPD #48419576605.
- Production source SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` host checks listed in handoff passed; XY-C1 #48418371925 remained at Build with TRX/artifact pending at the latest poll. No L3/L4 claim.

---

## 2026-12-09 — Verify scheduled firewall filter integration

- A focused caller/callee review of URL, MAC and Lightweight Filter schedules in `firewall_ex.c` found no confirmed production bypass: checked URL fields are copied before subsequent NVRAM reads; read failures abort both IPv4 and IPv6 rule publication; malformed/oversized schedules remain inactive rather than becoming unqualified all-time rules; MAC whitelist rows are counted before schedule evaluation, preserving the terminal DROP rule.
- Added semantic integration checks to `scripts/check_firewall_ip_nvram_status.py`. They guard formatter validation order, checked URL reads/copies, Lightweight Filter and indexed MAC pointer lifetimes, inactive-schedule behavior, whitelist terminal DROP, and caller abort ordering. The existing Firewall Startup Stability workflow includes this checker for push and pull_request; its exact-SHA result must be checked after this commit.
- Latest production source parent: `684a401e38a2a1f3dba912d438a6122c3bbfcc58`. Exact host regressions PASS: DHCPv6 IA #48418371782, WAN DHCP callback #48418371968, DHCPv6 config durability #48418371812, DHCPv6 Reply retry #48418371899, udhcpc event status #48418371786, USB hotplug #48418371878, NVRAM #48418371888, Process #48418371879 and HTTPD #48418371898. XY-C1 #48418371925 was still at Build XY-C1; no L3 claim.
- Documentation checkpoint `f70c114c936310b6a9160c205d3c06f608dd704b` exact checks: AI handoff #48418513677 and its seven MiniUPnP/802.1x companion checks PASS.
- No production source behavior changed in this review. No local full firmware build or physical-router L4 validation was performed.

---

## 2026-12-09 — Fail closed on incomplete enabled guest-AP schedules

- Source commit `430da1b07626e01b7e1e6d1d4377dbddfb34d8f3` adds `wireless_guest_schedule_config_status()` and calls it from the checked guest schedule resolver before reading the clock. With the guest flag enabled, missing/empty or malformed date, weekday time or weekend time now returns `EINVAL` instead of falling through to the legacy unrestricted result. The legacy helper remains unchanged and its permissive behavior is explicitly asserted by the new regression.
- `trunk/user/rc/src/tests/wireless_guest_schedule_policy.c` now covers complete valid schedules, each missing value, an empty weekday window, invalid day selectors, and out-of-range hour/minute values. The wireless and iNIC workflows compile and execute this test with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- Parent exact wireless run #48417676820 PASS. Follow-up comment-only commit `c127e8876c31014f0b5c803b0038f1b3834ca2db` avoids a stale source-checker function locator matching a comment; exact c127 wireless #48418031651 and iNIC #48418031587 PASS. On c127, AP/router #48418031720, Process inventory #48418031791 and HTTPD #48418031786 also PASS; NVRAM #48418031648 and XY-C1 #48418031619 were still running at checkpoint.
- The parent iNIC source-checker failure #48417676489 was caused by the comment/function-locator collision and is superseded by the exact c127 PASS. BusyBox telnetd's stale assertion was corrected in `642406278ec2822b1666e2b7213211088c27d3d6`; exact focused run #48417430512 PASS.
- No full local repository build, production firmware/TRX, or physical-router L4 validation is claimed.

---

## 2026-12-09 — Harden asynchronous signal snapshots and signal-mask failures

- **rp-l2tp** — `25d614b0b8dfa7369e9e58683a5699fc305830a4` fixes the `DoPipe()` read/clear race by blocking the corresponding signal across the snapshot, requeues/wakes on mask-restore failure, and rejects out-of-range signal indices. Exact focused run #48412595308 PASS.
- **BusyBox inetd** — `586099a39fbee26e3bfb8c42f45ffda57baadf39` adds checked managed-signal mask construction and restoration. Its first focused test exposed a missing `<string.h>`; `863c466dbf975de3e337d2c4a9a74d782f2c4a3d` adds it, and exact regression #48413406743 PASS.
- **PPPD** — `7832215036867a94e346f3ced702c2c10d4bd81e` checks all handled-signal mask construction/block/unblock operations and fails closed on syscall errors. `4c8fd5e5332977526ef3452496108cd80666ba3e` consumes and applies SIGUSR1 debug-toggle state while managed signals remain blocked. `6b295f1cff603a5b57d6dfdf2c5b3146a6b705e2` aligns the existing PID-file checker with the new signal path; an intermediate run failed because the checker referenced `re` without importing it. `9280cd09e4d0d2bcfc21fbe09c320700decf3367` removes that dependency. Exact PPPD regression #48414971778 PASS on the final checker/source SHA, including GNU89/Werror/ASan/UBSan policy tests and both production source checks.
- **UDPXY** — `67c5d9d83277ab41faf430a01388564605ef7872` adds checked `sigemptyset`/`sigaddset` construction and testable, failure-aware `sigprocmask` operations to both select and pselect server loops. Early errors now enter a cleanup path; the original signal mask is restored only when successfully captured. Exact workflow #48416084378 PASS, including all existing signal/fork/wait regressions plus the new signal-mask compile/run and source checker. Select descriptor regression #48416084340 PASS.
- On `67c5d9d83277ab41faf430a01388564605ef7872`, workflow-size guard #48416084410, handoff contract #48416084591, process lifecycle inventory #48416084477 and HTTPD #48416084469 PASS. NVRAM #48416084280 and XY-C1 firmware validation #48416085036 remained in progress at the last poll; retrieve their final exact-SHA outcomes before relying on them.
- Validation boundary: host-side GNU89/Werror/ASan/UBSan and source-integration tests only for these changes. No physical XY-C1 router or target firmware/TRX result is claimed.

---

## 2026-12-10 — Keep roadmap within the handoff workflow size limit

- AI handoff workflow #48407274084 found `REFACTOR_ROADMAP.md` at 131391 bytes, 319 above the 131072-byte limit. Consolidated duplicate runsvdir notes and compressed one historical PID 1 summary; detailed evidence remains in `dev_log.md`/Git history. The roadmap is 129185 UTF-8 bytes; recheck the handoff workflow on this docs commit.

---

## 2026-12-10 — Preserve runsvdir service-child exits during signal-script waits

- Parent main SHA: `d3ea089383bbce92257b09ac184072d6a2f19723`. Source review found that runsvdir temporarily changes SIGCHLD to SIG_DFL while running `-s SCRIPT`, then uses `wait()` for the script PID. Because `wait()` may return any exited child, an exited `runsv` service process could be reaped by this helper and silently discarded; its `sv[i].pid` remained nonzero, so `do_rescan()` would not restart that service.
- Commit `64f2cf5ad69d8f0950ac160cbf07381710d93156` adds a reaped-child callback to the wait policy and wires it to the live service table: matching PIDs are cleared and `need_rescan` is set before restoring the prior SIGCHLD disposition.
- Regression now injects another child PID before the signal-script PID and asserts the callback receives the PID and wait status. The checker verifies callback wiring and service-table reconciliation. Test-fixture correction `72e91ff27b6cc5b5f5f4a40e28021aa8eb1d59e2` fixed invalid-argument callback arguments and observer initialization; checker locator correction `93ce7701f46619888f9331c1859a5b804931f754` followed an exact-head checker-only failure (#48406503985).
- Commit `55410e690bf839c26e85738ef246621ec4ad7a62` also bounds consecutive wait EINTR retries to eight retries (nine attempts); regression exercises the limit and preserves errno=EINTR.
- Exact focused runsvdir CI #48406884304 PASS on the final source SHA: SIGCHLD policy compile/run, pending-signal policy compile/run and production checker all passed under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. Process lifecycle inventory #48406884279 and HTTPD #48406884413 also passed on this SHA. NVRAM #48406884330 and USB #48406884623 were pending at the checkpoint. No target firmware/TRX or physical L4 claim.
- This is a source/runtime fix, not only a docs/checker change.

---

## 2026-12-10 — Align process-inventory checker with bidirectional -x snapshots

- Parent main SHA: ef1f3f9055fe3e1caf584beb4cfcd528d57198a9. Process lifecycle run #48404398752 passed every compiled GNU89/Werror/ASan/UBSan host regression, including the new start-stop-daemon executable-path policy test, then failed only in scripts/check_busybox_pidlist_scan.py. The checker still required an old if (match) branch before the second /proc/PID/exe read and a return stable_match; the active matcher now intentionally takes two reads unconditionally and returns stable positive matches before the cmdline fallback.
- Updated the source contract to require first read < verification read < snapshot helper < positive return < cmdline fallback, forbid early match gating, and require the unstable-snapshot error path. Added the new nonmatching-to-requested-executable transition test token to the process-inventory contract.
- This is a test/checker repair; no production source change. Re-run the process lifecycle regression on the new main SHA. The original #48404398752 is accurately a checker failure after all host C tests passed, not a production regression.

---

## 2026-12-10 — Remove the preserved backslash before GitHub SHA expression

- Parent SHA: 44b5077d8e582c7040e1ffb6d8311fab26a1e0a9. Follow-up review of the committed YAML found that using String.raw preserved the escaping backslash, so the first workflow correction still emitted a literal backslash before ${{ github.sha }}. The exact-head run is pending/failed at the guard and has not compiled the C regression.
- Replaced the malformed literal directly with the native GitHub Actions expression. This is the first workflow file revision expected to populate SOURCE_SHA with the checked-out commit SHA; compile remains one line.
- Validate by inspecting the next exact-head run environment: SOURCE_SHA must equal the full 40-character commit SHA, with no leading characters. Then require regression compile, execution and Python source checker.

---

## 2026-12-10 — Repair exact-SHA guard in new start-stop-daemon -x workflow

- Parent SHA: 5ba487ba23891aaac008693bee838cc0cc57b9ad. The first exact-head run (#48404398753) stopped at the checked-out revision guard, before compiling or executing the new C regression. Logs show the workflow environment contained a literal leading backslash in SOURCE_SHA because the committed YAML had "\\${{ github.sha }}" rather than the GitHub expression. The assertion correctly rejected it.
- Rewrote the workflow expression as the native ${{ github.sha }} syntax and collapsed the compiler invocation to one shell line to avoid another escaping ambiguity. No production source or regression policy changed.
- Exact-head rerun after this workflow-only commit must pass the guard, compile/run the GNU89/Werror/ASan/UBSan policy binary, and run the production source checker. The prior run is a workflow-configuration failure, not a C test result.

---

## 2026-12-10 — Close the start-stop-daemon -x nonmatch-to-match execve window

- Parent SHA: a55a0aba95baa8c42faa3e94c44455e0d65d19d1. Source review found pid_is_exec() only re-read /proc/PID/exe when its first symlink target already matched --exec. A process could execve() from another image into the requested executable between the first read and cmdline fallback; because execve preserves PID start_time, this transition could be missed and a duplicate daemon launched.
- The active pid_is_exec() now takes two executable-link samples before classifying either a match or a stable nonmatch. Changed snapshots return UNKNOWN/EAGAIN, stable positive matches return 1, and only stable nonmatches continue to the existing cmdline fallback. ENOENT/ESRCH behavior remains consistent with the former positive-match path.
- Added a nonmatching-to-requested-path execve transition case to the GNU89/ASan/UBSan policy test, a dedicated production source checker, and a push/PR regression workflow. The same helper test retains stable positive, stable negative, changed-positive and invalid-argument cases.
- Exact-host and exact-head Actions for this source SHA are pending. Target BusyBox/MIPS and physical-router L4 are not verified.

---

## 2026-12-10 — Compact roadmap and verify daemon signal-wait regressions

- Parent main SHA: a46b0edcba1cff12c25d4b4a6ddebbf70825d2a7. Handoff docs workflow #48403334402 failed only because REFACTOR_ROADMAP.md was 132,316 UTF-8 bytes, above the 131,072-byte guard. Replaced duplicated runsvdir top entries with one concise verified record and removed repeated horizontal-rule whitespace; new size is 130624 bytes (saved 1692 bytes).
- Exact-head runsvdir workflow #48402748768 passed both policy executables and source integration; runsvdir process inventory #48402748827 passed. Telnetd bounded EINTR workflow #48403170208 and process inventory #48403170236 passed after the fixture was corrected to nine EINTR outcomes (initial attempt plus eight retries).
- On exact SHA a46b0edcba1cff12c25d4b4a6ddebbf70825d2a7, iproute2 exact-child waitpid EINTR regression #48403334455 and workflow-size guard #48403334484 passed. Process lifecycle inventory #48403334827, HTTPD #48403334427, NVRAM #48403334340 and XY-C1 firmware validation #48403334447 were still in progress at checkpoint.
- This commit changes documentation only. Verify the AI handoff docs workflow on the resulting SHA; no MIPS/TRX/hardware L4 claim.

---

## 2026-12-10 — Keep runsvdir service respawn guard wired to pending control signals

- Parent SHA: 515fde652b827536a34206ea48813f293c0d106e. Final source review found one remaining consumer of the former shared bb_got_signal slot in runsv(): its early guard stopped starting services after a control signal. After moving handlers to the new local sig_atomic_t bitset, that read would stay zero and could allow additional runsv children to launch during shutdown. Moved the pending bitset declaration ahead of runsv() and updated the guard to consult it.
- Corrected the new workflow compile command to a single shell line (no escaped-line ambiguity) while retaining the new pending-signal GNU89/Werror/ASan/UBSan compile and execution steps.
- Source checker now asserts that the respawn guard uses the local pending flag and that the old bb_got_signal slot is absent from runsvdir.c. Local pending-signal policy regression had passed using the repository-style relative include layout. Exact-head Actions for this follow-up remain pending until fetched.

---

## 2026-12-10 — Run the new runsvdir pending-signal regression in CI

- Parent SHA: 8ddef1dc825f2df79648bfd7d13cdb59b25d568f. Review of the exact workflow showed its existing job still compiled and ran only the older SIGCHLD wait-policy test; the new signal-policy test was path-triggered but not executed. Added a separate GNU89/Werror/ASan/UBSan compile and run step for the pending-signal policy.
- Corrected the new test's include to the same relative include-path convention used by the existing runsvdir host test (../../include/runsvdir_signal_policy.h).
- Follow-up local test uses the exact repository-style test/header layout and workflow compiler flags; CI for the follow-up SHA remains pending until queried.

---

## 2026-12-10 — Preserve every runsvdir control signal across the event-loop snapshot

- Base SHA: fafdc6662fa4714caa414b073a49233f7f6eee62; source/test/workflow change is this commit. The old runsvdir event loop copied bb_got_signal and cleared it in two unmasked operations. A second handler between those statements could be erased by the final zero assignment. The slot was also a non-volatile smallint and different handlers could nest.
- Replaced the shared slot with local volatile sig_atomic_t pending bits. Each handler blocks the entire handled-signal set; distinct events accumulate in independent low bits. The main loop blocks that set while snapshotting/clearing, then drains every captured signal individually. Events delivered after unmask remain for the next event-loop turn.
- Added GNU89 policy regression for accumulation, atomic take/clear, post-restore arrivals, mask failures, requeue and invalid inputs. Extended the runsvdir SIGCHLD workflow and source checker to cover the new policy.
- Exact-host GNU89/-Wall -Wextra -Werror/ASan/UBSan policy executable PASS in the local container. Full BusyBox target/MIPS build, XY-C1/TRX artifact and physical-router L4 are not yet validated.
- New source SHA and exact-head Actions must be checked after this commit; do not transfer status from the parent SHA.

---

## 2026-12-10 — Parse the BusyBox inetd handler body structurally

- Base SHA: `040b82b0838cac6a10d1844d09a202310a150186`; resulting SHA: THIS COMMIT. The source itself is unchanged; this is a checker/test-contract repair.
- Exact-head BusyBox inetd workflow #48399563566 failed at `scripts/check_busybox_inetd_sigchld.py` after the GNU89 Werror ASan/UBSan policy binary compiled and ran successfully. The checker searched for the old `request_network_setup` declaration as the end delimiter, but the current source names the following function `retry_network_setup`; the split therefore included unrelated functions and falsely matched their `bb_error_msg`.
- Replaced the stale declaration delimiter with a balanced-brace C function-body extractor that skips braces inside comments and quoted literals. Added an inline scanner regression fixture with nested braces, a brace in a string and a brace in a comment. The production handler contract still requires signal-only flag recording and forbids waitpid/logging inside that handler.
- Changed path: `scripts/check_busybox_inetd_sigchld.py`. No production C code or ABI changed.
- Validation: the extractor fixture was executed locally and passed. On the previous exact SHA, workflow #48399563566 reported policy compile PASS and policy executable PASS, then source contract FAIL at `assert "bb_error_msg" not in handler`. The new main SHA's push workflows must be fetched and checked; no full firmware build, TRX artifact or hardware validation is claimed.

---

## 2026-12-10 — Defer BusyBox telnetd child cleanup out of SIGCHLD

- Base SHA: `8be2e4f2a3b0bb4615d00aef144e76a897c8aa2c`; source commit: `040b82b0838cac6a10d1844d09a202310a150186`.
- `handle_sigchld()` previously reaped children, walked `G.sessions`, updated utmp and changed session state in signal context. It now only records a `volatile sig_atomic_t` flag. The normal event-loop path blocks SIGCHLD while taking the flag and performs child reaping/session mutation after restoring the mask.
- Added a wait-policy header and injected GNU89 tests for EINTR draining, no-ready-child, ECHILD, unexpected errors and invalid callbacks; bounded the watched-session select wait to one second to avoid a lost-wakeup strand. Added source integration checker and focused workflow.
- Exact focused workflow #48400109677 (BusyBox telnetd deferred SIGCHLD regression): success. At the time of checkpoint, the other exact-source push checks #48400109500, #48400109590, #48400109778, #48400109772, #48400109857, #48400109874 and #48400109941 were in_progress; their results must not be inferred from the focused test. No TRX or hardware validation is claimed.

---

## 2026-12-09 — Defer PPPD SIGUSR1 debug updates out of signal context

- `toggle_debug()` changed global `debug` and called `setlogmask()` directly in the SIGUSR1 handler. `setlogmask()` is not async-signal-safe and can deadlock if SIGUSR1 interrupts logging or another libc critical section.
- The handler now only flips a `volatile sig_atomic_t` pending parity flag and wakes the event loop. SIGUSR1 is included in the managed signal mask; `handle_events()` drains the flag with handled signals blocked, then updates `debug` and the syslog mask in mainline context. Multiple delivered toggles retain even/odd parity.
- Extended the PPPD production source checker to require signal masking, early wakeup, handler-only flag updates and mainline-only log-mask changes. Exact-head PPPD ASan/UBSan workflow and XY-C1 cross-build are pending; no firmware/TRX or hardware PASS is claimed.

---

## 2026-12-09 — Use sig_atomic_t for PPPD signal/event-loop flags

- `pppd`'s `hup()`, `term()`, `chld()` and `open_ccp()` handlers write flags that `handle_events()` later reads and clears. Those flags, including `waiting` read by the handlers, were ordinary `int`; asynchronous signal-handler communication requires `volatile sig_atomic_t`.
- Changed `got_sigusr2`, `got_sigterm`, `got_sighup`, `got_sigchld` and `waiting` to `volatile sig_atomic_t`, preserving the existing event flow while using the C-defined signal flag type. The production source checker now enforces all five declarations.
- The exact-head PPPD bounded PID-file I/O ASan/UBSan workflow on `175f2b89546a41a6e0f34a3c1efdd2a38726a245` passed as run #48389547476; AI handoff #48389547633 also passed. Its XY-C1 run #48389547420 was still in progress when last queried.

---

## 2026-12-09 — Close the reverse execve race in start-stop-daemon --name matching

- `pid_is_name()` returned ABSENT immediately when its first `/proc/PID/stat` comm read did not equal `cmdname`. Linux `execve()` can change task comm while preserving PID `start_time`; a process could transition from a nonmatching executable to the daemon name after that single read, letting `--start` miss an already-running instance.
- The comm-length policy now treats every readable, non-ambiguous comm string, including definite full-width length mismatches, as a snapshot. `pid_is_name()` always obtains a second snapshot before deciding; the existing snapshot policy returns UNKNOWN/`EAGAIN` if the values differ. Ambiguous 15-byte/full-15-byte observations remain UNKNOWN/`EOVERFLOW`.
- Added a reverse-transition regression and strengthened the dedicated name checker and broader BusyBox procps checker to require two reads before the name decision. Exact-head GNU89 Werror ASan/UBSan and source-contract Actions are pending.
- PoPToP IPv4 range parser policy workflow #48385963854 and AI handoff docs #48385963841 passed on predecessor `a1e0c1fada9bac1de51953f878b8276ca4629546`. No firmware target or hardware result is inferred.

---

## 2026-12-09 — Align procps lifecycle checker with full-width comm fail-closed policy

- The new dedicated start-stop-daemon name-boundary workflow passed, but the broader BusyBox procps stat-parser workflow failed at its existing source contract because it still required the old `strlen(p) >= COMM_LEN - 1` early-return implementation.
- Updated the broader checker to require the new policy decision before publishing the comm pointer, its distinction between definite mismatch and ambiguous exact-15-byte match, and all four added boundary regressions. This is a checker-only correction; no source behavior was weakened.
- Exact-head reruns of both the broader procps workflow and AI handoff documentation workflow are required on this repair SHA.

---

## 2026-12-09 — Fail closed on ambiguous 15-byte start-stop-daemon names

- `/proc/PID/stat` exposes Linux task `comm` with a 15-byte payload limit. The `--name` reader treated every 15-byte observation as ABSENT because it could be truncated. When the requested name was itself exactly 15 bytes, an actually running process could therefore be missed and `--start` could launch a duplicate.
- Added a length policy: a full-width observation with a full-width requested name is UNKNOWN (`EOVERFLOW`), not ABSENT; shorter or longer requested names still cannot equal that full-width value and remain a definite non-match. Invalid lengths fail with `EPROTO`. The production reader returns this UNKNOWN before publishing the comm pointer; existing scan/start/stop paths already propagate negative inspection results fail-closed.
- Added GNU89 Werror ASan/UBSan boundary regressions and a source-contract checker proving the policy runs before name publication and that UNKNOWN propagates through procfs scan and start preflight. A dedicated exact-main workflow now runs both. No target BusyBox/MIPS runtime or firmware L3/L4 result is claimed.

---

## 2026-12-09 — Repair wpa_supplicant wait checker and handoff heading

- The exact-head wpa_supplicant test executable passed, including all new injected EINTR and real-child tests. Its source checker failed because it looked for the literal text `errno = ECHILD`, while the shared policy correctly assigns `errno = result == 0 ? ECHILD : EIO`; corrected the assertion to match the actual fallback expression.
- The exact-head AI handoff validator failed because the replacement handoff used `## Active source changes` instead of its required `## Active task` heading. Restored the required heading and retained the completed-source subsections.
- No product source changed in this repair. Both exact-head Actions must pass on this documentation/checker commit before the wpa slice is closed.

---

## 2026-12-09 — Retry interrupted wpa_supplicant external-command waits

- The POSIX and internal OS backends implemented `os_exec(..., wait_completion=1)` with one unchecked `waitpid(pid, &pid_status, 0)`. A caught signal can make `waitpid()` return `EINTR`; `os_exec()` then returned success although the requested command was still running and had not been reaped.
- Added a shared wait policy that retries only `EINTR`, accepts only the exact child PID, preserves terminal wait errors and rejects impossible zero/wrong-child results. Both `os_unix.c` and `os_internal.c` now return `-1` when the requested completion wait fails. The asynchronous (`wait_completion=0`) path is unchanged; child exit status remains outside this API's documented return contract.
- Extended the existing GNU89 Werror ASan/UBSan wpa daemon regression with injected repeated-EINTR/terminal-error/result/argument tests and a real fork/waitpid child test; extended the production checker and workflow trigger for the new policy header. Exact-head Actions pending. No target firmware or hardware test claimed.

---

## 2026-12-09 — Match the bootchartd wait checker to the wrapped call

- The policy binary passed on `72a342c`, including archive-status cases, but the source checker failed because it searched for the full retry invocation as one line while production wraps the argument list over two lines.
- The checker now anchors on the helper call and separately asserts both arguments are present in the command block. This is test-only; the source change continues to preserve raw samples until tar succeeds.
- Exact-head bootchartd validation must pass after this correction; the failing predecessor is recorded accurately and is not counted as green.

---

## 2026-12-09 — Preserve bootchart source logs when archive creation fails

- `finalize()` previously ignored `system(tar ...)` status and deleted `header`, proc samples and optional process-accounting data even when tar could not create `/var/log/bootlog.tgz`. This silently destroyed the only raw logs while reporting success.
- `finalize()` now returns its status to the logger child, checks the tar command result, reports launch/nonzero failures and leaves raw source files intact in the normal temporary directory. Cleanup runs only after archive success. Existing detached-tmpfs behavior is unchanged (the data is not unlink-cleaned there).
- Added GNU89 Werror ASan/UBSan status-policy coverage and source ordering assertions that failure returns before any log unlink. The prior command-child policy executable passed but its checker failed on an over-escaped delimiter; the corrected checker in `d9b1d74` is included. Exact-head validation pending.

---

## 2026-12-09 — Correct bootchartd source-checker block delimiter

- The exact-head bootchartd host policy binary passed, but the source checker failed with `ValueError: substring not found`: a Python string literal in the new command-child integration check had one extra escaping layer and searched for the two literal characters `\n` instead of a newline/tab delimiter.
- Corrected the checker delimiter to match the source block; no production code changed. Exact-head Actions for this checker-only repair must pass before the command-child wait slice is considered green.

---

## 2026-12-09 — Wait for bootchartd's profiled command before closing its log

- The `bootchartd start PROG` parent used an unchecked `waitpid(pid, NULL, 0)` and then immediately sent `SIGUSR1` to the logger. A signal-interrupted wait could return early while the profiled program was still running, prematurely terminating collection; a hard wait error or logger-stop error was also reported as success.
- The parent now retries `waitpid()` on `EINTR`, accepts only the expected child PID, and captures both wait and logger-stop errors. It always attempts logger cleanup after the wait attempt, but returns failure if either operation failed. Child exit status remains intentionally unpropagated to preserve the existing command semantics.
- Added a GNU89 Werror ASan/UBSan regression for exact-child, interrupted/error, zero, wrong-PID and invalid-PID classification; the bootchartd source checker pins wait/retry/classify ordering before logger `SIGUSR1`.
- The base `f2eab98` bootchartd readiness workflow and AI handoff contract passed. At this commit creation, XY-C1 firmware, USB hotplug and NVRAM audit checks were still pending on the base SHA; no MIPS/TRX or hardware PASS is claimed.

---

## 2026-12-09 — Handle an unavailable procfs directory in bootchartd

- A follow-up review found `dump_procs()` unconditionally passed the result of `opendir("/proc")` to `readdir()`. An absent/inaccessible procfs path therefore dereferenced a null `DIR *` in the logger child.
- Added an explicit open-result policy: expected early-boot `ENOENT`/`ENOTDIR` means an empty process sample; unexpected errors are reported and the current sample is skipped. The uptime line and record separator are still emitted, allowing later samples to resume once procfs becomes available.
- Extended the GNU89 Werror ASan/UBSan regression and production ordering checker. The bootchartd readiness workflow on parent `39158e9` passed. Its separate AI handoff workflow failed because the added roadmap text exceeded the 131072-byte UTF-8 hard limit (131257 bytes); this commit restores the pre-addition roadmap baseline, whose exact-head validation had passed. No product target or hardware test is claimed.

---

## 2026-12-09 — Preserve bootchartd logger signal-handler readiness handshake

- `bootchartd_main()` previously ignored the result of `waitpid(logger_pid, ..., WUNTRACED)` and unconditionally sent `SIGCONT`. If waitpid was interrupted, or the child exited before reaching its intentional post-handler `SIGSTOP`, the parent could resume or signal a logger that had not completed handler setup, defeating the readiness barrier documented in the code.
- The parent now retries only `EINTR`, requires the returned PID to equal the logger PID and the wait status to be exactly a `SIGSTOP`, and fails closed on wait/handshake errors. A failed `SIGCONT` is now reported instead of silently continuing without a logger.
- Added a pure policy regression for EINTR retry classification, stop-status/PID validation, child-exit rejection and errno preservation; a dedicated GNU89 Werror ASan/UBSan workflow and source-contract checker exercise the production ordering.
- Completed the 13-file audit of legacy PR #1: current main already contains its CA-bootstrap/HMAC privacy implementation, tests and workflow, with later, more extensive lifecycle and trust-store hardening. No missing behavior requires a port; do not merge or replay the closed PR.
- Exact-head bootchartd Actions are pending at commit creation. No local target firmware build, MIPS runtime test or physical-router L4 is claimed.

---

## 2026-12-09 — Complete cross-session handoff governance contract

- The exact-head AI documentation workflow on MPPE decrypt hardening SHA `21dd73db307fd121f95af1d4561e5365a50387d7` reached the canonical handoff and found three required cross-session execution clauses missing. The preceding end-of-session checkpoint repair passed that validation stage; the next validator failure identified the remaining handoff-specific wording.
- Added the explicit cross-session mandate to the live handoff: recover once, continue across sessions, one atomic main commit, and an accurate checkpoint before context exhaustion. No product source changed.
- The AI handoff workflow on this documentation commit is the required revalidation. The MPPE decrypt policy and 802.1x production changes remain under exact-head Actions; no target build or hardware result is claimed.

---

## 2026-12-09 — Validate RADIUS Microsoft MPPE decrypt inputs and plaintext padding

- `decrypt_ms_key()` dereferenced `sent_msg->hdr->authenticator` and passed the shared-secret pointer directly to MD5 without validating either pointer. It also accepted a plaintext key-length byte that left more than the RFC 2548 maximum of 15 padding octets, including zero-length decoded keys.
- Added MPPE decrypt input policy: non-null encrypted attribute, 16-bit salt with required high bit, 16-byte ciphertext alignment after the two salt octets, present request authenticator, and either a valid shared-secret pointer or the supported zero-length secret case (normalized to a non-null byte before MD5). Validate nonempty key length and no more than 15 trailing padding bytes.
- Hardened Microsoft VSA traversal against inconsistent attribute-array count/capacity, null attribute pointers and undersized attribute headers. Added GNU89 Werror ASan/UBSan policy regression, workflow execution and exact source-contract assertions. This commit's exact-head Actions are pending; no target build or hardware validation claimed.

---

## 2026-12-09 — Repair mandatory handoff checkpoint contract

- Exact-head AI handoff checks on `ee636bf97b2ee4f82ffafa93938bb1e030d41081` (run #48375754735) and `d7c2ed934d7b838ed722ab92d5987ee3caf9f2d3` (run #48376157383) failed because the live handoff omitted required end-of-session accuracy-checkpoint language and structural headings. The failure was in the canonical handoff record, not the validator or product source.
- This atomic documentation correction aligns the handoff with live main through `d3c371528c154d7de456b67c6354cd0f300a362c`, including bounded MPPE receive-key installation, station timeout cancellation and deauthentication-buffer cleanup. It records the exact-head 802.1x PASS and the then-pending AI handoff validation.
- No local checkout was available to execute `scripts/check_ai_handoff_docs.py`; exact-head AI documentation Actions on this commit is the required validation. No product source changed; no L3/L4 result is claimed.

---

## 2026-12-09 — Free session-timeout deauthentication buffer on ioctl failure

- \`Ap_handle_session_timer()\` allocated a small deauthentication frame but returned from its \`RT_ioctl()\` error branch without freeing it. A failed driver request therefore leaked one allocation per expired station session.
- Added \`free(buf)\` before the error return and extended the 802.1x source checker to enforce that failure-path ownership rule.
- The preceding station-timeout UAF fix and this leak fix are both included in the next exact-head 802.1x validation.

---

## 2026-12-09 — Cancel per-station session timers before freeing station state

- Access-Accept processing can register \`Ap_handle_session_timer\` with the station pointer as eloop's \`timeout_ctx\`. The driver's \`DOT1X_DISCONNECT_ENTRY\` path calls \`Ap_free_sta()\` directly; that function previously freed the station without cancelling the registered timeout. If the timeout fired later, its callback dereferenced the freed station's address and BSS index.
- \`Ap_free_sta()\` now cancels the exact (callback, apd, sta) timeout before removing/freeing station state. Added a production-source regression requiring cancellation to precede hash/list removal.
- Exact-head Actions pending after commit; no hardware run is claimed.

---

## 2026-12-09 — Align 802.1x source checker with bounded MPPE key installation

- The focused GNU89/ASan/UBSan MPPE lifecycle test passed on `a829e1f`, but the enclosing source-contract checker still asserted the removed legacy receive-key guard and failed with `ValueError: substring not found`.
- Updated the checker to require the new capacity/pointer validation, complete bounded receive-key copy, valid 32-byte pair handling, cleanup invariants, and short-key/64-byte boundary regressions.
- The new checker assertions are part of the same 802.1x workflow; exact-head result pending.

---

## 2026-12-09 — Bound MPPE receive-key copies to the driver key buffer

- The 802.1X caller advertises the decrypted receive-key length in `NDIS_802_11_KEY.KeyLength`, whose `KeyMaterial` storage is 64 bytes. It previously copied only one byte for every non-32-byte key while advertising the full decrypted length, and it did not reject a vendor key longer than the driver buffer.
- Added a pointer/length/capacity policy check before the ioctl path, copy the complete accepted key, and require valid pointers plus the existing 32-byte pair lengths before combining the WPA send/receive halves.
- Preserved short dynamic-WEP receive keys (including 5- and 13-byte keys); no 32-byte-only restriction was introduced. Added boundary and pair-policy regressions. Hosted GNU89 Werror ASan/UBSan validation is triggered by this commit; no physical-router validation is claimed.

---

## 2026-12-09 — Make the MPPE lifecycle test header self-contained

- The first exact-head run of the new partial-key ownership regression stopped at compile time because the standalone test included \`radius.h\` without the declarations for \`htonl()\` and \`ntohl()\`.
- Added the standard networking declaration header before \`radius.h\`; production behavior is unchanged. The 802.1x workflow is rerun on this correction SHA.

---

## 2026-12-09 — Release partial Microsoft MPPE key results

- \`Radius_msg_get_ms_keys()\` returns a zero-initialized container even when one or both vendor attributes are absent or fail decryption. \`ieee802_1x_get_keys()\` previously entered cleanup only when the receive key length was nonzero, leaking the container and any independently decrypted send key when the receive key was missing or invalid.
- All exits now converge on \`radius_ms_mppe_keys_free()\`. Successful key transfer detaches the transferred buffers before cleanup; ioctl failures use the same path; empty and partial results always release every remaining allocation.
- Added a GNU89/Werror/ASan/UBSan regression covering empty, send-only, receive-only and complete key allocations, plus source contracts for ownership transfer and unconditional cleanup. Exact-head Actions pending after commit; no router L4 is claimed.

---

## 2026-12-09 — Correlate RADIUS responses to the station's BSS and clear abandoned IDs

- The response handler used \`Ap_get_sta_radius_identifier()\` to select a station by the 8-bit RADIUS Identifier alone, although each queued request carries its originating \`ApIdx\`. After a request times out or its ID is reused, the station could retain the stale value and shadow a different station's reply; lookup could also cross BSS boundaries.
- The receive-handler contract now carries the request's \`ApIdx\`, and station lookup requires both identifier and BSS. A common cleanup helper clears matching station identifiers when requests expire, are evicted by the queue limit, are flushed, are replaced on identifier reuse, or fail before being queued. Local packet-construction failures clear the newly assigned ID too.
- Added GNU89/Werror/ASan/UBSan policy coverage for ID/BSS correlation and source contracts for request-abandonment paths. Exact-head Actions pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Correct MPPE cleanup source-check regex

- The exact-head 802.1x workflow for `9639a7688f72d1aec9ffe1701cc442f811a4cbbf` was triggered and is running. Review of the checker edit found its new return matcher was double-escaped (`r"\\breturn;"`), so it would not enumerate the ioctl failure returns despite the separate key-dump assertions.
- Corrected the regex to use a real word boundary before `return;`. The source contract now actually visits both early returns and checks the three allocations are freed immediately before each exit. No production code changed.

---

## 2026-12-09 — Remove unsafe and secret-bearing MPPE key debug dumps

- `ieee802_1x_get_keys()` logged fixed MPPE key offsets through byte 23 even though the decryptor accepts shorter key lengths. A validly authenticated legacy key shorter than 24 bytes could therefore trigger out-of-bounds heap reads in the debug path. The same logs exposed PMK bytes to system logs whenever INFO logging was enabled.
- Removed all raw PMK byte dumps while retaining the non-secret length diagnostic. Both pre-auth PMKID and WPA-key ioctl failure paths now free the decrypted send/receive buffers and container before returning; previously these early returns leaked the buffers.
- Extended the exact-source checker to reject key-byte logging and require complete key-buffer cleanup before each ioctl-error return. The existing 802.1x sanitizer suite still covers the RADIUS MPPE parser/decrypt bounds; exact-head Actions pending after commit.

---

## 2026-12-09 — Validate RADIUS User-Password pointers before cryptographic reads

- `Radius_msg_add_attr_user_password()` checked only plaintext length before calling `memcpy(buf, data, data_len)`, then dereferenced `msg->hdr->authenticator` and passed `secret` to MD5. A malformed/null message, password pointer, or non-empty secret pointer could therefore crash the caller before the later `Radius_msg_add_attr()` validation had any chance to reject the request.
- Added an input policy that validates the message/header/buffer invariants, the password pointer and 1..128-byte length, and the shared-secret pointer/length relationship before any copy or MD5 operation. A zero-length shared secret retains existing behavior while MD5 receives a valid non-NULL pointer.
- Extended the GNU89 Werror ASan/UBSan attribute-bounds regression and exact-source checker for null input combinations and validation ordering. Exact-head Actions pending after commit.

---

## 2026-12-09 — Bind MULTIPLE_RADIUS responses to their originating BSS socket

- \`Radius_client_receive()\` matched requests only by RADIUS Identifier and message type, even though MULTIPLE_RADIUS creates a separate connected UDP socket for each BSS and stores the originating \`ApIdx\` in every queued request. A forged or misrouted packet arriving on one BSS's socket could therefore target another BSS's pending request if its Identifier and shared-secret authenticator matched.
- Response matching now requires the receiving socket to equal the socket recorded for the request's BSS, with an \`ApIdx < MAX_MBSSID_NUM\` guard before indexing. The send path also rejects invalid MBSSID indices, missing server records, or unavailable sockets before dereferencing the per-BSS arrays, protecting the same invariant at queue creation.
- Added GNU89/Werror/ASan/UBSan regression coverage for same-socket, cross-socket, and invalid-descriptor cases plus production source contracts. Exact-head Actions pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Saturate RADIUS queue count when timed-out requests are removed

- The retransmission timeout path still decremented `radius->num_msgs` directly after unlinking an expired request, unlike response handling and identifier-reuse cleanup, which use the saturating `radius_client_pending_count_after_remove()` helper. If the counter had already become inconsistent at zero, this final removal underflowed the unsigned count and could leave subsequent queue-limit accounting believing that an effectively empty queue contained an enormous number of requests.
- Replaced the direct decrement with the shared saturating helper and added a source contract ensuring the timeout-removal path cannot regress to raw unsigned decrement. Existing GNU89/ASan/UBSan policy regression already covers zero, one, and positive queue counts.

---

## 2026-12-09 — Restore RADIUS primary failback timer after configuration reload

- \`Radius_client_clear()\` cancels \`Radius_retry_primary_timer\` but retains the allocated \`radius_client_data\`. In \`MULTIPLE_RADIUS\`, \`Radius_client_init()\` treated a reused allocation as a reason not to schedule the timer (\`bReInit\`), so every reload silently disabled periodic failback to the primary RADIUS server.
- Removed the allocation-age gate. Scheduling now depends on the configured retry interval and the number of ready authentication sockets, and the same helper is used by single- and multiple-RADIUS builds. Existing timers are cancelled before re-arming to prevent duplicates.
- Initial timer allocation failure now fails RADIUS client initialization; a later re-arm failure emits an explicit error instead of silently stopping automatic failback. Added GNU89/ASan/UBSan policy coverage and production-source assertions for the reload contract.
- Exact-head 802.1x and XY-C1 Actions are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Do not let unauthenticated RADIUS replies ACK pending requests

- `Radius_client_receive()` removed a request from the retransmission queue as soon as the response Identifier matched, before any registered handler checked the Response-Authenticator / Message-Authenticator. `ieee802_1x_receive_auth()` returned UNKNOWN on failed authentication, but the caller had already freed the request. A spoofed response with a guessed 8-bit Identifier could therefore cancel a legitimate authentication retry without a valid shared-secret authenticator.
- The client now detaches the matched request while handlers run, frees it only when a handler returns PROCESSED or QUEUED, and requeues it when every handler rejects the response. Detaching prevents a challenge callback from finding/reusing the same Identifier while processing. The 802.1x handler now verifies the response and validates its code before station lookup; a cryptographically valid response for a station that has already disconnected is treated as processed and safely releases the stale request.
- Added a GNU89 Werror ASan/UBSan regression for ACK decisions and source contracts proving ACK occurs only after handler acceptance and verification precedes station lookup. Exact-head Actions pending after commit.

---

## 2026-12-09 — Align RADIUS queue checker with the helper return type

- Exact-head 802.1x run `48369233702` on `18285c17dbf494a3042b506f0cd475ddeb37b90c` compiled and executed all GNU89 Werror ASan/UBSan regressions successfully. The Python production-source checker then stopped at a stale marker expecting `static void Radius_client_list_add()`; the current production helper correctly returns `int`.
- Corrected the checker marker to match the actual `static int` definition. This is checker-only; the prior diagnostic newline fix still requires a successful source-check run on a later exact SHA.
- Exact-head 802.1x and firmware Actions are pending after this correction; no router L4 is claimed.

---

## 2026-12-09 — Fix escaped newline in RADIUS failover cleanup diagnostic

- Corrected the diagnostic emitted when `Radius_change_server()` cannot re-arm the retry timer for pending requests. The C string previously contained two backslashes, so it printed the literal characters `\\n` instead of terminating the log line.
- Strengthened `scripts/check_rtdot1x_eloop_safety.py` to require the single-backslash C newline escape and reject the double-escaped form.
- This is a diagnostic-only production-source correction. Exact-head 802.1x and firmware Actions are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Drop RADIUS queue when failover timer re-arm fails

- The same-server-secret branch in `Radius_change_server()` cancelled the current retransmission timer and then ignored `eloop_register_timeout()` failure. If timer allocation failed, requests remained linked in memory but had no scheduled retry, so the failover had silently stranded the entire pending RADIUS queue.
- Re-arming now uses the existing `radius_client_retry_schedule_action()` policy. On failure with queued work it logs the error and calls `Radius_client_flush()`, releasing all pending messages instead of leaving an unserviceable queue. The retry policy's regression already covers the pending-queue failure action; the production source checker now asserts that the server-switch path consumes it.
- Exact-head Actions for this source change pending; no router L4 is claimed.

---

## 2026-12-09 — Anchor failover source check to the actual function definition

- The 360655 source-check rerun failed because the first escaped-newline lookup fix used `rindex("Radius_change_server(")`, which selected the last call site inside the retry timer, not the function definition. The policy tests still passed; only the source locator was wrong.
- Narrowed the locator to the complete `Radius_change_server(rtapd *rtapd` signature. This uniquely matches the forward declaration and definition, and `rindex` now selects the implementation. The new source assertions also exercise both retransmission failover branches added in `7c9002b4...`.
- No production code changed in this checker-only correction. Exact-head 802.1x Actions for `7c9002b4...` are running; this correction's workflow is pending after commit.

---

## 2026-12-09 — Commit active RADIUS failover only after UDP peer selection succeeds

- Follow-up path review found the retransmission-time failover branch still updated `auth_server` / `mbss_auth_server[i]` before checking the new non-blocking `Radius_change_server()` result. A failed UDP peer selection could therefore leave the configured active-server pointer out of sync with the socket's still-current peer, despite the primary retry path already preserving state on failure.
- Both single-server and MULTIPLE_RADIUS retransmission failover branches now use the same success-only pointer commit policy as the primary retry timer. On failure, the prior active pointer is retained and the next retransmission timer can retry without claiming a server switch. The checker now asserts both branches gate their pointer updates on the connect result.
- Local failover state-policy sanitizer regression: PASS. Exact-head 802.1x Actions pending after commit.

---

## 2026-12-09 — Fix failover checker function locator after exact-head CI failure

- Exact `ecfb6439e7cec3ffa405fc53c2b6005c12a020a1` 802.1x Actions run `48367102846` compiled and passed every GNU89 Werror ASan/UBSan regression, including the new RADIUS failover policy test. The Python checker then failed before validating the new failover source because its function locator searched for the literal two-character sequence `\\n` rather than a source newline.
- Replaced that brittle escaped-signature lookup with `rindex("Radius_change_server(")`, which selects the final function definition rather than the forward declaration; the body parser then starts at the selected definition. This is a test-only correction; the production failover change remains unchanged.
- Local failover policy regression: PASS. Exact-head 802.1x Actions for this correction pending.

---

## 2026-12-09 — Keep RADIUS server failover non-blocking and retryable

- `Radius_change_server()` contained an unconditional retry loop around UDP `connect()` with `sleep(10)`. It is also called from `Radius_retry_primary_timer()`, an eloop callback, so a persistent connection error could block all 802.1x station processing indefinitely. The previous loop also delayed failure handling without a finite bound.
- The function now performs one UDP peer-selection attempt and returns an error immediately; the already-scheduled primary-server timer retries on its normal interval. Pending requests and retry timers are now flushed/reset only after the new peer connects successfully. The failover callback keeps the existing active-server pointer when connection fails and updates it only after success, for both MULTIPLE_RADIUS and single-server builds.
- Added a GNU89 Werror ASan/UBSan regression for the active-server commit policy plus source contracts proving no sleep/retry loop and connect-before-queue-mutation ordering. Exact-head host and XY-C1 workflows are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Make RADIUS attribute offset validation safe for unrelated pointers

- Follow-up review found the first pointer-rebase helper still computed `pointer - buffer` before it could reject an out-of-buffer pointer. That subtraction is itself undefined unless both pointers belong to the same array object, so it could not safely validate a corrupted/stale attribute pointer.
- Replaced pointer subtraction with `uintptr_t` address comparison/difference, then bounds-check against the live buffer length before converting the offset. Added an unrelated-allocation negative case so the sanitizer regression exercises the previously unsafe validation scenario. No production call flow changed.
- GNU89 Werror ASan/UBSan regression and exact-head CI rerun are pending.

---

## 2026-12-09 — Always verify RADIUS Response-Authenticator when Message-Authenticator is optional

- The Access-Reject receive path had an empty special-case branch for packets with neither EAP-Message nor Message-Authenticator. That branch skipped `Radius_msg_verify()` completely, so the RADIUS Response-Authenticator was not checked. A forged Access-Reject matching an outstanding 8-bit request identifier could be accepted without the shared-secret response authenticator.
- `Radius_msg_verify()` now treats Message-Authenticator as optional when it is absent, but still validates its exact length, uniqueness and HMAC whenever it is present. The Response-Authenticator check remains unconditional for every response. The receive handler now enforces RFC 2869's Message-Authenticator requirement exactly when EAP-Message is present and always invokes verification; the old Access-Reject verification bypass is removed.
- Added a GNU89 Werror ASan/UBSan presence-policy regression and source-contract assertions for unconditional Response-Authenticator verification. Exact-head host and XY-C1 Actions are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Align RADIUS source contract after buffer-growth hardening

- Exact 802.1x workflow run `48364416522` for source SHA `46add744c6d6ebcb3b03e5f5672637ef837c5eed` passed all six GNU89 Werror ASan/UBSan compile/runtime regressions, including the new pointer-rebase regression, then failed in the Python source checker before its completion marker.
- The failing assertions expected the previous verbose `%lu` oversized-attribute diagnostic. The production function was intentionally rewritten in `46add744...` to reject malformed input and wire-length overflow with fixed, bounded diagnostics, so the old format assertion became stale. Updated the checker to assert the new production failure paths and to scope the preserved `%lu` extra-byte diagnostic to `Radius_msg_parse()`. No production logic changed in this correction.
- The sanitizer and policy regressions were all PASS; the overall workflow remains FAIL until the corrected exact-head checker reruns. XY-C1 validation for the production-bearing source SHA remains a separate pending gate; no physical-router L4 is claimed.

---

## 2026-12-09 — Preserve RADIUS attribute pointers safely across buffer growth

- `Radius_msg_add_attr()` used `realloc()` and then subtracted the returned pointer from the old buffer pointer and applied that difference to saved attribute pointers. When `realloc()` moves storage, the old pointer and all interior pointers are invalidated; arithmetic on them is undefined. Buffer-size doubling also used signed `int` arithmetic without an explicit overflow guard.
- The code now validates the total 16-bit RADIUS wire length before allocation, captures validated per-attribute offsets while the original buffer is still alive, performs overflow-checked size_t capacity growth, and rebuilds attribute pointers from the new base after `realloc()`. On allocation failure, the original buffer and its pointers remain intact.
- Added a GNU89 Werror ASan/UBSan regression for offset bounds and pointer rebasing plus production-source ordering checks. Exact-head Actions are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-09 — Fail closed on RADIUS message finalization errors

- `Radius_msg_finish()` previously assumed that appending the Message-Authenticator attribute always succeeded. `Radius_msg_add_attr()` can fail during buffer or attribute-array allocation, leaving a NULL attribute pointer that the old code used in `attr + 1`. The old code also narrowed the packet length to the 16-bit wire field before reporting oversized packets.
- The finalizer now validates the complete packet size, including the optional 18-byte Message-Authenticator, before appending or narrowing. It returns an error on invalid state, an oversized packet, or attribute append failure. `Radius_client_send()` now frees and drops the packet instead of sending/enqueuing an unsigned or truncated message.
- Added a GNU89 Werror ASan/UBSan length-policy regression and production-source ordering checks. Local policy regression: PASS. Exact-head GitHub Actions and XY-C1 status are pending after commit; no physical-router L4 is claimed.

---

## 2026-12-10 — Require XY-C1 build for PPPoE checker changes

- `121691c8db5991f7d200eeba097d8b590bff000e` aligns the WAN teardown cleanup-only marker and adds `scripts/check_pppoe_mwan_status.py` to the firmware-checker build gate and its unit test. Editing the PPPoE-MWAN source contract now requires target MIPS validation.
- Exact-head host checks: WAN teardown `48358322025`, HTTPD security `48358322145`, workflow-size guard `48358322068`, and AI handoff contract `48358322246` all PASS. PPPoE lifecycle, WAN route and WAN teardown on the preceding test-alignment SHA `dc1c5f8f36027ad72bb45ce51ce4bfdc7f657094` passed runs `48358133080`, `48358133556`, and `48358132487`.
- Exact XY-C1 run `48358322008` detected production inputs and entered `Build XY-C1`; at checkpoint, build was IN_PROGRESS and TRX/artifact steps were pending. Do not claim L3 until all three firmware steps pass on the exact source tree.

---

## 2026-12-10 — Fix PPP credential symlink regression fixture formatting

- Exact PPPoE lifecycle run `48355543818`, WAN teardown run `48355543920`, and WAN route run `48355543731` all reached the same new test assertion. The cleanup test already confirmed the `options.wan1` symlink itself was removed; the subsequent target-content comparison failed because the fixture used a doubled backslash in the `printf` format and wrote a literal `\\n`, while the assertion expected a plain line.
- Corrected the fixture writes to use `printf '%s\\n'` consistently. This is a test-only correction; the production cleanup code is unchanged. The earlier three runs are FAIL at test level and must be rerun on the corrected exact SHA.
- Current production/test commit `503bcaada957cce6271855c9bb7c9b92b25711c2` is in the XY-C1 workflow and includes the production `mwan.sh` input. Build/TRX/artifact outcomes are still pending; do not claim L3 until those exact steps pass.

---

## 2026-12-10 — Purge PPP credential files after confirmed PPPD shutdown

- Confirmed WAN teardown stops all `pppd` processes, fences callback generations, then invokes `mwan.sh --rc-lifecycle-locked --cleanup`. Partial multi-WAN startup rollback uses the same cleanup-only mode only after every partially launched PPPD stopped successfully.
- Previously cleanup-only removed `macvlan1..255` but retained `/tmp/ppp/options.wanN` credential files in private tmpfs. Interrupted multi-WAN launches could also leave `.options.wanN.<pid>` staging files containing passwords. This unnecessarily retained PPP credentials after normal WAN shutdown and successful partial-start rollback.
- Added bounded cleanup for `options.wan0..255` and `.options.wanN.*`. It removes regular files and symlinks themselves (never follows symlinks), refuses directories/FIFOs/other non-regular objects, continues independent removals after an error, and fails closed when `/tmp/ppp` is a symlink or non-directory. Cleanup-only still performs no NVRAM reads or PPPD launches. Normal multi-WAN startup also reconciles stale credential files before replacements.
- Added lifecycle regressions for primary/high-index files, interrupted staging files, symlink target preservation, non-regular fail-closed behavior with independent removals, and normal-start stale-file reconciliation. Added XY-C1 path coverage for the PPPoE package Makefile; the shipped `mwan.sh` path was already covered. This ensures the runtime source change schedules a real target firmware build rather than host-only validation.
- Resulting commit: `THIS COMMIT`; exact-head PPPoE lifecycle, WAN route, XY-C1 MIPS build/TRX/artifact validation pending. No local checkout/toolchain was available; L1 source review only until CI completes. Physical-router L4 remains unverified.

---

## 2026-12-10 — Anchor VPN down-state contract to successful cleanup branch

- Exact WAN route run `48352705752` on `5a8124c1b88da4226454c99cbc7aed10c3d0a778` passed PPPoE-MWAN contract, detector, lifecycle and the preceding route/sanitizer checks. The final embedded WAN contract failed at ordering assertion for VPN down-callback. It selected the first `if(route_cleanup_status == 0)` in the function, which is the inner compatibility-path branch before route cleanup. The assertion intended to select the later state-clear branch after `route_status_accumulate(status, route_cleanup_status)`.
- Replaced the ambiguous token with the compact unique sequence `if(route_cleanup_status==0){route_status=vpn_client_nvram_set_temp_status(`, anchoring the tested ordering to the actual NVRAM state-clear operation after successful route cleanup. This is a checker correction; production VPN source is unchanged.
- Resulting test commit: `THIS COMMIT`; exact-head WAN route and XY workflows pending. L2 for PPPoE source still requires final host workflow PASS; L3/L4 remain outstanding.

---

## 2026-12-10 — Normalize compact VPN callback route-lease test tokens

- Exact WAN route run `48352276001` on `6f42e58f0553e3c9865bd3e3fe25de6802046334` passed the PPPoE-MWAN partial-start source contract and the complete preceding WAN route/sanitizer checks, then reached an additional stale assertion in the embedded VPN route-lease test. The workflow removes all whitespace from `ipup_vpnc_main` / `ipdown_vpnc_main` before comparing ordered tokens, but the new `_ex` token still contained a space after the comma; it therefore could not match the compact source.
- Updated both callback token expectations to the whitespace-free `vpn_client_route_lease_publish_record_ex(&route_lease,&route_lease_published)` form. The function/API assertion already checks the real `_ex` implementation and `published` outcome propagation. No production code changed.
- Exact-head rerun pending. Earlier run failure was a test string-normalization defect, not production compilation or PPPoE lifecycle failure.
- Resulting test commit: `THIS COMMIT`. L2 for PPPoE is pending; L3 for production SHA `6a1227685be0675e34fcb5ab9bd3839c82b8d314` has not yet been obtained; L4 remains not tested.

---

## 2026-12-10 — Repair stale VPN route-lease names in WAN workflow contract

- Exact WAN route-status run `48351289657` on checker commit `ef0c939dc487c5b92ea8bfa7def6d01ab17a043b` passed the PPPoE-MWAN WAN-up/WAN-down source contract and all preceding sanitizer/lifecycle steps, then failed in the workflow's embedded VPN client source contract. It searched for removed pre-publication-outcome names `vpn_client_route_lease_publish_record()` and `vpn_client_route_lease_file_publish()`; production has `vpn_client_route_lease_publish_record_ex(..., &published)` and `vpn_client_route_lease_file_publish_ex(..., published)`. Both PPP callbacks use the `_ex` path to preserve visible-publication outcome on parent-directory sync errors.
- Updated the WAN workflow contract to inspect the actual `_ex` function and both up/down call sites, retaining the assertion that the publication outcome pointer is propagated. This changes no production source.
- XY-C1 run `48351289341` on `ef0c939dc487c5b92ea8bfa7def6d01ab17a043b` completed SUCCESS at job level, but Build XY-C1, TRX verify and artifact upload were **skipped** because that checker-only commit introduced no firmware input changes. It is not L3 evidence for the PPPoE production source SHA `6a1227685be0675e34fcb5ab9bd3839c82b8d314`.
- Resulting checker commit: `THIS COMMIT`; exact-head WAN workflow rerun pending. L1 source review is complete; L2 remains pending; L3 for the new PPPoE production source and L4 hardware behavior remain NOT VERIFIED.

---

## 2026-12-10 — Fix PPPoE-MWAN rollback contract index-space mismatch

- Exact WAN route-status run `48350564877` on checker commit `7315334afe522b1ab4ce19447c60d12128d437b1` again failed only at the PPPoE-MWAN source contract. All preceding route, sanitizer, detector, and `mwan_lifecycle.sh` checks passed. The second failure was in the regression itself: it compared offsets from the outer launch-failure block with offsets relative to the extracted success branch.
- Updated the checker to compare all ordering positions in one `launch_failure` index space while separately asserting the cleanup call is inside the successful-stop branch. The production C change at `6a1227685be0675e34fcb5ab9bd3839c82b8d314` is unchanged.
- Pre-commit source-contract simulation: PASS. Resulting checker commit: `THIS COMMIT`; exact-head WAN route-status and XY-C1 workflows must rerun. Earlier failure is not a production compiler or shell-lifecycle failure.

---

## 2026-12-10 — Correct PPPoE-MWAN rollback contract branch ordering

- The exact WAN route-status run `48349625688` on production source/test SHA `6a1227685be0675e34fcb5ab9bd3839c82b8d314` completed with a checker-only failure in `check_pppoe_mwan_status.py`. The PPPoE detector regression, full multi-WAN shell lifecycle regression, all preceding GNU89/ASan/UBSan checks and earlier workflow steps passed; the new assertion incorrectly placed the stop-failure log after the success `else`.
- Corrected the source contract to require callback invalidation → PPPD stop → stop-failure log → success `else` → cleanup-only call → cleanup-failure log → original launch errno restoration. No production C change is part of this checker correction.
- Resulting commit: `THIS COMMIT`; re-run the WAN route-status workflow on this exact SHA. Other Actions still in progress at correction time are not treated as PASS. The original source commit remains the production change under validation.

---

## 2026-12-10 00:18 CST (UTC+8) — Clean partial PPPoE-MWAN interfaces after failed startup

- Base main SHA: `e7a09ac6e49d887b35ea0ae2f2990da0297f066c`; resulting commit: `THIS COMMIT`.
- Confirmed a rollback gap in `launch_wan_pppd_locked()`: if `mwan.sh` partially created macvlan devices and then failed, RC invalidated the callback identity and attempted to stop partial `pppd` instances but did not invoke the existing cleanup-only path. The next start or full WAN teardown eventually cleaned them, but an unsuccessful start could leave unused interfaces allocated.
- After `kill_services(svcs_pppd, 5, 1)` succeeds, RC now invokes `mwan.sh --rc-lifecycle-locked --cleanup` under the existing lifecycle lock. Cleanup is deliberately skipped when any PPPD stop fails, so a surviving daemon is not detached from its interface. The original launch errno is restored before returning; cleanup failure is logged without masking the primary error.
- Extended `scripts/check_pppoe_mwan_status.py` to require callback invalidation → PPPD stop → cleanup-only invocation only on the successful-stop branch → original errno restoration. Existing `mwan_lifecycle.sh` exercises cleanup-only behavior and fail-closed interface deletion. No local repository checkout was available, so the updated checker and shell regression were not run locally; exact-head WAN Actions are PENDING at authoring time.
- Validation boundary: L1 source review completed; L2 awaits exact-head host Actions; L3 target build and L4 physical-router behavior are NOT VERIFIED for this change.

---

## 2026-12-09 — Record XY-C1 L3 firmware validation PASS

- Exact XY-C1 run `48343219584` on production-source SHA `2ddd771e5baa1835d5dd9b3b085ac972992ea71c` completed SUCCESS. Job `148443171664` reports `Build XY-C1`, `Verify TRX output`, and artifact upload all PASS on that same SHA.
- Firmware artifact `XY-C1-firmware-2ddd771e5baa1835d5dd9b3b085ac972992ea71c` was published as artifact `16306400470`, 12,984,609 bytes, expiring `2026-12-16T16:10:40Z`. This closes L3 for the listed production-source SHA only; physical-router L4 remains unverified.
- Refreshed the active handoff: the XY-C1 first action is closed, exact current-head host validations are recorded, and the next source-review candidate is PPPoE-MWAN interface cleanup ownership (a risk to verify, not a confirmed defect).

---

## 2026-12-09 — Refresh active handoff after exact-SHA VPN validation

- Refreshed the live handoff at main `4e6c2be497b4184278dc0e15b80732f34285dafb`: exact current-head focused host/Actions coverage is recorded, the frozen backup SHA is confirmed unchanged, and the legacy MiniUPnP handoff is explicitly marked historical.
- Recorded OpenVPN credential publication L2 evidence (run `48344322188` on checker-only descendant `6124a09...`) and VPN lifecycle/AI handoff PASS on current main (runs `48344492578` and `48344492575`).
- XY-C1 run `48343219584` on production SHA `2ddd771e5baa1835d5dd9b3b085ac972992ea71c` remains in Build XY-C1; TRX verification and artifact upload are pending. No L3 result is claimed.

---

## 2026-12-09 — Align VPN NVRAM checker with credential publication outcome

- Exact VPN server lifecycle run `48343933113` on `bb55bfa65a1242c635aedacde51ac566094848f6` passed the route-lease, runtime-NVRAM and related GNU89/ASan/UBSan regressions, then failed only in `check_vpn_client_nvram_state.py`: its OpenVPN secret assertions still required the pre-outcome publisher and old four-argument helper call. Updated both source contracts to require the `published` outcome pointer to reach `openvpn_client_secret_publish_ex()`.
- Re-run the VPN server lifecycle workflow on the checker-fix SHA; no production C was changed in this checker-only slice.

---

## 2026-12-09 — Fix OpenVPN publication checker Python quoting

- Exact OpenVPN credential run `48343828845` on `147dcd52ca9f26f0f84ce076027f7af75c5b1bf2` passed the GNU89/ASan/UBSan regression executables but the source checker stopped at import time: the new C-call assertion had invalid Python escaping. Replaced it with single-quoted Python fragments; this is checker-only and leaves production C unchanged.
- Re-run the focused credential workflow on the new exact SHA and require the complete source contract to pass.

---

## 2026-12-09 — Align VPN down-callback checker with journal publication outcome

- Exact VPN lifecycle run `48343219476` on `2ddd771e5baa1835d5dd9b3b085ac972992ea71c` passed the route-lease and NVRAM C regressions but its source guard then found the down-callback order list still expected the removed `vpn_client_route_lease_publish_record()` wrapper. The up-callback assertions had already been updated; the analogous down-callback expectation was missed.
- Updated the down contract to require the extended publisher, the pre-rename failure gate, the visible-lease state transition, and only then route deletion. This preserves the intended retry-safe ordering and makes the workflow cover both directions.

---

## 2026-12-09 — Align OpenVPN credential publication outcome checker

- Exact OpenVPN client credential run `48343481191` on `ceedc1b3b9873c55154b8c0280ca80dc53beb241` passed all GNU89/ASan/UBSan regression executables, then exposed stale source-contract expectations that the caller itself set the publication flag and used the pre-outcome helper signature. Updated the checker to require the outcome pointer to be initialized and forwarded to the publisher, and to reject caller-side forced publication; the publisher remains the sole authority after `renameat()`.
- Re-run the focused OpenVPN credential workflow on this checker-fix SHA before closing the publication slice.

---

## 2026-12-09 — Normalize the OpenVPN credential publisher call assertion

- Exact OpenVPN credential staging run `48343219556` on `2ddd771e5baa1835d5dd9b3b085ac972992ea71c` passed the OpenVPN configuration atomic-publication regression, then stopped at `check_openvpn_client_secret.py` because the new `openvpn_client_secret_publish_ex()` invocation is formatted across two C lines. Changed the source assertion to compare whitespace-normalized function text; the production and C regression changes are unchanged.
- Re-run the credential workflow on the checker-fix SHA before treating the secret publication slice as validated.

---

## 2026-12-09 — Preserve OpenVPN credential publication state after parent-sync errors

- Found a second post-rename ambiguity in `openvpn_client_secret_publish()`: after the secret's `renameat()` made the credentials visible, a parent-directory `fsync()` error returned failure without telling `openvpn_create_client_conf()` that the target now existed. The caller therefore left `secret_published_out` at zero, so `start_openvpn_client()` skipped its existing stopped-daemon credential removal path.
- Added `openvpn_client_secret_publish_ex()` with an explicit publication outcome while preserving the old helper as a compatibility wrapper. The outcome is passed through `openvpn_create_client_secret()` into the existing rollback flag; pre-rename errors remain unpublished, while post-rename errors trigger the existing safe cleanup check.
- Added exact-call fsync fault injection proving that a parent-sync failure returns `EIO` with `published=1` and readable credentials, while a staged-file sync failure keeps `published=0`. GNU89/ASan/UBSan and source-flow checks run in the OpenVPN client credential workflow.

---

## 2026-12-09 — Align VPN runtime NVRAM checker with publication outcome contract

- Exact VPN server lifecycle run `48342455608` on `eabca385ff1f29fd13241fc84c2633ebeb485fe8` passed the new route-lease publication regressions and `check_vpn_client_route_lease.py`, then the shared NVRAM/DNS source checker failed because its up-callback order list still named the pre-`_ex` publisher.
- Updated the source contract to require the extended publisher, explicit pre-rename fail-closed gate and route application in order. This is a stale checker expectation; the runtime NVRAM fail-closed C regression itself passed.

---

## 2026-12-09 — Repair VPN route checker and rotate the rolling log

- Exact VPN lifecycle run `48341639757` on source SHA `8e7631fc52ccbbef977da6c6a70d77a984b19c57` passed both GNU89 ASan/UBSan route-lease C regressions, then failed in `scripts/check_vpn_client_route_lease.py`: the checker expected the down-route call on one line, but the production call intentionally spans two lines. Updated the assertion to locate the call and validate its following argument text; no production-source failure was reported.
- Exact AI handoff-doc run `48341639878` exposed the required log rotation at 120 dated root entries. Archived the oldest 100 complete records verbatim and in chronological order to `docs/dev-log/2026/12/part-073.md`; the root retains its newest 20 pre-existing records plus this repair entry. Archive range: **2026-12-09 — Finish bounded USB config string and source contracts** through **2026-12-09 — Validate PID-file notification and read-error gates**; 83507 UTF-8 bytes; Git blob `5208ae94a6a027038bfe6efa4864c79fe91e6627`. Pre-rotation root blob: `8a70cf7613d1177e1ed218b69d4cb8511679a1db`.
- The next exact-head VPN and handoff-doc runs must verify the checker and archive index contracts.

---

## 2026-12-09 — Keep VPN route journal and route side effects consistent after rename

- Audited the atomic VPN route-lease publisher. It could successfully `renameat()` the new journal, then fail the parent-directory `fsync()` and return an error without telling callers the file was already visible. The PPP up callback then skipped route installation while leaving a lease that a later cleanup would interpret as owned routes; the compatibility down path could similarly skip deletion after publishing its journal.
- Added an explicit `published` outcome to the config publisher and VPN route-journal writer. A pre-rename failure remains fail-closed; a post-rename sync failure reports its error but callbacks continue the matching route operation against the already-visible journal. The down callback clears its state marker only after route cleanup and lease removal succeed.
- Added injected GNU89/ASan/UBSan regressions for pre-rename vs post-rename fsync failure and source-order checks for both PPP callbacks. Exact-SHA Actions status will be recorded after the run completes.

---

## 2026-12-09 — Align QMI private-credential checker with mutable path signatures

- USB modem identity Actions on SHA `23a447d30feabfd4c3b82ab332a0aa406682421b` passed WDM/NDIS discovery and WAN-start/firewall propagation, then failed the private-credential source check because `scripts/check_uqmi_private_credentials.py` still attempted to extract `qmi_control_network_stop_locked(const char *device_path)`.
- Updated the stop-body lookup and asserted the internal start/rollback/stop helper signatures match the writable, bounded caller buffer. The QMI credentials C regression itself passed; rerun the full integration contract on this checker commit.

---

## 2026-12-09 — Refresh remaining QMI helper body signatures in WAN checker

- The QMI helper signature change also left two later body-extraction calls in `scripts/check_modem_wan_start_status.py` using the old `const char *device_path` signatures. The earlier checks were updated, but the later rollback and stop-body checks still raised “missing function body” in the exact WAN/firmware/process checks on SHA `4cc78abe01cecf253454959706197338c407afe2`.
- Updated both remaining source-body lookups to the mutable path signatures. This completes the static checker migration; exact-SHA Actions rerun pending.

---

## 2026-12-09 — Update QMI device-path workflow signatures

- The exact USB modem identity workflow on `d3e2972573dfff947b03dd7eb1536d283e2a840f` and `4cc78abe01cecf253454959706197338c407afe2` failed its source contract because three inline checks still searched for the previous `const char *device_path` QMI helper signatures. The production helpers now correctly accept the writable path buffer built and length-checked in `qmi_control_network()`.
- Updated the workflow's stop/start helper signature matches and explicitly asserted the mutable stop prototype/rollback helper path. The dedicated modem checker is now positioned after its parser helper definition. Exact-SHA workflow rerun pending.

---

## 2026-12-09 — Place QMI argv contract after the C body parser definition

- While inspecting the newly committed QMI mutable-argv checker, found its new assertions had been inserted above the local `body()` helper definition. That would raise `NameError` before any contract could execute.
- Moved the assertions below the C-aware function-body parser; production source changes from `d3e2972573dfff947b03dd7eb1536d283e2a840f` remain intact. Exact Actions validation pending.

---

## 2026-12-09 — Keep QMI device path mutable through argv launch helpers

- The successful XY-C1 firmware log for `47931638fdc0409acb52c461e00755c0234eda14` also showed `-Wdiscarded-qualifiers` at both `_eval(stop_argv)` and `_eval(release_argv)` in `qmi_control_network_stop_locked()`: its `const char *device_path` parameter was inserted into the mutable `char *argv[]` vectors.
- The actual path is constructed in a writable, bounds-checked `char device_path[64]` by `qmi_control_network()` and is only synchronously forwarded through the static start/rollback/stop helpers. Changed those private helper parameters and prototype to `char *` so the argv type is honest without casting or copying, and added a source contract for the writable path flow.
- Exact-SHA XY-C1 build and WAN source-contract validation pending.

---

## 2026-12-09 — Normalize compact IPTV marker-return assertion

- Exact process-lifecycle run `48339007473` on `2fb504c2b2bf4447cd262ff26d97501686bee4b2` passed the dedicated IPTV NVRAM snapshot/mode regression and all preceding test steps, then failed in the final integration checker because it searched for `return marker_status;` after the same checker had removed all whitespace from that function body.
- Corrected the compact-source assertion to `returnmarker_status;`. No production source changed; rerun the exact process-lifecycle workflow on the new checker commit.

---

## 2026-12-09 — Remove const-discard warnings from WAN post-hook argv

- The successful XY-C1 build log for `47931638fdc0409acb52c461e00755c0234eda14` identified `-Wdiscarded-qualifiers` at both `eval(script_postw, ...)` calls in `wan_up_internal_with_route_status()` and `wan_down_internal()`: the argv wrapper accepts mutable `char *` arguments, but the fixed script path was held as `const char *`.
- Changed each local to a mutable `char script_postw[] = SCRIPT_POST_WAN`; the path bytes and argv invocation are unchanged. Extended the WAN source integration contract to keep both declarations mutable and preserve argv-based execution.
- Exact-SHA WAN route and XY-C1 validation pending.

---

## 2026-12-09 — Keep WAN6 route argv integration assertions const-correct

- The exact WAN-route Actions run `48337916670` on `2151c2de0101d67f2419e1cbf8b678ea852ea428` reached the source checker but failed because `scripts/check_modem_wan_start_status.py` still expected casts from the native route delete context's old `const char *` fields. Commit `2151c2de0101d67f2419e1cbf8b678ea852ea428` made the fields `char *` to match eval's mutable argv ABI; the casts were correctly removed.
- Updated the cross-WAN integration checker to assert the cast-free argv expressions and reject reintroduction of cast-away-const. The dedicated `wan6-native-route-rollback` run `48337916873` already passed on that source SHA; WAN-route workflow rerun pending.

---

## 2026-12-09 — Align process-lifecycle integration with IPTV marker helper

- Exact-head process-lifecycle run `48336881752` on `32f1181ce56f32da514ff726bc84c6abdda6848c` failed only in the shared source checker: it still expected the old inline `nvram_set(..., "1")` after the checked marker publication had been factored into `iptv_proxy_msd_lite_marker_publish()`. All preceding test steps passed; this was stale test wiring, not a firmware/runtime failure.
- Replaced the obsolete inline-write assertions with checks for checked NVRAM error propagation and both APP_MSD_LITE/udpxy compile-time marker values before either configuration/daemon launch. The dedicated IPTV NVRAM checker remains complementary.
- Exact checker-fix commit and its process-lifecycle Actions result are recorded in the session handoff after validation.

---

## 2026-12-09 — Match native WAN IPv6 route argv storage to eval ABI

- The XY-C1 build reported `-Wdiscarded-qualifiers` in `wan6_native_route_delete()`: its callback context exposed the IPv6 gateway/interface as `const char *`, while the `eval()` argv macro builds a mutable `char *` vector. Both pointers are assigned from caller-owned mutable buffers and the rollback callback runs synchronously before those buffers leave scope; change the private context to `char *` and remove the casts.
- Extended the native-route source contract to prevent reintroducing casts that discard constness. Existing native route ownership and identity regressions remain unchanged.
- Parent main: `32f1181ce56f32da514ff726bc84c6abdda6848c`. Exact-SHA WAN6 host/sanitizer workflow pending.

---

## 2026-12-09 — Refresh the IPTV status endpoint marker for the active firmware variant

- The web UI chooses MSD Lite's `/stat` or udpxy's `/status` endpoint using persisted NVRAM key `msd_lite_enable`. The key is written as `1` only by APP_MSD_LITE builds and is absent from default NVRAM values; NVRAM survives firmware upgrades. After switching from an MSD Lite image to a standard udpxy image, the stale `1` could leave the status link pointing at the wrong HTTP endpoint.
- `start_udpxy_locked()` now republishes the marker from the current compile-time `APP_MSD_LITE` selection before daemon setup/launch; checked NVRAM-write failures still abort startup. Added a policy regression for both values, a production source contract, and wired the existing IPTV NVRAM regression into the process-lifecycle Actions workflow.
- Parent main: `7384efdc5e13fc30810940ad3db7f1c0e3ab4c3b`. Exact-SHA GNU89/ASan/UBSan and source-contract Actions pending.

---

## 2026-12-09 — Validate bridge teardown ownership guard

- Source fix commit `3da13bab7df0377aa5bc71a59d548577024d42f8`: `br_del_all_ifs()` now records only ports for which this invocation's `SIOCBRDELIF` succeeded. A concurrent EINVAL/already-absent reconciliation still succeeds but cannot authorize bringing down or deleting the VLAN of an interface this invocation did not detach.
- The first exact-SHA workflow attempt `48334069716` failed before job creation because the new Python source-contract lines were mis-indented in the YAML block scalar. Workflow-only repair commit `e3a248afa33ef4f0068d92973faaf09f44c5c59c` corrected the indentation.
- Exact SHA `e3a248a`, Bridge port teardown hotplug run `48334403535`: **PASS**. GNU89/`-Wall -Wextra -Werror` ASan/UBSan compile/runtime passed; source-order contract confirmed the successful-detach ownership gate precedes EINVAL reconciliation and is the only assignment to `detached[i]`.
- Exact SHA `e3a248a`, AI handoff contract `48334403672`: **PASS**. Other observed regression runs on the same SHA for HTTPD auth/security, 802.1x, MiniUPnP packet/input/descriptor safety and workflow-size guard passed.
- Main has since advanced to `47931638fdc0409acb52c461e00755c0234eda14` with unrelated IPTV source fixes; exact XY-C1 build is currently running on that new SHA (run `48334760678`). No firmware L3 claim for that new SHA yet.

---

## 2026-12-09 — Keep MSD Lite exec argument mutable for the eval ABI

- The XY-C1 cross-build reported `-Wdiscarded-qualifiers` at the MSD Lite `eval()` call: its argv macro builds a `char *` vector, but the destination path was declared `const char *`. Make the fixed destination a local mutable character array so the argument type matches the exec wrapper without casting away const; the path contents and launch behavior remain unchanged.
- Exact-SHA firmware compile validation pending.
- Parent main: `e3a248afa33ef4f0068d92973faaf09f44c5c59c`.

---

## 2026-12-09 — Repair bridge cleanup workflow indentation

- The first exact-SHA run for bridge ownership commit `3da13bab7df0377aa5bc71a59d548577024d42f8`, run `48334069716`, failed before creating a job because the inserted Python source-contract assertions were not indented inside the YAML block scalar.
- Corrected the workflow indentation and simplified its assertions: the successful-detach ownership gate must appear before the EINVAL membership reconciliation, and the detached list must have exactly one assignment.
- The implementation and C policy test were not executed by the malformed workflow attempt; the corrected exact-SHA workflow is required before claiming PASS.
- Parent main: `4882d1ec0abbf91ff372c6243dfbc6e9e1d7028d`.

---

## 2026-12-09 — Initialize IPTV fallback status for fail-safe flow analysis

- The XY-C1 build of source SHA `123d8021fd0e7016cd6e15abb6f1bf90733899db` emitted `-Wmaybe-uninitialized` for `fallback_wan_status` in `restart_iptv_locked()`. The value was assigned and read under matching `!is_ap_mode` guards, so the warning was a conservative control-flow diagnostic; initialize it to zero explicitly to make the safe default unambiguous and avoid leaving a genuine future read-before-write hidden in build noise.
- This does not change the current AP-mode or router-mode control flow; the WAN fallback is still validated before it can be selected. Exact-SHA firmware compile validation pending.
- Parent main: `3da13bab7df0377aa5bc71a59d548577024d42f8`.

---

## 2026-12-09 — Do not down ports detached by a competing bridge teardown

- `br_del_all_ifs()` snapshots the target bridge's ifindices, then attempts `SIOCBRDELIF`. When the ioctl returns `EINVAL`, it rechecks membership and rewrites the operation result to success if the port is no longer in this bridge. The old code then marked that port as `detached[]` and proceeded to lower the interface and/or remove its VLAN, despite not having detached it. A concurrent bridge reconfiguration could have moved that interface to another bridge; target-bridge absence did not establish ownership for post-detach mutation.
- The cleanup list now records only a successful detach ioctl from this invocation. An idempotent `EINVAL` + absent-membership reconciliation still returns success, but does not authorize bringing the interface down or deleting the VLAN.
- Added a policy regression for successful versus idempotent/failed detach, plus a source contract ensuring the original ioctl result is captured before the membership-race path can rewrite it.
- Parent main: `112c85f11f910e63f7f15ec19098dfcc5843ecd5`; exact GNU89/ASan/UBSan bridge teardown workflow pending.

---

## 2026-12-09 — Roll back WLAN VIF when hardware-NAT registration fails

- Found a partial-startup path in `wif_control()`: on supported MT76xx builds, `ifconfig(..., IFUP)` could succeed and `hw_nat_register=1` fail. The caller then reported startup failure before bridge membership was committed, but the VIF remained administratively up. It now attempts to bring that VIF down and preserves the registration error while reporting rollback failure separately.
- Added a policy regression for success/no-op, failed registration with successful rollback, failed rollback and missing rollback callback, plus a source-order contract in the wireless radio Actions workflow.
- Parent main: `b02b63dac79425d6f7a69bfc6eb563dad533b1bb`. Exact-SHA wireless host/sanitizer and source-contract validation pending.

---

## 2026-12-09 — Close the full-scan daemon PID-generation validation checkpoint

- ZeroTier source fix `54095fe4da2577dc0dc669e01bb4a9b81ee696ae`: exact XY-C1 run `48212107540` completed SUCCESS; Build, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-54095fe4da2577dc0dc669e01bb4a9b81ee696ae`, ID `16241572843`, 12,977,028 bytes.
- The source commit's first host run `48212107384` exposed only a fixture escape error in the test; test-only correction `971f1bb29299cb84ac5cc177a0846ed5e6a4f3a1` passed the ZeroTier host regression `48212427927` (shell syntax, bounded lifecycle runtime, RC integration and WAN-up propagation). The source file was unchanged between the production and test-correction commits.
- Thus the ZeroTier scan/revalidation source has exact-host and XY-C1 L3 evidence; physical-router L4 remains unverified. This closes the Dec 8 roadmap pending item.
- Current main parent: `d640ee5dc281a8fe475534ba2faec6cb57d7eb35`.

---

## 2026-12-09 — XY-C1 firmware validation PASS for PID-file source

- Production-bearing source SHA `5ae9cbac38f8f8990dec2df4b67dfc117cca8004`, XY-C1 run `48328579276`: workflow/job completed SUCCESS; `Build XY-C1`, `Verify TRX output` and artifact upload all PASS on the same exact SHA.
- Published artifact `XY-C1-firmware-5ae9cbac38f8f8990dec2df4b67dfc117cca8004`, artifact ID `16298421687`, 12,984,674 bytes. The artifact is available through 2026-12-16.
- Together with host process lifecycle run `48330255651` on test/checker SHA `b26a486edbfdb71a3a46de62e247147a5c96e080`, this closes the host validation and XY-C1 L3 build slice for the PID-file authority recheck. Physical-router L4 remains unverified.
- Parent main: `d2b613ce87d2947ae4afa6381b5bd535a37d94cd`.

---


## 2026-12-09 — Retry rp-l2tp self-pipe wakeups after interrupted writes

- In `rp_l2tp_signal_pipe_wakeup()`, the one-byte self-pipe write result was ignored and `PipeFull` was set unconditionally. If the write was interrupted with `EINTR`, no byte had been queued but later signals were prevented from trying to wake the event loop.
- Mark the pipe full only after the byte is written or the pipe reports `EAGAIN` (already full/readable). Leave the coalescing flag clear on `EINTR` and other failures; preserve the interrupted code's `errno`.
- Added regression cases for EAGAIN, EINTR retryability, successful writes, already-full pipe behavior and errno preservation. Host GNU89 Werror ASan/UBSan test passed.
- Source commit: `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`; exact-head Actions #48392774210 was pending at checkpoint.

---

## 2026-12-09 — Harden rp-l2tp signal dispatch and child reaping

- `dfa56d1405ed54af034cc49e386349a6de2285b1`: convert libevent async event flags from ordinary `int` to `volatile sig_atomic_t`; add isolated state-policy coverage and build/source contract.
- `b3d395130dfaf8cd2f93aec60a1a762634268207`: retry the synchronous SIGCHLD `waitpid(-1, ..., WNOHANG)` drain when interrupted, preventing a signal-interrupted reap pass from abandoning exited children. Exact wait-policy workflow #48391129648 passed.
- `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`: preserve `errno` across async signal-pipe writes. Exact signal flags workflow #48391796203 (8/8) and child reaper workflow #48391796558 (7/7) passed.

---

## 2026-12-09 — Retry iproute2 exact-child command waits

- `cmd_exec()` in `trunk/user/iproute2/iproute2-5.12.0/lib/exec.c` previously treated one interrupted blocking `waitpid(pid, ..., 0)` call as command failure, leaving the child unreaped. Route the wait through an exact-child helper that retries only `EINTR`, rejects zero/unexpected PID results, and preserves terminal errors.
- Added GNU89 Werror ASan/UBSan policy tests, a production source contract, focused workflow and XY-C1 path trigger.
- Source commit `ec52b5d7f65a3750ae3ead3381381d45a1100592`; exact wait-policy workflow #48389717101 passed.

---


## 2026-12-09 — Harden BusyBox archive transformer child waits

- `check_errors_in_children()` in `archival/libarchive/open_transformer.c` used single wait calls and returned on EINTR; the nonblocking path could inspect an unchanged status after wait returned zero.
- Replaced it with an injected `waitpid(-1, ...)` policy that retries EINTR, drains child exits, treats ECHILD as completion, stops at zero in nonblocking mode and propagates unexpected wait errors. Each status is initialized per iteration and inspected only after a child PID is returned.
- Added GNU89 Werror ASan/UBSan tests, production source checker, focused workflow and XY-C1 trigger.
- Source commit `0454d6117abd665bc83566f122c81009d1ed4a80`; workflow #48393888102 PASS (7/7).

---

## 2026-12-09 — Fix BusyBox timeout monitor EINTR handling

- `miscutils/timeout.c` ignored the return from `wait(&status)` and immediately evaluated the status word. If wait is interrupted, the wrapper could inspect a stale status and make an invalid decision before the monitor child completed.
- The parent now waits for the exact monitor PID with an injected policy, retries EINTR, validates the return PID, preserves terminal errors, and returns failure without exec if waiting fails.
- Added exact-child tests for repeated EINTR, terminal errors, zero/wrong PID and invalid arguments; corrected the test include path before validation.
- Local GNU89 Werror ASan/UBSan run PASS; exact-head workflow #48394447425 PASS (7/7).
- Source commits `96990cc536489f6a40633fad0d45dbc9fa614ad7` and `fea0ce77dac7d1af0bb6be56328906da94239029`.

---

## 2026-12-09 — Retry interrupted iproute2 daemon child reaping

- `ifstat`, `nstat` and `rtacct` previously decremented their child counters only while a single nonblocking waitpid call returned a child PID. EINTR could leave stale child counts in long-running daemon loops.
- Extended the shared exact-child policy with `iproute2_reap_children()`: retry EINTR, decrement per reaped PID, stop on zero, reconcile the count to zero on ECHILD and preserve the count on other errors. The source checker and regression now cover all three daemon callers.
- Follow-up `112799654fd89ede2ea1e01160de3768bb2ab357` places helper includes after normal headers and removes obsolete status locals.
- Exact-head iproute2 workflow #48394903683 PASS (7/7); XY-C1, inventory and NVRAM checks were still running at handoff.

---


## 2026-12-09 — Defer BusyBox inetd SIGCHLD work to its event loop

- `reap_child()` was installed directly as a SIGCHLD handler but traversed and modified the service table, updated fd sets, logged via BusyBox diagnostics, and called the wait helper. These operations are not async-signal-safe and can race with service configuration changes.
- The handler now only records a coalesced `volatile sig_atomic_t` flag. The main loop takes it with managed signals blocked and runs the reaper in normal process context.
- The reaper uses nonblocking waitpid, retries EINTR, drains all exited children, stops on zero/ECHILD and propagates unexpected errors. Added standalone injected-wait tests and source-contract workflow.
- Source commit `bbbe4fc5dadde5252250873a90d1fb4dd8124345`; exact-head result: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success.

---

## 2026-12-09 — Defer all BusyBox inetd signal work to normal context

- SIGHUP previously performed configuration reload work in signal context; SIGALRM retried network setup directly; SIGTERM/SIGINT called full cleanup directly. These handlers may allocate, manipulate sockets/service state, log, or close resources and therefore must not run in asynchronous signal context.
- All managed handlers now only set `sig_atomic_t` flags (and capture the shutdown signal). The event loop blocks SIGCHLD, SIGHUP, SIGALRM, SIGTERM and SIGINT while snapshotting/clearing pending flags, restores the prior mask, then performs shutdown/reload/network retry/reaping on its normal path.
- Extended independent-flag tests and source contract to reject unsafe calls from all signal handlers.
- Source commit `see current main history`; exact-head result: no exact-head push run returned at checkpoint.

---

## 2026-12-09 — Harden PoPToP child waits

- The manager SIGCHLD reaper now retries EINTR and reports unexpected wait errors; the control process waits for its exact PPP child rather than ignoring a one-shot waitpid return.
- Added shared injected wait policy, five regression cases, production source contract and GNU89 Werror ASan/UBSan runner/workflow integration.
- Source commit `79172f21959d722d41a609500cb67c1fbbc258e0`; checker follow-ups `6be45a5489b3ae72017fef7184eae85ded9ef908` and `2c09c30d50d61ec72a63aba128a548da94e17964`. Exact source/checker workflow results: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success; XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.

---


## 2026-12-09 — Defer BusyBox inetd SIGCHLD processing

- The previous SIGCHLD handler called wait helpers, traversed the service list, mutated wait-service state/fd sets and emitted diagnostics. Those operations are not async-signal-safe and could race with configuration updates.
- Handler now records only a coalesced sig_atomic_t flag. Main event loop takes it with SIGCHLD blocked, then reaps ready children in normal context; EINTR is retried, zero/ECHILD stops the drain, and other errors propagate.
- Added injected wait/callback tests, source checker and focused workflow.
- Commit `bbbe4fc5dadde5252250873a90d1fb4dd8124345`; exact result: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success.

---

## 2026-12-09 — Defer all managed BusyBox inetd signals

- SIGHUP reload, SIGALRM network retry and SIGTERM/SIGINT cleanup were also performed from signal context. Replaced these handlers with sig_atomic_t event recording and moved all work to the normal event loop.
- Pending flags are snapshotted while all five managed signals are blocked, avoiding a lost-event window. Independent-flag tests and checker assertions cover the normal-context dispatch.
- Commit `see current main`; exact result: no exact-SHA push run returned.
- Corrected the source checker to delimit only the SIGCHLD handler, rather than including adjacent normal-context callback/reaper functions: `c1abf76ba7768509791858aad7bbfbfe0198eaf0`; exact result: HTTPD Authentication and Security Regression #48399147359: success; BusyBox inetd deferred SIGCHLD regression #48399147403: failure.

---

## 2026-12-09 — Repair PoPToP child reaping/waiting

- Manager SIGCHLD reaper retries EINTR and reports unexpected errors; control child waits for its exact PPP child PID and validates the wait result.
- Added shared wait policy, injected tests and source/workflow checks.
- Source commit `79172f21959d722d41a609500cb67c1fbbc258e0`; checker corrections `6be45a5489b3ae72017fef7184eae85ded9ef908`, `2c09c30d50d61ec72a63aba128a548da94e17964`. Exact workflow results: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success; XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.

---


## 2026-12-09 — Tighten BusyBox inetd signal source contract

- The SIGCHLD checker now delimits the handler by the following `request_network_setup` declaration, avoiding an escape-sensitive newline split and ensuring the contract examines only signal-handler code.
- Current exact-head commit `2b9e093de424cde2b591ad62951743ce6039c550` (`test(busybox): delimit inetd SIGCHLD handler explicitly`) has Actions: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.
- Previous checker correction `2b9e093de424cde2b591ad62951743ce6039c550`: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.

---

