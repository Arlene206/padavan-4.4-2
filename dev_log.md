## 2026-12-03 — Make the handoff checkpoint's context boundary explicit

- Parent main SHA: 92662b0dd139ac7bff79f753f574096cd08c1707.
- AI handoff docs #47147136873 failed at the exact-case requirement for the phrase `Before context exhaustion`. The checkpoint rule was present semantically but used lowercase wording; adjusted it to the exact required phrase without changing the rule.
- USB storage #47147136869 was still running through Transmission/Aria syntax checks; the new SCUT/MentoHUST shell-owned stop assertion had not yet been reached at the last poll. XY-C1 #47147136954 was building the current source tree.
- This is a continuity wording correction only. Exact-head AI/docs and storage Actions remain pending; L3 remains pending until XY-C1 Build/TRX/artifact completes; L4 is unverified.

---

## 2026-12-03 — Align handoff checkpoint and storage stop contracts with shell ownership

- Parent main SHA: b2c8cc0b0fa85d1ce85960068c6f3cb9c0c0a6b4.
- Exact LLTD workflow #47146224877 on b2c8: SUCCESS; GNU89/ASan/UBSan cross-process lock regression and source checker passed.
- Exact PID 1 queue workflow #47146224911 on b2c8: SUCCESS; internal restart_lltd_unlocked contract and public restart_lltd dispatch both passed.
- Process inventory/integration #47146224916 on b2c8 was IN_PROGRESS at last check; XY-C1 #47145547085 on product-source SHA 373cd was still building.
- AI handoff docs #47146224832 failed because the replacement handoff omitted the exact mandatory end-of-session accuracy checkpoint phrase. This update restores that phrase and the required handoff sections.
- USB storage #47145546839 on 373cd failed only because its old contract expected C-owned optional_daemon_stop_status() for SCUTClient, which now delegates to the locked scutclient.sh script. The revised checker follows the C-to-shell path and asserts identity-bound pl_stop_named, stop-status propagation and lock coverage. Storage workflow path filters now include both shell scripts.
- This slice changes regression/documentation contracts only; no firmware product source. No local full checkout/build is available; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Correct LLTD and PID1 regression assertions after lifecycle lock split

- Parent main SHA: 373cd143ac63dda17e187abb1d7cbb81b23ca7ea.
- Exact LLTD workflow #47145546897: C GNU89/ASan/UBSan lock regression passed; source checker failed only because it searched for LLTD_LIFECYCLE_LOCK_FILE in the C test instead of the header (the header check already existed). Removed that misplaced test marker.
- Exact PID1 queue workflow #47145546984 failed at its inline restart body loop: after the lock split, stop_status belongs to restart_lltd_unlocked(), not public restart_lltd(). Added an explicit internal-worker case while retaining public notification dispatch through restart_lltd().
- These are test-contract fixes only; no production code changed. Exact-head LLTD, PID1, Process, XY-C1 and AI docs workflows must be checked again. L4 remains unverified.

---

## 2026-12-03 — Serialize LLTD RC lifecycle transactions

- Added a dedicated LLTD transaction lock, separate from lld2d's per-interface PID-publication lock. Public start/stop/restart serialize preserved readiness, identity and rollback logic; restart holds one lock across private stop/start.
- Added GNU89 ASan/UBSan lock regressions, source checker/workflow and Process/XY-C1 path filters. Corrected Process checker failures on a3ce by scoping ttyd ordering to its restart arm.
- Process #47143714343 FAILED on parent a3ce due the ttyd checker false positive; AI docs #47143714487 PASS. Prior XY-C1 #47139794929 passed Build/TRX/artifact only for pre-LLTD source 240a. Exact-head validation remains required; no local or hardware build claimed.

---

## 2026-12-03 — Scope shell restart-order assertion to the restart arm

- Parent main SHA: be87ff3471a819b3c54e3633b19216d9dc388116.
- Process workflow #47142572474 reached the shared RC integration checker after all prior process regressions, including the MentoHUST lock-root fixture, passed. It then failed in the SCUT/MentoHUST restart source contract: the assertion searched for func_stop/func_start in the entire case statement, so it incorrectly compared the earlier standalone stop arm against the later start text.
- Narrowed the order assertion to the restart arm itself and retained the fail-closed `if func_stop; then func_start` gate. This changes only the static test contract, not runtime scripts.
- AI handoff documentation #47142572245 passed on exact parent be87ff3471a819b3c54e3633b19216d9dc388116. PID 1 notification queue #47142135623 passed on a43d5c. Exact-head Process and file-size Actions are required for this correction. XY-C1 production-source baseline 240aebb... has Build/TRX/artifact PASS; L4 remains unverified.

---

## 2026-12-03 — Isolate MentoHUST lifecycle test lock root from runner /tmp

- Parent main SHA: a43d5c2724ef3329b980bd3f5070ad85670561b8.
- Exact Process workflow #47141882824 on parent bcad54d3d42c1627f3ec54f661353d13b585da79 passed the previously failing SCUT helper-name contract and advanced to check_mentohust(). It then failed because the MentoHUST harness invoked the real pl_lifecycle_lock_acquire helper without setting PL_LIFECYCLE_LOCK_ROOT; the helper correctly rejected GitHub runner's root-owned system /tmp for this unprivileged process.
- The MentoHUST fixture now points its lock root at its own already-created mode-0700 TemporaryDirectory, matching the SCUT fixture. Production lock validation, flock and inode checks remain enabled; no security check is bypassed.
- PID 1 notification queue #47142135623 passed on a43d5c2724ef3329b980bd3f5070ad85670561b8. XY-C1 firmware validation #47139794929 completed SUCCESS on product-source SHA 240aebb954b257448c77575f97f8c26c9d4634eb, including Build, TRX verification and artifact upload. This Process fixture correction still requires exact-head Actions. No local full checkout/build; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align PID 1 notification checker with locked shell lifecycle ownership

- Parent main SHA: `bcad54d3d42c1627f3ec54f661353d13b585da79`.
- PID 1 notification queue workflow #47139794538 on ancestor `240aebb954b257448c77575f97f8c26c9d4634eb` failed at the stale assertion that `restart_ttyd()` must stop in C, inspect `stop_status`, then call the C start helper. The same inline checker retained the former C-side optional-daemon stop/start expectations for SCUTClient and MentoHUST.
- Updated the inline checker to validate ttyd's checked mode read and delegation to `ttyd.sh restart`, and SCUT/MentoHUST's checked mode reads plus per-daemon shell-script start/stop/restart delegation. The C-owned vlmcsd and iperf3 contracts remain unchanged.
- No product source changed; the exact-head Process checker helper-name correction is present on this parent and its Process workflow #47141882824 was IN_PROGRESS at the time of this handoff. This PID 1 workflow change must trigger a fresh exact-head run. No local full checkout/build is available; L3/L4 remain unverified.

---

## 2026-12-03 — Correct SCUT/MentoHUST helper-name assertion in optional-app checker

- Parent main SHA: `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc`.
- Exact Process run #47141340777 failed after the SCUT/MentoHUST/ttyd shell regressions all passed. The new C delegation contract assembled the helper name as `scutclient_with_mode` / `mentohust_with_mode`, while the actual private C functions are named `start_scutclient_with_mode` / `start_mentohust_with_mode`. This was a checker typo, not a production failure.
- Corrected the assertion to include the `start_` prefix. The prior 240a architecture change and the already-validated shell lifecycle behavior are unchanged.
- AI handoff documentation #47141341131 SUCCESS on exact `73e40ed9e7ac1f7fbf777f2a7d61eb20422ff9cc`; Process inventory/lifecycle #47141340777 FAILURE on that exact SHA at the above assertion. The current XY-C1 firmware run #47139794929 is still IN_PROGRESS on the earlier firmware source SHA `240aebb954b257448c77575f97f8c26c9d4634eb`; it has not validated this checker-only update.
- No firmware source changed. The new exact-head Process run is required; no local full-checkout test is claimed. L4 remains NOT VERIFIED.

---

## 2026-12-03 — Align optional-app RC checker with script-owned lifecycle transactions

- Parent main SHA: `240aebb954b257448c77575f97f8c26c9d4634eb`.
- Exact Process run #47139794710 on this SHA failed in `check_optional_app_start_status.py::check_rc_optional_daemon_enable_reads`. The first stale assertion still required `optional_daemon_presence()` in the C startup body for ttyd. Commit `240aebb954b257448c77575f97f8c26c9d4634eb` deliberately moved ttyd's inventory/readiness/rollback into `ttyd.sh` under its process lifecycle lock, and likewise moved SCUT/MentoHUST stop/start/restart into their locked scripts. The same checker also still asserted the former C stop-then-start restart implementation for those two clients.
- Updated the checker to require the RC C wrappers to preserve checked enable reads and delegate start/stop/restart to their corresponding scripts, while the shell integration checker continues to assert real lifecycle lock acquisition/release, bounded readiness, targeted rollback, restart ordering and daemon FD closure. Kept the direct C postcondition/rollback assertions for `skipdbv2` and the separate LLTD/RStats contracts.
- No firmware production source changed in this slice. The Process inventory workflow #47139794816 on parent `240aebb954b257448c77575f97f8c26c9d4634eb` was SUCCESS; Crond #47139794418 and Logger #47139794854 were SUCCESS; Process integration #47139794710 failed only at the stale checker assertion described above. XY-C1 #47139794929 was IN_PROGRESS on the parent at Build XY-C1; exact TRX/artifact status remained pending. This checker repair still requires exact-head Process and AI-doc validation.
- No local full checkout was available. This update does not claim local execution; L3 remains pending and L4 NOT VERIFIED.

---

## 2026-12-03 — Isolate SCUT optional-start checker lock files from runner /tmp ownership

- Parent main SHA: `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9`.
- The auth-client checked-NVRAM shell regression was made independent of lock behavior by `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9`, and the exact Process workflow on that head advanced farther. It then failed in `scripts/check_optional_app_start_status.py::check_scutclient`: the test deliberately sources the real lifecycle helper, whose default lock root `/tmp` must be owned by the current effective UID. GitHub's unprivileged runner uses root-owned `/tmp`, so SCUT exited 1 at lock acquisition before the mocked launcher could return status 29.
- The SCUT checker now sets `PL_LIFECYCLE_LOCK_ROOT` to its already-created private `TemporaryDirectory` for this test case. The real flock/inode/ownership implementation remains exercised; only its configured test path moves away from system `/tmp`. No production behavior or security validation was weakened.
- Exact Process workflow #47138892318 on `dcdd57c45bcb3dc573f1e9fe8c6c1eb970ffc1a9` failed at this fixture-only environment mismatch after the checked-NVRAM shell regression passed. The separate process inventory workflow #47138892378 on the same SHA completed SUCCESS. Exact-head Process and AI-doc runs after this correction are required. XY-C1 #47138283898 on production-source SHA `231af0a2a15a5e0498309210b5046f80dac94b28` remained IN_PROGRESS at its Build XY-C1 step; TRX/artifact steps had not started.
- This is a CI checker fixture fix only; the crond production fix and its exact Crond workflow #47138283648 PASS remain unchanged. No local full checkout is available; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Fail closed when crond cannot apply the configured timezone

- Parent main SHA: `0993132eec86fa6b0e68423b71c82c24620f0540`.
- `start_crond_unlocked()` called checked `setenv_tz()` as a discarded expression. That helper can return a positive error when the checked NVRAM read, TZ value validation or process-environment update fails. The scheduler could still launch with an inherited/default timezone while RC reported successful startup, allowing cron jobs to run at unintended local times.
- Crond startup now normalizes and checks the timezone result before `_eval()`. A setup failure preserves the positive errno, logs the refusal and returns without launching the scheduler; a missing NVRAM key retains the helper's existing successful empty-TZ compatibility behavior.
- Added GNU89 policy regressions for success, multiple positive errno values and unexpected negative status normalization, plus a source-order contract proving the timezone gate precedes launcher execution. Changed only `services.c`, the crond policy/test, the dedicated crond source checker, and this handoff record.
- Parent validation: Process lifecycle #47135931427 SUCCESS on `e0ee55b22de101aa47ce3667cb32e30bac0264e1`; AI handoff docs #47136466266 SUCCESS on `832ed68c914b8bbd4c6636e388b1eca7325688ad`; XY-C1 #47134312450 SUCCESS on firmware source-equivalent SHA `b6c72eae272304c8d2109bdba7abcfccc47d83e8` (Build, TRX verification and artifact upload passed). This slice changes production `services.c`, so exact-head crond, Process, AI-doc and XY-C1 results remain required.
- No local full checkout was available; host compilation, sanitizer tests and source contracts must be confirmed by Actions. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-03 — Restore mandatory handoff checkpoint contract after validator failure

- Parent main SHA: `e0ee55b22de101aa47ce3667cb32e30bac0264e1`.
- AI handoff docs #47135931057 failed on this SHA with one reported contract failure: `SESSION_HANDOFF.md` did not contain the mandatory checkpoint heading and the exact statement that the checkpoint is mandatory while document edits are conditional. The prior rewrite had also replaced validator-required current-state, active-task and verification-boundary headings with different labels. Restored the mandatory end-of-session accuracy checkpoint and canonical sections while preserving the true live main base, frozen backup SHA, active CI IDs and first next action.
- Process lifecycle #47135931427 on this parent was IN_PROGRESS at last poll. Its RStats checker update now targets `start_rstats_unlocked()` and asserts public start/stop/restart lock delegation; that source/test result remains pending.
- This is a documentation-validator repair, not a production-source change. The exact AI handoff docs rerun on the resulting SHA must pass; L3 firmware and L4 hardware remain NOT VERIFIED.

---

## 2026-12-03 — Align RStats integration contract with locked startup implementation

- Parent main SHA: `af8e7418faad541f798cfa0bd2945281e8bcd17e`.
- Process lifecycle run #47135051199 on `945817bfbc4c94d42d54eaa856600bc83d2267f3` completed FAILURE in `check_process_lifecycle_integration.py` at the optional-daemon contract: it attempted to locate checked `rstats_enable` and PID/readiness logic inside public `start_rstats()`. The RStats serialization change keeps these operations in `start_rstats_unlocked()`; the public start/stop/restart wrappers acquire the process-associated lock and delegate to their lock-held implementations.
- Updated the optional-start contract to inspect `start_rstats_unlocked()` and added explicit checks that all three public RStats operations acquire the lifecycle lock, delegate to their corresponding unlocked helper, and finish/release the lock. The prior logger-stop contract correction remains in the same checker.
- Process lifecycle run #47135465389 on parent `af8e7418faad541f798cfa0bd2945281e8bcd17e` was IN_PROGRESS when prepared and still contains this stale assertion; its result must be checked, but it cannot validate this update. No production source changed.
- The process workflow executes this checker and its push/PR path filters include it. Exact-head Process lifecycle Actions on this commit are the required L2 evidence. Target firmware L3 and physical hardware L4 remain NOT VERIFIED.

---

## 2026-12-03 — Check serialized syslogd/klogd stop wrappers in process integration

- Parent main SHA: `945817bfbc4c94d42d54eaa856600bc83d2267f3`.
- After the preceding mainline correction moved klogd and syslogd startup assertions onto their lock-held `*_unlocked()` implementations, review of the remaining process integration checker found the same stale assumption for single-daemon stop wrappers: it required public `stop_syslogd()` and `stop_klogd()` to contain `kill_services()` directly. The production entry points now acquire the shared logger lock, delegate to target-specific unlocked helpers, and release the lock while preserving the stop result.
- Updated the integration contract to validate lock acquisition, delegation and lock completion in each public wrapper, then verify the corresponding unlocked function targets only its named daemon and propagates `kill_services()` status.
- Parent exact-head Process lifecycle run #47135051199 was IN_PROGRESS when this change was prepared; its result must be checked but cannot validate this new checker change. Logger workflow #47134312416 and AI handoff documentation #47134312323 passed on ancestor `b6c72eae272304c8d2109bdba7abcfccc47d83e8`. No production code changed in this slice.
- Local full-checkout execution was unavailable. The updated Process lifecycle workflow on this exact commit is the required L2 validation; target firmware L3 and hardware L4 remain NOT VERIFIED.

---

## 2026-12-03 — Align lifecycle contracts with serialized RStats entry points

- Parent main SHA: 2835cb06b42e7507bb677e00e2e1dee28c3d0b6d.
- RStats was moved behind public cross-process lifecycle-lock wrappers: `start_rstats()` now acquires the lock and delegates to `start_rstats_unlocked()`; restart similarly delegates to `restart_rstats_unlocked()`. Its focused stability workflow initially failed on the stale test expectation and was corrected in 2835cb06b42e7507bb677e00e2e1dee28c3d0b6d.
- The exact 6f577f27 run still exposed two dependent stale contracts: the optional-daemon checker searched the public start wrapper for the NVRAM/PID identity checks, and the PID1 queue checker searched the public restart wrapper for the internal stop status. Both checks now target the lock-held implementation; lifecycle-lock semantics remain tested by the RStats-specific workflow.
- Exact-head reruns are pending. No production source changed in this contract-only slice.

---

## 2026-12-03 — Assert telnetd readiness timeout rollback in cross-service contract

- Parent main SHA: 994cf29f79ca1b2529df2a7981f043d70fe1729c.
- Process-lifecycle run #47128199482 reached scripts/check_optional_app_start_status.py after its compiled tests and SSH firewall checker; it failed on an obsolete telnetd direct-return expectation. Commit 994cf29 aligned the success-gate assertion.
- This follow-up also requires the explicit ETIMEDOUT call to telnetd_start_failure_recover() and rejects the obsolete ABSENT-only exit, covering the previously unasserted timeout rollback branch.
- Exact process-lifecycle rerun pending; no production source changed.

---

## 2026-12-03 — Align PID 1 queue contract with SSHD timeout rollback

- Parent main SHA: 47688d5f47d7caef113e9b9a048ffa30439a2159.
- The PID 1 notification queue workflow on 47688d5f47d7caef113e9b9a048ffa30439a2159 passed its compiled notification and SSHD policy regressions, then failed in its inline cross-component source contract: it still required the old direct ABSENT-only SSHD timeout return after `start_sshd_with_mode()` had been hardened to invoke `sshd_start_failure_recover()`.
- Updated that single stale expectation to require the targeted rollback call after `ETIMEDOUT` and to reject the removed direct ABSENT return. The separate process-lifecycle SSH firewall checker was already aligned on 47688; its exact-head run is still in progress.
- No production source changed in this slice. Exact-head queue workflow rerun pending.

---

## 2026-12-03 — Align PID 1 and SSHD lifecycle contracts with current rollback flow

- Parent main SHA: 04ea5926a2eb5bdba37674f54eba081e338e164e.
- Current-main PID 1 notification queue run #47127298888 passed its compiled C regressions, then failed because the inline checker found the first modem-rule restart gate instead of the later modem-type restart gate. The lookup now starts after the modem-type cache publication.
- Process lifecycle run #47127297112 passed the PPPoE relay, generic process-presence, detached-daemon and SSH firewall policy tests, then failed because check_sshd_firewall_status.py still expected the old ABSENT-only timeout return. The current production code correctly routes readiness timeout into targeted stop/rescan recovery; the checker now asserts that recovery and its ETIMEDOUT ordering.
- A separate HTTPD auth/security run #47127297645 had failed on a stale recovery-helper name; concurrent commit 04ea5926a2eb5bdba37674f54eba081e338e164e corrected the contract, and exact HTTPD security run #47127760440 passed.
- These are regression-contract corrections only; no production behavior changed in this commit. Exact-head reruns are pending.

---

## 2026-12-03 — Reconcile detached HTTPD after launcher failure

- Parent main SHA: 326551a937ab53a5ec321c123245a013536eacb7.
- `start_httpd_locked()` returned immediately when the `_eval()` launcher failed. HTTPD may have forked its detached listener before the launcher reports an error, so this bypassed the existing stop/rescan/publication path and could leave an active listener with stale `httpd_started` state.
- Generalized the startup failure recovery helper name and routed launcher errors through it. The same rollback already covers initial/retry waits and uncertain post-launch inventory; it sends a targeted stop, rescans the listener and keeps published state conservative if absence cannot be confirmed.
- Extended the existing HTTPD lifecycle workflow source contract to enforce launcher-failure recovery ordering; the existing GNU89 ASan/UBSan policy test remains part of that workflow. Exact-head results pending; no router runtime result claimed.

---

## 2026-12-03 — Roll back SSH daemon when detached startup misses readiness

- Parent main SHA: 4d0b5bfa75c84af89f35f392b5525722d9288160.
- `start_sshd_with_mode()` performed four detached-child probes and returned the failed ABSENT postcondition directly on timeout. Launcher, wait, and unknown-inventory errors already use `sshd_start_failure_recover()`; the timeout path alone skipped targeted stop and fresh identity scan, leaving a race for a late detached child.
- Timeout now uses the same rollback path, preserving `ETIMEDOUT` while stopping the selected SSH daemon and recording whether a fresh inventory confirms absence.
- Added an SSHD source contract and a focused GNU89 ASan/UBSan workflow reusing the existing SSH daemon policy regression. Exact-head results pending; no SSH runtime or router result claimed.

---

## 2026-12-03 — Roll back telnetd when detached startup misses its readiness window

- Parent main SHA: e036c64d76f33d4160f5dfbbeef9c9dcd132594e.
- The telnetd startup loop performed its final ABSENT process scan and, on timeout, returned the failed postcondition directly. Unlike launcher, wait, and inventory failures, this path skipped `telnetd_start_failure_recover()`; a detached listener appearing just after the last scan could survive while the caller was told startup failed.
- Routed readiness timeout through the same targeted stop and fresh process-inventory reconciliation as the other startup failures. The helper preserves the primary `ETIMEDOUT` result while separately logging whether rollback confirmed absence.
- Extended the existing telnetd source contract to enforce the timeout rollback call and ordering. The existing GNU89 ASan/UBSan lifecycle-lock test and checker workflow provide exact-head validation; no router runtime result claimed.

---

## 2026-12-03 — Keep PID 1 emergency shutdown grace interval intact across SIGCHLD

- Parent main SHA: 67bf4c757f509649a20b5eede089014fa42b1dcf.
- `handle_sig_fatal()` reset all PID 1 handlers except the SIGCHLD reaper, then sent SIGTERM to remaining processes and called `sleep(1)`. Each child exit could run the retained reaper and interrupt that sleep; because its remainder was ignored, a busy shutdown could reach `sync()` and reboot before children received the intended one-second grace period.
- Added a terminal emergency-shutdown sequence that blocks catchable signals before sending SIGTERM, then uses the shared bounded EINTR-safe one-second wait before syncing/rebooting. All three stages are attempted and the first failure is logged without skipping later shutdown steps.
- Added ordered callback regression cases and a focused GNU89 ASan/UBSan + source-contract workflow. Exact-head Actions pending at commit creation; no device reboot/runtime result claimed.

---

## 2026-12-03 — Restore required handoff section heading after validator failure

- Parent main SHA: e117d9268d192ee13d0cbbf0e42816dd4e66e3ff.
- AI handoff documentation run #47124852991 failed on this SHA because the active section was titled `## Active work and CI`, while `scripts/check_ai_handoff_docs.py` explicitly requires `## Active task`. Restored the canonical heading without changing the substantive status records.
- Exact LAN bridge settle-wait workflow #47124853176 passed all three validation steps (GNU89 ASan/UBSan bridge policy, shared wait policy, and Python source-order contract) plus checkout cleanup on e117d9268d192ee13d0cbbf0e42816dd4e66e3ff.
- Exact-head documentation rerun is pending; no L3 firmware or physical hardware result is claimed.

---

## 2026-12-03 — Preserve LAN bridge wireless settle intervals across handled signals

- Parent main SHA: 417a4d8764dcf72b5e3a5730a0380c2e363e2e87.
- `init_bridge()` used `sleep(1)` after launching AP/WDS/APCLI interfaces and two `usleep(500000)` waits before restoring station-mode radio interfaces. PID 1 signal delivery can interrupt these calls; the return values were ignored, so bridge bring-up or radio reconfiguration could run before the hardware settle interval completed.
- Routed the one-second and both 500 ms waits through the shared bounded `service_wait_seconds()` / `service_wait_microseconds()` policy, which retries the exact unslept remainder and bounds repeated EINTR. A failed wait is converted to a positive errno/EIO, recorded in the existing bridge failure aggregate, and prevents the timing-dependent bridge-up or per-band restoration operation.
- Added bridge wait status-policy regressions and a focused ASan/UBSan workflow with a source-order contract. Exact-head Actions pending at commit creation; no MIPS build or hardware result claimed.

---

## 2026-12-03 — Bound WAN link-down probe delay during shutdown

- Parent main SHA: b71e64869a805a92a93ac6e4705235a4eab7455d.
- The no-Ethernet-link branch in `poll_gateway()` used raw `sleep(2)`, unlike the surrounding monitor backoffs which use `detect_wan_wait()` and re-check the sticky SIGTERM stop flag in one-second slices. SIGTERM arriving just before that raw sleep could leave the monitor asleep for the full two seconds.
- Replaced it with `detect_wan_wait(2)`; the existing WAN ARP workflow now asserts the retry branch uses the shutdown-aware helper and contains no raw two-second sleep.
- Exact-head Actions pending at commit creation; no full firmware or router runtime result claimed.

---

## 2026-12-03 — Preserve USB ZeroCD settle intervals across EINTR

- Parent main SHA: ab5722b6bceeb519c3bc044dedb54f829f4051a2.
- `mdev_sg_main()` and `mdev_sr_main()` used raw one-second sleeps around SCSI-generic module readiness and CD-eject cleanup. A handled signal could return early and race the module-presence probe or unload attempt. Both use the shared bounded `service_wait_seconds()` helper now.
- SG reports a bounded wait failure before making the module-readiness decision. CD handling still attempts the safe module unload even when the settle wait fails, then reports the overall hotplug action as failed.
- Extended the existing storage hotplug source contract to assert both call orders and fail paths; the workflow already watches `hotplug_usb.c` and the shared wait policy/test.
- Exact-head Actions pending at commit creation; no full firmware or physical-device result claimed.

---

## 2026-12-03 — Accept wrapped Optware stop-error calls in storage source contract

- Parent main SHA: 9e1ae76a2b49575019a0036800cf5f251a6ff576.
- USB storage hotplug run #47122925306 on b79fed324be7c77778de54d06d7dcf3ed25ba007 completed all preceding regression steps, then failed in the Python source-contract step with `ValueError: substring not found`. The checker assumed the production `rwfs_optware_record_stop_error()` call was on one line, while the valid C call is wrapped across lines.
- Adjusted the contract to locate the call and its error argument independently, preserving the order/failure assertions without constraining C formatting. No production source change and no passing exact-head storage result is claimed yet.

---

## 2026-12-03 — Match GPIO startup-wait checker to C declaration layout

- Parent main SHA: b79fed324be7c77778de54d06d7dcf3ed25ba007.
- GPIO lifecycle run #47117756760 on d0c29496e117f32a062a16d7a24c413b2c6e2376 passed all four GNU89 ASan/UBSan C regressions, then failed in the Python source contract because it expected the startup-wait helper's return type and name on one line. The actual C definition correctly places them on separate lines.
- Corrected only the checker locator to search for the function name independent of storage-class/whitespace formatting, matching the preceding callback-contract correction. No production behavior or behavioral assertion was weakened.
- Main also contains the Optware worker-stop bounded-wait changes and follow-up brace/checker corrections; their latest exact-head storage Actions remain pending/in progress. This GPIO correction requires its own exact-head validation.

---

## 2026-12-03 — Correct Optware lifecycle checker escape sequences

- Parent main SHA: 35501ff9997d8768a1513a67cea44a96d4d61fc6.
- The source-contract assertion introduced for the retry-block scope contained doubled Python escape sequences, which would compare literal backslashes instead of the intended newline and indentation. Corrected the assertion so it checks the actual C block layout.
- Exact-head storage workflow was still queued/in progress during this correction; no passing result is claimed for the preceding SHA.

---

## 2026-12-03 — Keep Optware retry wait scoped to bounded reap loop

- Parent main SHA: 52f4d8aaab81ec61ea61ea8650f08c6741a01106.
- Exact diff review caught a missing opening brace around the newly converted post-SIGKILL retry wait. Restored the intended `if (attempt < 2) { ... }` scope and strengthened the workflow source contract to require that scope explicitly.
- This follow-up is a syntax/control-flow correction to the EINTR-safe Optware shutdown change; no build or Actions result is claimed before the corrected exact SHA is checked.

---

## 2026-12-03 — Preserve Optware worker stop waits across EINTR

- Parent main SHA: caf289ef3fdb3af8bb65e6702ca1b8222f3b2cde.
- The RWFS Optware startup worker's graceful-stop interval and post-SIGKILL reap polling used raw `sleep(1)`; a handled signal could shorten either wait, causing premature SIGKILL or an early timeout decision. Both waits now use the shared bounded `service_wait_seconds()` policy, preserving the unslept remainder across EINTR.
- Wait failures are retained as the first stop error; the existing worker/group presence checks and fail-closed storage-persistence gate remain authoritative.
- Extended the storage hotplug workflow with the shared EINTR wait regression and source-order checks for both production wait sites.
- Exact-head Actions pending at commit creation; no local firmware build or physical-router result claimed.

---

## 2026-12-03 — Keep daemon-side NTP readiness retries behind settle wait

- Parent main SHA: 00765b7f667fd8e8776a5a35459e7606a32ceceb.
- Review found the watchdog's existing persistence-retry path could bypass the new ntpc_updated_main() settle wait: after an interrupted callback returned with ntp_ready clear, the next watchdog timer could set ntp_ready directly from ntpc_counter. The watchdog handler now completes its own bounded five-second settle wait before any retry publication; failure preserves ntp_ready clear, and success proceeds to the existing checked NVRAM write.
- Extended the watchdog source contract to assert the retry-side wait/error gate precedes publication. The same shared service-wait regression exercises unslept remainder and bounded repeated EINTR.
- Exact-head Actions pending at commit creation; no local target build or physical-router result claimed.

---

## 2026-12-03 — Correct watchdog NTP wait source-check ordering

- Parent main SHA: e61f50e0a51e83e7f3589190193b6c4412466528.
- Exact-head watchdog run #47118010995 passed all compiled C regression steps, including the shared service-wait EINTR suite, then exposed a source-checker mistake: the assertion used index() and selected the new early wait-failure return instead of the final normal-completion return.
- Changed the check to rindex() so the contract distinguishes the fail-closed branch from normal ntp_ready publication. No production source changed in this follow-up.
- The checker correction is on main as `00765b7f667fd8e8776a5a35459e7606a32ceceb`; its exact-head watchdog rerun was still in progress at this checkpoint. No local target build or physical-router result claimed.

---

## 2026-12-03 — Keep watchdog probe and NTP readiness waits complete across EINTR

- Parent main SHA: d0c29496e117f32a062a16d7a24c413b2c6e2376.
- Fixed two timing-sensitive paths in watchdog.c. HTTPD health probing now waits the full one-second interval between retries; if the bounded shared wait fails, it skips the liveness decision and cannot trigger a false restart. NTP completion now keeps ntp_ready clear unless the full five-second settle interval completes; a wait failure is returned through the existing first-error publication policy.
- Extended scripts/check_watchdog_ntp_lifecycle.py with source-order/fail-closed assertions and the shared wait policy's injected EINTR tests. The watchdog workflow now compiles/runs service_wait_policy.c with GNU89, ASan and UBSan and tracks it in both push and pull-request filters.
- Exact-head watchdog workflow #47118010995 compiled and passed the HTTPD probe, shared EINTR wait, RC retry, signal, NTP and service-lifecycle C regression steps; the source integration checker then failed because its new ordering assertion used index() for a return that now appears once in the fail-closed wait path and once on normal completion. This is a checker-only ordering error; no C regression failed. No local target build or physical-router result claimed.

---

## 2026-12-03 — Correct GPIO startup wait checker signature

- Parent main SHA: 3ec6e643fa05cf9c3f33348ff4b45e153f6319a6.
- Exact-head GPIO lifecycle #47117130775 passed all four ASan/UBSan C regression binaries, including the new startup-wait status test, but failed in scripts/check_gpio_btn_lifecycle.py because the source checker expected the callback signature on one line. The actual definition is valid C with the storage-class line preceding the function name.
- Changed the checker to locate the unique callback signature without depending on the preceding storage-class line. This is a source-contract correction; the C regression itself was green.
- On 3ec, AI handoff #47117131258, SkipDBv2 #47117130865, process inventory #47117130942 and NVRAM audit #47117131033 PASS. Remaining cross-checks were queued/in progress at last poll.
- Exact-head validation pending for this checker-only repair. No firmware/hardware result claimed.

---

## 2026-12-03 — Preserve GPIO button daemon startup waits across EINTR

- Parent main SHA: b9509f08ad8ff5cdf1d2a3b6ebc8b3ff52a0c20c. This parent concurrently converted OpenVPN startup/stop waits to shared service_wait_seconds(); exact-head VPN/OpenVPN Actions were in progress at last poll.
- Found start_gpio_btn() using raw sleep(1) for the detached child's initial grace period and each readiness retry. A handled signal could shorten either interval and cause an early ABSENT result.
- Routed both startup delays through shared service_wait_seconds(), which preserves the unslept remainder and bounds repeated EINTR. Added an injectable policy wrapper and regression for success, EINTR error propagation, errno-less failure and invalid inputs. Updated the production checker to require the shared helper at both wait sites.
- Exact-head GPIO validation pending at commit creation. No local firmware build or hardware test claimed.

---

## 2026-12-03 — Preserve OpenVPN lifecycle waits across EINTR

- Parent main SHA: 8f58810f02c31fe48b0e1c30c1fa328fe2be86f8.
- Found OpenVPN detached-start readiness converting any interrupted sleep into an immediate startup failure, and stop confirmation advancing its three probes after an early interrupted sleep. Both now use shared service_wait_seconds(): unslept time is retained, interruption retries are bounded at eight, and exhaustion fails closed.
- Extended the VPN lifecycle source contract to cover both production call paths and the shared deterministic wait tests. The VPN workflow now runs the ASan/UBSan service-wait regression when either the helper or its test changes.
- Exact-head VPN lifecycle Actions #47116830281 passed, including both OpenVPN source contracts and the ASan/UBSan bounded shared service-wait regression. No local cross-build or hardware result claimed.

---

## 2026-12-03 — Bound WAN gateway monitor startup sleep interruptions

- Parent main SHA: 6d669f5a9e841956cc59ded9d2413e6d8425672b. Exact-head VPN lifecycle #47115046779 PASS; AI handoff #47115046679, 802.1x #47115046846, MiniUPnP select #47115046647, NFQUEUE #47115046672 and UDP #47115046869 PASS.
- Found detect_wan_startup_wait() in net_wan.c retrying sleep() on EINTR forever. Replaced its duplicate loop with existing service_wait_seconds(), which preserves unslept sleep remainder and fails closed after eight interrupted waits.
- Extended scripts/check_net_daemon_readiness_wait.py and its workflow path filter to ensure the WAN gateway monitor startup callback is wired to the shared policy. Existing service_wait_policy.c tests already inject and verify persistent EINTR exhaustion under ASan/UBSan.
- Follow-up exact-head validation at 8f58810f02c31fe48b0e1c30c1fa328fe2be86f8: WAN route operation status #47116043098 PASS (the first run exposed a stale source assertion that still expected the removed inline sleep loop); focused network daemon startup wait #47116043164 PASS.

---

## 2026-12-03 — Correct SIGPIPE drain source checker after exact-head test pass

- Parent main SHA: 7edb90520f6c16b4b40de0cc0f06d0ad6bc3fb13.
- Exact-head VPN lifecycle #47114768928 ran and PASSED the ASan/UBSan FIFO test, including new SIGPIPE drain interruption recovery/exhaustion and pre-existing pending signal preservation. It then failed only in scripts/check_vpn_client_control_fifo.py: an old source assertion still expected sigtimedwait inline in write_fd(), although the call now lives in vpn_client_control_fifo_drain_sigpipe().
- Updated the checker to assert the drain helper is called by write_fd() and that sigtimedwait is inside the helper. No code test failure indicated.
- Exact-head AI handoff #47114769387, AP/router #47114769306, UDP #47114769288, NFQUEUE #47114769230, select #47114769370, 802.1x #47114768944 and process inventory #47114769070 PASS. NVRAM audit #47114769504 and XY-C1 #47114769216 were IN_PROGRESS at last poll.

---

## 2026-12-03 — Declare SIGPIPE drain state after exact-SHA compile failure

- Parent main SHA: d0efc345c576795b56d79389f3b0ba8462caaf38.
- Exact-head VPN lifecycle #47114521498 failed compiling vpn_client_control_fifo.h: write_fd referenced undeclared keep_sigpipe_blocked and skip_mask_restore. Earlier route lease regression passed; FIFO step did not compile, so subsequent FIFO/lifecycle checks were skipped.
- Added both local declarations in write_fd() and checker assertions. This is a compile-fix follow-up; no passing result claimed for d0ef until this new SHA is checked.
- d0ef also introduced bounded SIGPIPE drain with pending-signal retention; tests will validate it on the corrected exact SHA.

---

## 2026-12-03 — Bound SIGPIPE drain interruptions without unblocking pending signal

- Parent main SHA: 18904a92cd46d221a5c3265fcb7ee664403a81ab. Exact-head VPN lifecycle #47113940612 PASS, including all FIFO bounded-open/write and prior-pending SIGPIPE regressions; AI handoff #47113940024, AP/router #47113939983, MiniUPnP select #47113940085, NFQUEUE #47113940117, UDP #47113940126, 802.1x #47113940016 and process inventory #47113940231 PASS. NVRAM audit #47113940197 and XY-C1 #47113940113 were IN_PROGRESS at last poll.
- Fixed remaining unbounded zero-time sigtimedwait EINTR retry after EPIPE. The drain temporarily blocks catchable signals; retries are bounded by shared 8-interruption policy. If a pending generated SIGPIPE cannot be consumed, return while retaining SIGPIPE blocked, rather than risking delivery on mask restore.
- Added injected drain retry and exhaustion regressions; exhaustion asserts pending SIGPIPE remains blocked and can still be explicitly consumed. Existing pre-pending signal preservation test remains.
- Exact-head validation pending for this slice at commit creation. No local router build/hardware test claimed.

---

## 2026-12-03 — Declare bounded FIFO retry counters after exact-SHA compile failure

- Parent main SHA: 455951af989ce9544ae080d9857454b4757bd9fd.
- Exact-head VPN lifecycle #47113566560 failed during compilation of vpn_client_control_fifo.c: the two newly bounded loops referenced undeclared local interruptions counters. Route lease ASan/UBSan test had already passed; remaining steps were skipped by set -e. This was a source compile failure, not an infrastructure failure.
- Added the missing counter declarations to open_writer_wait() and write_fd(), plus source-checker assertions to prevent recurrence.
- On 455951: AI handoff #47113566496 PASS; AP/router #47113566631, MiniUPnP UDP #47113566546, NFQUEUE #47113566690, select #47113566541, 802.1x #47113566739 and process inventory #47113566614 PASS. NVRAM audit #47113566608 and XY-C1 #47113566545 were in progress at last poll.
- The corrected slice requires exact-head validation. SIGPIPE zero-time sigtimedwait EINTR drain remains an independent lock-stall/signal-preservation review item. No local build or hardware result claimed.

---

## 2026-12-03 — Bound xl2tpd control FIFO EINTR retries

- Parent main SHA: 54f88ea27e780f217d9e12aeaa9a3d5f379064c7. VPN lifecycle #47112355625 and AI handoff #47112355731 PASS; AP/router #47112355883, process inventory #47112355808, MiniUPnP select #47112355787, UDP #47112355689, NFQUEUE #47112355665 and 802.1x #47112355548 PASS. NVRAM audit #47112355634 was IN_PROGRESS at last poll.
- Source review verified VPN PPP up/down callbacks keep the common lifecycle lock through route journal operations. Found two more unbounded waits in the xl2tpd control FIFO path: nanosleep in the writer-open retry and write to the FIFO.
- Applied the shared eight-consecutive-EINTR retry budget, resetting after successful sleep/write progress. Added injected tests for recovery, exhaustion, and absence of partial FIFO payload after write exhaustion. SIGPIPE draining via sigtimedwait remains a separate signal-safety review item.
- Exact-head Actions for this slice are pending at commit creation. No local host build or hardware result claimed; latest verified L3 is still older than the 720839 source baseline; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Bound VPN route-lease file read interruptions

- Parent main SHA: 3c7707f061f2b7067f34738be62308b0ba1182eb. Parent VPN lifecycle #47112011324 and AI handoff #47112011390 PASS; AP/router #47112011442, MiniUPnP UDP #47112011365, NFQUEUE #47112011401, select #47112011350, 802.1x #47112011316 and process inventory #47112011366 PASS. NVRAM audit #47112011363 was IN_PROGRESS at last poll.
- Reviewed reboot behavior: /tmp is tmpfs and per-boot VPN markers reset, so a full reboot drops both the journal and kernel routes; process-only rc restarts retain the journal. Direct-start preflight gates both PPP owners. Parent 3c7707f also added explicit missing-parent/absent-lease coverage.
- Fixed both route-lease read loops, which previously retried EINTR without a bound while lifecycle ownership was held. The shared eight-retry budget resets after successful read progress.
- Added injectable regression for interrupted data/EOF reads, retry-budget reset, bounded exhaustion, and preservation/retryability of the lease; updated the VPN NVRAM source contract.
- Exact-head Actions for this slice are pending at commit creation. No local host build or hardware result claimed; L4 remains NOT VERIFIED.

---

## 2026-12-03 — Cover first-boot VPN route lease parent absence

- Parent main SHA: 4e9b639737592af0196d7c321afed75a6d391c9b.
- Exact-head 4e9b639737592af0196d7c321afed75a6d391c9b: VPN lifecycle #47110919268 PASS; AI handoff #47110919089 PASS; MiniUPnP UDP #47110919060, NFQUEUE #47110919200, select #47110919368 and 802.1x #47110919114 PASS.
- Verified fresh-boot behavior in source: reading the lease calls the secure directory readiness path, creates a missing parent as owner-only 0700, and treats the missing lease file as absent. Added a focused C regression for the missing-parent case and bound its presence in the existing NVRAM source checker.
- Production XY-C1 #47108554465 on d9592822d682e686ee722eebfd972516b9f378ac completed successfully: Build, TRX verification and artifact upload PASS; artifact #15720084422 is unexpired. XY-C1 #47110608369 on 720839b61270a1cba1c9473da355ddd9e07f999f remained in progress at last poll, so later source is not yet firmware-build verified.
- The new C test and exact-head workflows are pending. No local build or hardware result is claimed.

---

## 2026-12-03 — Align NVRAM checker with cross-protocol PPP-owner preflight

- Parent main SHA: 720839b61270a1cba1c9473da355ddd9e07f999f.
- Exact 720839b61270a1cba1c9473da355ddd9e07f999f: the compiled PPPD route-preflight and combined-owner policy tests passed, as did the PPPD source-order contract. VPN lifecycle then failed at scripts/check_vpn_client_nvram_state.py line 122 because one assertion still expected firmware_update_vpn_client_presence(&scan_error), while production now uses the independent &l2tp_scan_error output.
- Updated the single stale checker token. No production code or C test changed in this follow-up.
- Exact 720839 AI handoff #47110608466 PASS; PPP options #47110608507, UDP #47110608548, NFQUEUE #47110608363, 802.1x #47110608476, AP/router #47110608413, firewall #47110608463, WAN route #47110608493 and DNSMasq #47110608709 PASS. Process inventory #47110608353 and XY-C1 #47110608369 were still running at last poll.
- d959 production XY-C1 run #47108554465 remains the meaningful build candidate: input detector passed, Build XY-C1 in progress, TRX and artifact steps pending. c232 checker-only XY run #47108995722 skipped those steps.
- Exact-head VPN validation for this checker correction is pending; no local build or hardware result is claimed.

---

## 2026-12-03 — Gate all VPN protocol starts on both PPP owners

- Parent main SHA: 983d134014fe66555bdb91b9ef60d11e542d1c5b.
- Exact-head 983d134014fe66555bdb91b9ef60d11e542d1c5b: VPN lifecycle #47109284951 PASS; AI handoff #47109285011 PASS; MiniUPnP UDP #47109285041, NFQUEUE #47109285158, select #47109284954 and 802.1x #47109284934 PASS.
- Review found start_vpn_client_locked() returned into start_openvpn_client() before the PPP route-lease preflight. A direct start after switching from PPTP/L2TP to OpenVPN could leave the previous PPP session and route lease unexamined. The disabled-client return also skipped stale-lease replay.
- Moved the preflight ahead of the OpenVPN and disabled-client early returns. PPTP link-pidfile and L2TP endpoint ownership are now probed independently; replay is allowed only when both are ABSENT. RUNNING preserves the current owner's lease; uncertain combinations fail closed.
- Added a GNU89 policy matrix regression and extended the PPPD and NVRAM source contracts to require both probes and preflight-before-start ordering. Exact-head CI for this slice is pending.
- /tmp/vpnc/route.lease is volatile: a full reboot drops the snapshot and kernel routes together; process-only rc restarts preserve both and require replay before a new session.
- d959 XY-C1 run #47108554465 remains IN_PROGRESS: production-input detector passed and cross-build is running; TRX and artifact steps are pending. c232 run #47108995722 passed host regressions but skipped build/TRX/artifact.

---

## 2026-12-03 — Correct route-preflight assertions in NVRAM source checker

- Parent main SHA: c232def3789a9f3a5f30f8b7fae1e234dd783e11.
- On exact head c232def3789a9f3a5f30f8b7fae1e234dd783e11, the VPN lifecycle run #47108995709 passed the route-lease policy/file C tests, the new PPPD route-preflight C regression, the updated PPPD source checker, control FIFO integration and xl2tpd start-gate C regression. It failed at the next Python checker line 118.
- Root cause: the two newly added route-preflight assertions referenced `ppp_policy`/`ppp_test`, which in `check_vpn_client_nvram_state.py` are the PPP option value policy and test, not the VPN client PPPD start policy. Added explicit `pppd_start_policy`/`pppd_start_test` reads and corrected the assertions. Production source/test logic is unchanged.
- Exact-head AI handoff #47108996385 PASS. XY-C1 #47108995722, MiniUPnP UDP #47108995753, NFQUEUE #47108995545, select #47108996218 and 802.1x #47108995979 were IN_PROGRESS at last poll. Prior NVRAM transaction audit #47108554760 and process inventory #47108554738 on d959... PASS.
- New exact-head validation will determine whether any subsequent checker or firmware build issue remains. No local build/test or hardware result claimed.

---

## 2026-12-03 — Align PPPD source checker with saved-route startup gate

- Parent main SHA: d9592822d682e686ee722eebfd972516b9f378ac.
- Exact-head VPN run #47108554522 compiled and passed the PPPD startup policy regression (including the new route-preflight cases), route-lease policy/file tests and earlier VPN C regressions. It failed next at `scripts/check_vpn_client_pppd_start.py` line 51 because that checker still expected the previous inline `process_presence_start_action_for_state(pppd_state)` switch.
- The implementation now delegates the tri-state to `vpn_client_pppd_start_policy_prepare_route_lease()`; the checker is updated to require the new ordered helper, L2TP checked-presence gate, refusal-on-cleanup-error log, and the route-preflight C regression. Production code is unchanged in this checker-only follow-up.
- Exact-head AI handoff #47108555043 PASS; WAN route status #47108554765, PPP options #47108554698, DNSMasq #47108554585, firewall startup #47108554720 and HTTPD security #47108555450 PASS. XY-C1 #47108554465, NVRAM audit #47108554760 and process inventory #47108554738 were still in progress at last poll.
- The follow-up VPN/AI Actions will validate this contract change. No local test/build or hardware result is claimed.

---

## 2026-12-03 — Preflight saved VPN route lease before new PPP startup

- Parent main SHA: 9fc5353fbba56174d1d3bae0de82585ad3c6a55f.
- The route-lease directory hardening and its 0755-to-0700 test passed in VPN lifecycle #47107545760. The NVRAM transaction audit #47107545916 also passed. AI handoff #47107546035 initially failed on missing literal contract wording; the docs-only correction at 9fc5353fbba56174d1d3bae0de82585ad3c6a55f passed exact-head AI run #47108049829.
- Start-path review found that PPTP verified its detached pppd pidfile, but L2TP did not distinguish a current VPNC endpoint from a shared xl2tpd daemon. Neither PPP path replayed a previous exact-route lease before runtime DNS/state clearing and new-session setup; relying on ip-up was too late to prevent a connected PPP link from remaining without fully configured routes after replay failure.
- Added a fail-closed preflight: PPTP uses pidfile identity, L2TP uses checked client endpoint/ownership presence, and only PROCESS_PRESENCE_ABSENT may replay the saved exact route tuple. Running sessions keep their lease and are left untouched; UNKNOWN identity or route cleanup failure blocks startup before runtime state is cleared.
- Added injectable PPPD start-policy coverage for ABSENT/RUNNING/UNKNOWN/invalid process states and route-replay error propagation. Extended the Python source checker to verify preflight ordering before runtime mutation. ip-up replay remains defense-in-depth.
- Firmware rollback path review: if exact lease replay fails during stop, the client marker is retained; lock-owned rollback retries stop and does not reach start while cleanup remains failed. The new direct-start preflight closes the additional bypass.
- Exact-head VPN/AI/XY-C1 runs for this source/test commit are pending. No local build/test or physical router validation is claimed; L3/L4 remain NOT VERIFIED.

---

## 2026-12-03 — Repair AI handoff contract and verification boundary

- Parent main SHA: 53724370c4dbf541099731cd85fc992162150b9f.
- Exact-head AI handoff workflow #47107546035 failed because `SESSION_HANDOFF.md` lacked the required literal rule `one atomic main commit`. The mandatory checkpoint sentence was already present; the failure log identified this separate missing rule.
- Added the exact atomic-commit rule, the explicit `Before context exhaustion` handoff rule, and the required `## Verification boundary` section with L1-L4 evidence constraints.
- Recorded exact SHA `53724370c4dbf541099731cd85fc992162150b9f` results: VPN lifecycle #47107545760 PASS (includes route lease C tests); AP/router #47107545809 PASS; MiniUPnP NFQUEUE #47107545644 PASS; 802.1x #47107545676 PASS; select bounds #47107545844 PASS; process inventory #47107545759 PASS; UDP receive #47107545815 PASS. NVRAM transaction audit #47107545916 was IN_PROGRESS at last poll.
- No local firmware cross-build or hardware validation is claimed. This docs-only correction requires a new AI handoff exact-SHA check.

---

## 2026-12-03 — Enforce private VPN route-lease parent directory

- Parent main SHA: e82c8f046512ec0abc3bb12607442fd85f2af311.
- Security review found that the generic PPP options directory helper permits an existing owner-owned 0755 directory. The route lease contains active interface/gateway/network identity, so its own parent must be stricter.
- `vpn_client_route_lease_file_directory_ready()` now validates the parent directory type and owner, then enforces exact owner-only 0700 mode. It verifies the resulting mode after chmod; the shared PPP helper is unchanged.
- Added a regression that starts with a 0755 parent and checks it is tightened to 0700 before route lease file operations; extended the client NVRAM source checker to bind the new invariant.
- Also repaired the handoff contract's missing exact sentence: `The checkpoint is mandatory; a document edit is conditional.` The earlier AI handoff run #47106827891 failed on that omission.
- On the parent SHA, WAN route #47106827816, MiniUPnP UDP #47106827812, MiniUPnP NFQUEUE #47106827851, MiniUPnP select #47106827720, 802.1x #47106827856 and workflow-size #47106827687 passed. XY-C1 #47106827813 completed but skipped its firmware build because no production-input changes were detected. VPN lifecycle #47106125288 passed on preceding production SHA `0e3629f0b980268d8e83f689f84598594b2070c2`.
- New exact-head checks are pending. No local cross-build or physical-router validation is claimed.

---

## 2026-12-03 — Migrate WAN route-status checks to VPN route leases

- Parent main SHA: 0e3629f0b980268d8e83f689f84598594b2070c2.
- Exact-head VPN lifecycle run #47106125288 on this parent passed, including route-lease policy/file regressions, client NVRAM/DNS checks and the corrected stop-owner lifecycle contract. AI handoff, 802.1x and the three MiniUPnP suites also passed on the same main SHA.
- Earlier WAN route-status run #47105232646 on 3f71ff3c7d3b503a4c5add9ff98a4a2b294e315d passed the compiled policy steps but failed in its inline source contract because it still searched for the removed `vpnc_route_dgw` and `vpnc_route_to_remote_lan` helpers.
- Replaced those obsolete assertions with checks for checked route-intent snapshotting, durable lease publication before route add, exact saved-tuple replay on down, and state-marker retention when cleanup fails. Push and pull_request dependency filters remain symmetric and unchanged.
- No production C source changed. The edited workflow includes itself in both path filters, so exact-head push validation is expected; the new run is pending at commit creation. L3/L4 remain NOT VERIFIED.

---

## 2026-12-03 — Finish VPN client-stop lifecycle checker migration

- Parent main SHA: 7c3e97c896a7095855f81bb20bfd1caa4ac758a7.
- Exact-head VPN lifecycle run #47105838265: route-lease policy/file C tests PASS; client NVRAM/DNS checker PASS; failure remained in `check_vpn_server_lifecycle.py` because a second, later assertion still required the old unconditional L2TP/client marker-clear ordering.
- Replaced the remaining stop assertion with the production ordering: stop PPP/OpenVPN, replay the exact saved route lease, restore DNS, clear client markers only when replay succeeds, then remove callback links.
- No new production change in this commit; rerun Actions on the new exact SHA.

---

## 2026-12-03 — Align shared VPN lifecycle checker with route lease teardown

- Parent main SHA: eda49b78253184f071b12cbb707592d3bcd095f3.
- Exact-head run #47105452097 passed the VPN client route lease policy/file tests and `check_vpn_client_nvram_state.py` after the first checker correction. It then failed in `check_vpn_server_lifecycle.py`, which still expected the old ip-down state assignment indentation and pre-lease stop ordering.
- Updated the shared checker to require route-lease replay after PPP teardown, DNS restoration, and guarded state clearing. Updated the down-callback expected argument indentation.
- Exact-head run #47105452097 remains FAIL; this correction needs a new Actions result.

---

## 2026-12-03 — Correct VPN client route-lease checker indentation

- Parent main SHA: 3f71ff3c7d3b503a4c5add9ff98a4a2b294e315d.
- Exact-head VPN lifecycle run #47105232533 exercised all VPN C regression binaries successfully, including route lease policy and secure route lease file tests. The source checker failed on an indentation-sensitive token for the nested `vpnc_state_t` update in ip-down; the production source itself had the intended nested indentation.
- Adjusted that single expected token to match the three-tab argument indent. Re-run the VPN lifecycle on the follow-up SHA; the previous run remains recorded as FAIL, not relabelled.

---

## 2026-12-03 — Wire exact VPN client route leases into PPP lifecycle

- Parent main SHA: aa7003523333bda79bdccbd375851ea3b313715c.
- ip-up publishes a checked canonical route lease atomically before adding split-default or optional remote-LAN routes. An older lease must be completely replayed before reconnect can replace it.
- ip-down deletes only the saved route tuple. A pre-lease session journals its current checked tuple before deleting. It clears vpnc_state_t only after every route removal and lease unlink succeeds.
- Stop-owner repeats route lease cleanup after PPP teardown and retains L2TP/client state markers when cleanup fails, so a later stop can retry.
- Updated the client source checker for lease creation, replay and retry ordering. Exact-head Actions pending; no local firmware build/router runtime/hardware test is claimed.

---

## 2026-12-03 — Add secure VPN client route-lease file I/O

- Parent main SHA: f9574474723f95b10dfd155ccf10c42bd8491ad5.
- Added `vpn_client_route_lease_file.h` to atomically publish canonical route leases through a pinned no-symlink parent directory, fsync file and parent metadata, and validate owner, regular-file type, single-link count and exact 0600 mode on read/removal.
- Use a private volatile `/tmp/vpnc` directory rather than assuming `/var/run` has no symlink components; this state tracks routes that disappear on reboot.
- Added ASan/UBSan regressions for round-trip/atomic replacement/removal, symlink refusal, permissive-mode refusal, hard-link refusal and malformed-state retention. Added the helper/test to both focused-workflow path filters and the VPN job.
- Route-policy parser width defect was fixed in `f9574474723f95b10dfd155ccf10c42bd8491ad5`; exact-head VPN lifecycle #47103340166 passed. This helper commit's Actions are pending. Production up/down/stop wiring is still next; no local C execution or firmware/hardware validation is claimed.

---

## 2026-12-03 — Add persistent VPN client PPP route-lease policy

- Base main SHA: 2cded457d66da0901fc409fa05535b7869fb2c17.
- Added vpn_client_route_lease_policy.h with a canonical versioned record containing pppN interface, IPv4 gateway, split-default flag and optional remote network/netmask. The parser rejects non-canonical data, malformed IPv4 values, invalid interfaces and unknown flags.
- Route replay uses the exact saved gateway and masks, processes both split-default halves and the optional remote subnet, normalizes EEXIST/ESRCH, and continues independent operations after a failure while preserving the first error.
- Added the policy C regression for round-trip parsing, malformed input, captured route arguments, idempotent add/delete, partial failure and default-only sessions. Wired ASan/UBSan compilation and both push/PR path filters in .github/workflows/vpn-server-stability.yml.
- This commit is the pure policy/test foundation. No production caller has been wired yet; the next commit must add the secure state file and up/down/stop integration. Exact-head Actions pending at commit creation; no local test/build or L3/L4 result claimed.

---

## 2026-12-03 — Correct PPPD K&R function signature in VPN lifecycle checker

- Parent main SHA: `6c5151ca3b2ddd3dd1596f8eed42aea078b170d4`.
- Exact-head VPN workflow #47100504788 compiled and ran the new lease-policy regression successfully (`VPN server lease inventory policy: PASS`) and passed preceding C regressions. It failed only when the Python source checker searched for `childwait_end(arg)` without the K&R argument declaration. The actual PPPD definition includes `void *arg;` between the declarator and opening brace.
- Corrected the checker to match the real K&R signature rather than changing PPPD production code. The AI handoff documentation workflow #47100504586 passed on the parent SHA. XY-C1 firmware run #47100504821 was still in progress at checkpoint.
- This is a test-contract-only repair; it does not alter the VPN source behavior. New exact-head VPN Actions are required before the cleanup slice is considered green.

---

## 2026-12-03 — Replay VPN server peer cleanup after PPPD kills blocked down callbacks

- Base main SHA: `c5beec1acb6c884b4633a08bd75e235655527af3`. Result: THIS COMMIT.
- Confirmed the asynchronous PPPD callback race: `options.c` defaults `child_wait` to 5 seconds, `childwait_end()` sends SIGTERM to outstanding children, and the VPN lifecycle lock waits 10 seconds. PPPD's IPCP down script is asynchronous; a callback blocked behind the stop owner can die before it reaches cleanup.
- Integrated complete lease-record snapshots into production teardown. The stop owner validates the private inventory with O_NOFOLLOW, root ownership, regular-file type, single-link, private mode and a bounded 50-record/line-size limit; it then replays firewall permission and peer-specific remote-LAN route deletion under lifecycle → lease lock order. PID and lease markers are removed only after every peer cleanup succeeds.
- Made firewall deletion retry-safe with exact `iptables -C` before `-D`. Normal down callbacks now delete route/firewall state before pruning the lease row and retain the row on any failed side effect. A failed owner cleanup leaves the full inventory for a later retry.
- Added a C replay regression that models the 5s/10s timeout ordering and verifies a second pass succeeds after a partial first pass. Extended the VPN source checker and both workflow path filters for the new `pppd/options.c` dependency.
- Changed paths: `trunk/user/rc/src/vpn_server.c`, `trunk/user/rc/src/vpn_server_lease_policy.h`, `trunk/user/rc/src/tests/vpn_server_lease_policy.c`, `scripts/check_vpn_server_lifecycle.py`, `.github/workflows/vpn-server-stability.yml`, `SESSION_HANDOFF.md`, `dev_log.md`, `REFACTOR_ROADMAP.md`.
- Validation: parser-only parent VPN workflow #47098027295 passed; this production integration and its C regression have not yet run on Actions. Parent XY-C1 #47098027269 was IN_PROGRESS. No local C test, firmware Build/TRX or router hardware result is claimed.
- Risks/follow-up: exact production C compile and VPN workflow must validate the stop-owner integration and `iptables -C` behavior; then address the analogous client split-route cleanup gap. L3/L4 remain unverified.

---

## 2026-12-03 — LED boot-status fix, WAN-safe VPN rollback and callback teardown investigation

- Main checkpoint: `f0bd0dc03afc5ec1be6260402c190e08cf207341`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807` (unchanged).
- Source commit `44816ce69c8d726a775745091218daeaad487a9c` now folds the initial detect_link LED notification failure into `boot_services_status` with first-error semantics. Its regression verifies later Optware/Crond startup attempts still run.
- Source commit `8615cf5e08dc5215beb2f87071affea699607e89` removes broad firmware-update teardown of residual `pppd` services and uses VPN endpoint ownership, preserving unrelated WAN PPP.
- Checker-only commits `f2f9b7446dea4469bd628753d8bf48a866aade97`, `0d0b8580fa812f41299b008a95cf338cd440d4ad` and `f0bd0dc03afc5ec1be6260402c190e08cf207341` repair normalized source-order and endpoint-stop expectations after the source changes.
- Exact `f0bd0dc03afc5ec1be6260402c190e08cf207341` Actions all PASS: detect-internet #47095465788; AI handoff docs #47095466127; HTTPD security #47095465980; workflow-size guard #47095465915; process lifecycle/inventory #47095465806. VPN server lifecycle #47095115489 on the immediate test-only predecessor `0d0b8580...` also PASS.
- XY-C1 #47094656064 on production source SHA `8615cf5e...` completed Cross-build, Build XY-C1, TRX verification and artifact upload successfully. Compare confirms only checker/workflow files differ between that SHA and `f0bd0dc03afc5ec1be6260402c190e08cf207341`; current production source tree has L3 build evidence. Hardware L4 remains unverified.
- New finding for next slice: VPN down callbacks are asynchronous PPPD children; PPPD's default child wait is 5 seconds, while callbacks may wait up to 10 seconds on the lifecycle lock held by the stop owner. PPPD can SIGTERM a blocked callback before cleanup. In server teardown, the normal down callback removes firewall/route state and prunes the lease; the stop owner currently clears the lease file without performing those per-peer actions. Next action is a deterministic regression and a lock-safe owner-side cleanup design. Do not simply enlarge the wait or make callbacks lockless.
## 2026-12-03 — Exact-SHA CI and VPN lock handoff checkpoint

- Main at checkpoint: 5d4841621a4d9b10f2391e8840b3aa4f13721028; frozen backup: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Exact-main Actions:
- AI handoff documentation contract #47092300180: completed/success.
- 802.1x event-loop signal and descriptor safety #47092300241: completed/success.
- MiniUPnP NFQUEUE SSDP packet framing regression #47092300172: completed/success.
- MiniUPnP UDP datagram receive framing regression #47092300170: completed/success.
- MiniUPnP select descriptor bounds regression #47092300165: completed/success.
- Product-source 646665855420027f129d64ebd679cb6294329ce9 XY-C1: XY-C1 Firmware Validation #47090533879: completed/success (head 646665855420027f129d64ebd679cb6294329ce9).
- Product-source 646665855420027f129d64ebd679cb6294329ce9 NVRAM audit: NVRAM transaction boundary audit #47090533868: completed/success (head 646665855420027f129d64ebd679cb6294329ce9).
- Keep L3 unclaimed unless Build, TRX and artifact all pass on one exact product source SHA. Hardware L4 remains unverified.
- Next investigation: determine whether synchronous VPN teardown can wait on PPPD up/down callbacks while firmware update holds the shared lifecycle lock. Do not change lock semantics without a deterministic test.

---

## 2026-12-03 — Serialize VPN rollback snapshot with endpoint lifecycle

- Found a race in `flash_firmware()`: VPN client/server process and NVRAM state were sampled before acquiring `vpn_server_lifecycle_lock`, while public VPN start/stop operations use that same lock. A concurrent transition in the gap could make the rollback snapshot disagree with the endpoint state subsequently stopped.
- Moved lock acquisition ahead of the complete background-service snapshot and retained that lock through VPN client, server and residual L2TP/PPP teardown. If preflight snapshot fails, the lock is released and the original snapshot errno is preserved; a secondary unlock failure is logged.
- Extended the firmware-update source contract to enforce acquire → snapshot → client stop → server stop → residual stop → release, and to assert that snapshot failure releases the lock while preserving its primary errno.
- Base main SHA: `f0a66da128631c16ded8dbc001fcc25b1d97eaa3`. Exact-head validation for this slice is pending. Parent `48d953dab9e4d8d280a25087670e426974ca9a92` had 46 successful Actions and only XY-C1 #47089067977 still running; that run is not yet L3.

---

## 2026-12-03 — Restore exact cross-session handoff mandate

- AI handoff run #47088210129 on product/source SHA `a887b73034f09e3f80bb68c53b8b17361ff86ef5` failed because the active handoff no longer contained the exact `# Cross-session execution mandate` section. Restored the required continuous-execution paragraph and recorded exact source-test CI states.
- The underlying Shadowsocks lifecycle #47088210235 and Process lifecycle #47088209832 both PASS; XY-C1 #47088210387 is still at Build XY-C1, with TRX/artifact pending. This doc-only correction does not claim L3.

---

## 2026-12-03 — Preserve healthy local-only Shadowsocks during rollback

- `ssp_start()` intentionally returns legacy status 1 when no global proxy node is configured, even if local service/watchdog stages succeeded. Firmware rollback previously treated every nonzero result as a failed start.
- Added a rollback-only shell adapter that maps status 1 to success only when `SS_START_STATUS` remains zero. Required-stage failures remain nonzero; the public `start` action is unchanged.
- Added `start_ss_for_firmware_restore()` with the checked `ss_enable` NVRAM gate, shell regressions for healthy local-only startup and a watchdog-stage failure, and C/Python source contracts.
- Exact-head validation is pending. XY-C1 #47086848952 on parent `90862c4939eeac43c48dc7abbe0587fb11fcb709` was host-only; Build/TRX/artifact steps were SKIPPED, not L3.

---

## 2026-12-03 — Align wireless VIF teardown source contract with ENODEV handling

- Wireless radio workflow #47086326798 on exact SHA `219b2955defdcf0bfc7d2b625dff02cc4b2426eb` failed only in its first large source-contract step after the compiled wireless policy, Ralink, bridge-membership, and guest-isolation tests had passed.
- Root cause was an obsolete assertion still requiring `wif_control_success(ifname, 0)`; the production fix now captures the raw result, accepts only success/ENODEV through `wireless_radio_interface_stop_succeeded()`, exits early for ENODEV, and detaches the bridge only after a successful down operation.
- Updated the workflow assertion to match the intended checked order and retain the non-ENODEV failure and detach checks. No product source was changed in this correction.

---

## 2026-12-03 — Treat absent optional wireless VIFs as already stopped

- The radio shutdown loop visits optional AP-client, WDS and guest interface names even when some VIFs were never instantiated. The checked `ifconfig(SIOCGIFFLAGS)` path returns positive `ENODEV` for a missing netdevice, but `wireless_stop_interface()` collapsed that into a generic failure; the aggregate shutdown result could therefore fail despite the interface already being down.
- The stop path now calls `wif_control()` directly, normalizes only `ENODEV` to “already absent/down”, skips bridge detach for that absent device, and continues to fail closed for permission, I/O, socket and bridge-detach errors.
- Added a compiled policy regression for success, ENODEV and preserved EACCES/EPERM/EIO/-1 failures, plus a workflow source contract proving the production stop path uses the policy before bridge detach. The existing wireless-radio workflow path filters already cover these source/test files.
- Exact-head wireless and XY-C1 Actions are pending; no router hardware behavior is claimed.

---

## 2026-12-03 — Snapshot and restore Shadowsocks during firmware-update rollback

- Fixed a real rollback gap: `stop_services(0)` stops the Shadowsocks proxy group, but the firmware-update snapshot and reverse-order restore had no Shadowsocks slot. A later independent teardown failure could leave a previously active proxy service offline.
- Added tri-state `shadowsocks.sh status` integration to the firmware snapshot. Only confirmed RUNNING/ABSENT can be recorded; UNKNOWN aborts before the first teardown. Rollback uses the existing `start_ss()` checked NVRAM gate and verifies the process group became RUNNING before reporting restore success.
- Added snapshot slot 31, widened the snapshot bitsets to 64-bit to avoid undefined `1U << 32`, and inserted Shadowsocks between Adbyby and AdGuardHome in reverse teardown order. Added policy-order and selective-restore regressions plus exact source-contract checks.
- The separate legacy `ss-tunnel.sh` remains an optional helper and is not shipped in this repository's Shadowsocks ROMFS script set; its existing ENOENT-as-inactive guard remains unchanged. This slice tracks the managed main Shadowsocks proxy group exposed by `shadowsocks.sh`.

---

## 2026-12-03 — Correct Shadowsocks status test fixture literals

- Corrected the mock PID-list fixtures to emit actual newline-terminated PID values (rather than literal backslash-n text), and made the UNKNOWN-monitor test retain a confirmed running proxy so it proves partial uncertainty is not reported as healthy or absent.

---

## 2026-12-03 — Add tri-state Shadowsocks aggregate status

- Added `shadowsocks.sh status`: exit 0 means at least one managed proxy/monitor is confirmed running, exit 3 means the full group is confirmed absent, and exit 4 means process inventory is UNKNOWN. The group includes every daemon that `kill_process()` stops plus `ss-monitor`; a partial/unknown scan never degrades to ABSENT.
- Added mocked regression coverage for ABSENT, daemon RUNNING, monitor RUNNING, unknown daemon inventory and unknown monitor inventory; wired the Shadowsocks tree into Process lifecycle workflow path filters and execution.
- This is the service-presence primitive needed for the separate firmware-update rollback snapshot fix; no RC snapshot wiring is included in this commit.

---

## 2026-12-03 — Make SQM source-order contract newline-safe

- The first correction to the IFB-order assertion double-escaped a newline literal, which would search for backslash characters rather than the shell command line. Replaced it with an explicit `chr(10)` delimiter so the checker targets the actual `sqm_stop` command.
- The complete IFB test fixture in `b330e544249a4f976984a7a549a181579a5105bc` covers shaper-selected DEV, discovered association, deterministic fallback, state-write rollback and success. The equivalent mocked prototype passed locally; exact Actions on the newest commit remain authoritative.

---

## 2026-12-03 — Correct exact-source SQM IFB ordering assertion

- The IFB rollback commit's XY-C1 host contract failed because the checker used `index("sqm_stop")`, which matched the explanatory comment preceding `CUR_IFB` rather than the actual function call. The ordering assertion now searches for the standalone shell command line.
- The preceding Process run also caught a malformed incremental splice in `start_status.sh`; the complete test file was rewritten in commit `b330e544249a4f976984a7a549a181579a5105bc`. Its fresh exact-head Process run is pending. The source fix itself was not rolled back.
- Re-run exact-SHA Process and XY-C1 checks after this checker correction; no L3 claim is made.

---

## 2026-12-03 — Repair SQM IFB regression fixture

- Exact file review after the IFB rollback commit found the incremental test-file splice had retained fragments of the previous assertions and malformed the new cleanup checks. Replaced the test with a complete standalone fixture covering shaper-selected DEV, discovered IFB, deterministic fallback, state-write rollback and normal success.
- The shell prototype for the same five branches passed locally; this corrective file commit must still be validated by exact-head Process Actions. Production source is unchanged in this correction.

---

## 2026-12-03 — Preserve SQM IFB identity during failed-start rollback

- Follow-up review found that all five shipped SQM shaper profiles select the ingress IFB in `DEV`, but failed-start cleanup called shared `sqm_stop()` without setting its expected `CUR_IFB`. That cleanup could remove root/ingress qdiscs and firewall rules but skip deleting the IFB qdisc/link created before failure.
- The rollback path now uses the shaper-selected `DEV`; if startup failed before selection it discovers an existing IFB, then falls back to the deterministic interface-derived name. Normal successful startup is unchanged.
- Extended `start_status.sh` to assert all three resolution paths (DEV, associated IFB, fallback name) and state-file write rollback. The firmware-update source checker now pins this cleanup ordering. Local mock regression passed; exact-SHA Process/XY Actions are required.

---

## 2026-12-03 — Propagate SQM state-marker removal failures

- The firmware-update SQM stop path already preserves and propagates the wrapper's first nonzero result, but leaf `stop-sqm` discarded failures from `rm -f ${STATE_FILE}` and always exited 0. A filesystem unlink failure could therefore leave an authoritative stale `.state` marker while reporting teardown success.
- `stop-sqm` continues treating qdisc/iptables deletion as best-effort because individual delete operations are idempotent and may legitimately find no rule/qdisc; it now separately checks state-marker unlink, logs the failure code and returns it.
- Added a direct shell regression using a PATH-injected `rm` fault (status 29), verifying successful removal and failure propagation/marker retention. Wired the test into Process and XY-C1 path filters, Process execution and firmware-update source contracts.
- Local `sh -n` and mocked runtime prototype passed. Exact-source Actions and target XY-C1 Build/TRX/artifact remain required.

---

## 2026-12-03 — Align storage caller regression with the optional Shadowsocks tunnel guard

- On production-source SHA `2a74207ed3ca93adde015eb96142251348ab6224`, USB storage hotplug run #47080535062 passed its setup and 46 earlier contract/test steps, then failed only because `check_storage_safe_remove.py` still required every optional stop function to directly call its shell helper.
- `stop_ss_tunnel()` intentionally checks helper availability: ENOENT means the removed legacy feature is inactive, while other lookup errors fail closed and an installed helper's stop status is propagated. The dedicated Shadowsocks source checker already verifies these conditions.
- Updated the storage caller checker with a dedicated `ss_tunnel` contract instead of the obsolete direct-call assumption. Product source is unchanged; exact-head workflow validation is pending on THIS COMMIT.

---

## 2026-12-03 — Exact-SHA validation for the Shadowsocks helper guard

- Source SHA `2a74207ed3ca93adde015eb96142251348ab6224`: Shadowsocks lifecycle #47080534795 PASS; Process lifecycle #47080534823 PASS; Process inventory #47080535070 PASS; AI handoff docs #47080535003 PASS; workflow-size guard #47080535011 PASS.
- XY-C1 #47080534880 was IN_PROGRESS at the checkpoint: host contracts had completed, target Build was running, TRX verification and artifact upload pending.
- Prior SQM source SHA `27b6610efddb914bae5bcd4eb0deb765bf8d333e` later completed its XY-C1 Build, TRX verification and artifact upload (#47079256254). That L3 evidence does not cover the newer `services.c` source change.
- No physical router L4 validation is claimed.

---

## 2026-12-03 — Tolerate the removed optional Shadowsocks tunnel helper

- The current Shadowsocks UI has no tunnel controls, the package installs the current `scripts/` directory wholesale but that directory has no `ss-tunnel.sh`, and the legacy tunnel NVRAM keys remain only in defaults. Nevertheless, `stop_services()` still unconditionally called the missing script, making an optional removed feature capable of failing firmware-update teardown.
- Added a fail-closed helper availability check: ENOENT means the obsolete optional feature is absent/inactive; permission and other lookup errors remain errors. Stop/start still invoke the legacy script when it is present, and the existing NVRAM start gate and stop-before-start restart order remain intact.
- Extended the Shadowsocks source-contract checker and its push/PR path filters to cover `services.c`. Exact-SHA host and XY-C1 Actions are required; no firmware or hardware result is claimed here.

---

## 2026-12-03 — Restore mandatory handoff checkpoint contract

- Exact source SHA `27b6610efddb914bae5bcd4eb0deb765bf8d333e` passed the Process lifecycle run, including both SQM shell regressions, C rollback policy tests and firmware-notification source checks. XY-C1 remained PENDING at its target Build step.
- The AI handoff validator rejected the condensed checkpoint because it requires the standard current-state/active-task/verification/first-action headings and the exact statement `The checkpoint is mandatory; a document edit is conditional.`. Restored those required sections and preserved the current exact-SHA CI states. No production source changed in this documentation repair.

---

## 2026-12-03 — Propagate SQM startup failures and roll back partial setup

- Fixed a fail-open result in `start-sqm`: the old `sqm_start && write_state_file ...` chain was followed by unconditional `exit 0`, so a failed qdisc start or state publication could be reported as successful to RC and firmware rollback.
- The launcher now returns the original startup/state-write status, attempts the shaper's cleanup hook after either failure, removes any partially written state marker, and only reports success after both setup and state publication succeed.
- Added a shell regression for shaper failure, partial state-file write failure (including preserving the primary status when cleanup itself reports an error), and the successful path. Wired it into Process lifecycle path filters and execution, and added a source contract.
- Prototype regression execution in the session container passed with mocked SQM helpers and the Linux loopback interface. Exact repository-source Actions are still required; no target firmware or router validation is claimed.

---

## 2026-12-03 — Repair exact-SHA source-contract regressions

- Exact SHA `792c7e65dc585f6f04063f0c1fdaa35998365de5`: Process fail-closed #47072051735 failed only in the C snapshot policy test because index 6 was asserted twice in the 16-slot reverse-order fixture; XY-C1 #47072050869 stopped in the notification checker because it incorrectly searched for APP_WIREGUARD in the outer snapshot body rather than its dedicated helper.
- The next main commit `8b00a27322c87564558aa3ff683cedcd557b0953` added the independent AliDDNS read-only keeper status action. Its shell lifecycle regressions (including status RUNNING/ABSENT/UNKNOWN and lock failure) passed, but AliDDNS API transport run #47073043455 failed in the source checker with a Python NameError: `lifecycle_lock_run` was referenced before assignment. This patch corrects that declaration order.
- The current patch corrects the C array indices 0–15, removes only the wrongly-scoped APP_WIREGUARD checker assertion, and fixes the AliDDNS checker NameError. No local tests/build are available; new exact-SHA Actions are required.

---

## 2026-12-03 — Add fail-closed AliDDNS keeper status

- Added `/usr/bin/aliddns.sh status` under the existing lifecycle flock. It returns 0 for an exact keeper match, 3 only for a complete inventory with no keeper, and 4 when procfs/process identity cannot be confirmed. Lock path, setup, missing flock, contention/timeout and unexpected wrapper results fail closed to UNKNOWN.
- Status bypasses NVRAM initialization/enable handling, optional helper provisioning and `initconfig`; it is read-only. Existing start/stop/restart/check actions remain unchanged.
- Added direct and lock-wrapper regressions for RUNNING, ABSENT, UNKNOWN, NVRAM independence and lock-path failure, plus source-contract assertions. No local shell execution is claimed; exact-SHA Actions remain authoritative.

---

## 2026-12-03 — Preserve WireGuard across firmware-update abort

- Added a read-only `wireguard.sh status` contract based on the managed `wg0` interface: exit 0=present, 3=confirmed absent, 4=inspection failure/unknown. It only calls `ip link show`; it does not read NVRAM or modify interface, firewall or key state.
- Firmware preflight records the WireGuard slot unconditionally (ABSENT when the feature is not compiled) and aborts before teardown when the live status is unknown. Rollback only calls the normal `start_wireguard()` path when the snapshot was RUNNING and the interface is now confirmed absent; this preserves its current NVRAM enable/configuration gate and verifies the interface afterwards.
- Added policy selective-restore and reverse-order coverage (ZeroTier, WireGuard, AliyunDrive), status exit-code shell tests, firmware notification source assertions and process lifecycle linkage assertions. The existing process-lifecycle workflow already runs the WireGuard lifecycle test. No local shell/C test execution is available; the exact-SHA Actions run is authoritative.

---

## 2026-12-03 — Restore Ralink IAPP after firmware-update abort

- Added an unconditional tri-state snapshot for Ralink IAPP because `stop_services(0)` always invokes `/usr/bin/iappd.sh stop`. Firmware preparation queries the launcher's existing exact-process `test` action: exit 0 means RUNNING, exit 1 means confirmed ABSENT, and wait, execution or process-inventory errors become UNKNOWN and abort before teardown.
- Rollback restarts IAPP only when the pre-teardown snapshot was RUNNING and a fresh query confirms ABSENT. It invokes the existing `iappd.sh start` path and verifies RUNNING afterwards; the launcher also reconciles its daemon-owned TCP/UDP firewall rules. No optional-feature guard is used because the stop hook is unconditional.
- Added the IAPP policy slot to complete-snapshot fixtures, dedicated RUNNING/ABSENT/UNKNOWN restore tests, and reverse-order coverage (after vlmcsd, before MentoHUST). Extended the firmware notification checker, process-lifecycle source contract and inline CI contract. No local C build or test execution is available; exact-SHA Actions are authoritative.

---

## 2026-12-03 — Handoff checkpoint: FRP, DDNSTO and AliyunDrive rollback slices

- Main source checkpoint before this handoff-only commit: `4a9b706be9041f4ffa8ac997080bf0b40565a53e`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- This session added a feature-guarded DNS Forwarder rollback callback, lock-serialized tri-state status and selective rollback for FRP, DDNSTO and AliyunDrive WebDAV, matching policy/unit/source regressions, and archived the oldest 100 root devlog entries into part-053 with a validated index row.
- Exact-main host evidence on `4a9b706be9041f4ffa8ac997080bf0b40565a53e`: AliyunDrive lifecycle #47068788073, DDNSTO lifecycle #47068788167, FRP lifecycle #47068787581, Process lifecycle inventory #47068787877, process fail-closed #47068788111, AI handoff #47068787780, EEPROM MTD #47068787632 and USB storage #47068788101 all PASS. XY-C1 #47068787764 was at Build XY-C1 with TRX/artifact pending; NVRAM audit #47068787898 was IN_PROGRESS. No L3/L4 claim.
- Next task: poll XY-C1 and NVRAM exact-SHA results, then review the remaining AliDDNS/WireGuard/SQM/Shadowsocks/IAPP stop_services gaps without weakening process identity or restore ordering.

---

## 2026-12-03 — Include AliyunDrive WebDAV in firmware-update rollback

- Added a dedicated `APP_ALDRIVER` snapshot slot. Firmware preparation now queries `/usr/bin/aliyundrive-webdav.sh status` through the launcher's exact process inventory and private lifecycle flock. Exit 0 records RUNNING, exit 3 records confirmed ABSENT; lock, procfs, execution and all other errors remain UNKNOWN and abort before service teardown. Builds without the package record ABSENT without invoking a missing script.
- Rollback starts AliyunDrive WebDAV only when it was active before teardown and is now confirmed absent. It uses the ordinary launcher (current checked NVRAM, flock, HTTP readiness), and the start helper verifies RUNNING afterwards. UNKNOWN never authorizes a restart. Policy ordering places AliyunDrive after ZeroTier and before DDNSTO, reversing its position in the optional-app stop sequence relative to currently snapshotted neighbors.
- Extended the C policy test and firmware source checker for the feature gate, 0/3/UNKNOWN mapping, start verification and selective restore. No local C compile or unit test is claimed; exact-SHA host CI and XY-C1 build are authoritative.

---

## 2026-12-03 — Expose AliyunDrive WebDAV process status for rollback

- Added `/usr/bin/aliyundrive-webdav.sh status`. It reuses the existing exact UID/executable-inode/PID-generation process inventory under the pre-provisioned lifecycle flock and returns 0 for RUNNING, 3 only for confirmed ABSENT, and 4 for UNKNOWN. Lock-path, lock-contention, preparation and unexpected failures are fail-closed to UNKNOWN. The query does not read NVRAM.
- Extended the AliyunDrive lifecycle shell regression and source checker for all three states, NVRAM independence, lock contention and missing-lock handling. The existing workflow also checks launcher syntax, QEMU daemon CLI, full lifecycle behavior, private lock provisioning and source contracts. No local shell execution is claimed; exact-SHA Actions will validate.

---

## 2026-12-03 — Repair DDNSTO firmware helper insertion boundaries

- Review of commit `8600138b868d0fd21ac0d4f847526108e7f2c1b6` found that a stale source offset had inserted the DDNSTO snapshot helper inside the FRP snapshot function signature. Rebuilt `rc.c` from the immediately preceding clean commit and reapplied all DDNSTO helpers by exact function-body anchors, then checked brace-balanced extraction for every touched firmware helper and the two surrounding snapshot/restore functions.
- No new behavior was added beyond the DDNSTO snapshot/rollback integration in the preceding commit. This syntax repair must pass the exact-SHA XY-C1 source checker/build and Process policy tests before the integration is considered validated.

---

## 2026-12-03 — Include DDNSTO in firmware-update service rollback

- Added a dedicated DDNSTO snapshot/restore slot. Before any firmware teardown, an `APP_DDNSTO` build now queries `/usr/bin/ddnsto.sh status` under the launcher's existing flock. Only exit 0 (RUNNING) and exit 3 (confirmed ABSENT) are accepted; lock, procfs, execution and all other status failures poison the full snapshot and abort preparation before stopping services. Builds without DDNSTO record ABSENT without invoking an unavailable script.
- Rollback restarts DDNSTO only when it was originally RUNNING and is now confirmed ABSENT. It reuses the normal launcher (therefore current checked NVRAM gates and lifecycle lock apply) and verifies the daemon is RUNNING after start. UNKNOWN never authorizes launch. The policy order places DDNSTO before Adbyby, reversing the stop sequence.
- Added policy coverage for RUNNING/ABSENT/UNKNOWN and original-absence behavior, plus ordering assertions and static source contracts for the dedicated feature gate. Exact-SHA Actions will validate C policy, checker and XY-C1 compile; no local cross-build is available in this environment.

---

## 2026-12-03 — Correct FRP and DDNSTO CI source-contract assertions

- Exact-head CI for `7fd814bbb6ab7d562dc5a1dd56db27b32b003f3f` found two test-only checker defects. XY-C1 and the Process lifecycle job stopped before firmware compilation because the FRP checker incorrectly prohibited the intentional exit-3 `case` branch, although that branch maps to confirmed ABSENT. The DDNSTO shell regression passed, but its static checker incorrectly expected the lock invocation and action name to be adjacent even though the production shell command uses a line continuation and separate command arguments.
- Corrected the FRP contract to require the exit-3-to-ABSENT mapping and the DDNSTO contract to check the lock executor and locked status action independently. Production source is unchanged in this commit. Exact-head Actions will rerun both affected workflows.

---

## 2026-12-03 — Harden DDNSTO status tests and keep procfs trust fixed

- Exact DDNSTO run `47066206388` completed all shell lifecycle regressions, including the new RUNNING/ABSENT/UNKNOWN status cases, but its static checker stopped on an overly short status-action extraction: it ended at the inner `case` terminator before validating the UNKNOWN branch. The checker now scopes that block through the next `start)` action.
- Kept the production procfs root hard-coded to `/proc`. The test already injects its temporary procfs root before sourcing extracted helper functions, so making a privileged launcher trust an inherited `DDNSTO_PROC_ROOT` environment variable was unnecessary and weakened process-identity trust. Restored the stable lock-path fixture's newline format.
- Exact-SHA Actions on this correction will rerun the dedicated contract and shell suite; the previous run's shell suite itself passed, but the workflow as a whole failed the checker.

---

## 2026-12-03 — Fix DDNSTO status source-check escaping

- Review of the new status checker caught two over-escaped newline literals before the exact-SHA DDNSTO run completed: the wrapper-scope splitter and public dispatcher check were looking for literal backslash-n bytes rather than the source layout. Replaced them with a real Python newline/tab escape for scope extraction and a newline-independent dispatcher marker.
- This changes only the static checker expression; production DDNSTO status semantics and shell regression remain unchanged. Exact-SHA Actions are still authoritative.

---

## 2026-12-03 — Add a lock-serialized DDNSTO status contract

- Exposed `/usr/bin/ddnsto.sh status` using the launcher's existing exact executable-inode/UID/procfs process inventory. It returns 0 for RUNNING, 3 only for confirmed ABSENT, and 4 for UNKNOWN. The status action is NVRAM-independent and runs under the same persistent flock; path/prepare/flock/timeout/unexpected wrapper failures all become UNKNOWN (4), never false absence.
- Made `DDNSTO_PROC_ROOT` injectable while retaining `/proc` as the production default. Extended the dedicated shell regression with direct and public-wrapper RUNNING/ABSENT/UNKNOWN checks, NVRAM-independence and lock-path failure coverage; extended the checker source contract. The host regression has not yet run locally; exact-SHA Actions will provide executable verification.

---

## 2026-12-03 — Align FRP feature-gate check with its dedicated snapshot helper

- Exact-SHA XY-C1 run `47065420968` for `d9339da2992c1dc1f4fae733ae433f98a0995afc` failed at the firmware notification source checker, before firmware compilation. The checker incorrectly expected `APP_FRP` inside the generic snapshot function even though FRP has a dedicated `firmware_update_snapshot_frp_service()` helper; the existing dedicated assertion already verifies `APP_FRP` at the correct location.
- Removed only the misplaced generic-function expectation. FRP's actual feature guard and dedicated helper contract remain explicitly checked. No firmware Build/TRX/artifact was produced by the failed run.

---

## 2026-12-03 — Add FRP to firmware-update rollback snapshots

- Integrated the new FRP launcher status action (commit `42098ca0d6a816fba1093626351bd9a897780003`) into firmware preparation. APP_FRP builds now snapshot the complete managed FRPC/FRPS group using exact executable+argv+root-UID validation under the FRP lifecycle lock. Status exit 0 records RUNNING, exit 3 records ABSENT; lock/procfs/exec ambiguity poisons the full pre-teardown snapshot as UNKNOWN and aborts before service teardown.
- On rollback, only a previously active FRP group that is now definitely absent may be restarted. The existing launcher applies current per-role NVRAM enable flags and serializes start; a successful command is followed by a second exact status query so a disabled pair cannot be mistaken for a restored daemon. Restore ordering places FRP before TTYD, reversing the documented stop sequence.
- Added policy coverage for original-running/current-absent, still-running, unknown and originally-absent cases, plus reverse-order assertions and the firmware source contract. No local firmware/compiler or host test execution is available; exact-SHA host Actions and XY-C1 Build/TRX/artifact remain authoritative.

---

## 2026-12-03 — Expose a fail-closed FRP process status action

- Implemented a lock-serialized `/usr/bin/frp.sh status` action for firmware rollback. It reports exact managed-daemon presence as exit 0 (RUNNING), 3 (ABSENT), or 4 (UNKNOWN); procfs ambiguity, lock preparation/availability/timeouts and other unexpected wrapper statuses all map to UNKNOWN. The query bypasses NVRAM: configuration read failure cannot masquerade as an empty process inventory.
- Added direct and public-lock-wrapper regressions for RUNNING, ABSENT, UNKNOWN and lock-path failure. Extended the dedicated FRP source contract. The shell suite has not been run locally in this environment; exact-SHA FRP Actions are required for executable confirmation.

---

## 2026-12-03 — Add the part-053 shard to the machine-readable archive index

- Exact-head AI handoff documentation workflow #47064311766 on `9e0c9f57cb59900ef33a24b62506cea250092b1b` failed because the new archive shard was described in prose but omitted from the validator's required pipe-delimited index table. Archive contents and their blob SHA/byte/record counts were consistent; the inventory check correctly caught the missing row.
- Added the exact table row for `docs/dev-log/2026/12/part-053.md`. This commit should be validated by the exact-head documentation workflow before the rotation is considered closed.

---

## 2026-12-03 — Correct DNS Forwarder guard regression expression

- Follow-up to source commit `79942e644b7d39cc344e29d419c05166466e3200`: inspection of the newly committed checker caught double-escaped backslashes in its raw Python regex, which would have matched literal escape text instead of whitespace. Corrected the pattern before treating the queued regression as passing.
- The corrected expression was checked against the exact guarded `rc.c` case shape. GitHub Actions for this follow-up commit remain the authoritative execution result; no local Python run is claimed.

---

## 2026-12-03 — Guard the DNS Forwarder rollback hook for disabled builds

- Exact-head XY-C1 validation #47061402153 on source SHA `78ce044b7755bb1b01558b2036ee4bb4d060404d` failed in the production build: `rc.c:1876` referenced `start_dnsforwarder` while `APP_DNSFORWARDER` was disabled and therefore hid its public prototype.
- Wrapped the rollback callback assignment in the same `#if defined(APP_DNSFORWARDER)` feature gate as the declaration. A disabled build retains the process slot but has no callback to an unavailable symbol; enabled builds keep the existing checked service starter.
- Extended `scripts/check_firmware_update_notification.py` with a source-contract regression requiring the callback assignment to remain inside the feature guard. The checker is already executed by both Process lifecycle and XY-C1 validation workflows.
- This is a source repair; inspect exact-SHA Actions on the resulting commit. No local compiler or checkout was available, and no firmware L3 or hardware L4 claim is made until same-SHA Build/TRX/artifact and hardware evidence exist.

---

## 2026-12-03 — Restore ZeroTier after firmware-update abort

- Added APP_ZEROTIER tri-state snapshot/rollback using the launcher’s exact executable identity, `zerotier-one`. The script verifies `/proc/PID/exe`, argv and process start-time identity; the firmware path now snapshots that name before teardown and restores through `start_zerotier()`, retaining its checked NVRAM enable gate.
- Extended the complete snapshot baseline, reverse teardown-order regression and both firmware rollback source contracts to require the ZeroTier slot, daemon identity and starter.
- Exact parent-head Actions were queued/pending when this slice was prepared. Inspect the new commit’s exact-SHA runs before claiming verification. No local build or physical-router test was performed; hardware L4 remains unverified.

---
## 2026-12-03 — Restore TTYD after firmware-update abort

- Added an APP_TTYD tri-state process snapshot before firmware teardown using the script's exact daemon identity, `ttyd`. On abort, the existing restore policy restarts only an originally running, currently absent daemon through `start_ttyd()`, which retains the checked NVRAM gate and startup postcondition checks.
- Added the TTYD slot to the complete-snapshot baseline and reverse-teardown policy test. The Process lifecycle workflow now checks the snapshot identity, build-option gate, restore callback and test linkage.
- The exact parent-head Actions had not reached terminal status when this slice was prepared; inspect the new commit's Actions before treating the regression or firmware build as verified. No local build or physical-router test was performed; hardware L4 remains unverified.

---
## 2026-12-03 — Fix VPN client rollback declaration and close exact-head firmware validation

- Production source commit `b2a06efddbe424514ac18023923f003e279f1e01` adds the required static forward declaration for `restart_vpn_client_locked()` before the WAN/process-lifecycle wrapper calls it. The XY-C1 compiler had reported an implicit declaration and then rejected the later static definition; this is fixed in source, not hidden by a test-only change.
- Exact production-source Actions run #47052499104 on SHA `b2a06efddbe424514ac18023923f003e279f1e01` completed SUCCESS. `Build XY-C1`, `Verify TRX output`, and artifact upload all succeeded. Artifact `XY-C1-firmware-b2a06efddbe424514ac18023923f003e279f1e01`, ID `15693783439`, size 12,912,251 bytes. L3 is verified for this source tree; physical-router L4 remains unverified.
- Added a sequence of test-only fixes for stale VPN source checkers whose unrestricted signature search confused forward-declaration suffixes with function definitions. The VPN lifecycle source parser now handles complete identifier boundaries, prototype skipping, C line/block comments, and legacy K&R parameter declarations. Latest VPN server lifecycle regression #47054241108 is SUCCESS on current main `476ef557e077ab5abdcc927f9316f59ca9f591fc`.
- Process inventory and lifecycle fail-closed #47052499269 is SUCCESS on the production-source SHA; Process lifecycle regression #47052775550 is SUCCESS on `f27d5bae2d44a1040b15ab24bf9407ff7f9cc723`. The latter is not being misreported as a result for a different process-lifecycle implementation; following commits changed only the VPN checker.
- Other exact-source b2 checks observed PASS: DNSMasq #47052499256, Firewall #47052499229, WAN route status #47052499116, HTTPD security #47052499194, AP/router mode #47052499159, PPP options #47052499246, and NVRAM transaction audit #47052499189.
- Main checkpoint before this documentation commit: `476ef557e077ab5abdcc927f9316f59ca9f591fc`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No local checkout/compiler or physical router was available.
- Next P1 task: fix `flash_firmware()` abort rollback after the pre-`stop_misc()` teardown stages. Inventory exact pre-stop daemon identity and NVRAM-aware start hooks; snapshot tri-state and restore only daemons confirmed active. Do not blindly restart all optional services.

---

## 2026-12-03 — P1 firmware rollback and lifecycle validation

- Main checkpoint before this record: `d5899a6cbe21fe8c02dbc69a52fb45f10e4a98d2`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Latest production-source checkpoint: `d5899a6cbe21fe8c02dbc69a52fb45f10e4a98d2`.
- Confirmed source changes in this workstream: checked `detect_wan` snapshot/restore during firmware-update abort, shared VPN-server `xl2tpd` recovery after incomplete teardown, and PID 1 discarded-status checker hardening. The latest source also restores the VPN client after a partial firmware-stop failure.
- Exact-run observations: Process #47049624759 completed/success; PID 1 mdev #47049323462 completed/success; XY-C1 #47048323254 completed/success; VPN server #47049087972 completed/success. Each result is tied to its recorded head SHA.
- No local tests, MIPS build, or hardware test were run. Do not claim L3/L4 beyond the exact CI artifact evidence.
---

## 2026-12-02 — WAN abort monitor restoration and PID 1 initializer result contract

- Completed the WAN gateway-ARP monitor recovery path: `detect_wan` is snapshotted before `stop_misc()` and restored after firmware-update abort only if it had been running. Restoration uses current checked WAN identity/protocol and the same idempotent process-postcondition helper as normal WAN-up.
- `gw_arp_ping` read failure remains explicit; modem and non-DHCP WANs do not start the optional detector.
- Fixed the WAN source checker’s status-aggregation range after observing the exact failure on the earlier commit. The checker now anchors at the route-status merge statement. Follow-up commit: `aa41baa394980a4b2cce5e484575e751df1cda73`.
- Added a PID 1 source-contract check so integer-returning initializers cannot be called as bare statements and silently discard their return status. The source was patched in the same logical task if an unhandled integer-returning call was present; current scan: no remaining bare calls among init_time/init_nodes/init_mdev/init_sysctl.
- Main at checkpoint: `b8e1238da1a8ae08480638390858e8b92efe90f1`. Exact workflow states at checkpoint:
- Current main `b8e1238da1a8ae08480638390858e8b92efe90f1`: #47048344892 Process inventory and lifecycle fail-closed regression=queued.
- WAN checker fix `aa41baa394980a4b2cce5e484575e751df1cda73`: #47047005930 WAN route operation status regression=success.
- XY-C1 source baseline `4cab3a9928e24ca78b25caee2716ba9b13de37e3`: #47044551009 rstats persistence and signal lifecycle stability regression=success; #47044550670 IPv6 service-type checked-read regression=success; #47044550819 watchdog signal lifecycle stability regression=success; #47044550763 infosvr packet and signal lifecycle stability regression=success; #47044550662 RC kernel console loglevel NVRAM failure regression=success; #47044550600 PID 1 notification queue stability regression=success; #47044550936 Router mode NVRAM update failure regression=success; #47044550669 EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy=success; #47044550764 Adbyby download and dnsmasq configuration stability regression=success; #47044550752 AdGuardHome config security regression=success; #47044551005 vsftpd configuration publication stability regression=success; #47044550796 DNS Forwarder launch path stability regression=success; #47044551016 Inadyn fail-closed lifecycle regression=success; #47044550823 DDNSTO lifecycle stability regression=success; #47044550806 Router runtime NVRAM reset failure regression=success; #47044550681 iNIC signal lifecycle stability regression=success; #47044550606 Wireless radio state regression=success; #47044550750 FRP asynchronous startup lifecycle regression=success; #47044550919 GPIO button daemon startup and press timing stability regression=success; #47044551071 detect_internet signal lifecycle stability regression=success; #47044550856 HTTPD daemon lifecycle stability=success; #47044550772 Telnetd lifecycle serialization regression=success; #47044550921 WAN gateway ARP probe socket stability regression=success; #47044551086 detect_link signal lifecycle stability regression=success; #47044551542 OpenVPN client credential staging regression=success; #47044551004 HTTPD Authentication and Security Regression=failure; #47044550959 RC timezone environment NVRAM failure regression=success; #47044551055 AP/router mode checked-consumer regression=success; #47044551006 miniupnpd atomic configuration publication regression=success; #47044550727 Process lifecycle inventory - 4cab3a9928e24ca78b25caee2716ba9b13de37e3=success; #47044550939 Manual DDNS hostname result failure regression=success; #47044551061 ZeroTier lifecycle stability regression=success; #47044551029 USB modem WDM/NDIS physical identity stability=success; #47044551011 DNSMasq lifecycle stability regression=success; #47044550979 NFS daemon start and reload lifecycle regression=success; #47044550923 WAN route operation status regression=success; #47044550840 VPN server lifecycle stability regression=success; #47044550986 Samba share configuration stability regression=success; #47044551019 Crond daemon lifecycle stability regression=success; #47044551158 networkmap signal lifecycle stability regression=success; #47044550956 Firewall Startup Stability Regression=success; #47044550932 AliDDNS signed API transport security regression=success; #47044551246 Process inventory and lifecycle fail-closed regression=failure; #47044551419 SkipDBv2 Regression=success; #47044551089 AliyunDrive WebDAV lifecycle stability regression=success; #47044550947 USB storage hotplug stability regression=failure; #47044550966 NVRAM transaction boundary audit=success; #47044550874 WAN DHCP callback state stability regression=success; #47044550837 XY-C1 Firmware Validation=success. Its earlier exact firmware validation #47044550837 was recorded as Build/TRX/artifact PASS; do not extend L3 to later code without a matching firmware run.
- The earlier XY-C1 firmware-validation PASS is limited to SHA `4cab3a9928e24ca78b25caee2716ba9b13de37e3`; no later source tree is claimed as firmware-L3 verified. No physical hardware validation; L4 NOT VERIFIED.

---

## 2026-12-03 — Restore guest-isolation workflow dependency contract

- Beijing checkpoint time (UTC+8): 2026-12-03T13:50:34. This commit adds the guest isolation policy header and regression source back to the Wireless workflow's explicit source-path contract tuple. Both paths were still present in actual push and pull-request filters; the missing tuple entries had weakened the guard against future trigger omissions.
- The inline workflow checker continues to run the dedicated `check_guest_lan_isolation_status.py` source contract. This change does not alter firmware source.
- Local test execution was NOT RUN (no local checkout). Exact-head Wireless and AI documentation Actions are PENDING for THIS COMMIT.
---

## 2026-12-03 — Align shutdown recovery contracts with shared firmware-abort helper

- Commit `0231906ea829275b773c34cbb77e184ead9bc2b2` updates the Process lifecycle, USB storage and HTTPD consumers to assert the shared watchdog/GPIO/optional-SkipDBv2 recovery helper rather than old inline watchdog-only logic.
- At the last exact-head observation, AI handoff docs #47045377563 and workflow-size guard #47045377476 passed. Process #47045377616, HTTPD #47045377637, USB storage #47045377510 and XY-C1 #47045377552 were IN_PROGRESS. No latest-source firmware L3 claim.
---

## 2026-12-03 — Restore SkipDBv2 after firmware-update abort

- Source commit `4cab3a9928e24ca78b25caee2716ba9b13de37e3` extends firmware-abort recovery to restart optional SkipDBv2 through the checked `start_skipdbv2()` path while preserving the original preparation errno.
- SkipDBv2 #47044551419, GPIO button #47044550919 and Process inventory #47044550727 passed. Process lifecycle #47044551246 and HTTPD #47044551004 failed stale checker contracts; USB storage #47044550947 and XY-C1 #47044550837 were in progress before downstream contract correction.
---

## 2026-12-03 — Pin checked AP DHCP guest-isolation state

- Commit `d33c60f12685223430404c8ef6e276b2e795c605` strengthens the guest-isolation source checker to require checked AP DHCP reads, failure reporting, fail-closed fallback and the dedicated unknown-state regression.
- Wireless #47043668459 passed. Process #47043668510 failed on the then-stale firmware-abort checker.
---

## 2026-12-03 — Restore watchdog and GPIO button after firmware-update abort

- Commit `6b307b41aba193c2b3cafc077fb0c4958afbe6d5` adds a shared recovery helper on all four abort paths after `stop_misc()` is attempted; the initiating errno remains authoritative.
- GPIO #47043608926 passed. XY-C1 #47043608476, USB storage #47043608659 and HTTPD #47043608857 exposed stale checker assumptions, subsequently corrected by descendant commits.
---

## 2026-12-03 — Report unknown AP DHCP state in guest isolation

- Commit `efea440aa270502285e323dc9721d74ce8537991` replaces the unchecked AP DHCP boolean read with a checked selector, records read failures, and retains fail-closed drop-all INPUT behavior. Added `test_unknown_ap_dhcp_state_is_reported_and_dropped`.
- Process #47043008090 passed. Wireless #47043004682 was an empty failed run with no jobs; descendant Wireless #47044550606 passed. Commit `0285b39d46829ef069dc7f32ce42200c8482b00e` had removed new path-contract tuple entries, restored by this checkpoint.
---

## 2026-12-03 — Preserve LAN gateway when DHCP selector is unknown

- Commit `8752bf59ed8bedcf1fbc2827981c1d3eaeabb53e` makes runtime LAN gateway publication use checked DHCP server state and abort before metadata publication on UNKNOWN, avoiding an unintended switch from the lease gateway to static LAN address.
- Regression covers AP independence, DHCP/static choice, EIO and ENODEV. WAN DHCP callback #47042483208, Process #47042483318, AP/router mode #47042483205 and XY-C1 #47042483340 passed on this source SHA. Later product changes require their own L3 validation.
---

## 2026-12-02 — XY-C1 firmware build and TRX verification completed

- XY-C1 run #47040727386 on source/workflow checkpoint `37845ef252721770416ad72d5d6acd4abd740fd4` completed SUCCESS (GitHub Actions updated 2026-12-03T05:20:30Z). Host regression steps, production-input detection, `Build XY-C1`, `Verify TRX output`, and artifact upload all passed.
- Uploaded firmware artifact: `XY-C1-firmware-37845ef252721770416ad72d5d6acd4abd740fd4`, artifact ID `15688249960`, 12,911,174 bytes.
- Compared `37845ef...` with current pre-documentation main `19da89e81ce57b30c541f6d47d8f1754cff6c657`: the three descendant commits changed only `.github/workflows/nfsd-start-stability.yml`, `.github/workflows/watchdog-signal-stability.yml`, `SESSION_HANDOFF.md`, and `dev_log.md`. No production-source files changed, so the XY-C1 build validates the same production-source tree as main. Firmware L3 is VERIFIED for the source tree containing the PID 1 console-status fixes, NFS IPv4/IPv6 export ACL hardening, and CPU-watchdog restart policy.
- Exact supporting host checks: NFS daemon start/reload #47040152414 PASS on `e485c34248c9b5d35cffe6f45bc4a624164558d0`; NFS XY-trigger contract #47040874238 PASS on `11e9c6c89b8d84aa206e0531e0f46a95b1ef84cd`; watchdog signal lifecycle #47041216501 PASS on `0231381ce7c0e4c3869dcac1a5b89df05e4598b5`; AI handoff documentation contract #47041606668 PASS on main `19da89e...`. The same main SHA also passed MiniUPnP NFQUEUE packet framing #47041606619, UDP datagram receive framing #47041606592, select descriptor bounds #47041606679, and 802.1x event-loop signal/descriptor safety #47041606601.
- The first NFS policy run exposed an authoring error in two test-only C NUL literals (multi-character `'\\0'`); the follow-up changed them to the correct `'\0'`. The corrected NFS exact-source run #47040152414 passed GNU89/`-Werror` IPv4/IPv6 policy compilation and execution, NFS start/reload checks, and the sanitizer-backed shared wait-policy regression.
- Current main before this checkpoint was `19da89e81ce57b30c541f6d47d8f1754cff6c657`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Firmware L3 is verified by the same-production-tree comparison and completed Build/TRX/artifact run; physical-router/hardware L4 remains NOT VERIFIED. No local target build or physical-router test was performed.

---

## 2026-12-03 — Reject embedded-IPv4 NFS ACL forms and close the XY-C1 trigger gap

- NFS IPv6 export ACL formatting now rejects IPv4-mapped and deprecated IPv4-compatible addresses before applying the firmware's /48–/64 LAN prefix. Accepting these address forms and applying a broad IPv6 prefix could authorize clients outside the represented IPv4 endpoint.
- Regression cases cover dotted-decimal and hexadecimal spellings for mapped and deprecated-compatible addresses and verify rejected calls leave the output ACL empty. Source/test commits: `d4a568c7c81bf99c22a045b5d3601284dcb3d2ed` and `e485c34248c9b5d35cffe6f45bc4a624164558d0`.
- The exact NFS lifecycle workflow #47040152414 passed on `e485c34248c9b5d35cffe6f45bc4a624164558d0`, including compilation/execution of the IPv4/IPv6 export ACL policy regression. The same NFS lifecycle workflow #47040874238 passed on trigger-fix SHA `37845ef252721770416ad72d5d6acd4abd740fd4`.
- Review found that XY-C1 production-input filtering omitted the NFS policy header and test. Commit `37845ef252721770416ad72d5d6acd4abd740fd4` adds both exact paths; `11e9c6c89b8d84aa206e0531e0f46a95b1ef84cd` adds an NFS workflow assertion to prevent regression. Commit `0231381ce7c0e4c3869dcac1a5b89df05e4598b5` extends the same source-filter contract to `services.c` and the CPU-watchdog policy/test.
- XY-C1 run #47040727386 on `37845ef252721770416ad72d5d6acd4abd740fd4` passed host regressions and production-input detection; Build XY-C1 remained IN_PROGRESS and TRX/artifact steps PENDING at the last poll. Firmware L3 is NOT VERIFIED until Build, TRX verification and artifact upload all succeed on the same run.
- Current main before the next documentation checkpoint was `0231381ce7c0e4c3869dcac1a5b89df05e4598b5`. Exact-main watchdog signal lifecycle #47041216501, AI handoff #47041216511 and workflow-size guard #47041216560 all passed. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no physical-router L4 validation was performed.

---

## 2026-12-02 — Fence daemon process identity across procfs generations

- SmartDNS's process identity now brackets `/proc/PID/exe` and NUL-delimited argv reads with matching `/proc/PID/stat` start-time observations. A PID recycled between those reads returns UNKNOWN instead of combining old executable metadata with the replacement argv. The regression forces PID reuse mid-read and verifies no signal is emitted. Follow-ups restored the confirmed-absence helper, made the race marker filesystem-backed so it survives command substitution, fixed the SmartDNS checker function boundary, and moved the DNSMasq checker assertion to the extracted start-time reader.
- AliDDNS keeper identity now uses the same pre/post start-time fence around argv inspection. Its race fixture changes the procfs generation while the NUL-to-LF conversion runs in command substitution; the helper returns UNKNOWN. A later slice tightens the task-state whitelist and rejects an invalid `Q` state.
- ZeroTier process identity now rejects non-kernel task-state bytes and treats malformed procfs identity as UNKNOWN; the test asserts stop emits no signal and does not wait. The earlier start-time fencing and checker escape correction are in the parent chain.
- Corrected exact-head evidence: SmartDNS DNSMasq #47023739377, Process lifecycle #47023739421, Process inventory #47023739358 and USB storage #47023739468 PASS on `f1b1a9c1b408c9126262e7592ce9914e2fb2326e`; AliDDNS #47023647999, HTTPD #47023647960 and Process inventory #47023647891 PASS on `dbc04c149662169880d99fdbc42302e750e32c00`; ZeroTier #47023880578, Process inventory #47023880512 and WAN route #47023880590 PASS on `4f73126b98def515f9731ab1190f65f69bdcf6d1`.
- Exact latest production-source XY-C1 #47023880707 on `4f73126b98def515f9731ab1190f65f69bdcf6d1` remained IN_PROGRESS during setup/ccache, before Build XY-C1; TRX verification and artifact upload were PENDING. No firmware L3 or hardware L4 claim. No local cross-build or physical-router test was performed.
- Main before this checkpoint commit: `4f73126b98def515f9731ab1190f65f69bdcf6d1`; backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`. Earlier checker/fixture failures were corrected on descendant commits; the PASS entries above identify the exact successful SHAs.

---

## 2026-12-02 — RC notification queue hardening and validation

- Added bounded EINTR retry wrappers for privileged queue open/openat/fstat/fchmod/unlinkat operations and set O_CLOEXEC on queue directory/marker descriptors.
- Changed marker validation to expose a separate known-unsafe flag; transient EPERM/EINTR/EIO probe failures remain UNKNOWN and must not cause queue or completion marker deletion.
- Hardened PID 1 dequeue, pending-tail cleanup, completion-marker cleanup and notifier rollback; preserved incomplete markers on uncertain probes and scheduled retries.
- Added regressions for interrupted syscalls/sleeps, openat EPERM, known-unsafe symlink/mode entries, retry exhaustion, batch-tail stale marker removal, and rollback cleanup.
- Updated HTTPD, Process Lifecycle, RC queue and XY-C1 workflow contracts/path filters. Queue PASS recorded on 8eef29..., 366adf..., f496ee...; HTTPD PASS recorded on 43a798...; Process Lifecycle PASS recorded on bb017... and 1b2...; see SESSION_HANDOFF.md for exact run IDs and the latest re-check status.
- Lifecycle checker fix: bb017ae9c77a86dc16a73df563c143a80d2886ad.
- Main checkpoint entering this doc update: d4a568c7c81bf99c22a045b5d3601284dcb3d2ed; backup/pre-plugin-overhaul-2026-11-14 remained 72f4f157a084f8184b9597ca5bf334b8080e5807.
- No-op SHA 189f1552bef6dd122e885cd6421de430600ec071 had the same tree as its parent; actual CLOEXEC implementation is a6f3b31a4ec24fc9e842b3e76eaf30f7fe825f82.
- Physical XY-C1/L4 testing was not performed. The console retry wait was reviewed but left unchanged because PID 1 blocks main event signals during the backoff; no defect was demonstrated.

## 2026-12-02 — Gate MiniUPnP startup and keep restart under one lifecycle lock

- Closed a WAN/firewall prerequisite defect: a failed WAN interface setup or firewall rebuild could still call `update_upnp()`; if miniupnpd was absent, that refresh path would launch it despite the prerequisite failure. `update_upnp_no_start()` now refreshes/signals an already-running daemon but skips an absent daemon; successful WAN/firewall startup retains the normal update/start behavior. GNU89 policy coverage checks absent/running/unknown states and invalid start-policy values.
- Closed a lifecycle-lock ownership defect in `restart_upnp()`: its firewall callback formerly entered public `restart_firewall()`, which called a public MiniUPnP update API. POSIX fcntl record locks are process-associated, so the nested API's unlock could release the outer restart lock prematurely. The callback now uses `restart_firewall_rules()` and the already-locked `start_upnp_locked()`; it never recursively acquires or releases the lock. Host tests cover success, firewall failure, AP mode and invalid policy.
- The restart wrapper also stopped claiming every failure meant miniupnpd was still active; `bde13f9e4266128dc0c1c04560878fb140af005a` now logs a neutral restart-sequence failure and pins that contract in the standalone and workflow checkers.
- Production source commits: `a51c7de2c17246a33695621439bb9208d76197f4` and `b8a6b34d70fe41712040b5cb928d868ab459dee0`. Checker/log follow-ups: `7df55bf48b828743b50abdd0b4d70c3b55c4461b`, `b205a57ad1c3c1d2676249f002281859a2acfbaa`, `fe024725ce7d10c28d0c857079282aec0e3790dd`, `f87386c7319c8407844f42a46b06ff37f9c19f41`, `ce62b6d23963c05a64aea47248189470fa5fddad`, `17a8628050a4acf01bd5f89bec960344f16f7774` and `bde13f9e4266128dc0c1c04560878fb140af005a`.
- Exact production SHA `b8a6b34`: MiniUPnP #47011425471, Firewall Startup #47011425578 (compiled restart-result regression included), WAN route #47011425445, WAN DHCP #47011425823 and Process inventory #47011426247 passed. Its Process integration run #47011425755 exposed a stale mode-lookup assertion; checker-only descendant #17a8628 passed #47011919454. Production-source SHA `bde13f9`: MiniUPnP #47012487434, Process #47012487463, WAN route #47012487405, AI docs #47012487600 and workflow size #47012487432 passed.
- Current-source XY-C1 #47012487464 / job 143933601541 on exact `bde13f9`: setup passed; Build in progress; TRX and artifact upload pending. No firmware L3 or hardware L4 claim. No local firmware build or physical-router test was run. Root log remains at 102 records; no rotation.
- Documentation follow-up: the missing `## Active task` / `## Verification boundary` headings were restored in `5964e13d4ce9533ea753255192fef3700fbe8a91`; exact handoff validation #47013159504 PASS, then latest-main contract #47013273661 PASS on `256f7e6e34aea530c77a1ff8b87382990f47c177`.

---


## 2026-12-02 — Protect watchdog singleton lock in sticky /tmp

- Security review found that the watchdog's root-owned mode-0600 singleton file was still replaceable when placed directly in `/var/run`: that directory is intentionally 0777 and non-sticky, so an unprivileged user can unlink or rename entries. A private child directory below the same non-sticky parent remains vulnerable through its parent entry.
- Final source commit `e7508d81dded9677065e7b2e1b95ca409ce9a7cb` moves `WD_LOCK_FILE` to `/tmp/watchdog.lock`. PID 1 provisions `/tmp` as a sticky mode-1777 tmpfs; `dev_init.sh` now exclusively pre-creates the root-owned mode-0600 lock before `mdev -s`. The watchdog retains no-follow, owner, mode, link-count and flock validation. Shell and source-contract regressions bind the lock path and creation ordering.
- Intermediate same-slice commits `2d69c0070e9b949af04e4d3616699a3aaba23576` (direct `/var/run`) and `7a1f7e8b09a8128f8f36b263df64cec5442d2e43` (private `/var/run/.watchdog`) were superseded after review showed the parent directory remained non-sticky. The final correction was a separate atomic commit; no force push or backup mutation.
- Exact SHA `e7508d81dded9677065e7b2e1b95ca409ce9a7cb`: Watchdog signal lifecycle #46998827473 PASS; PID 1 mdev security #46998827546 PASS; Process lifecycle #46998827435 PASS; USB storage #46998827549 PASS; Process inventory #46998827543 PASS (artifact #15668548633); NVRAM boundary #46998827385 PASS; AI handoff docs #46998827395 PASS on the pre-documentation tree.
- Exact-head XY-C1 #46998827581 / job 143885518293 remained IN_PROGRESS at `Build XY-C1`; TRX verification and artifact upload were PENDING at the last poll. Do not claim firmware L3 until Build, TRX and artifact all succeed on this exact source SHA. No local firmware build or physical-router test was run; L4 remains NOT VERIFIED. Root log had 100 complete records before this entry and now has 101, so no rotation is required.

---

## 2026-12-02 — Fail closed on WISP association and required USB RAS underlay failures

- `start_wan()` had a status-domain bug: `launch_wanx()` mixed AP-client association timeout with physical IPv4 setup status, while PPPoE intentionally tolerates a missing physical lease. As a result, PPPoE could continue without a ready WISP/AP-client link. Added `wan_apcli_wait_status_if_needed()` and explicit gates for USB RAS PPP, ordinary PPPoE/PPTP/L2TP and IPoE; a WISP wait error now sets WAN error state, restores WAN runtime identity and skips protocol activation. The physical `launch_wanx()` helper no longer owns the AP-client wait.
- USB modem RAS previously continued into firewall/RAS launch after required physical setup failure. PPTP/L2TP now abort and restore WAN identity; PPPoE retains best-effort handling for a missing physical IPv4 lease. Both regular PPP and USB RAS use the shared `modem_wan_start_ppp_physical_failure_is_fatal()` policy.
- Regression coverage: AP-client caller contract checks all three WISP gates; modem policy C test verifies the four-case PPPoE/non-PPPoE truth table and RAS abort/best-effort outcomes. Updated WAN route, firewall and DHCP callback source contracts to bind to the new helper.
- Source commits: `427906e304a6cf47a8f42b74e8c03728f7f2d3b6`, `72c5a66043b26f9b0557e1fd9c1af311b78f7da9`, `8bf04b2ae6cc985091d3d4312e036c063d68878a`, `5549f70fa8e28cd851aeaf4da696ea24c9bf58c1`. Checker/doc follow-ups: `5973520f53d595a02218d71e7e3f71846a5d01fc`, `63751c87f147078b5e4784d0d0be7e879afb53ca`, `cd8152a8a622042c9165d16b1eef382bd201811a`, `47d06405194af1c3ccf3921f86805a1da2f8e888`, `1521ba1643788df6874f905f920a6da29e9d7ff7`.
- Exact Actions: on `1521ba1`, WAN DHCP callback #46987433372 PASS, AI handoff docs #46987433404 PASS, and workflow size guard #46987433417 PASS. On `5973520`, WAN route status #46986755651 PASS. On source tree `47d0640`, Process lifecycle #46987342082, NVRAM boundary #46987342039, AP/router checked-consumer #46987342048 and USB WDM/NDIS #46987342049 PASS. XY-C1 #46987342145 / job 143844571769 was still building; TRX/artifact pending. No firmware L3 or physical-router L4 claim.
- Several earlier red CI results were stale source-contract/test-quality mismatches and were repaired; the final relevant WAN route and DHCP callback contracts above passed. No local firmware build or hardware test was run. Main before the handoff commit: `1521ba1643788df6874f905f920a6da29e9d7ff7`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-03 — Finish VPN firmware rollback snapshot/lock slice and repair CI contracts

- Firmware rollback now captures VPN client/server endpoint state before teardown, restores endpoints in reverse dependency order (server before client), and fails closed when endpoint/config/process state is UNKNOWN. L2TP state is distinguished from shared `xl2tpd`: the client requires its ownership marker and confirmed up callback; the server requires its own L2TP ownership marker. Source commits: `48d953dab9e4d8d280a25087670e426974ca9a92`, `85777efb34cbcd13bfdec0b72cc99696780e79eb`, and `f0a66da128631c16ded8dbc001fcc25b1d97eaa3`.
- `2f0d64ca422bd2b0108f7532a2cba9c63fe01ad6` acquires the shared VPN lifecycle lock before the firmware-update snapshot and holds it through client/server/residual teardown. Snapshot failure releases the lock while preserving the original error.
- `646665855420027f129d64ebd679cb6294329ce9` makes an enabled OpenVPN profile UNKNOWN/ENOTSUP in builds without the OpenVPN backend; it can no longer fall through to a PPTP/PPPoE process check.
- Exact SHA 646: VPN server lifecycle #47090533990, NVRAM transaction boundary #47090533868, Process inventory #47090533972, OpenVPN credential #47090533825, PPP options #47090533965, DNSMasq #47090533953, Firewall startup #47090533876, WAN route #47090533874 and AP/router checked-consumer #47090533996 PASS.
- The first Process lifecycle #47090533832 and HTTPD #47090533994 runs exposed stale assertions that compared teardown against the first lock-release occurrence (the snapshot-failure path). Checker/workflow-only commit `c79ddd96e38c99b070406d2f331155ab33ae2288` switched those checks to the final release. Exact reruns: Process lifecycle #47091196516 PASS, HTTPD #47091196557 PASS, AI handoff docs #47091196599 PASS and workflow-size guard #47091196506 PASS.
- XY-C1 run #47090533879 / job 144197976997 passed preceding host checks and production-input detection, but `Build XY-C1` remained IN_PROGRESS; TRX verification and artifact upload were PENDING at this checkpoint. Firmware L3 is NOT VERIFIED. Physical-router L4 is NOT VERIFIED; no local target build or hardware test was performed.
- Current main: `c79ddd96e38c99b070406d2f331155ab33ae2288`; latest production-source SHA: `646665855420027f129d64ebd679cb6294329ce9`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

