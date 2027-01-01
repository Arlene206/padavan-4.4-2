## 2027-01-01 — Model Aria2 restart in the Optware controller fixture

- Parent main: `3cc995f4d46aa6ea214338f77a17cc8a9dafc4e6`. Process-inventory workflow #53115711236 passed its preceding process inventory, C compilation, GNU89, ASan, UBSan, scanner and lifecycle regression steps, then the Optware lifecycle lock test failed with `aria2.runner: 71: func_restart: not found`. The isolated controller fixture stubs start/stop/reload and extracts only the dispatcher. Aria2 now routes restart through standalone `func_restart()`, which was missing from that fixture.
- Added a fixture restart stub implementing `func_stop || return $?` followed by `func_start`, allowing the existing test to verify failed-stop status propagation and that start is not called. Added a checker assertion to require this stub.
- Production Aria2 source is unchanged. Exact process-inventory workflow must be rerun on this SHA. No local shell/Python execution is claimed.
- Result: THIS COMMIT.

---

## 2027-01-01 — Point Aria2 restart contract assertions at their actual fixture

- Parent main: `6eedb1cb794ee8c33a73a4c05840e9284be03c6a`. Exact Aria2 run #53115711238 passed all shell syntax checks and then failed the Python source checker at the assertion for the restart PASS marker. The checker read `aria2_process_identity.sh` into `test`, but the restart preflight regressions and PASS marker are in `aria2_nvram_read_fail_closed.sh`; all runtime steps were skipped.
- Added a dedicated `nvram_test` input in `scripts/check_aria2_process_identity.py` and redirected the five restart fixture assertions to it. The restart function order assertion had already advanced successfully after the prior parser-boundary correction.
- Production source and shell fixtures are unchanged. Exact-head Python checker, Optware lock, checked-NVRAM restart, and process-identity workflow must rerun.
- Result: THIS COMMIT.

---

## 2027-01-01 — Make Aria2 restart checker independent of blank-line formatting

- Parent main: `8b2ba5b7fb467fd659095f1dbe2464d79c22d2f5`. Exact run #53115521755 passed all shell syntax checks, then failed the Python source checker with `ValueError: substring not found` at the expected two-newline delimiter after `func_restart()`. The source has an extra blank line before the top-level case dispatch; production source was not implicated and all runtime regression steps were skipped.
- Relaxed the checker to delimit the function at its unindented closing brace, independent of whitespace before the next top-level construct.
- No Aria2 production/test shell changes in this follow-up. Fresh exact-head Python checker, Optware lock, checked-NVRAM restart and process lifecycle Actions are required.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve Aria2 during restart NVRAM preflight failure

- Parent main: `a536cd6de97a681a29e5186ba12e9c45850a07d0`. Aria2 restart called `func_stop()` before `func_start()` read checked NVRAM selectors `aria_pport`, `aria_rport`, and `http_proto`; a transient backend failure could stop a healthy daemon without valid replacement settings.
- Added `aria_prepare_start_settings()` / `aria_clear_start_settings()` and `func_restart()`. Restart reads all selectors before stopping the daemon and reuses the snapshot without a second read. Failed preflight and failed stop clear cached settings.
- Extended `aria2_nvram_read_fail_closed.sh` with active-daemon fault injection for each selector plus a successful one-read snapshot-reuse case. Wired the fixture into `aria2-process-identity.yml` for syntax/runtime execution and strengthened the source checker.
- Static review only; no local checkout or shell/Python runner is available. Exact-head Actions are required. No firmware/TRX or physical-router L4 claim.
- Result: THIS COMMIT.

---

## 2027-01-01 — Align Shadowsocks backup source checker with extracted validation helper

- Parent main: `bb52eb7d1e394ce47698407024641facbe36512d`. Exact Shadowsocks run #53115176300 passed shell syntax, startup status, DNSMasq cleanup, process lifecycle, lifecycle-lock regressions (including all new backup-selector cases), and adblock publication. Its final Python source-contract step failed because one assertion still searched for the “Backup server is not configured” diagnostic in `ressp()`, although validation had been correctly moved into `ss_read_backup_server()`.
- Updated that one stale checker assertion to inspect the new helper. Production source and shell tests are unchanged. AI handoff #53115176356 and process inventory #53115176319 passed on the parent; #53115176314 and XY-C1 #53115176374 were still pending/in progress at the last poll.
- Fresh exact-head Shadowsocks and AI handoff Actions required. No local Python/shell test is claimed.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve an active iperf3 server when restart binary preflight fails

- Parent main: `869e4425d50aada9b3fd63d40737f8d10da2adc8`. `func_restart()` previously stopped the current server before `func_start()` discovered that `IPERF3_BIN` was missing or no longer executable. The stop succeeded, then startup returned 127, leaving the service unavailable.
- Added `iperf3_check_start_binary()` as the shared start preflight; both direct start and restart use it. Restart now validates the replacement executable before entering the teardown path, while `func_start()` repeats the check after teardown to reject a binary that disappears later.
- Added a process-lifecycle regression with an active verified server, temporarily removed execute permission from the replacement image, and required status 127 with the original procfs process intact and no signal/launcher event.
- Static patch review only. This environment has no local checkout or shell runner; exact-head `iperf3-process-lifecycle.yml` is the test gate. No firmware/TRX or physical-router L4 claim.
- Result: THIS COMMIT.

---

## 2027-01-01 — Restore the rolling development log after checkpoint regression

- Exact handoff checks #53114445711 on b48de3068b3aaab6878b7ab5ef06668a54159163 and #53114533059 on 6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6 both failed because the root dev_log.md had been replaced by a one-entry/two-entry excerpt, despite the previous full rolling log remaining available at ancestor 9da84ad127119d2732ac0c47fd6f2ae1d9ebe368 (133,835 bytes; 109 dated records).
- Restored the full prior root log verbatim, then prepended the DNS Forwarder preflight entries and this recovery record. The 101 existing archived shards and INDEX.md are left untouched; no historical entry or archive was rewritten.
- Recheck the AI handoff documentation workflow on this exact commit. Result: THIS COMMIT.

---

## 2027-01-01 — Check DNS Forwarder replacement executable before restart teardown

- Parent main: `b48de3068b3aaab6878b7ab5ef06668a54159163`. Review of the NVRAM-snapshot restart transaction found it did not verify `/usr/bin/dns-forwarder` remained executable. A removed or permission-damaged replacement binary would still be discovered only after the old daemon was stopped.
- Added executable preflight inside `dns_forwarder_prepare_start_config()`, before configuration capture and before restart's stop. The lifecycle test removes execute permission while a verified old process is present and asserts status 127, no PID-scoped signal, and no replacement launch.
- Updated the source-contract checker for executable-check ordering and the new regression marker. Exact DNS Forwarder workflow #53114533113 on SHA `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6` PASSED, including shell syntax, lifecycle fixture, and the checker. No local execution is claimed.
- Result: `6767c9111bb2c8d46fa5509b1f12b8f329ad2bd6`.

---

## 2027-01-01 — Preflight DNS Forwarder restart configuration before stopping the daemon

- Parent main: `9da84ad127119d2732ac0c47fd6f2ae1d9ebe368`. The locked restart path validated only the enable selector before calling `func_stop()`. `func_start()` then read bind address, port and upstream server, so a transient checked-NVRAM failure could leave a working DNS Forwarder daemon stopped without a replacement.
- Split the launch path into `dns_forwarder_prepare_start_config()`, `dns_forwarder_launch_prepared()`, and the `func_start()` wrapper. Enabled restart captures all three settings before teardown; the prepared launch reuses the immutable snapshot, and the wrapper clears cached settings on every launch outcome. If stop fails, restart clears the snapshot and returns the stop status.
- Added active-daemon restart fault injection for enable/bind/port/server NVRAM reads. Each case requires no PID signal and no launch. A successful restart asserts exactly one checked read per selector. Updated `scripts/check_dns_forwarder_launch.py` to enforce source order and rollback wiring.
- Exact DNS Forwarder workflow #53114445598 on SHA `b48de3068b3aaab6878b7ab5ef06668a54159163` PASSED, including the lifecycle fixture and source checker. The AI handoff job failed only because the root log was truncated to one complete entry; this is repaired above.
- Result: `b48de3068b3aaab6878b7ab5ef06668a54159163`.

---

## 2027-01-01 — Fix DDNSTO source-checker guard ordering

- Parent main: bdc0873c6911bc1e6cd3556ce9a8fe491b7f39cc. Exact run #53114149967 passed both shell syntax checks and the entire DDNSTO lifecycle fixture, including the restart preflight cases. The Python checker then failed with NameError because the newly inserted helper-sed guard called require() before that function was declared.
- Replaced that early require() call with a direct assert. The source checker now validates each helper extraction line has exactly one trailing POSIX continuation without relying on later definitions.
- This is a test-checker-only correction; production code and lifecycle shell fixture are unchanged. Fresh exact-head DDNSTO Actions are required.
- Result: THIS COMMIT.

---
## 2027-01-01 — Guard DDNSTO test helper sed continuations

- Parent main: c6c8079bf6e57e19e00bb01ad60a9a0756a54d3c. Exact DDNSTO run #53114044951 on c6 passed both shell syntax checks, the full DDNSTO lifecycle fixture including restart preflight regressions, and scripts/check_ddnsto_lifecycle.py. AI handoff #53114044912 also passed.
- The prior two fixture commits had left a repeat-prone quoting hazard in test setup; the corrected three helper lines now all end with one continuation slash. Added a Python source-contract guard that rejects a missing or doubled trailing slash for any imported helper.
- No production source change. Fresh exact-SHA DDNSTO run is required to validate this checker guard.
- Result: THIS COMMIT.

---
## 2027-01-01 — Correct the remaining DDNSTO helper-extraction continuation

- Parent main: `2e6f09501c8dc32cc6b4535be4be9596541298c4`. The previous sed continuation fix corrected the new prepare and launch helper entries but left the clear-settings helper entry with two trailing backslashes. Sed would still receive a literal backslash argument and fail before exercising lifecycle assertions.
- Corrected the final extraction line so all three newly added helpers use the same single-backslash newline continuation as the existing entries.
- DDNSTO production source is unchanged. The restart preflight code from `be976ce...` remains unverified until the exact-head lifecycle run passes.
- WireGuard lifecycle #53113624556 and AI handoff #53113624506 passed on `2b49aa6...`; XY-C1 #53113624567 was host-only with Build/TRX/artifact skipped. Process lifecycle #53113624731 was still running at last poll.
- No local shell/Python execution is available.
- Result: THIS COMMIT.

---
## 2027-01-01 — Fix DDNSTO lifecycle fixture sed continuation

- Parent main: `be976ce7b83bb29be90ae83e198b6f1ae9ca6498`. Exact DDNSTO lifecycle workflow #53113853565 passed both `sh -n` steps, then failed before executing assertions: `sed: can't read \\\\: No such file or directory`.
- The three newly inserted helper-extraction options had two trailing backslashes before the newline rather than one shell continuation character. Corrected the two added entries to use the same single-backslash continuation as the surrounding `sed -n` arguments.
- No production source change. The DDNSTO restart preflight implementation in `be976ce...` remains unverified until a fresh exact-SHA workflow passes.
- WireGuard lifecycle #53113624556 and AI handoff #53113624506 on parent `2b49aa6...` both PASS. XY-C1 #53113624567 was host-only: firmware Build, TRX verification and artifact upload skipped. Process inventory fail-closed #53113624731 was still in progress at last poll.
- Static correction review only; no local shell/Python runner is available.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve a running DDNSTO daemon on restart preflight failure

- Parent main: `2b49aa6df1b1bd9fc0adf72cd7bb2f8475c5b0fa`. The locked `restart` dispatch read `ddnsto_enable`, stopped the daemon, then called `start_zero()`; only after teardown did `start_zero()` check the installed executable and fetch `ddnsto_id`. An unavailable binary, failed checked NVRAM read, or empty replacement identity therefore left a healthy existing daemon stopped.
- Split the start transaction into `ddnsto_prepare_start_config()` and `ddnsto_launch_prepared()`. The preflight validates the executable and captures the checked identity; restart now completes it before `stop_zero()`, reuses the single captured identity after the stop, and clears it if teardown fails. Direct start retains its prerequisite-before-stop ordering; disabled restart remains stop-only.
- Added host-fixture cases for restart with a missing executable and a failing identity read, asserting the old daemon remains running with no signals or launch. Successful restart now asserts one checked identity read. Updated `scripts/check_ddnsto_lifecycle.py` to enforce preflight → stop → prepared launch and test markers.
- No local checkout, shell runner or Python checker was available; exact `ddnsto-lifecycle` Actions are required. No firmware/TRX or hardware L4 claim for this SHA.
- Result: THIS COMMIT.

---

## 2027-01-01 — Correct WireGuard restart failure injection status

- Parent main: `787599137ad6eb71a0a21972486cec217ddf1ce8`; exact WireGuard lifecycle run #53113375320 failed at its shell fixture, after POSIX syntax checks passed.
- The failure was caused by the new test overriding `WG_TEST_NVRAM_FAIL_KEY=wireguard_peerip` while inheriting the fixture's `WG_TEST_NVRAM_FAIL_STATUS=0`. The mock NVRAM command thus returned success with an empty value and the production validator correctly returned status 2; the fixture expected an injected status 1.
- Set the failure status explicitly to 1 for that restart-only fault injection. Strengthened `check_wireguard_boot_start.py` to reject this class of ineffective zero-status failure injection.
- AI handoff #53113375307, WireGuard private configuration staging #53113375005, and process inventory #53113375003 passed on the source SHA; process inventory fail-closed #53113374997 was still running at the previous poll. Fresh exact-head WireGuard and docs Actions are required for this correction commit. No local tests were run.
- Result: THIS COMMIT.

---

## 2027-01-01 — Preserve an active WireGuard tunnel when restart preflight fails

- Parent main: `cb2a7784cedff896b2058d0749088fda25b23eb2`. The locked WireGuard restart path previously ran `stop_wg` before runtime authorization and before reading all required replacement settings. A transient checked-NVRAM/utility failure could remove the working tunnel and then prevent its replacement from starting.
- The shell lifecycle path now checks authorization and all required commands, captures the four required NVRAM settings once under the lifecycle lock, and reuses that snapshot after a successful stop. Start and restart both use the same preflighted configuration; secret-bearing shell variables are cleared after the attempted start or failed teardown.
- Added an end-to-end shell fixture that injects failure at `wireguard_peerip` while the current interface is up, then verifies the interface, firewall, fwmark, route and packet-mark rules remain and that no `ip`, `wg` or `iptables` side effect occurs. Updated the WireGuard boot/lifecycle source checker to enforce the order and snapshot reuse.
- Static source/fixture construction review only; no local checkout, `sh -n`, shell test or Python checker execution is available. Exact-head WireGuard lifecycle and AI handoff Actions are required after commit. No firmware/TRX or physical-router L4 claim for this new SHA.
- Result: THIS COMMIT.

---

## 2027-01-01 — Record BusyBox procps fix and exact-head validation checkpoint

- Product-source SHA: `cd71a7c5106acbd397b2eeac8cd042b703566d8a`; handoff/log update parent: `cd71a7c5106acbd397b2eeac8cd042b703566d8a`. The scanner now copies `procps_stat_comm_bounds()`'s exact first-command-byte pointer; the Python source contract rejects the former `comm1 + 1` off-by-one and the C parser suite now includes a valid empty-comm PID/start-time fixture.
- Exact-head Actions on the product SHA: BusyBox procps stat regression #53110260323 PASS (48/48); process inventory/lifecycle fail-closed #53110260356 PASS (158/158); process lifecycle inventory #53110260282 PASS (5/5); USB storage hotplug #53110260275 PASS (70/70); NVRAM boundary audit #53110260285 PASS (25/25); AI handoff #53110260278, HTTPD #53110260293, 802.1x #53110260373 and all six listed MiniUPnP packet/parser tests PASS.
- XY-C1 Firmware Validation #53110260280 is exact-head and still IN_PROGRESS at 59/66; Build step 60 is running, TRX verification and artifact upload are pending, with no failure observed. No firmware L3 or router hardware L4 claim until the exact-source Build/TRX/upload steps finish.
- Targeted continuation review of the BusyBox process-name callers and PID 1 synchronous recovery-shell/event-loop paths did not find another confirmed defect; no speculative source edit was made. No local checkout or local GNU89/ASan/UBSan/Python/docs-validator execution is available.
- First task next: poll #53110260280 and investigate its first failed step if any; then continue a distinct evidence-backed P1 RC/PID1 result-propagation or service-lifecycle item. Preserve backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Result: THIS HANDOFF CHECKPOINT COMMIT.

---

## 2027-01-01 — Fix BusyBox procps comm first-byte loss

- Parent main: `14c190708661f8911ad0f9908206d871e7f92dc1`. The stat parser returns `comm_start` at the first command byte (`open_paren + 1`), and its regression checks the exact bounds/bytes. Production `procps_scan()` incorrectly passed `comm1 + 1` to `safe_strncpy`, dropping the first character from every scanned process. The source-contract checker had preserved the same wrong offset and masked the integration defect.
- Changed the production copy to use `comm1` unchanged. Updated `scripts/check_busybox_procps_stat.py` to require that exact pointer and reject the old offset. Added an empty-comm stat record test proving PID-bound start_time parsing remains valid for the kernel's empty comm representation.
- Static in-memory preflight PASS. No local checkout, so C/ASan/UBSan and Python checker execution were not run. Fresh exact-head BusyBox procps stat and Process inventory/lifecycle Actions required. No firmware/TRX or hardware L4 claim.
- Parent exact-head Process inventory/lifecycle run #53109655534 passed all 158 steps; that result predates this fix.
- Result: THIS COMMIT.

---

## 2027-01-01 — Repair Process lifecycle workflow YAML and fixture assertions

- Parent main: `59830781201b740fe01a26d102d0c21181df00bf`. The previous workflow-only correction `59830781201b740fe01a26d102d0c21181df00bf` put its added Python assertions at YAML document root. Exact push run #53109541105 failed before job creation (zero jobs; GitHub displayed the workflow file path). The prior run #53109367642 on `b01b89e...` confirmed the fixture-order NameError.
- Removed the invalid root block. Kept the `process_inventory.c` regression fixture immediately after loading production source and added checks inside the intended Python step for dead-state PID reuse, disappearance, recheck failure, and missing PID/comm delimiter. Each named C test must be present and invoked.
- Static preflight PASS for top-level YAML layout, fixture assignment-before-use, and assertion placement. No local checkout/YAML validator/test runner; Python/C tests and docs validator not run locally. Fresh exact-head Actions required.
- No product C/C-test change, firmware/TRX or hardware L4 claim. Result: THIS COMMIT.

---

## 2027-01-01 — Repair Process lifecycle fixture ordering and assert proc-stat race regressions

- Parent main: `b01b89e270b5072c582ea8088eeae3f392b53031`. Exact Process inventory/lifecycle run #53109081069 passed the scanner GNU89/`-Werror`/ASan/UBSan compile and fault-injection execution, then failed its inline Python source contract with `NameError: name 'test' is not defined`: the script referenced the regression fixture before loading it.
- Moved the `process_inventory.c` fixture read immediately after production source loading. Added explicit checks for dead-state PID reuse, disappearance and EACCES cases, plus malformed PID/comm separator parsing; each required test function must also be called from the C test's main routine.
- Static preflight PASS: fixture assignment precedes first use, all four cases exist in the current C test and are invoked. Product C/C tests unchanged. Local repository checkout is unavailable; no local Python/compile/test or documentation-validator run. Fresh exact-head Actions required; no firmware/TRX or hardware L4 claim.
- Result: THIS COMMIT.

---

## 2027-01-01 — Reject a malformed /proc/PID/stat PID/comm boundary

- Parent main: 35b0b0fc3dd5203884b102ab054f4c668dfd77cd. A targeted review of the fail-closed stat parser found it required an unsigned decimal PID but accidentally accepted a missing delimiter before the parenthesized comm: when digits ended exactly at the opening `(`, the whitespace-skipping loop did nothing and the final cursor equality check passed.
- The kernel procfs format is `PID (comm) ...`; a missing separator is malformed input and should not be accepted as a valid task identity. The parser now rejects both an empty PID token and a PID token immediately adjacent to `(`, while still accepting valid space-delimited records.
- Added a C regression that removes the space from a valid fake stat record (`123(dnsmasq) ...`) and verifies UNKNOWN/EPROTO, zero partial matches and no cmdline read. Existing unsigned PID and standard stat parsing tests remain unchanged.
- This is a separate parser-hardening slice on top of the procfs cmdline fast path and terminal-state revalidation. Exact GNU89/Werror/ASan/UBSan Actions on the resulting commit are required; no local compiler or full firmware/hardware validation is claimed.

---

## 2027-01-01 — Revalidate zombie/dead proc entries before declaring ABSENT

- Parent main: 425b4993f0e10251138f07792334fbdbbcb03596. Found a remaining early-return race in proc_read_identity(): one /proc/PID/stat sample in state Z/X/x returned ABSENT immediately. The task may be reaped and its numeric PID reused before the scan completes, allowing a stale dead-process observation to hide a new live service.
- Added proc_confirm_dead_state(): re-read stat after observing a terminal task. A second dead state or ENOENT/ESRCH confirms ABSENT; read/parse errors remain UNKNOWN; a live second read returns EAGAIN UNKNOWN because a terminal task cannot resume.
- Added C tests for dead-to-live PID reuse, disappearance between reads, and second-stat EACCES; updated all Z/X/x state-table cases to assert exactly two stat reads and zero cmdline reads.
- This follows the unrelated-cmdline optimization in 56f8978c4d220468d5ec3cbf87934e7697713f4a. Its first exact workflow #53108699896 compiled and ran the GNU89/Werror/ASan/UBSan scanner tests successfully, but failed only at a stale inline workflow contract (three old negative-identity fallback calls expected, one remains after the optimization). Workflow contract correction #425b4993f0e10251138f07792334fbdbbcb03596 was pushed; exact process run #53109081069 is in progress at this checkpoint. This dead-state change will rerun the combined tests and checks on its own SHA.
- No local full compiler run, firmware/TRX artifact, or physical-router L4 validation is claimed.

---

## 2027-01-01 — Update procfs identity source contract for stat-only negative matches

- Parent main: 56f8978c4d220468d5ec3cbf87934e7697713f4a. Exact Actions run #53108699896 for this SHA completed FAILURE only in step 15, “Verify procfs identity completeness and bounded read interruption handling” (job 164457573336). The GNU89/Werror/ASan/UBSan scanner compile and fault-injection executable in steps 13–14 both completed SUCCESS; Shared procps PID scan #53108699916 and lifecycle inventory #53108700056 also passed.
- The inline Python contract failed at its old assertion that proc_read_identity() contains three `return proc_confirm_negative_identity(` paths. The new stat-comm fast path deliberately moved two nonmatching cases out of cmdline processing into `proc_confirm_nonmatching_comm()`; the matching/truncated-comm path retains one negative-argv confirmation. This is a stale contract, not a C regression.
- Updated the workflow check to expect one in-function negative-argv fallback, assert that a comm mismatch returns before opening cmdline, and validate the helper's second `/proc/PID/stat` read, start_time/comm generation comparisons, and EAGAIN race result. It also requires all three new EOVERFLOW/PID-reuse/stat-error regression cases to be present.
- No production or C-test change in this follow-up. The exact workflow must rerun on this checker SHA; local full repository test execution is unavailable.

---

## 2027-01-01 — Skip irrelevant procfs cmdline reads with stat-only PID revalidation

- Parent main: 28b8be6e7b90523f18ac5abdedcc65b2d03aa4b1. The proc scanner currently reads /proc/PID/cmdline for every live process before checking stat's comm. This is unnecessary because the production match predicate requires comm to match (or, for a truncated task comm, its prefix to match) before argv0/argv1 may be used as supplemental identity evidence.
- This ordering let an unrelated process with a huge or unreadable cmdline (for example, an argv longer than the scanner's 4095-byte payload bound, producing EOVERFLOW) make the entire process inventory UNKNOWN and block unrelated service lifecycle decisions.
- Added proc_confirm_nonmatching_comm(): when stat comm disproves a candidate, the scanner skips cmdline entirely but reads stat a second time, requiring the same start_time, comm_truncated flag and comm. A vanished process remains ABSENT; a PID recycle/exec identity change yields EAGAIN UNKNOWN; other stat recheck errors remain UNKNOWN with their original errno. Matching or truncated-prefix candidates retain all existing cmdline parsing, multi-read exec validation and PID generation checks.
- Added C regressions proving an unrelated EOVERFLOW cmdline does not poison an inventory containing a valid dnsmasq process, a stat-only recheck catches PID reuse, and a stat recheck permission error remains UNKNOWN. Updated prior nonmatching-comm assertions to expect zero cmdline reads; truncated-prefix negative-argv tests still exercise the original cmdline revalidation path.
- Static in-memory source/test/workflow assertions: PASS. No local checkout is mounted; GNU89/Werror/ASan/UBSan execution is delegated to the exact-SHA process-lifecycle Actions run. No firmware/TRX or hardware L4 claim.

---

## 2027-01-01 — Fix the remaining MiniUPnP restart source contract

- Parent main: 0524d30951129e5f6464db1ec4e1abe7586d45dc. Exact process-lifecycle workflow run #53108096858 on this SHA passed all preceding production regressions, including proc inventory, service lifecycle, PID identity and bounded child wait. Its final Python integration checker failed at line 7097 with ValueError: substring not found.
- The remaining stale assertion required miniupnpd_lan_identity_snapshot(), MAC validation and bridge probing to appear directly inside miniupnpd_restart_preflight_locked(). Production intentionally centralizes these checks in miniupnpd_lan_live_identity_status("restart"); the latter checks readiness, takes a transactional identity snapshot, validates the MAC, probes the live bridge/address, then checks readiness again. The restart preflight delegates to this helper only after process inventory says the daemon is running.
- Updated the source contract to assert the delegation in the restart preflight and verify the ordered checks inside the shared helper. This is checker-only; production code unchanged.
- Exact process workflow #53108096858 remains a checker failure (not a production test failure). The checker repair must be re-run at its own exact SHA. The earlier stale direct firewall readiness check had already been corrected in this script; this second stale expectation was exposed at the next assertion.
- No full local build/test or router hardware validation is claimed.

---

## 2027-01-01 — Repair stale process-lifecycle MiniUPnP source contract

- Parent main: `ada94627dd7f60ce810fcec27c04511a0cbc2e1d`. Exact process-lifecycle job `#53107431486` on `325592f1514e69f2a738b991b5e35d9f1334f472` reached the final shared-library/RC integration checker after the preceding procfs, service lifecycle, PID identity, child wait, and other production regressions passed. It failed at `scripts/check_process_lifecycle_integration.py:6712` with `ValueError: substring not found`.
- The failure is a stale source assertion, not a runtime regression: the checker looked for a direct call to `miniupnpd_lan_startup_readiness_status("firewall restart")` in `restart_firewall_with_upnp_lifecycle_lock_status()`. Production correctly delegates this step to `miniupnpd_lan_live_identity_status("firewall restart")`, which checks the startup LAN tuple before the live bridge/address probe and checks it again after the probe. Listener revocation and firewall-table restore occur only after this helper succeeds.
- Updated the checker to assert the live-identity helper call and independently verify both startup-tuple checks and the live bridge probe inside the helper. The ordering assertion still requires listener revocation and firewall mutation to occur after the helper returns. No production code was changed.
- The prior process-lifecycle run was on SHA `325592f...`; this checker repair is committed separately and must be re-run on its exact SHA. Current main `ada94627dd7f60ce810fcec27c04511a0cbc2e1d` has mdev run `#53107687655` PASS, HTTPD run `#53107687622` PASS and XY-C1 firmware validation run `#53107687612` PASS. Other selected MiniUPnP, 802.1x, workflow guard and AI handoff regressions on that SHA also passed. Inspect XY-C1 TRX verification and artifact upload steps separately before asserting an artifact result.
- Exact-source in-memory assertions for the new checker: PASS. No full local checkout is available, so the complete Python integration checker has not been run locally. No router hardware L4 claim is made.

---

## 2027-01-01 — Align mdev PID 1 contract with the SIGHUP no-op wakeup fix

- Parent main: `325592f1514e69f2a738b991b5e35d9f1334f472`. Exact PID 1 emergency shutdown/wait run `#53107431417` passed on the SIGHUP-ignore commit `325592f1514e69f2a738b991b5e35d9f1334f472`, including GNU89/Werror/ASan/UBSan compilation and execution of both PID 1 policy regressions plus `check_pid1_signal_contract.py` and `check_pid1_emergency_shutdown_wait.py`.
- The exact mdev security run `#53107431328` failed only in its inline source-contract step (job `164453622876`), with `ValueError: substring not found` at its old locator `init.index("sa.sa_handler = catch_sig_event;")`. This was a stale workflow assertion: production now selects the action inside the event install loop through `pid1_signal_event_disposition()`. All preceding mdev, signal, console, sync-wait, and boot policy C tests and the boot shell regression passed.
- Updated the mdev workflow's locator to the work-event setup comment and made it assert the new per-event production mapping, SIGHUP `SIG_IGN` policy, and runtime regression. No production code or signal semantics changed in this correction.
- At checkpoint on exact SHA `325592f1514e69f2a738b991b5e35d9f1334f472`: process lifecycle inventory `#53107431409`, AP/router mode `#53107431385`, MiniUPnP NFQUEUE `#53107431411`, network/lease `#53107431337`, UDP framing `#53107431365`, parser safety `#53107431402`, SSDP bounds `#53107431442`, HTTPD `#53107431392`, DNSMasq `#53107431382`, notification queue `#53107431399`, 802.1x `#53107431347`, RC timezone `#53107431394`, and AI handoff `#53107431414` passed. XY-C1 firmware validation `#53107431342`, Wireless DBDC `#53107431375`, NVRAM transaction audit `#53107431419`, USB storage hotplug `#53107431517`, and process inventory fail-closed `#53107431486` were still in progress at that poll. Recheck exact-source Build/TRX/artifact steps; no firmware L3 or hardware L4 claim is made here.
- No local firmware build or router hardware test is claimed. The standalone minimal GNU89/ASan/UBSan SIGHUP disposition smoke passed; full repo tests are evidenced only by exact Actions above.

---

## 2027-01-01 — Ignore PID 1's no-op SIGHUP event to prevent useless wakeups

- Parent main: `1dfbce3d838b2b737f32fd67457ee7adf44ac029`. The preceding review correction established that vendored Linux 4.4 marks global/container child reapers SIGNAL_UNKILLABLE and ignores their ordinary default-disposition signals; the earlier “SIGHUP can kill PID 1” theory was false and was reverted.
- A distinct, source-backed event-loop issue remains: PID 1 installed `catch_sig_event` for SIGHUP, but `pid1_signal_record_event()` only queues SIGUSR1 and SIGALRM. The queued-work wait mask also excludes SIGHUP, so this no-op handler can interrupt `sigsuspend()` without creating work. The synchronous recovery-child wait retries EINTR in blocking mode while no queued work is pending, so repeated SIGHUP delivery can produce repeated no-progress wakeups.
- Select `SIG_IGN` for SIGHUP through a small tested signal-disposition policy helper. SIGUSR1/SIGUSR2/SIGALRM retain the existing handler. If installing SIG_IGN fails, the original default disposition is ignored by the target kernel for PID 1; SIGHUP remains an optional setup status and does not gate router startup. `reset_signals()` continues to reset event signals to SIG_DFL in the recovery-shell child.
- Added a C regression that installs the policy-selected SIGHUP action, raises SIGHUP, proves the catch handler is not called, restores the prior disposition and verifies the other event signals still select the event handler. Extended `check_pid1_signal_contract.py` to verify production wiring.
- Pre-commit in-memory source/test/checker assertions: PASS. No local checkout is mounted, so the GNU89/ASan/UBSan binary and Python checker were not executed locally. Exact-SHA Actions are required. No firmware/TRX or hardware L4 evidence is claimed.

---

## 2027-01-01 — Revert the SIGHUP PID 1 false-positive

- The previous commit `e1e9e57d260be9d7778076c7fc8bf99dc1af443c` added an SIGHUP handler-status/block gate based on an incorrect assumption that a failed SIGHUP handler installation would expose PID 1 to the default terminating action.
- Verified the exact checked-in Linux 4.4 target kernel: `kernel/fork.c` sets `SIGNAL_UNKILLABLE` for every `is_child_reaper(pid)` (global init and namespace init); `include/linux/sched.h` defines that flag as “for init: ignore fatal signals”; and `kernel/signal.c` ignores ordinary default-disposition signals for such tasks. In particular, `sig_task_ignored()` returns ignored for `SIGNAL_UNKILLABLE` + `SIG_DFL` (unless forced kernel-only), and `get_signal()` discards non-`sig_kernel_only()` default signals. Source locations in this repository: `trunk/linux-4.4.x/kernel/fork.c` lines 1662–1665, `include/linux/sched.h` line 816, and `kernel/signal.c` lines 68–78 and 2309–2320.
- Therefore the claimed “ordinary SIGHUP can kill PID 1 when sigaction fails” defect does not exist on the target kernel. Reverted the unnecessary SIGHUP-specific changes to `init.c`, its C test, and the signal source checker. Keep SIGHUP optional; do not add a mask gate without a different reproducible behavioral problem.
- Exact e1e9 Actions exposed two checker compatibility failures caused by that unnecessary signature change: PID 1 emergency wait run `#53106838950` failed at `scripts/check_pid1_signal_contract.py:147` because it still locates the original four-argument `init_signals()`; the sync-wait regression and signal policy C compilation/test steps passed. mdev security run `#53106838888` failed at `scripts/check_dev_init_boot.py:582` on the same stale four-argument contract, after its C policy regressions passed. Notification queue run `#53106838906` and AI handoff docs run `#53106838922` passed. Correction commit Actions are pending and must be checked on their exact SHA.
- A local repository checkout is unavailable in this runtime; no local compile/test claim is made. No firmware/TRX or hardware L4 evidence is claimed.

---


## 2026-12-31 — LAN startup identity and MiniUPnP live-interface continuation

Main at start of documentation snapshot: `03695473f28f8fc33826bf7272e2af0f90bb8606`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`.

Completed in the current development line:
- Persisted and checked the LAN startup NVRAM tuple and made startup-bound snapshot failures fail closed.
- Moved idempotent bridge-bound service checks ahead of already-running shortcuts (infosvr, LLTD, networkmap), and gated AP IPTV proxy startup.
- Added MiniUPnP live-identity preflight for start/update/restart/firewall rebuild, including live br0 IPv4/netmask/MAC/interface checks and a second startup-tuple check against concurrent NVRAM changes.
- Protected existing UPnP mappings by rejecting an unsafe firewall rebuild before listener suppression or firewall table restore.
- Repaired stale source-contract tests and workflow locators in follow-up commits; see SESSION_HANDOFF.md for the key SHAs and next tasks.

Exact-SHA runs visible for `03695473f28f8fc33826bf7272e2af0f90bb8606` at log preparation:
- AI handoff documentation contract: queued (run 53104675332)
- HTTPD Authentication and Security Regression: in_progress (run 53104675285)
- GitHub Actions Workflow File Size Guard: in_progress (run 53104675339)
- XY-C1 Firmware Validation: in_progress (run 53104675302)
- Wireless radio state regression: in_progress (run 53104675303)

Verification limitation: no physical router hardware/L4 test was available. Do not treat static preflight or a workflow that was not triggered as CI PASS. Next: verify MiniUPnP config-stability on the exact latest SHA, check XY-C1/TRX artifact evidence, then continue the PID 1 child/session/wait lifecycle slice.

---

## 2027-01-01 — Prevent LAN startup from publishing a newer NVRAM identity over older br0 configuration

- Parent main: 3af18a1dd21efdf7cce4c4929569903d86bf10c4. `start_lan()` configures br0 from one coherent transaction for `lan_ipaddr`, `lan_netmask`, and `wan_route_x`, then AP-DHCP/router branches call `update_lan_status()`, which obtains a second independent transaction. AP-manual does so after routes/resolver. A concurrent config commit between these phases could leave br0 at the old address/mask while `lan_ipaddr_t`/`lan_netmask_t` and other runtime metadata are published from newer config.
- Added `lan_dhcp_runtime_snapshot_matches_startup_interface()` and a startup-aware metadata refresh requiring exact address/netmask/route-mode agreement. Mismatch returns EAGAIN, sets `lan_interface_start_status` to block dependent LAN services, and refuses to publish mismatched runtime identity. The original tuple is threaded through AP-DHCP/router branches and the manual resolver helper. Public `update_lan_status()` and `lan_up_manual()` preserve legacy unpinned wrappers.
- Added pure C cases for match, address mismatch, netmask mismatch, route-mode mismatch, partial expected tuple, empty runtime tuple field and legacy no-expected-tuple mode. Added the GNU89 `-Wall -Wextra -Werror -fsanitize=address,undefined` regression and the LAN runtime snapshot checker to `lan-bridge-init-waits.yml` path filters and steps.
- In-memory source-contract preflight is run before commit. Full local C/Python tests are NOT RUN because no checkout/toolchain is mounted; exact-head Actions pending. This is the first product C change in this conversation; prior WAN commits were checker/workflow alignment only.
- WAN route exact run #53098496633 PASS. DBDC for production source 4c51 PASS both boards. XY-C1 #53098496607 on checker-only SHA 3af SUCCESS but target Build/TRX/artifact were SKIPPED and no artifacts exist; production-source XY-C1 L3 and physical hardware L4 remain NOT VERIFIED. Result: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Fix embedded WAN route checker launch_wanx locator

- Parent main: f9175c8df56302ecb234f21e6e1bf7e933445091. Exact WAN route #53098232699 failed at the workflow's final embedded Python checker (72/74 steps completed). The preceding standalone scripts/check_dhcp_gateway_unicast.py test passed on f917; the traceback maps to the separate inline `wanx = body(...)` call in `.github/workflows/wan-route-status.yml`, which still referenced the old one-line four-argument launch_wanx signature.
- Updated that single embedded source-body locator to the stable first declaration line ending `use_zcip,`, matching current `net_wan.c` where `startup_snapshot` is the continued fifth parameter. Retained all body-level route/error assertions.
- In-memory preflight PASS: exactly one inline stale marker replaced, no stale marker remains, and production multiline signature prefix exists. Full embedded script/local C tests not run locally; exact-head Actions required.
- Exact f917 non-route checks: AI docs, HTTPD, 802.1x and all nine named MiniUPnP checks PASS. XY-C1 #53098232830 was still progressing through host validation at last poll; Build/TRX/artifact not yet confirmed. DBDC 4c51 PASS; XY-C1 L3 and hardware L4 remain NOT VERIFIED. No production C changed. Result: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Fix stale DHCP gateway launch_wanx body locator

- Parent main: 41c7db1ce22a8f7d212ffc1ce4789d5b52dd14e4. Exact WAN route #53098061675 ran 73 of 75 steps and failed at scripts/check_dhcp_gateway_unicast.py line 105 because its manual WAN launch body extraction still searched for the obsolete one-line four-argument launch_wanx definition. Production now has a fifth startup_snapshot argument on the continuation line.
- Updated the remaining checker lookup to the stable first-line prefix ending `use_zcip,`; retained the MAN endpoint host-tuple preflight, ifconfig-before/after ordering and static route unicast assertions.
- In-memory preflight confirms the new marker exists in live net_wan.c and the old marker is absent. Full Python and local GNU89/-Werror/ASan/UBSan tests were NOT RUN (no local checkout/test runner). Exact-head Actions pending.
- Exact 41c7 actions: AI docs, HTTPD, 802.1x and seven MiniUPnP regressions PASS; WAN route is the identified checker failure. This checker-only change does not repair product code. Product source 4c51 DBDC PASS; XY-C1 L3 and hardware L4 remain NOT VERIFIED. Result: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Align WAN initial-MTU checker with eight-slot startup snapshot

- Parent main: c19b3f749109a69f8b43641d77a378373e237899. WAN route #53097910847 failed at scripts/check_wan_initial_mtu_status.py's MAN MTU source contract, which still required `fields[4].param_name = man_mtu_key;`. The current implementation inserted route/protocol/interface identity into slots 4–6 and correctly appends optional MAN MTU at slot 7 after seven base fields.
- Updated the contract to require `fields[8]`, seven default entries, optional `fields[7]` name/destination, `field_count = 8`, strict parser index 7 and cleanup of every copied destination when the snapshot or parse fails. Existing launch-side MTU failure/route gating remains unchanged.
- Live source in-memory preflight PASS for all these invariants. Local Python / GNU89/-Werror/ASan/UBSan execution not available; exact-head Actions pending.
- Exact c19 AI docs, 802.1x and six listed MiniUPnP checks passed; HTTPD was in progress. WAN route reached this last stale checker contract after AP-client source checks passed. Product source unchanged. DBDC L3 for 4c51 PASS; XY-C1 L3 remains NOT VERIFIED because the later 6fba workflow skipped firmware build/TRX/artifact. Result: THIS COMMIT; exact-head Action pending.

## 2027-01-01 — Fix second stale AP-client launch signature locator

- Parent main: 8665769f940de479a71a04c07a38977e20eb9191. Exact WAN route #53097764083 advanced past the corrected first AP-client helper lookup but failed at check_apcli_wait_status.py line 185 because the DHCP settle-interval assertion still used the old one-line `launch_wanx(..., use_zcip)` signature.
- Changed the remaining body() locator to use the stable multiline first-line prefix ending `use_zcip,`; the assertion requiring service_wait_seconds(2) and forbidding sleep(2) remains intact. In-memory preflight confirms production signature presence and no old marker remains.
- Full Python and GNU89/-Werror/ASan/UBSan tests were NOT RUN locally (no checkout/test runner). Exact-head WAN route and dependent Actions pending.
- Product source is unchanged. DBDC on 4c51 PASS; XY-C1 on the checker-only 6fba SHA completed host checks while Build/TRX/artifact were skipped. Production-source XY-C1 L3 and physical L4 remain NOT VERIFIED. Result: THIS COMMIT; Actions pending.

## 2027-01-01 — Align AP-client checker with multiline WAN startup signature

- Parent main: c35d96b06c845b56184850977a9316d3f2bf526c. Exact c35 WAN route #53097615366 failed at scripts/check_apcli_wait_status.py line 64, before its AP-client readiness source assertions, because the checker still searched for the old one-line launch_wanx(char *, int, int, int) signature. Current production adds the startup snapshot parameter on a continuation line.
- Updated the body locator to use the stable first-line prefix ending in `use_zcip,`; did not relax the subsequent AP-client gate, errno propagation, three caller checks, or wait-policy assertions. In-memory source preflight confirmed the new prefix exists in current net_wan.c.
- Other exact c35 checks: AI docs, HTTPD, 802.1x and all six listed MiniUPnP checks passed. Full Python checker execution and GNU89/-Werror/ASan/UBSan were NOT RUN locally (no checkout/test runner). New exact-head Actions pending.
- XY-C1 #53097380623 on checker-only SHA 6fba3b completed host checks PASS, but Build XY-C1, TRX and artifact were all SKIPPED; product source 4c51 L3 remains NOT VERIFIED. DBDC #53095400263 on 4c51 passed both JCG boards. This commit is checker/handoff/log only; no product C changed. Result: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Align WAN route checker with snapshot-backed teardown identity

- Parent main: 6fba3b762e265a4f6720709c6ed7e0003822a579. WAN route #53097380600 failed in check_wan_dns_read_status.py lines 779–786 and 814–829: the stop_wan_locked contract still expected get_usb_modem_wan_status/get_wan_modem_is_ndis_status and an independent get_wan_unit_value_copy_status for manual ifname, although production uses rc_wan_nvram_wan_teardown_snapshot_read_with() for all six WAN teardown identity values.
- Replaced the stale assertions with exact checks for transactional snapshot → modem devnum parse → optional modem type range/NDIS parse → snapshot-owned manual interface validation → monitor pause. Requires transport/IPTV/protocol snapshot values, checks old independent getters are absent in stop_wan_locked, and preserves read/copy error fail-closed semantics. WISP/AP-client and full-restart checks remain unchanged.
- In-memory source preflight PASS against live net_wan.c. Full checker/local GNU89/-Werror/ASan/UBSan not run locally (no checkout/test runner). Exact-head Actions pending.
- The prior exact-head commit 6fba3b762e265a4f6720709c6ed7e0003822a579 had WAN DHCP PASS, AI docs/802.1x/HTTPD and MiniUPnP checks PASS; WAN route was the above contract failure; XY-C1 still IN_PROGRESS on last poll. DBDC for source 4c51c6a PASS; XY-C1 L3 still pending exact firmware Build/TRX/artifact. This commit is checker/handoff/log only; no C code changed. Result: THIS COMMIT; Actions pending.

## 2027-01-01 — Correct WAN startup snapshot checker signature and optional MTU fields

- Parent main: dcac49ba6b0d5a2496d9fb538d73b7575d76c766. Exact WAN DHCP callback #53096851939 and XY-C1 #53096851947 passed the compiled WAN IPv4 startup snapshot policy regression, then failed at check_wan_ipv4_startup_snapshot.py line 134 because the checker searched for a one-line launch_wanx definition while the production signature spans lines. WAN route #53096851962 failed at check_wan_dns_read_status.py line 587 because its MAN MTU contract still expected a five-field transaction and slot 4.
- Updated the launch_wanx checker anchor to the stable first-line signature prefix. Updated the MAN MTU source contract to require the existing eight-slot array, seven base fields, optional eighth field at slot 7, field_count 7/8, strict slot-7 parsing and clearing of copied fields on error.
- In-memory source preflight PASS for signature/body lookup and the eight-slot/7-base/optional-MTU index-7 snapshot. Local Python test execution and GNU89/ASan/UBSan are NOT RUN (no local checkout/test runner). Exact-head Actions are pending.
- Product source 4c51c6ac750b4f7335a1bf43005d61e3f728e44b DBDC #53095400263 passed both JCG boards; XY-C1 #53095400277 did not reach Build/TRX due an older checker failure. Earlier 72803 XY-C1 Build/TRX/artifact and DBDC runs passed, but do not validate 4c51. This commit is checker/handoff/log only; no production C changed. Result: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Align WAN snapshot checkers with transactional NVRAM fields

- Parent main: 2ce36091c0d004eb5f527d6873260e424bf5fd5d. Exact push Actions on this SHA exposed four stale source contracts: WAN DHCP callback #53095993346 expected a literal field_count=7; instead of the seven-field declaration; USB modem #53095993264 still searched for the removed independent modem getter in stop_wan_locked(); WAN route status #53095993290 expected the old independent protocol getter; Firewall Startup #53095993294, Process Lifecycle #53095993360 and XY-C1 #53095993339 all expected optional MAN MTU at field 4 after production inserted route/protocol/interface identity and moved MTU to field 7.
- Updated check_wan_ipv4_startup_snapshot.py, check_wan_dns_read_status.py, check_modem_wan_start_status.py, and the USB identity workflow's embedded source contract. The new stop contracts require one teardown snapshot, protocol parsing from teardown_snapshot.proto, and identity validation before monitor pause; existing first-error and conservative cleanup checks remain.
- In-memory source-contract preflight against current net_wan.c passed for seven base fields, MTU field 7, and transactional snapshot → protocol parse → monitor-pause ordering. No local checkout/Python runner was available, so full checker execution and GNU89/ASan/UBSan compilation were NOT RUN. Exact-head push Actions are required.
- The earlier source commit 72803a83e30ef8bda8dfc418b61379c7e1a34586 has since completed XY-C1 #53093319521 PASS (Build/TRX/artifact; artifact #18383034520, 13,092,784-byte ZIP) and DBDC #53093319725 PASS on both JCG boards. This evidence is limited to the 72803 source tree; the later source change 4c51c6ac750b4f7335a1bf43005d61e3f728e44b still needs exact-source L3 validation. Physical hardware L4 is NOT VERIFIED.
- PR #1 remains closed/unmerged with 17 commits ahead of the common base. Its diff includes CA bootstrap and an OpenSSL 3 EVP_MAC HMAC helper; verify target OpenSSL compatibility and security/build integration before porting. This commit changes checker/workflow contracts plus handoff/log only; no production C changed. Resulting commit: THIS COMMIT; exact-head Actions pending.

## 2027-01-01 — Align remaining Process lifecycle firmware stop gate

- Parent main: 2c7bfb7652ee9e23ef1f39880f6b315dd63e4700. Exact Process Lifecycle run #53093575137 on 58282abe5d60f18490ca7f7ba88e4403dbafd697 reached step 132 and failed at `scripts/check_process_lifecycle_integration.py:2330`: a second legacy source assertion still expected `if (upnp_stop_status != 0 || service_stop_status != 0)`. Production `flash_firmware()` now adds `vlmcsd_dns_stop_refresh_status != 0` to that fail-closed abort gate.
- Updated both the inline gate-presence assertion and the `stop_gate` source locator to include the KMS DNS refresh status. The new dedicated KMS source-order contract added earlier had already passed, as had the preceding firmware snapshot errno and IPTV proxy rollback integrations.
- Checker/handoff/log only; no production code changed. Exact-head Process Lifecycle verification is pending. Local full script execution is unavailable.
## 2027-01-01 — Correct WAN inline checker indentation and handoff contract wording

- Parent main: bb8fb90acf76f03a99c5698b4435899925571a82. Exact WAN DHCP callback run #53093702269 on 87a failed at step 36 with Python IndentationError: one inserted assert line had doubled indentation because the replacement preserved the old line prefix. Normalized the four new assertions to the same indentation as surrounding stop_wan contracts; no source behavior changed.
- Exact AI handoff documentation run #53093785149 on bb8 failed because SESSION_HANDOFF.md did not include the literal required cross-session rule 'one atomic main commit'. Restored that exact governance phrase while keeping the mandatory end-of-session checkpoint section.
- Targeted snapshot-backed stop_wan source inspection against net_wan.c passed. This is workflow/handoff/log only; local GNU89/ASan/UBSan was not run. Exact current SHA WAN and AI-doc Actions are required.
## 2027-01-01 — Restore required end-of-session handoff checkpoint

- Parent main: 87a473a064ea12c665c470a4553714e28d39b671. Exact AI handoff documentation run #53093575097 on 58282abe5d60f18490ca7f7ba88e4403dbafd697 failed because SESSION_HANDOFF.md no longer contained the mandatory end-of-session accuracy checkpoint heading/text. The checkpoint section had been removed while replacing the stale state block; this was a documentation-contract regression, not a source/test failure.
- Restored the full mandatory checkpoint rule and updated the handoff's live-main value, active Actions and next-step ordering. The AI docs run #53093702331 on 87a473a064ea12c665c470a4553714e28d39b671 was still in progress at the last poll; this commit should re-trigger the contract.
- Handoff and dev_log only; no production code or workflow logic changed. Exact AI docs result after the restoration is pending.
## 2027-01-01 — Align WAN teardown checker with atomic NVRAM snapshot

- Parent main: 58282abe5d60f18490ca7f7ba88e4403dbafd697. Exact WAN DHCP callback run #53093319710 on production commit 72803a83e30ef8bda8dfc418b61379c7e1a34586 failed at step 36, inline Python line 1116, after preceding WAN callback, PPP, LAN and new snapshot assertions executed. The obsolete assertion still required an independent rc_wan_nvram_copy_value() read of viptv_ifname in stop_wan_locked().
- stop_wan_locked() now sources viptv_ifname and WAN protocol from the six-field transaction snapshot; the same checker already rejects independent getters. Replaced the contradictory old assertion with explicit snapshot field/parser checks and retained the no-independent-read condition.
- Workflow, handoff and log only; no production RC or C unit-test source changed. Targeted in-memory source-contract validation against current net_wan.c passed. Local GNU89/ASan/UBSan execution is unavailable; exact-head WAN callback rerun and Process Lifecycle #53093575137 remain pending. XY-C1/DBDC validation on the production SHA is still pending; no L3/L4 claim.
## 2027-01-01 — Align Process lifecycle checker with firmware KMS DNS stop gate

- Parent main: 72803a83e30ef8bda8dfc418b61379c7e1a34586. Exact prior Process Lifecycle push #53092635675 on ee3f23faa764286e6cc83713c48e41da7040a203 passed the preceding functional process/C regressions, then failed at step 132 in scripts/check_process_lifecycle_integration.py: its firmware stop contract expected the obsolete two-term UPnP/services diagnostic after KMS DNS refresh became a third fail-closed condition.
- Updated the expected abort diagnostic and added an explicit source-order contract for service stop → DNS refresh → errno/first-error capture → three-term abort gate → background rollback → primary errno restore.
- Checker, handoff and log only; no product C or unit-test source changed. The targeted in-memory contract check against the current rc.c passed. The full Python checker and local GNU89/ASan/UBSan suite were not run because no local checkout/test runner is available. Exact-head Process Lifecycle Actions are pending; WAN snapshot regression and XY-C1/DBDC source builds remain pending. No new L3/L4 claim.
## 2026-12-31 — Snapshot WAN teardown identity and protocol as one NVRAM generation

- Parent main: ee3f23faa764286e6cc83713c48e41da7040a203. `stop_wan_locked()` previously read `wan0_modem_dev`, `modem_type`, `wan0_ifname`, `wan0_ifname_t`, `viptv_ifname` and `wan0_proto` through separate checked getter calls. Each getter releases the shared NVRAM API lock, so a concurrent UI/config update could interleave and make one teardown combine modem transport, interface and PPP protocol values from different generations.
- Added `rc_wan_nvram_wan_teardown_snapshot_read_with()` to copy all six values under one transaction. `stop_wan_locked()` now derives modem/NDIS selection, validates interface identities and parses protocol from that stable snapshot before pausing monitoring or stopping callbacks. Read/close failures fail closed before side effects; empty modem type keeps the legacy zero/RAS default and protocol parse failures retain conservative teardown.
- Added a GNU89 regression for one transaction, borrowed-cache copying, every field-read failure, missing modem type, and transaction-close failure. Extended the WAN DHCP workflow source checker to prohibit the old independent getters and require snapshot-before-pause ordering.
- No local compiler/test runner was available; no local pass is claimed. Exact-SHA Actions must run the C test and static checker.

## 2026-12-31 — Align optional-app checker with firmware KMS DNS stop gate

- Parent main: 67d27ded67657a276ce5db9c70773c792d9570c5. Exact Process Lifecycle run #53092339641 passed both bridge initialization GNU89/ASan/UBSan regressions and failed later in `check_optional_app_start_status.py`, where `check_dns_forwarder_rc_shutdown_registration()` still required the old two-term firmware stop condition and old diagnostic.
- The firmware source now adds a third fail-closed term for KMS DNS convergence and captures its errno; this increases the expected `firmware_update_stop_first_errno()` call count from seven to eight. Updated the checker to require the DNS refresh after service stop and before the abort gate, match the new diagnostic, and account for the extra errno capture.
- This is a regression-checker/handoff correction only. Exact-head rerun required; no local script/test execution or firmware L3/L4 claim.

## 2027-01-01 — Add shared include root to all bridge policy regression workflows

- Parent main: d5c2212f1b52215de693225dfb0949821c0c52a4. Four independent Actions exposed the same harness defect after `bridge_init_policy.c` gained `#include "ap_mode_read_policy.h"`, which resides under `trunk/user/shared/src`: Process Lifecycle #53091909953, Firewall Startup #53091910094, WAN DHCP callback #53091910287 and WAN route status #53091910041 all failed at preprocessing with `ap_mode_read_policy.h: No such file or directory`. The LAN bridge workflow already supplied both include roots.
- The firewall compile command was corrected in the parent commit `d5c2212f1b52215de693225dfb0949821c0c52a4`. Added the same shared include root to the remaining three compile commands. Updated push/pull-request path filters in all five related workflows so changes to the shared header trigger their regression.
- This is a workflow/handoff correction only; no production C or test implementation changed. Exact-head Actions are pending. Firmware L3 and physical-router L4 remain unverified.

## 2027-01-01 — Add shared include path to firewall bridge regression

- Parent main: b05864daaa9701a9f2af5d5fdf5965e280bf3cd3. Exact b058 Firewall Startup run #53091910094 passed its firewall service alias, VPN listener authorization, Adbyby revocation, firewall NVRAM fail-closed, IPTV selector, firewall lifecycle lock, firewall startup policy, closed-inbound-listener and script authorization checks. It then failed compiling bridge_init_policy.c because its new ap_mode_read_policy.h include lives in trunk/user/shared/src, but the firewall workflow only passed -I trunk/user/rc/src.
- Added `-I trunk/user/shared/src` to that one gnu89/ASan/UBSan compile command, matching the LAN bridge workflow's include roots. No production or test source was changed.
- Exact b058 LAN run #53091910452, XY-C1 #53091910056 and DBDC #53091910060 were still in progress. New firewall exact-head rerun is pending; no firmware L3 or router L4 claim.

## 2026-12-31 — Validate router mode in the switch VLAN snapshot transaction

- Parent main: ${parent}. Traced both `init_bridge()`'s startup override and `switch_config_vlan_internal()`; both use `lan_switch_vlan_nvram_snapshot()` for router-only WAN VLAN/bridge programming. That transaction previously omitted `wan_route_x`, leaving a stale-mode window after callers had selected router mode.
- Added `wan_route_x` match plus `rc_ap_mode_snapshot_matches(0, snapshot_ap_mode)` to the same checked transaction before WAN bridge mode, isolation and VLAN selectors are read. A concurrent transition to AP mode now returns EAGAIN before VLAN/PVID/PHY programming. Added a GNU89 unit regression and source-order checker assertions.
- The earlier multicast bridge mode guard passed LAN workflow #53091213749. This second path now needs fresh exact-head LAN policy, XY-C1 Build/TRX/artifact and DBDC validation. No local tests or new L3/L4 claim.

## 2026-12-31 — Align firmware-update KMS DNS stop gate in detect-internet checker

- Parent main: e813b910da169b7e75b5ba367ca3e9a33a2af6ad. Detect-internet run #53091477763 passed the GNU89/ASan/UBSan signal deferral, checked probe endpoint, EINTR socket retry, bounded daemon readiness and Internet-status NVRAM retry regressions. Its source integration checker then failed at line 554 because the embedded contract still searched for the pre-KMS gate `if (upnp_stop_status != 0 || service_stop_status != 0)`. The production abort gate now also requires `vlmcsd_dns_stop_refresh_status == 0` after the optional VLMCSD DNS refresh.
- Updated the embedded checker to require the DNS refresh and errno capture before the abort decision, and to match the updated KMS convergence diagnostic. Also fixed the dedicated firmware update checker to walk duplicate VPN-lock-release call sites in source order using a moving cursor; its stop list already includes the optional DNS refresh.
- This is a checker-only commit; `rc.c` production code is unchanged. Storage-hotplug #53091376902 and XY-C1 #53091376877 were IN_PROGRESS at last check; LAN bridge policy #53091213749 passed. No local tests, new firmware L3 or hardware L4 are claimed.

## 2027-01-01 — Fix detect-internet firmware stop-order source checker

- Parent main: 6ded678c6029eb507562c2c48ae3e8a55550fd2c. Exact detect-internet workflow run #53090952028 failed only in its embedded checker at line 535. The loop used `flash.index(call)`; the VPN lock-release operation occurs first in the snapshot-failure cleanup path and again in the success stop path, so the checker paired the later release with the earlier occurrence and then searched forward for the wrong errno capture.
- Corrected the checker to walk call sites monotonically from the previous capture, ensuring duplicate operations are matched in source execution order. Added the optional `vlmcsd_dns_stop_refresh_status = restart_dhcpd()` to the stop-call list so its errno capture is included in the existing cardinality/order contract. Production `rc.c` is unchanged.
- LAN bridge policy workflow #53091213749 passed after its checker correction. Storage-hotplug checker correction #6ded678 is running in #53091376902; exact XY-C1 firmware #53091376877 is in progress. No new firmware L3 or hardware L4 claim.

## 2027-01-01 — Keep storage safety checker aligned with firmware stop gate

- Parent main: 8c1c82de4241f4cb449b62d960501bc41bd8e48b. Exact-SHA storage-hotplug run `53090951936` failed only because `check_storage_safe_remove.py` still matched the previous two-term firmware stop condition after KMS DNS refresh was added to the fail-closed gate.
- Updated the source contract to require the DNS refresh operation and its failure term alongside printer/IPTV stop failures. The storage behavior assertions preceding this check passed; this commit changes the checker only.
- Exact-head retest is required. No production change or L3 claim in this slice.

## 2026-12-31 — Correct LAN bridge checker test-variable reference

- Exact LAN bridge run #53091050005 on d315c3ad0a6b4815119c22800b180ab49c596856: GNU89/ASan/UBSan bridge policy binary and preceding wait/rollback contracts passed; check_bridge_init_waits.py failed at line 752 because the test source is loaded as `test`, not `bridge_config_test`.
- Corrected only the checker to assert the new stale AP/router-mode regression name and invocation in `test`. Production LAN code and the compiled regression are unchanged.
- Exact-head checker rerun, XY-C1 Build/TRX/artifact and DBDC board builds remain to be checked. No local tests, firmware L3 or router L4 claims.

## 2026-12-31 — Bind LAN bridge selector reads to the caller's AP/router mode

- Parent main: ff9aa2055773178f00c3d6d48f55bfa3807902e8. Found a stale-mode window in config_bridge(): init_bridge() and RCN_RESTART_SWITCH_CFG select AP/router mode before config_bridge() opens its multicast-selector transaction. That transaction previously read ether_igmp, ether_m2u and mode-specific mr_enable_x/ether_uport but omitted wan_route_x, so a concurrent mode switch could pair the previous caller mode with a different selector generation.
- The snapshot now reads wan_route_x in the same transaction as bridge selectors and calls rc_ap_mode_snapshot_matches() before mode-specific fields or hardware operations. A mismatch aborts with EAGAIN; an absent wan_route_x retains the existing router-mode default. Added GNU89 policy coverage for matching, stale AP/router mode, missing-key default and read-error preservation, plus source-order assertions.
- Exact-head LAN bridge Actions and a fresh XY-C1 Build/TRX/artifact are required for this source change. DHCPv6 IA publication #53090141615 passed on a8592cd95f38eb905891ab8a2e46ca5662cc0206; the prior XY-C1 run #53090035735 was still in progress. No local tests or new firmware L3 are claimed; router L4 remains NOT VERIFIED.

## 2027-01-01 — Reconcile KMS DNS publication across firmware-update rollback

- Parent main: a8592cd95f38eb905891ab8a2e46ca5662cc0206. Firmware preparation stops VLMCSD through `stop_services_without_usb_printer()` while DNSMasq remains running; the existing `_VLMCS._tcp` configuration therefore survived a stop transition. Rollback restored VLMCSD through the generic background-service loop but did not rebuild DNSMasq, so a failed daemon restoration could leave a stale KMS SRV record.
- Added a live-process-based DNSMasq refresh after successful VLMCSD teardown and after all firmware-abort restoration attempts. A failed stop-side refresh aborts firmware preparation and enters rollback; the rollback refresh then republishes only if the daemon is actually RUNNING. First firmware-update errno remains sticky.
- Extended `check_firmware_update_notification.py` to enforce stop → DNS convergence → continue/abort ordering and refresh after rollback. Existing Process lifecycle and XY-C1 workflows execute this source contract.
- No local checkout/test runner was available. Exact-head GNU89/ASan/UBSan and firmware Build/TRX/artifact Actions are pending; no L3 or router L4 claim.

## 2026-12-31 — Align DHCPv6 source checker with per-IA timer discard

- Exact source commit b4a48dfd77a013311a36006051d84e17fbce6465 triggered DHCPv6 IA publication run #53090035746. The GNU89/ASan/UBSan DHCPv6 rate-limit policy binary passed; source integration checker then failed at line 274 because it still expected the removed local `timer_status`. No IA test failure occurred; subsequent test steps were skipped.
- Updated the stale source declaration contract to `int ia_error = 0, update_status;` and asserted the new boolean timer-validity policy is wired into production. The RFC 8415 per-IA discard logic and C unit test are unchanged in this checker-only follow-up.
- Exact XY-C1 run #53090035735 was still in progress at last observation. New DHCPv6/XY-C1 Actions are required on the resulting commit; no local tests or firmware L3 are claimed.

## 2026-12-31 — Discard malformed DHCPv6 IA timer tuples without stalling Reply processing

- Parent main: f790147a9a5dab76a12ed44c31e70cd5270c7890. Corrected a DHCPv6 protocol handling defect in dhcp6c_ia.c: when both T1/T2 were nonzero and T1 > T2, the client discarded the IA but also added EINVAL to update_ia()'s aggregate error. client6_recvreply() then retried the whole Reply and skipped configuration-script processing, contrary to RFC 8415 Sections 21.4 and 21.22, which require discarding only the invalid IA_NA/IA_PD option and processing the rest of the message.
- The new boolean policy helper validates the IA timer tuple; the production loop now skips only that IA without touching first_error. The GNU89 policy regression covers valid/invalid timer tuples, and the source checker asserts the malformed-IA branch neither updates first_error nor creates an IA.
- Exact-head DHCPv6 IA publication and XY-C1 Build/TRX workflows are pending after this atomic source/test/checker/handoff/log commit. Local tests were not run because no local checkout is available; no firmware L3 or router L4 claim is made for this new source SHA.

## 2027-01-01 12:43 UTC+8 — Add exact context-exhaustion checkpoint anchor

- Exact main SHA c25322cd9cd3b3c244c90fa09d365d810315e23f: AI handoff documentation run #53088495566 advanced past the mandatory-checkpoint heading/sentence and Verification boundary checks, then failed because SESSION_HANDOFF.md did not contain the exact phrase `Before context exhaustion`. Added that phrase to the mandatory checkpoint sentence; no production or test source changed.
- Wireless radio state #53088308859, HTTPD #53088308878, 802.1X #53088308881 and seven MiniUPnP regression workflows all passed on parent de4f111d972e44c03b3071b6e1ada824e7f26744. Exact production firmware L3 remains XY-C1 #53086714796 and DBDC #53086715121 on source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8; L4 NOT VERIFIED.
- The updated exact-head AI handoff check is pending. This follow-up fixes the validator's literal contract without weakening the validator or changing firmware code.

## 2027-01-01 12:40 UTC+8 — Restore mandatory end-of-session handoff checkpoint

- Exact main SHA de4f111d972e44c03b3071b6e1ada824e7f26744: Wireless radio state #53088308859 PASS, HTTPD Authentication #53088308878 PASS, 802.1X #53088308881 PASS, and all seven MiniUPnP regression workflows (#53088308825, #53088308860, #53088308861, #53088308874, #53088308819, #53088308903) PASS.
- AI handoff validation #53088308869 failed only because SESSION_HANDOFF.md omitted the exact mandatory checkpoint sentence and the Verification boundary heading. Restored the required statement/section and refreshed current main, frozen backup, exact Action results and L3/L4 evidence; historical completed-work records are retained.
- The production wireless source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 already passed XY-C1 Build/TRX/artifact #53086714796 and both DBDC board builds/RC/TRX/artifacts #53086715121. The nine commits from that source SHA through de4f111 changed only workflow/checker/documentation files; wireless production source and policy tests did not change.
- This documentation-only atomic commit is intended to rerun the AI handoff validator on the exact resulting SHA. No local tests are claimed; physical-router L4 remains NOT VERIFIED. Next source task follows roadmap P1 RC/PID 1 startup-result propagation after the handoff check passes.

## 2027-01-01 12:31 UTC+8 — Fix wireless restart snapshot checker function lookup

- Parent main: 20dbe5a1b92c144f2d183bbf14f1bca348a414ae. Exact Wireless radio-state runs #53087986546 and #53087891245 failed at scripts/check_wireless_radio_control_error.py:1073: the checker searched for literal escaped \\n\\t characters inside the C signature instead of matching its actual definition. Changed the locator to the stable wireless_restart_start_snapshot_status( prefix; production C and policy tests are unchanged.
- The source file contains one function definition before its three call sites, so the prefix selects the definition. The checker must still verify transaction callbacks, schedule/mode/APCLI selectors and restart call ordering.
- Product-source SHA 11891a9598396e496bd30b7ade246ca0a44e0ea8 already has exact XY-C1 Build/TRX/artifact PASS (#53086714796; artifact #18381026693, 13,092,316 bytes) and both DBDC board builds/RC/TRX/artifacts PASS (#53086715121).
- New exact-head Actions are pending after this atomic checker/handoff/log commit. No local host execution is claimed; physical-router L4 remains NOT VERIFIED.

## 2027-01-01 11:34:00 UTC+8 — Align DBDC rollback peer-start marker with restart snapshot API

- Parent main `ab2bb7c7523749d41cd0f45d8fd10474e12cb543`: Wireless radio state #53082811713 PASS, HTTPD Authentication #53082811777 PASS, workflow-size guard #53082811761 PASS. The updated restart source checker and policy binary pass.
- Wireless restart marker #53082811781 still failed at inline `<stdin>:340`: the final rollback-order check's `peer_start` anchor expected `start_wifi_ap_rt(rt_radio_on)` / `start_wifi_ap_wl(wl_radio_on)`, but production peer startup now calls the snapshot-aware wrappers. Updated both DBDC directions to exact mode-snapshot AP startup calls. No production or test source changed.
- Exact parent XY-C1 #53082811793 was pending in Build/TRX/artifact, and prior 2cd DBDC #53082299119 was pending on both JCG-Q10Pro and JCG-836PRO. Reconcile them before claiming firmware L3 / DBDC board validation.
- Local tests remain NOT RUN (no local checkout/network). Physical-router L4 NOT VERIFIED.

## 2027-01-01 11:32:00 UTC+8 — Align compacted peer-auth and restart-marker checks

- Parent main `951e83270145213a521146c0edb4fafd4aa95fb6`.
- Wireless radio-state #53082552998 reached the full policy test and early snapshot checks, then failed at inline line 1804. The restart function body had been whitespace-compacted, but the checker still passed raw spaced strings when locating peer authenticator start/failure/cleanup/return markers. Normalized all those needles and the own-auth cleanup token to the compacted representation; no production change.
- Wireless restart-marker #53082552909 passed the GNU89 preflight regression, then failed at inline line 59 because the expected first AP start was still the old no-snapshot wrapper. Updated both radio variants to their current snapshot-aware AP startup calls.
- HTTPD Authentication #53082552912 and workflow-size guard #53082553198 PASS on parent. AI handoff, 802.1x safety, MiniUPnP select/SSDP/NFQUEUE/network/lease/options/UDP checks also PASS on parent.
- XY-C1 #53082552886 was still IN_PROGRESS at last query; exact DBDC and firmware build results must be reconciled. Local test execution unavailable (no local checkout/network); physical-router L4 remains NOT VERIFIED.

## 2027-01-01 11:28:00 UTC+8 — Align dependent wireless restart checkers with snapshot-aware calls

- Parent `2cd80cc148f9298266e7819e3264b7b23e18496c`: duplicate typedef and read-error mock accounting fixes allowed the wireless restart policy binary to compile/run; the exact policy binary passed. New static selector-generation check also printed PASS.
- Wireless radio state #53082299165 then failed in its large inline checker at `<stdin>:1694`: primary peer startup locator still searched for `start_wifi_ap_{rt|wl}(`, removed from restart sequence. The same block further down still expected the old AP/WDS/AP-client wrappers for both primary and DBDC peer. Updated it to assert all six snapshot-aware calls and preserve start/error/rollback ordering in compacted bodies.
- HTTPD Authentication #53082299236 failed at `<stdin>:84` for the same old primary AP wrapper assumption; updated to require the snapshot-aware AP wrapper with captured mode arguments. Restart-marker #53082299205 failed in `check_wireless_auth_start_failure_cleanup.py:129` on old peer AP tokens; updated to the exact snapshot-aware peer call.
- Production C and unit tests unchanged in this checker-only commit. Exact-head Actions must now prove the updated contracts; DBDC and XY-C1 production builds remain required.

## 2027-01-01 11:26:00 UTC+8 — Record failed snapshot read attempts in wireless test mock

- Parent `f92f61b1f7586f005e90a71efb0d1fd711054488`: duplicate fixture typedef fix compiled successfully and the new source-order checker passed. The policy binary still failed in Wireless radio state #53082181741, HTTPD Authentication #53082181847 and restart-marker #53082181662.
- Root cause: `wireless_start_snapshot_test_read_mode()` appended its event only after checking the injected status, so the failed `rt_mode_x` read was absent from the test's expected event sequence even though the policy correctly closed the transaction. Changed the mock to record the read attempt before returning the injected error; production code unchanged.
- Next exact-head Actions must confirm the GNU89 and ASan/UBSan test binary passes and all subsequent workflow checks continue. XY-C1/DBDC production builds are still required for the net_wifi.c source change.

## 2027-01-01 11:25:00 UTC+8 — Remove duplicate wireless restart snapshot test fixture declaration

- Parent `main`: `1ec859dec28d31e7fd711c8ed1fdea201948114f`. Exact Wireless radio state #53082070204 failed in the newly added restart snapshot test step because `wireless_start_snapshot_test_context_t` was defined twice (lines 1147 and 1167). HTTPD Authentication #53082070210 stopped at its same wireless restart preflight step when compiling that test file. Removed the second redundant typedef; the first definition remains before all callbacks.
- The source-generation snapshot implementation and workflow assertions are unchanged. Exact-head Actions must recompile/run the regression and demonstrate subsequent workflow steps execute. The production change still requires exact SHA DBDC and XY-C1 build/TRX/artifact validation.

## 2027-01-01 11:22:00 UTC+8 — Share one selector generation across wireless restart startup

- Base `main`: `c59084c116462c1413fa188f0b8b5ce541b13140`. Found a source-level race in `restart_wifi_wl()`/`restart_wifi_rt()`: the sequential AP, WDS and AP-client public start functions each performed their own `*_mode_x` read. A concurrent NVRAM configuration apply between calls could combine mode selectors from different generations; the same split was present in DBDC primary/peer start sequences and stop-failure interface restoration.
- Added `wireless_restart_start_snapshot_read()` policy and mocked begin/read/end regression cases. Production `net_wifi.c` now reads both `wl_mode_x` and `rt_mode_x` plus `wan_route_x` in one transaction before shutting interfaces down, then passes the captured band mode and AP/router selector through AP → WDS → AP-client startup. Rollback restore now takes one complete snapshot and stops the band rather than guessing when it cannot be read.
- Updated `check_wireless_radio_control_error.py` for snapshot-aware DBDC start ordering and extended `wireless-radio-state.yml` to compile/run the restart policy regression under GNU89, ASan and UBSan and verify the production call graph.
- Local C/Python test execution NOT RUN: no local checkout and environment network/DNS is unavailable. New exact-SHA Actions and XY-C1 firmware Build/TRX/artifact must validate this production change. Prior 64320 firmware L3 does not apply to this changed `net_wifi.c`; physical-router L4 remains NOT VERIFIED.

## 2027-01-01 11:21:00 UTC+8 — Reconcile VPN slice, firmware build and wireless/process regressions

- Live main at checkpoint: `9dec1f62371207899257160e08617b4b8a9ccf3f`; backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact production-input SHA `64320aad1cf9fd8f40ae116a1d026e423154c53b` completed XY-C1 Firmware Validation #53079960289 successfully, including Build XY-C1, TRX verification and artifact upload. Artifact `XY-C1-firmware-64320aad1cf9fd8f40ae116a1d026e423154c53b` exists (13,091,565 bytes). DBDC production cross-build, NVRAM transaction audit, process lifecycle inventory and process fail-closed Actions on the same SHA passed.
- The four commits after `64320` modify only VPN regression/checker/handoff/log files; compare confirms no production source changed. VPN lifecycle later passed on `7b25e80`; current Firewall Startup passed on `9dec1f6`. The earlier failures were stale test/checker contracts and were repaired in d06/c29/7b/9dec.
- Current exact-main push Actions all completed successfully: Firewall Startup, HTTPD, MiniUPnP network/lease, UDP framing, select bounds, 802.1x, AI handoff, SSDP, NFQUEUE and options parser. Wireless radio-state #53078706137 and process fail-closed #53078304955 passed on descendants carrying the current wireless/process source tree.
- Local compile/test commands remain NOT RUN because there is no local checkout and container DNS access is unavailable. Router hardware L4 remains NOT VERIFIED. Next development slice is the remaining wireless bridge/APCLI restart snapshot-consumer audit, not another VPN/LAN/WAN re-audit.

## 2027-01-01 11:13:00 UTC+8 — Separate raw and compacted VPN listener assertions

- Base `main`: `7b25e8089fba046461745838dfba7e29d8b9900e`; resulting commit: THIS COMMIT. Exact parent Firewall Startup run #53080547281 failed at line 345 because the compact-token change had also rewritten a raw-source assertion to `"VPNserver"`; the actual C source correctly contains `"VPN server"`. Restored the raw `vpn_start_body` and `vpn_reapply_body` assertions to the source spelling, while retaining `"VPNserver"` only for the two checks against whitespace-compacted function bodies. This keeps listener authorization coverage and normalized execution ordering independently checked.
- Exact parent VPN lifecycle #53080547267 log reached the process-presence tail and had no reported error at the last log read; query job status before classifying it. No production source changed. Local Python execution unavailable (no local checkout / DNS failure); exact-head Actions validate the checker correction.

## 2027-01-01 11:12:00 UTC+8 — Align VPN lifecycle checkers with transactional startup snapshot

- Base `main`: `c29fc0388b9f0009974296b9bcc5f2103967a796`; resulting commit: THIS COMMIT. Exact parent VPN lifecycle run #53080383423 failed in `scripts/check_vpn_server_lifecycle.py:932` because the ordered startup/reapply/PPTP checks still required `vpn_server_read_type_status(&i_type)`. Updated those checks and the corresponding fail-closed phase labels to the shared transactional snapshot helper; the separate type-reader helper remains checked for its other consumers.
- Exact parent Firewall Startup run #53080383551 failed with `ValueError: substring not found`: its function body was whitespace-compacted, including the embedded literal `"VPN server"`, but the new order assertion searched for the un-compacted literal. Updated both normalized order assertions to match `"VPNserver"`; raw-source listener authorization assertions remain unchanged.
- Parent VPN policy binary passed before its lifecycle source checker failed; Firewall startup's earlier steps passed before the stale source assertion. No production VPN C code changed. Local Python execution remains unavailable; exact-head VPN lifecycle and Firewall Startup Actions must validate these checker repairs.

## 2027-01-01 11:11:00 UTC+8 — Anchor VPN snapshot checker to the post-close failure branch

- Base `main`: `d06b327f5a8c0e7849599873010bfdcc3e1d5b04`; resulting commit: THIS COMMIT. Review of the just-published checker exposed an ambiguous `.index("if(result!=0)")`: it selected the earlier error-save branch before `nvram_transaction_end()`, not the later fail-closed return. Tightened the checker to locate the exact compacted post-close return branch and verify it lies between transaction close and output publication. No production C or test assertions changed.
- This is a genuine checker correctness correction to the same VPN snapshot validation slice. Local Python execution remains unavailable (no local checkout and GitHub DNS resolution failed); exact-head Firewall Startup and VPN lifecycle Actions remain authoritative for executable validation.

## 2027-01-01 11:10:00 UTC+8 — Repair VPN transactional snapshot regression contracts

- Base `main`: `64320aad1cf9fd8f40ae116a1d026e423154c53b`; resulting commit: THIS COMMIT. Exact-head VPN server lifecycle run #53079960144 failed at GNU89 compilation because the hostname-token test body had lost its `static void test_server_hostname_token_validation(void)` declaration while `main()` still called it. Restored the named test function; the policy assertions are unchanged.
- Exact-head Firewall Startup run #53079960175 failed in `scripts/check_firewall_remote_service_revocation.py`: it still required the removed standalone VPN type-read failure phase. Updated the contract to assert the transactional enable/backend snapshot in both startup and reapply, transaction-close-before-output publication, fail-closed containment, and snapshot-before-listener ordering. Production C behavior is unchanged.
- Parent-head Process lifecycle inventory #53079960063 PASS; AI handoff docs #53079960321 PASS; MiniUPnP UDP framing, network/lease input, select bounds, SSDP headers, OpenVPN credential staging, PPP options stability, 802.1x and HTTPD security runs #53079960124, #53079960283, #53079960142, #53079960232, #53079960263, #53079960288, #53079960274 and #53079960248 PASS. NVRAM transaction #53079960108, Wireless DBDC #53079960099 and XY-C1 firmware validation #53079960289 were still IN_PROGRESS at handoff. XY-C1 Build/TRX/artifact status remains to be inspected.
- Local GNU89/ASan/UBSan compilation and Python checker execution NOT RUN: no local checkout and the execution environment cannot resolve GitHub. The changed source contracts were checked against the fetched parent source before commit. Exact-head Actions are required to establish executable validation; no firmware L3 or router L4 claim.

## 2027-01-01 11:06:06 UTC+8 — Make VPN startup enable/backend selection transactional

- Base `main`: `5bb1d7981c1e8120eac172363380a031f5a6ed93`; resulting commit: THIS COMMIT. Both `start_vpn_server_locked()` and `reapply_vpn_server_locked()` previously checked `vpns_enable` and `vpns_type` through separate NVRAM reads. A concurrent UI update could combine the enabled flag from one generation with a backend selector from another.
- Added `vpn_server_read_start_config_snapshot_status()`: it reads `vpns_enable` and, only when enabled, `vpns_type` inside one `nvram_transaction`; preserves the first error, requires transaction-close success, and publishes neither output on failure. The early enable-only read remains for the disabled fast path and AP-mode precedence; final pair validation precedes the remote listener and service side effects.
- Added `vpn_server_config_start_snapshot_status()` and host policy regression cases for disabled short-circuit despite type-read failure, missing-type default, supported/unavailable OpenVPN, malformed selectors, read failures, null outputs, and output stability on failure. Exact-head VPN CI still needs to validate the checker and host binary; local host tests/firmware build NOT RUN (no local checkout). Firmware L3 and physical-router L4 NOT VERIFIED.

## 2027-01-01 10:54:08 UTC+8 — Align AP startup errno checker with captured mode API

- Base `main`: `32fb4eb4d61fe5bb446e54142bc234e4e4382f30`; resulting commit: THIS COMMIT. Wireless radio state run #53078449148 failed at `scripts/check_wireless_radio_control_error.py:788`: the checker expected `mode_status` and `ap_mode_status` diagnostics inside `start_wifi_ap_*_internal()`, but the production API now reads/validates `mode_x` and RT AP/router mode in dedicated preflight helpers before those internal functions are called.
- Updated the error-propagation checker to retain internal checks for guest schedule, iNIC enable, authentication selector, and to separately assert that the mode read, mode snapshot, and AP/router-mode read helpers restore errno after logging. This moves the stale assertions to the actual failure boundary instead of weakening selector-error coverage. Production C is unchanged.
- The failing Wireless run had already passed the guest/AP schedule and 802.1X br0 readiness checks. The prior single text-policy job #53078449145 succeeded but was not the Process lifecycle workflow. XY-C1 #53078449103 was still in setup/ccache with Build, TRX and artifact pending; exact workflow names/IDs need a fresh query for this commit.
- Local Python/host execution NOT RUN (no local checkout). Helper bodies were inspected from the parent SHA. Firmware L3 NOT VERIFIED; physical-router L4 NOT VERIFIED.

## 2027-01-01 10:51:32 UTC+8 — Normalize compacted AP band selector assertion

- Parent `main`: `47552bbc54784db32c2c52ff53e7b603094cdddb`. Wireless radio state #53078305012 parsed and executed the repaired inline source-contract checker, then failed at script line 295. The checker normalizes function bodies with `"".join(body.split())`, which also removes the embedded space in the literal `"5GHz AP"`; the assertion incorrectly retained that space. Changed the expected compact form to `"5GHzAP","wl_mode_x"`. No production source changed.
- Exact parent Process lifecycle #53078304955 was still running its process inventory checks (3 successful steps; status propagation/bridge snapshot assertions not yet reached). AI handoff #53078304939 PASS. XY-C1 #53078304930 was still installing dependencies before Build; TRX/artifact pending. No L3 claim.
- The previous source-contract edit was checked against the actual `start_wifi_ap_wl()` helper, which passes `"5GHz AP", "wl_mode_x"` to the checked NVRAM selector reader. Local Python execution NOT RUN; this is an assertion-normalization correction supported by the exact CI traceback. This commit's exact-head Actions remain PENDING.

## 2027-01-01 10:50:06 UTC+8 — Repair wireless/process bridge snapshot source contracts

- Base `main`: `b4a0f5635301bd18087f3050f86294aed60499fd`; resulting commit: THIS COMMIT. Wireless radio state #53077748189 failed in its inline Python source-contract block with `SyntaxError: unterminated string literal` after guest LAN policy tests passed. The malformed signatures came from AP/APCLI/WDS function-body locators; repaired with source-accurate prefixes: AP uses `mode_x`, APCLI/WDS use `mode_snapshot_valid/mode_snapshot`. Replaced obsolete AP public/cleanup checks with current mode-read, mode-snapshot, RT AP-mode resolution and cleanup-result assertions.
- Process lifecycle #53077748093 failed its bridge startup status check because the checker expected `start_wifi_ap_rt_with_cleanup_status`, while current `init_bridge()` calls `start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(rt_radio_on, rt_mode_x, is_ap_mode, ...)`. Updated all six AP/WDS/APCLI call expectations, cleanup wrapper names and RT AP result ordering to the live snapshot-aware interface.
- AI handoff contract #53077748083 failed because the prior handoff lacked the exact mandatory accuracy-checkpoint statement/section headings. Restored validator-required text. WAN DHCP callback #53077748125 PASS; WAN route operation status #53077748109 PASS. XY-C1 #53077748142 remained in `Build XY-C1` at last poll; TRX verification and artifact upload were pending.
- New checker contracts were cross-checked against current `net_wifi.c` and `net_lan.c`. Local Python/host execution NOT RUN (no local checkout). Exact push Actions for this commit are PENDING. Firmware L3 NOT VERIFIED; physical-router L4 NOT VERIFIED.

## 2027-01-01 10:44:55 UTC+8 — Align APCLI mode-snapshot source contracts

- Base `main`: `7889ab5f66e054b55b017ab39dac9840114284e7`; resulting commit: THIS COMMIT. APCLI bridge startup forwards the RT/WL mode captured by `init_bridge()` through `mode_snapshot_valid/mode_snapshot`. The helper reuses that selector while reading remaining SSID/WISP/AutoConnect/AP-mode inputs in its NVRAM transaction; legacy wrappers still use their independent checked read path.
- Exact parent Wireless radio-state run #53077259021 on `e6735eb43880cc5da43c5b1a62d628d89397d38e` passed guest policy binaries and earlier source contracts, then failed at `scripts/check_guest_lan_isolation_status.py:827`: a multiline RT AP wrapper call was matched without whitespace normalization. Normalized the assertion and updated the stale APCLI internal, snapshot helper and wrapper contracts.
- Exact parent XY-C1 run #53077258985 failed before firmware detection at `scripts/check_modem_wan_start_status.py:3112`, because the checker still searched for the removed two-argument APCLI internal signature. The job log confirms Build XY-C1, TRX verification and artifact upload were skipped. Updated this checker to validate the snapshot-aware internals plus both compatibility and bridge-snapshot wrapper paths. Production C and workflows are unchanged.
- The new source-contract tokens were compared against current `net_wifi.c` contents. Local Python/host execution NOT RUN because no local checkout is available. Current parent-head MiniUPnP/802.1x/AI exact-push runs completed SUCCESS; they did not run these two corrected source contracts.
- Exact Actions for THIS COMMIT are PENDING until fetched. Firmware L3 NOT VERIFIED (no same-SHA Build+TRX+artifact); physical-router L4 NOT VERIFIED.

## 2026-12-31 — bridge wireless selector snapshot propagation

- Captured RT/WL radio enable and mode selectors inside one checked NVRAM transaction before bridge startup mutates radio/bridge state.
- Forwarded the captured mode into AP, WDS, and AP-client startup internals; compatibility entry points retain independent checked preflight reads. WDS apply/count and APCLI SSID/WISP/AP-mode continue to use their own transaction boundaries.
- Added bridge transaction lifecycle regression tests for begin/read/end failure and snapshot clearing.
- Updated CI source contracts as internal signatures and bridge wrappers changed.
- Implementation: `7440723`, `bcbfe70`, `35136da`, `4d8fc03`, `a670b9b`, `b24d975`, `392fafc`, `fea00ba`, `6a15a89`, `eceec4d`.
- CI checker maintenance: `5f1370e`, `a152e03`, `a8e11b9`, `9e96165`, `cc9a3d3`, `e6735eb`.
- Exact head at log creation: `e6735eb43880cc5da43c5b1a62d628d89397d38e`; Actions: XY-C1 Firmware Validation: in_progress/pending (53077258985); HTTPD Authentication and Security Regression: completed/success (53077259025); GitHub Actions Workflow File Size Guard: completed/success (53077259047); AI handoff documentation contract: completed/success (53077259006); Wireless radio state regression: completed/failure (53077259021)
- No local firmware compile or router hardware test was executed; validate using Actions and target hardware as appropriate.

## 2026-12-31 — Preserve AP/router mode snapshot through RT3352 iNIC startup

- In `init_bridge()`, AP/router mode had been selected before bridge setup, but the RT3352 iNIC internal startup queried `wan_route_x` again. That second read could observe a different configuration generation from the topology/guest-bridge decision.
- Commit `bf71f9018773845a9271c75fa30ba6d59c1af5b6` passes the selected AP/router value through `start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status()` into `start_wifi_ap_rt_internal()`; the internal MII path validates and consumes the supplied snapshot instead of re-reading NVRAM. Standalone wrappers retain checked mode reads.
- Added fail-closed AP-mode resolver regressions and updated `scripts/check_guest_lan_isolation_status.py` for the new wrapper signatures. Exact-head Actions are recorded in `SESSION_HANDOFF.md`; queued/in-progress checks are not counted as passing.
- The earlier LAN runtime gateway fix `a406595b188446fd0d9c2732159c1a4a36f2916a` and its stale-checker corrections remain in the current source history. Physical router L4 remains unverified.

## 2027-01-01 — Snapshot LAN runtime gateway selectors atomically

- Found a cross-generation read in `update_lan_status()`: AP/router mode and router DHCP enablement were read separately from the LAN address, gateway and previous-metadata tuple. A concurrent configuration update could therefore publish a gateway chosen using selectors from a different NVRAM generation.
- Production commit `a406595b188446fd0d9c2732159c1a4a36f2916a` extends the bounded runtime snapshot to include `wan_route_x` and `dhcp_enable_x` in the same NVRAM transaction, then derives mode and DHCP enablement from those captured strings. AP mode continues to use its independent AP gateway; router DHCP uses the exact `"1"` selector semantics.
- Added policy tests for enabled/disabled/noncanonical DHCP values, AP mode without a router selector, and fail-closed invalid/read-error cases. Added `scripts/check_lan_runtime_snapshot.py` to verify the production snapshot fields and ordering in CI.
- Exact source-SHA WAN DHCP callback workflow `#53073720435` compiled and ran the DHCP lease and LAN callback policy binaries with GNU89/`-Werror`/ASan/UBSan; both printed PASS. It then failed at `scripts/check_lan_dhcp_deconfig.py:1426`, a stale assertion expecting the removed separate DHCP-state read. Checker-only commit `d7cfdade62f91d3b8b1b5ef034643d555b41cd56` aligns that assertion with the coherent snapshot. Its exact-head Actions were not yet visible at the last poll.
- XY-C1 run `#53073720682` for the production-source SHA was still IN_PROGRESS at the last poll; Build/TRX/artifact status must be inspected before any L3 claim. No local tests or physical-router L4 result are claimed.

## 2027-01-01 12:06 UTC+8 — Check guest snapshot transaction callbacks at their actual boundaries

- Exact-head Wireless radio state workflow `#53071724355` on `93b24b6abbaffcdebd57d5319de4dba5e916b0bc` failed at step 7, line 491 of `scripts/check_guest_lan_isolation_status.py`: the checker still expected `nvram_transaction_begin()` directly inside `wireless_guest_activation_snapshot_status()`. The source intentionally delegates transaction begin/end to the registered callbacks `wireless_guest_activation_snapshot_begin()` and `wireless_guest_activation_snapshot_end()`, then passes them to the generic snapshot reader. The reader callback separately uses `wireless_apcli_snapshot_int()`.
- Updated the source checker to inspect wrapper, begin callback, scalar read callback and end callback separately. This directly matches the production adapter boundaries; no C code changed.
- The same checker failure also affects the Process lifecycle path because both workflows invoke `check_guest_lan_isolation_status.py`. This commit re-runs both checks. The 8438 XY-C1 run `#53071491316` completed PASS, but its Build/TRX/artifact steps must be inspected to establish whether firmware was actually produced for that SHA; checker-only builds do not establish L3 for the guest C change.
- No local tests/compilation or physical-router validation are claimed.

## 2027-01-01 11:42 UTC+8 — Correct guest snapshot adapter source assertion

- Exact-head Wireless radio state workflow `#53071491290` on `8438de31c3db1ab5ea040d3a832bc06f06a6c847` failed at step 7. The guest LAN isolation host regression itself passed, then `scripts/check_guest_lan_isolation_status.py:488` incorrectly asserted that `wireless_apcli_snapshot_int()` was called inside `wireless_guest_activation_snapshot_status()`. The production design deliberately separates the wrapper (begin/end transaction and generic snapshot reader) from the read callback `wireless_guest_activation_snapshot_read_int()`, which calls `wireless_apcli_snapshot_int()`.
- Updated the source contract to inspect the wrapper and callback separately. The wrapper is required to own the NVRAM transaction and call `wireless_guest_activation_snapshot_read_with()`; the callback must call the transactional scalar adapter. No production C change was needed.
- AECB Process lifecycle `#53071296062` failed at step 64 on the same misplaced assertion. The exact 8438 XY-C1 run `#53071491316` was still in progress at last poll; Build/TRX/artifact state must be checked before claiming firmware validation.
- No local tests or compilation were run. No TRX/artifact/L3 or physical-router/L4 result is claimed. This checker fix's exact-head Actions are pending.

## 2027-01-01 11:24 UTC+8 — Update duplicate guest activation source contract

- Reviewed the full `.github/workflows/wireless-radio-state.yml` after fixing its first guest-mode checker. A second, later source-contract block still expected independent `wl_radio_x/wl_mode_x` and `rt_radio_x/rt_mode_x` scalar reads. It would fail after the earlier step, even with the Python indentation fix.
- Replaced the duplicate check with band-specific `wireless_guest_activation_snapshot_status(1/0,...)` assertions, explicit rejection of scalar checked reads, snapshot-before-policy-before-interface ordering, and required transactional helper/failure regression tokens. Existing legacy mode helper rejection is retained.
- Parent `aecb019831df6c2dcf3277e84d9826ead1cebb74` has the corrected guest-isolation Python indentation. The new commit re-runs the wireless state workflow with both stale guest scalar checkers corrected. Exact-head Actions are pending.
- No local tests or firmware builds are claimed; no L3/L4 validation claimed.

## 2027-01-01 11:08 UTC+8 — Fix guest-isolation checker indentation

- Exact FC56 Wireless radio state regression `#53071168731` passed the updated mode-selector checker (step 4), then failed step 7 while running `scripts/check_guest_lan_isolation_status.py`: Python raised `IndentationError: unexpected indent` at line 509. The previous checker edit had inserted the mode-range assertion at column zero immediately before an indented statement inside the guest-control loop. This was a checker syntax defect, not a C regression failure.
- Corrected the assertion indentation so the mode-range guard and per-band snapshot checks remain inside the same loop. CI output before the checker error showed the wireless multi-key schedule regression, radio/interface lifecycle policies, Ralink config transaction and guest LAN isolation aggregation checks passing.
- Exact-head FC56 XY-C1 `#53071168773` remains IN_PROGRESS at last poll; Build/TRX/artifact steps have not yet started. Parent LAN Process run `#53071071086` remains IN_PROGRESS before step 134. This correction's exact-head Actions are pending.
- No local test/compile was run. No L3 or physical-router L4 result is claimed.

## 2027-01-01 10:55 UTC+8 — Align wireless mode checker with guest transaction

- Exact Be34 run `#53070855666` (Wireless radio state regression) failed at step 4, `Verify wireless mode selectors reject values outside 0 through 4`, line 74 of the inline checker. Production guest controls now correctly use `wireless_guest_activation_snapshot_status()` to read radio-enable and mode together, but this older checker still required both guest controls to call `wireless_nvram_get_int_status()` independently. AP startup continues to use the scalar checked getter; only the guest-control expectation was stale.
- Updated `.github/workflows/wireless-radio-state.yml` so AP startup retains the scalar contract, while guest controls must use the band-specific atomic snapshot and have no independent checked getter. It also requires the transactional helper and both new guest snapshot regression functions.
- The LAN identity checker fix is in parent `d02976cf453d0e4c401a118d33ac3a8823b1e3a9`; that source's Process workflow is in progress. This correction's exact-head Actions will re-run the wireless and process checks.
- No local C or shell tests are claimed. L3/TRX/artifact and physical-router L4 remain unverified.

## 2027-01-01 10:41 UTC+8 — Refresh LAN identity snapshot source contract

- The Process inventory/lifecycle workflow on parent `a610aab6604820f94f5afbb61ff1a79775a284c6` failed at step 134, `Verify LAN startup error propagation through PID 1 and LAN restart`. The source-level regression still expected `identity_fields[2]=lan_domain` and `identity_fields[3]=lan_proto_x`, but `start_lan()` now correctly snapshots `wan_route_x` at index 2 and shifts AP-only `lan_domain`/`lan_proto_x` to indices 3/4. This was a stale checker contract; the source transaction itself already reads IP, mask, route, domain and protocol together before interface activation.
- Updated the workflow contract to assert the actual field indices and include `wan_route_x` in the ordering assertion, preserving the snapshot-before-ifup requirement and all fail-closed checks.
- Parent main `be34b16545d4530955bfd8878adac5f36d55dd56`: exact Process inventory `#53070855869` PASS; Process lifecycle run `#53070855647` IN_PROGRESS at last poll; XY-C1 `#53070855778` IN_PROGRESS (job 164337759111); Wireless radio state regression `#53070855666` FAILED and requires log inspection. Other returned exact-head targeted Actions were PASS.
- Earlier WAN staged-header run `#53069984681` on SHA `7d0a143c835da805554ae4e6fd7d2101847341e7` remained IN_PROGRESS at last check; use exact-descendant XY-C1 evidence only if all Build/TRX/artifact stages pass on the same SHA.
- Local shell/C tests were NOT RUN. No L3 artifact or physical-router L4 result is claimed. This workflow correction's exact-head Actions remain PENDING.

## 2027-01-01 10:28 UTC+8 — Snapshot guest radio activation selectors atomically

- Reviewed `control_guest_wl()` and `control_guest_rt()`: each read its `*_radio_x` enable flag and `*_mode_x` selector with separate checked NVRAM calls. A concurrent WebUI apply could combine a radio-on value from one configuration generation with station/WISP mode from another before deciding whether guest AP activation is permitted.
- Added a band-aware transactional guest activation snapshot. The radio flag and mode selector now share one NVRAM transaction; a failed read/close discards both outputs and preserves the first error. Mode selectors outside supported range 0–4 are rejected before guest activation. Existing nonzero radio-flag truthiness remains unchanged.
- Added GNU89 host regression coverage for 5GHz/2.4GHz key pairing, single-generation reads, nonzero legacy radio values, first read failure, close failure, malformed mode selectors, begin failure and no partial output. Updated the guest-isolation source checker to reject independent selector reads and require the transactional path.
- Parent main `a610aab6604820f94f5afbb61ff1a79775a284c6`: Process inventory/lifecycle #53070293671 remained IN_PROGRESS at step 91 during this review; optional-listener step 87 PASS. WAN-header XY-C1 #53069984681 on `7d0a143c835da805554ae4e6fd7d2101847341e7` remained IN_PROGRESS at Build step 60; TRX/artifact pending. This commit's exact-head Process and XY-C1 Actions are pending.
- Local compilation and tests are NOT RUN. No MIPS/TRX/artifact or physical-router result is claimed.

## 2027-01-01 10:04 UTC+8 — Align Shadowsocks autostart checker with PID 1 queue

- Exact SHA `7d0a143c835da805554ae4e6fd7d2101847341e7` Process inventory/lifecycle #53069984599 passed the SmartDNS static checker (step 5) and executed the updated optional-listener regression at step 87: shell syntax checks passed and `optional add-on and SmartDNS autostart regression: PASS`.
- The same workflow then failed at step 91, `Check SCUT, vlmcsd, iperf3, mentohust, ttyd, OpenSSH and Dropbear lifecycle status propagation`, in `scripts/check_optional_app_start_status.py:55`. The checker still required the obsolete direct `/usr/bin/shadowsocks.sh start` string in autostart, but the production path now calls `run_optional_protected_listener_start "Shadowsocks" "shadowsocks"` to enqueue PID 1 dispatch. This was a stale source contract, not a service runtime failure.
- Updated the source checker to locate the PID 1 queue call, reject direct Shadowsocks launch within that autostart block, and require the regression tokens for queue dispatch, bypass prevention and UNKNOWN inventory. The CI log showed the new shell regression passing before this checker failed.
- Parent `7d0a143c835da805554ae4e6fd7d2101847341e7` XY-C1 run #53069984681 passed prerequisite steps 55–59 and was still executing Build XY-C1 (step 60); TRX and artifact upload had not started at last poll. This checker-only commit triggers a new exact-head Process validation; the previous build run's final result still must be captured.
- No local test execution is claimed. No L3 or L4 claim until exact-SHA Build/TRX/artifact and physical-router checks succeed.

## 2027-01-01 09:52 UTC+8 — Fix staged AP-mode header include in WAN snapshot

- XY-C1 validation #53068761827 on source SHA `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66` reached the MIPS RC build but failed compiling `net_wan.c`: `wan_ipv4_startup_snapshot_policy.h` used a relative `../../shared/src` include that is invalid after the package is copied into `trunk/build/rc`. The log confirms the shared package installed `ap_mode_read_policy.h` at `trunk/stage/include/shared`, which is already part of RC's staged compiler include path.
- Replaced the include with `<ap_mode_read_policy.h>`. Added `-I trunk/user/shared/src` to the host regression compile so its direct-source fixture resolves the same header. Strengthened `scripts/check_wan_ipv4_startup_snapshot.py` to guard both the production staged include path and the host test include path.
- Parent main: `089878a410d54d800cbd3d6cdfd56bf9d0057697`. Its exact Process inventory/lifecycle run #53069840399 is still IN_PROGRESS; steps 5 and 87 were pending at last poll. The prior `2a5` XY run did not reach TRX validation or artifact upload; this commit's XY-C1 result must be followed on its exact SHA.
- Local C host test and MIPS build are NOT RUN from this session. No TRX/artifact/L3 or physical-router/L4 success is claimed; exact-head Actions are the required verification.

## 2027-01-01 09:41 UTC+8 — Align SmartDNS lifecycle checker with PID 1 dispatch

- The exact `df12b7b77ad7e6371b031f839a57176e36c05bb4` Process inventory/lifecycle workflow #53069634308 failed at step 5, `Validate SmartDNS process-state and stop postconditions`. SmartDNS process lifecycle regression itself passed; the following static checker failed at `scripts/check_smartdns_lifecycle.py:138` because it still required the removed `SmartDNS autostart failed (status=45)` text. The updated autostart fixture now correctly expects PID 1's `SmartDNS start request rejected (status=45)` diagnostic.
- Updated the checker to require the PID 1 notifier stub, nonzero notification result and new diagnostic, preserving the explicit assertion that SmartDNS is not launched directly. The optional-start shell test at step 87 remained SKIPPED behind the earlier checker failure, so it is not yet verified.
- On source SHA `2a5bfb04f9595567a542d1e4e5ddbda0d62f5f66`, XY-C1 #53068761827 later FAILED at Build XY-C1 (step 60); compilation stopped because `wan_ipv4_startup_snapshot_policy.h` included a shared header using a source-relative path unavailable in the copied build tree. The shared header is staged at `trunk/stage/include/shared`; next fix is to include it through that staged include directory and add the shared source include path to the host regression compile.
- Parent exact-head results: Process inventory #53069634336 PASS; Process lifecycle #53069634308 FAIL at the stale SmartDNS source-check assertion. Exact-head Actions for this checker correction are PENDING. No local test, compile, firmware/TRX/artifact or router verification is claimed.

## 2027-01-01 09:26 UTC+8 — Align delayed listener regression with PID 1 dispatch

- Exact-main Process inventory/lifecycle workflow #53068761971 failed at step 87, `Verify optional add-on boot startup status propagation`. The first causal error was `AdGuardHome start was not attempted`: the fixture still expected a direct shell launcher after delayed protected-listener startup had correctly moved to PID 1's `notify_protected_listener` queue. Production authorization code was not implicated.
- Updated `trunk/user/scripts/tests/autostart_optional_start_status.sh` with an allowlisted PID 1 notifier stub. The regression now requires AdGuardHome, ABSENT Shadowsocks and SmartDNS to queue through PID 1, verifies nonzero notification status is logged, rejects direct protected-listener starts, and preserves independent DDNSTO/FRP startup and NVRAM fail-closed checks.
- Base main SHA: `2d21ea4712befd3cb0d59985574a02466d767420`. Exact parent Actions: Firewall Startup #53068761808 PASS; Process inventory/lifecycle #53068761971 FAIL at the stale fixture; XY-C1 #53068761827 IN_PROGRESS. This commit's exact-SHA push checks are PENDING until Actions reports them.
- Local shell syntax/test execution is NOT RUN (no local checkout/runtime available). No C cross-compile, MIPS build, TRX/artifact or physical-router L4 result is claimed. The exact-head Actions run must execute shell syntax and this regression before this slice is considered host-verified.

## 2026-12-31 — Move protected-listener autostart helper to unconditional scope

- Post-commit source review found the new `run_optional_protected_listener_start()` definition had been inserted inside the `adbyby_enable` branch. If Adbyby was disabled, later enabled protected listeners could call an undefined shell function. Moved the helper next to the generic top-level launcher before all feature-specific NVRAM gates.
- Changed all six protected listener calls to invoke the dispatcher directly, not through the generic wrapper, and strengthened `check_firewall_autostart_gate.py` to prove the helper precedes the first optional listener gate and each service call is a standalone top-level line.
- Exact c9cdb Firewall Startup #53068549962 PASS, including static authorization routing and all firewall policy/lifecycle regression steps. XY-C1 #53068549858 and several independent exact-SHA workflows were still queued/in progress at last poll.
- No local shell run, C cross-compile, firmware/TRX/artifact or physical-router L4 result is claimed; successor-SHA Actions required.

## 2026-12-31 — Route delayed protected-listener autostart through PID 1

- Confirmed a boot-time authorization gap: after `init_router()` granted startup, delayed `autostart.sh` invoked six protected listener scripts directly (Adbyby, AdGuardHome, Shadowsocks, SmartDNS, AliyunDrive WebDAV, WireGuard). That bypassed each existing PID-1 restart handler's live firewall/AP/WAN authorization if policy changed before delayed launch.
- Added strict `notify_protected_listener <allowlisted-service>` dispatch in `rc.c`, installed its `/sbin/notify_protected_listener` symlink, and changed only those six delayed boot calls to enqueue their existing RCN restart events. PID-1 handlers recheck current policy and retain their lifecycle locks; WireGuard also rechecks its separate remote authorization. Invalid service names and extra arguments fail closed.
- Kept AliDDNS, DDNSTO and ZeroTier direct as outbound clients, kept FRP on `notify_frp`, and preserved the top-level grant for arbitrary user startup scripts.
- Expanded `check_firewall_autostart_gate.py` to cover the allowlist/event/handler mapping, installed symlink, protected-service routing, absence of direct listener starts, and preservation of outbound-client launchers. Existing Firewall Startup and XY-C1 workflows already watch the changed source, Makefile, autostart and checker paths.
- Exact 5b954 WAN route #53067901112 and AI handoff #53067901141 PASS. This listener-dispatch commit requires its own exact-SHA Firewall Startup/XY-C1 results; no local cross-compile, firmware/TRX/artifact or hardware L4 result is claimed.

## 2026-12-31 — Align initial WAN MTU checker with the preflight snapshot

- Exact 23c6683 WAN route #53067532660 passed the WAN/VLAN, PPP, DNS, DHCP, NAT, bridge and gateway ARP source/status checks, then failed at `check_wan_initial_mtu_status.py:151` because the checker expected `wan_ipv4_startup_snapshot_read(unit, ...)`. The implementation reads a unit-0 snapshot before global WAN side effects and parses it at the per-unit loop entry.
- Updated the MTU contract to verify snapshot read-error and stale-AP rejection happen before global setup, then require protocol parsing from that snapshot before interface-name and MTU handling. Existing MTU failure propagation and IFUP cleanup assertions remain unchanged.
- Exact 23c6683 WAN DHCP #53067532642 and AI handoff #53067532560 PASS; XY-C1 #53067532504 was still in progress at last poll.
- No production C change, local compile, L3 firmware/TRX/artifact or hardware L4 result is claimed. Exact successor-SHA Actions are required.

## 2026-12-31 — Align WAN startup preflight, firewall and DHCP source contracts

- Exact 8c1 WAN route #53067160244 stopped at `check_wan_vlan_setup.py`: the contract still counted six `wan_start_abort_with_remote_service_status()` exits, but the unit-0 coherent snapshot read and stale AP/bridge mode guard add two early fail-closed exits. Updated the expected count to eight and asserted both guards run before global sysctl setup.
- Exact 49b XY-C1 #53067002493 stopped at `check_wan_firewall_status.py`: it expected a per-unit snapshot read followed by parse, while production code captures unit 0 before global setup and parses the same snapshot at the unit-loop entry. Updated the checker to prove read failure/AP-mode rejection precede global side effects and parse failure precedes interface identity/setup. All preceding WAN snapshot regression steps passed; Build/TRX/upload were skipped.
- Exact 49b WAN DHCP callback #53067002544 failed because the workflow compared integer source offsets against string markers, raising a Python TypeError. Converted the mode-read/match checks to explicit offsets.
- No production C changes were warranted by these failures. No local compile, L3 firmware/TRX/artifact or hardware L4 result is claimed; exact successor-SHA Actions are required.

## 2026-12-31 — Restore C-aware WAN checker function extraction

- Exact 3563450 WAN route #53066908260 failed in `check_wan_dns_read_status.py` at the USB-modem DNS identity source assertion. The parser rewrite immediately preceding that run did not skip a forward declaration before finding the next opening brace and compared escaped newline/backslash text incorrectly, so it extracted the wrong/truncated function body.
- Restored the prior C-aware extractor that finds a real definition after semicolon/prototype boundaries, skips braces in comments and literals, and restores self-checks for prototypes, escaped strings, and braces inside comments/literals.
- Exact 49b5031 AI handoff #53067002504 PASS after adding the validator-required canonical checkpoint sentence. WAN DHCP #53067002544 and XY-C1 #53067002493 remained in progress at last poll.
- No production C change, local compile, L3 firmware/TRX/artifact or physical-router L4 result is claimed. This parser fix requires exact successor-SHA WAN route Actions.

## 2026-12-31 — Align WAN snapshot checker and mandatory handoff contract

- Exact 0030190 WAN DHCP callback #53066604808 compiled and ran the GNU89 WAN IPv4 startup snapshot policy regression successfully, then failed in `check_wan_ipv4_startup_snapshot.py` because it still expected a direct `ap_mode_read_policy.h` include. The live `wan_ipv4_startup_snapshot_policy.h` correctly uses `../../shared/src/ap_mode_read_policy.h`; updated the source checker to require that exact relative include.
- Exact 0030190 AI handoff #53066605037 failed because `SESSION_HANDOFF.md` omitted the validator's exact sentence `The checkpoint is mandatory; a document edit is conditional.`. Added it and the explicit `Before context exhaustion` checkpoint wording.
- Exact 0030190 Process inventory #53066604904 and AP/router checked-consumer #53066604823 passed. XY-C1 #53066604778 was still in progress on that earlier SHA; it is not evidence for this commit.
- Rotated the 120-entry root log per protocol: the oldest 100 complete records are preserved verbatim in `docs/dev-log/2026/12/part-100.md`; the newest 20 plus this milestone remain at root (21 entries).
- No local compile, L3 firmware/TRX/artifact or physical-router L4 validation is claimed. Exact successor-SHA Actions are required.

## 2026-12-31 — Make C function extraction ignore comments and literals

- A WAN route source checker reported an unterminated-function error while extracting `start_wan_internal()`. Updated the affected checker helper(s) to count braces only in C code, ignoring braces inside strings, character literals and line/block comments. This preserves the same extracted function contract and avoids false parser failures from non-code text.
- The exact affected checker files were identified programmatically from the `unterminated function` diagnostic; no production C source changed in this parser repair.
- Exact-head WAN route/DNS checks must confirm the parser fix. No local test execution is claimed.

## 2026-12-31 — Align checked WAN configuration contract with preflight snapshot

- WAN startup now reads route mode, protocol, interface and physical MTU through one checked NVRAM snapshot before the unit loop and before WAN side effects. The exact-head `check_wan_dns_read_status.py` failure retained an older requirement for physical WAN configuration to be read by the prior getter path.
- Updated that source contract to require the preflight snapshot call and its MTU/interface/protocol fields, preserving the checked-read requirement while matching the single-generation design.
- Static validation of the fetched source confirms one snapshot declaration and the preflight/read fields; this is not a substitute for CI. The relative shared-header include correction and this contract change still need exact-head Actions.

## 2026-12-31 — Make WAN AP-mode policy include self-contained for host tests

- The exact-head WAN IPv4 startup policy compile failed because the host test compiler could not resolve `ap_mode_read_policy.h` from `trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h` using the test's narrower include search path.
- Changed the header to include the shared policy by a path relative to its own location (`../../shared/src/ap_mode_read_policy.h`). This avoids depending on a caller-specific `-I trunk/user/shared/src` flag and keeps production/test consumers resolving the same helper definitions.
- This is a compile-path fix only; exact-head WAN IPv4, WAN callback, WAN route and XY-C1 Actions must validate it. No local compile is claimed.

## 2026-12-31 — Repair WAN snapshot host regression and exact-SHA source contracts

- Exact b788485 WAN DHCP callback #53065938941 reached the WAN startup snapshot policy compile and failed because its standalone host command omitted the shared include root, even though the production header correctly includes shared `ap_mode_read_policy.h`. Added `-I trunk/user/shared/src` to that test compile command and direct unit assertions for bridge/router parsing, missing-key compatibility, read failures and snapshot mismatch.
- Exact b788485 WAN route #53065938908 passed the preceding NAT, PPP demand and DNS/manual-mode checks, then failed because the final source assertion still required a per-unit snapshot read. Updated it to require the actual one-time unit-0 preflight read.
- Exact b788485 AI handoff #53065938905 exposed that the durable handoff used different wording for the required one atomic main commit rule. Updated the checkpoint with the exact canonical phrase and current run states.
- No production C changes in this repair. No local compiler is available; exact successor-SHA push Actions are required. XY-C1 #53065938918 and Process inventory #53065938915 were pending at last inspection; no L3 or L4 result is claimed.
- Commit: THIS COMMIT (resolve SHA on next recovery).

## 2026-12-31 — Align WAN and VPN source checkers with refactored startup APIs

- The WAN startup implementation now reuses one function-scope configuration snapshot read before side effects, but the interface-name and modem status checkers still looked for the removed per-unit read. Updated those assertions to require `wan_ipv4_startup_snapshot_read(0, &startup_snapshot)`.
- The WAN PPP launch wrapper now requires `expected_ifname` and forwards it through the lifecycle-locked helper. Updated the VPN lifecycle source contract to verify that argument and the early null/empty-interface rejection before unit validation and lock acquisition.
- These were checker-only causes observed on exact d237e8c: WAN DHCP callback #53065319711; WAN route #53065319712; VPN lifecycle #53065319463; USB modem #53065319728; Firewall Startup #53065319697; Process lifecycle #53065319645; XY-C1 #53065319630. Relevant preceding C/policy regressions passed; XY-C1 stopped before the firmware build step. No production C changed in this milestone.
- No local checkout/compiler was available. Exact successor-SHA push Actions are required; no L3 firmware or hardware L4 result is claimed.

## 2026-12-31 — Fix WAN startup snapshot ownership and test literals

- Re-inspection of exact d237e8c source found a serious shadowing bug: start_wan_internal() had the correctly initialized function-scope startup_snapshot, but the existing WAN loop still declared a second block-local snapshot with the same name. The loop therefore parsed an uninitialized tuple instead of the mode/config snapshot acquired before WAN side effects. Removed the inner declaration; the one function-scope object now serves both the early AP-mode gate and subsequent protocol parsing.
- Fixed four malformed '\\0' character constants in the new AP-mode/read-error policy tests; they must be the single-backslash C null character constant '\0'.
- Updated the WAN snapshot checker to assert exactly one declaration, one pre-loop read, no per-unit reread, and parse only after the loop begins. Updated the PPPoE manual-mode checker to expect the same preflight snapshot rather than a removed per-unit read.
- This repair is source/test/checker-only and is not yet validated by Actions. Exact-head WAN IPv4, WAN callback, WAN route and XY-C1 runs are required; local compiler is unavailable.

## 2026-12-31 — Fence WAN startup against a stale router-mode caller

- The boot path caches is_ap_mode before LAN/DNSMasq startup and later enters start_wan_internal() using that earlier branch. LAN and DNSMasq now each validate wan_route_x in their own configuration transaction, but start_wan_internal() previously performed TCP sysctl, callback-link, VLAN/WISP/IPTV, NAT/resolver and route setup before it read wan_route_x at all. A concurrent router→AP change could therefore allow stale WAN startup to proceed.
- Extended wan_ipv4_startup_snapshot with is_ap_mode and read wan_route_x first in the same transaction as WAN protocol/interface/MTU/PPP/IPoE configuration. When bridged, policy returns the AP-mode marker without reading WAN-only keys; when missing, the selector retains legacy router default. Read and transaction-close failures invalidate the whole snapshot.
- Hoisted the snapshot read to the top of start_wan_internal(), before wan_vars_reset_status handling and every WAN setup side effect. AP mode rejects the stale start with EAGAIN and propagates that status to the remote-service gate, preventing router-only VPN/UPnP listeners from being authorized by the caller's cached false Boolean.
- Added GNU89 policy cases for AP-mode WAN-key suppression, missing selector defaulting to router, and route-selector read failure closing/clearing the snapshot. Updated the dedicated WAN startup checker and embedded WAN callback/WAN route workflow assertions. No local compiler is available; exact-head Actions are the validation gate.

## 2026-12-31 — Fix integer/string ordering bug in LAN mode source contract

- Exact 139aae9 WAN DHCP callback #53064751736 passed the compile/policy suite and failed only in the embedded Python checker with `TypeError: '<' not supported between instances of 'int' and 'str'` at line 2252. The new assertion compared source offsets against the route-field token string instead of its offset.
- Converted the route-field token to `start_route_field_at = start_lan_compact.index(start_route_field)` before comparing all source positions. This keeps the intended ordering contract intact; no production C changed.
- Exact 139aae9 HTTPD Security #53064751704 PASS, 802.1x #53064751748 PASS, AI handoff #53064751696 PASS. XY-C1 on production SHA 8678ecf #53064353255 remains active in Build XY-C1; TRX/artifact pending.

## 2026-12-31 — Update WAN callback workflow for LAN mode-generation snapshot

- Exact 6ac21ce WAN DHCP callback #53064559020 compiled and passed the DHCP and LAN runtime/deconfig policy binaries, then failed the embedded workflow source assertion because it still expected lan_domain at identity_fields[2]. The production LAN snapshot now stores wan_route_x at index 2 and lan_domain at index 3.
- Updated the embedded assertion and strengthened it to require the selector field, router/AP counts, and selector parse/compare to occur after the transaction snapshot but before br0 address configuration. The workflow watches net_lan.c and its own YAML, so this correction will trigger a fresh exact-head run.
- Exact 6ac21ce HTTPD Security #53064559014 PASS and AI handoff #53064559025 PASS. XY-C1 #53064559039 is still running; no TRX/artifact result yet. The production SHA 8678ecf has DNSMasq lifecycle, AP-mode, handoff and process-inventory PASS; its XY-C1 build remains in progress at last poll.

## 2026-12-31 — Complete LAN deconfig checker index migration

- Exact-head e005fcde WAN DHCP callback #53064089104 passed the LAN DHCP runtime/deconfig policy binary, then failed the source checker at line 1482 because its remaining AP protocol field marker still expected identity_fields[3]. The LAN mode fence correctly inserted wan_route_x at index 2, so lan_proto_x is index 4.
- Updated the last stale protocol-field marker and its ordering contract to index 4. DNSMasq mode-generation fence commit 8678ecf has exact-head DNSMasq lifecycle PASS (#53064353122), AP-mode consumer PASS (#53064353086), AI handoff PASS (#53064353063), and process inventory PASS (#53064353068).
- Exact-head XY-C1 on 8678ecf #53064353255 remains in progress with Build XY-C1 active; TRX/artifact not yet completed. No L3 claim.

## 2026-12-31 — Fence DNSMasq startup against stale AP/router mode

- LAN startup now verifies its caller-selected mode against wan_route_x in the LAN identity transaction, but DNSMasq can be started later from the same cached caller Boolean. Its own DHCPv4/DHCPv6/static-host startup transaction previously omitted wan_route_x, leaving a gap where a concurrent mode change after bridge setup could publish dnsmasq configuration using the old mode.
- dnsmasq_startup_nvram_snapshot_read() now captures wan_route_x and compares it with is_ap_mode inside the same transaction that captures DHCP, IPv6 and static-host settings. A mode drift returns EAGAIN and clears all output snapshots; a backend read failure is propagated and the transaction is still closed. Missing wan_route_x retains the legacy router-mode default.
- Added GNU89 policy regressions for both mismatch directions, matching AP mode, missing router default and mode-read failure/transaction cleanup; expanded the DNSMasq source checker to enforce transaction and call ordering. Local compilation is unavailable; dnsmasq-lifecycle Actions on the exact commit are the test gate.

## 2026-12-31 — Finish aligning the LAN DHCP snapshot checker index

- Exact-head aa6f504 AP/router mode regression #53063928804 passed both its GNU89 policy binary and AP/router source-contract checker.
- Exact-head WAN DHCP callback #53063928730 passed the LAN DHCP runtime/deconfig policy binary and earlier array/index checks, then failed on one redundant legacy assertion still expecting lan_dns2 at index 6. Updated this final assertion and its ordering check to index 7, matching the eight-entry snapshot with wan_route_x at index 2. Product source unchanged.
- Exact-head XY-C1 #53063928762 remained in progress at last poll; Build/TRX/artifact had not started yet. The current checker-only correction will run on the next SHA.

## 2026-12-31 — Refresh LAN snapshot checker contracts for the mode fence

- Exact 7086 AP-mode consumer run #53063670319 passed the compiled AP-mode policy test, then failed because the checker compared un-compacted multiline C calls as single-line strings. Normalized the LAN startup body for call/order assertions.
- Exact 7086 WAN DHCP callback #53063670514 passed the LAN DHCP runtime/deconfig policy binary and failed only at the old source contract requiring a 7-element snapshot array with AP fields at indexes 2–6. The newly added router-mode selector makes the array size 8, uses index 2 for `wan_route_x`, shifts AP fields to 3–7, and uses counts 3/8. Updated the checker to this actual source contract; no product code changed in this correction.
- Exact-head AP-mode, WAN DHCP, WAN route and XY-C1 Actions on the replacement SHA must validate the corrected contracts.

## 2026-12-31 — Make the LAN mode policy dependency explicit

- Follow-up build review found `net_lan.c` used `rc_ap_mode_read_status()` and the new snapshot comparison helper through transitive includes. Added the direct `ap_mode_read_policy.h` include so the dependency remains explicit and robust to unrelated header changes.
- Reordered the header comments so the legacy fallback contract documents its own helper. The production behavior and regression contract are unchanged; exact-head Actions remain the compile gate.

## 2026-12-31 — Fence LAN startup against a stale AP/router mode selection

- `rc.c` selects AP/router mode before bridge initialization and passes that Boolean into `start_lan()`. The LAN identity transaction previously captured IP/netmask and, for AP mode, domain/protocol/gateway/DNS, but not `wan_route_x`; a concurrent route-mode update could therefore make the branch choice disagree with the NVRAM generation that supplies the interface/resolver tuple.
- Added `wan_route_x` to the same transaction for both router and AP startup. `start_lan()` now parses the captured selector and rejects a mismatch with the caller's earlier mode using `EAGAIN` before `br0` IP configuration or dependent service activation.
- Extended the existing GNU89 AP-mode policy regression to cover both drift directions and Boolean normalization. The AP-mode checker now enforces snapshot/compare ordering before bridge activation. Exact-head AP-mode, WAN, HTTPD and XY-C1 Actions are the validation gate; no local compile is available.

## 2026-12-31 — Update WAN firewall recovery contract to the fenced PPP launch API

- Exact 47a4 XY-C1 host validation #53062652599 passed the WAN firewall UPnP refresh status checks, then failed `scripts/check_wan_firewall_status.py` because its three ordered-operation markers still expected `launch_wan_pppd(unit, wan_proto)`. The production call includes the original `wan_ifname` to enforce the PPP protocol/interface snapshot generation.
- Updated the three call markers to the three-argument API. This checker is already included in XY-C1, WAN DHCP callback, and WAN route path filters, so the new source-check contract will rerun on the next main SHA. No production C source changed.
- Exact 47a4 WAN DHCP callback #53062652722, HTTPD Security #53062652645, USB modem identity #53062652646, AI handoff #53062652819, Firewall Startup #53062652665 and workflow file-size guard #53062652697 PASS. XY-C1 is host-only and failed at the stale WAN firewall checker; Build/TRX/artifact were skipped. Process inventory #53062652682 remained in progress.

## 2026-12-31 — Normalize DHCP snapshot invocation tokens in the WAN route checker

- Exact-head 47a4 WAN route run #53062652760 passed the GNU89/ASan/UBSan policy suite through the XUPnPD regressions, then failed the source assertion `WAN DHCP must read dynamic-route intent in the transactional hostname/VCI option snapshot`. The cause was comparing a no-whitespace expected call against the spaced-normalized source body.
- Added a whitespace-free token stream for the snapshot invocation and `-O33/-O121/-O249` ordering checks, while leaving other source assertions on the readable spaced form. Exact new-SHA WAN route Actions are required.
- On 47a4, WAN DHCP callback #53062652722 PASS, HTTPD Security #53062652645 PASS, USB modem identity #53062652646 PASS, AI handoff docs #53062652819 PASS, Firewall Startup #53062652665 PASS, and workflow file size guard #53062652697 PASS. XY-C1 #53062652599 and Process inventory #53062652682 were still running at last poll. No firmware L3 claim.

## 2026-12-31 — Reconcile PPP launch interface contract and WAN snapshot checker

- Exact 84f072b WAN route run #53062288971 failed in `check_wan_vlan_setup.py` because generated `snprintf()` argument checks searched raw multiline source while the implementation's call spans lines. Updated the assertions to use the whitespace-compacted function body; route-add and IPTV checked-read requirements remain unchanged.
- Exact 84f072b HTTPD Security #53062288940 failed at an embedded assertion requiring the obsolete two-argument `launch_wan_pppd(unit, wan_proto)` call. Exact ancestor XY-C1 host regression #53061365504 failed in `check_modem_wan_start_status.py` at the same stale API expectation. The public launcher now takes `(unit, wan_proto, wan_ifname)` so it can fence PPP option publication against the expected interface generation. Updated both contracts and assert the wrapper validates and forwards `expected_ifname`.
- Added `scripts/check_wan_vlan_setup.py` to the WAN DHCP callback workflow's push/PR path filters so the shared DHCP snapshot contract change triggers that regression. No product C source changed; exact-head Actions on this replacement SHA are required.

## 2026-12-31 — Pin WAN DHCP route-option use after the snapshot gate

- Follow-up review of the new `check_wan_vlan_setup.py` contract found its route-option order check used an over-broad fallback token, which could not represent the actual `-O33/-O121/-O249` argument sequence. Replaced it with explicit ordered positions for all three options after `option_snapshot.request_dynamic_routes`.
- This is a checker-only correction to the just-published `1869e8f`; no product source changed. Exact-head Actions on the replacement SHA are still required.

## 2026-12-31 — Align DHCP snapshot source contracts with coherent startup generation

- Exact-head WAN DHCP callback #53061882117 reached its embedded source checker and failed because the checker expected the vendor-class selector to be tested before hostname sanitization; production code correctly builds the hostname argument before checking the vendor-class argument. Corrected the ordering contract to match actual execution.
- Exact ancestor WAN route #53061365481 failed only in `check_wan_vlan_setup.py`: it still required the old independent checked `dr_enable_x` read in `start_udhcpc_wan()`. The production path now includes dynamic-route intent in the same three-key transaction as hostname and vendor class. Updated the contract while retaining direct checked-read requirements for route-add and IPTV DHCP, plus the transaction missing/read/close-failure regression matrix.
- No product C source changed. Local checkout/compiler is unavailable; exact-head push Actions are required to validate both checker corrections.

## 2026-12-31 — generation-consistent wireless restart targets

- Fixed scheduled radio restart target capture so mode selectors, AP/router selector, APCLI values, and primary/DBDC peer radio targets are read within one NVRAM transaction (`11891a9598396e496bd30b7ade246ca0a44e0ea8`).
- Added policy regression coverage for target-read ordering and fail-closed target-read failure.
- Aligned static CI contracts with the snapshot flow and strengthened DBDC peer-target ordering checks through `d1833e21b9e4f7e2329cf6fc02a2e7c46f596624`.
- Local compile/host execution/cross-build was not available in this session; GitHub Actions state is recorded in `SESSION_HANDOFF.md`. No hardware runtime verification claimed.

## 2026-12-31 — autonomous continuation

- Confirmed the frozen backup ref remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Main before this handoff-only commit: `899a5d1780e725d4d224e25e4057c6972a67cdae`.
- Landed a coherent NVRAM snapshot for the RSSI driver thresholds and optional 802.1X auth selector on both bands, plus C regression and source/workflow contracts (see commit list in `SESSION_HANDOFF.md`).
- 802.1X regression run `#53104298594` on `bab2b98a68ff7335f071436593abc0b7204a31e`: PASS.
- MiniUPnP config stability run `#53105650986` on the expected `899a5d1780e725d4d224e25e4057c6972a67cdae` SHA: `SUCCESS`; exact run remains the authority for final status.
- No production firmware/TRX artifact or physical-router verification claimed.
- Next source-review task: PID 1 synchronous child wait and signal/wakeup semantics; implement only after confirming a reproducible defect.


## 2027-01-01 — Correct Aria2 workflow trigger path coverage

- Exact Aria2 lifecycle run #53115847541 on `3cc995f4d46aa6ea214338f77a17cc8a9dafc4e6` passed shell syntax, the Python source contract, shared lifecycle-lock ownership/contention, checked-NVRAM restart preflight, and process/PID-reuse regressions. Review then found a separate trigger defect: the NVRAM regression path was duplicated under `push` and missing under `pull_request`; the previous checker counted two aggregate occurrences and accepted the misplacement.
- Removed the duplicate push entry, added the missing pull-request entry, and strengthened the checker to require every required path exactly once in each trigger-specific block. No production source changed. Exact-head Actions on the replacement SHA must validate the corrected checker and filter.

