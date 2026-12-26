## 2026-12-26 — Preserve secondary cleanup error ordering

- Refined the detached-exec secondary status selection: when the handshake already failed, the child-stop result is first, mask-restore failure is next, and emergency SIGCHLD-unblock failure is last. The reported secondary status now retains the earliest nonzero outcome rather than accidentally preferring the later fallback result. The RC log label now covers either rollback or signal-mask recovery.
- Tightened the source contract to check this order. No primary error precedence changed; the handshake error remains the return value if it occurred before mask restoration.
## 2026-12-26 — Keep an earlier handshake failure primary when mask restoration also fails

- Tightened the detached-exec multiple-failure path before CI completed: a parent read/exec-handshake error occurs before SIGCHLD-mask restoration. When both fail, the handshake error must remain the returned primary status; the mask restoration or rollback error is reported through `cleanup_status_out`. The initial implementation already preserved the handshake error when mask restoration succeeded, but the double-failure branch still returned the later mask error.
- Updated the static integration contract to require the same first-error ordering in the mask-failure path. This is a narrow follow-up to `2a9fe87a440c35ea3ea40af2e26430ea82514292`; exact-SHA validation for both steps will be inspected, without claiming a completed run for the earlier SHA.
## 2026-12-26 — Preserve detached-worker startup errors and report failed rollback separately

- Found a concrete cleanup-reporting defect in `rc_detached_exec_start_with_session_ops()`: after a successful exec but a parent handshake failure, a failed targeted SIGKILL replaced the primary handshake errno; after parent SIGCHLD-mask restoration failed, the helper attempted to kill the launched worker but discarded the stop result entirely, and also discarded failure of the emergency SIGCHLD unblock. The `start_detached_script()` caller could not report those secondary outcomes.
- Added an explicit cleanup-status output API while retaining the existing helper signatures. The primary handshake/mask restoration status remains the return value and `errno`; the first failed child rollback or fallback mask recovery is returned separately. `start_detached_script()` now logs incomplete rollback cleanup without masking the original launch failure.
- Added a GNU89 regression that makes the exec handshake fail with EINTR after CLOEXEC EOF, injects EPERM for the targeted child SIGKILL, verifies EINTR remains primary and EPERM is returned through the cleanup output, then explicitly kills/reaps the test worker. Updated `check_process_lifecycle_integration.py` to require both failure paths to propagate cleanup status and the real RC caller to log it. Exact-SHA Process lifecycle Actions are pending.
- Prior exact CI: `a5feb40c48ae87ec7c145275faca846177616738` LLTD daemon lifecycle PASS (`51904871836`); AI handoff documentation PASS (`51904871867`); all nine other completed MiniUPnP/HTTPD/802.1x checks on that SHA PASS. Process inventory/lifecycle regression `51904871853` was IN_PROGRESS (116/151 steps at the latest poll); no PASS claim. No firmware L3 or physical-router L4 result is inferred from this slice.
## 2026-12-26 — Bring the LLTD lifecycle checker in line with PID-file stop postcondition

- LLTD lock workflow run `51904650878` on source SHA `4b39e3f6c20f3ef80eb295d49de23dee63435238` failed only in `scripts/check_lltd_lifecycle_lock.py`: the existing checker still required `stop_lltd_unlocked()` to immediately `return kill_services_with_pidfiles(...)`. The GNU89 ASan/UBSan LLTD lock test passed. The same production-source contract had already been updated in `check_process_lifecycle_integration.py`, but the dedicated LLTD checker was a second independent stale assertion.
- This commit updates the dedicated LLTD checker to require the targeted `br0` PID-file signal followed by a global `lld2d` inventory scan, `optional_daemon_stop_complete`, snapshot release and first-error mapping. It does not weaken or delete the PID-file identity requirement.
- cdb8931 Process inventory run `51904710822` had been queued at the last poll; its corrected compact-source assertions require a follow-up exact-SHA result. Exact LLTD checker and process-lifecycle reruns for this commit are pending.
## 2026-12-26 — Align compact-source postcondition assertions

- RStats policy run `51904389229` on `7b42581195750528578c03a0324e45d03eec9691` completed PASS: the GNU89/ASan/UBSan RStats test compiled and ran, and deferred dispatch/storage plus optional-daemon recovery checks passed. The process-lifecycle run `51904389201` executed its compile/runtime tests and all integration checks up to the RStats source contract, then failed only because the newly added checker searched a whitespace-compacted C function for the spaced token `return result;`; the actual compact token is `returnresult;`.
- LLTD source commit `4b39e3f6c20f3ef80eb295d49de23dee63435238` also introduced the same spaced-token assertion against a compact source string in two LLTD contract sections. This commit corrects all three checker assertions; no production C changes are made in this checker-only follow-up.
- MiniUPnP config workflow run `51904502677` on `f7578fbd3647ff55714b15b344a8f53d0da41d49` had reached its final regression steps and was still IN_PROGRESS at this poll. Exact-SHA result must be checked separately. 4b39 process-lifecycle rerun follows from the corrected static contract.
## 2026-12-26 — Confirm global LLTD absence after PID-file-targeted stop

- Applied the same singleton postcondition fix to LLTD after tracing its complete RC lifecycle: `start_lltd_enabled_unlocked()` launches only the `br0` instance and considers `lld2d` a process-name singleton, while `restart_lltd_unlocked()` already performs a global `process_inventory_scan("lld2d")` before starting a replacement. `stop_lltd_unlocked()` previously stopped only the br0 PID-file identity and returned success without checking for another live `lld2d` generation.
- LLTD stop now preserves the targeted PID/start-time signaling boundary, then requires a complete global inventory to confirm ABSENT before returning success. RUNNING maps to EBUSY, UNKNOWN preserves the scan errno, and a primary command failure remains primary. No non-PID-file generation is signaled.
- Updated both LLTD source-contract sections in `check_process_lifecycle_integration.py` to enforce command → global scan → stop postcondition ordering, snapshot release and first-error mapping. Existing `optional_daemon_policy.c` host regression already tests RUNNING/UNKNOWN/ABSENT postconditions and primary errno preservation; the process lifecycle workflow compiles/runs it and the integration checker.
- Exact-SHA process-lifecycle and lifecycle-inventory Actions are pending. No local compile or physical-router L4 is claimed.
## 2026-12-26 — Repair MiniUPnP heredoc assertion indentation

- Firewall Startup checker refresh on `e7eb91f91eccb2563899611c92efad43f45faaf2` passed (`51904166034`). MiniUPnP config run `51904166080` failed because the first inserted Python assertion line had 20 spaces while its heredoc peers had 10, causing `IndentationError` before the regression script executed. The C and all preceding MiniUPnP tests passed.
- This commit fixes only that heredoc line's indentation. The semantic assertions still distinguish boot-authorization revocation from the ordinary service selector path; exact-SHA MiniUPnP validation is pending.
## 2026-12-26 — Verify singleton RStats absence after PID-file-targeted stop

- Fixed a confirmed false-success path in `stop_rstats_unlocked()`: a stale PID file can identify a vanished process generation while a different `rstats` generation remains alive. The PID-file stop helper correctly avoids signaling an unowned generation, but the wrapper previously returned success without checking the singleton service's global postcondition.
- The stop path now performs a complete `process_inventory_scan("rstats")` after the targeted stop and only reports success when the command succeeded and the postcondition is ABSENT. RUNNING becomes `EBUSY`; UNKNOWN preserves the procfs scan error; a primary stop-command error remains primary. The inventory snapshot is always released.
- Added `test_pidfile_targeted_singleton_stop_requires_global_absence` to the GNU89 ASan/UBSan RStats policy test and updated the process-lifecycle integration checker to require command → global scan → stop postcondition ordering. `rstats-stability.yml` now includes the shared-header search path and asserts the regression is present.
- Exact-SHA RStats, process-lifecycle and compiler/checker Actions are pending for this commit. No local compilation or physical-router L4 is claimed.
## 2026-12-26 — Repair YAML heredoc indentation in the UPnP checker refresh

- The first checker-update commit `0c2b2cfc9ca4f430212dea5db1b7bb358c030ae2` created the intended assertion changes but omitted YAML block indentation on inserted heredoc lines. GitHub recorded Firewall run `51904100341` and MiniUPnP config run `51904101771` as failed with zero jobs; no test job ran and no product behavior was evaluated.
- This commit restores the required ten-space YAML `run: |` indentation while preserving the new assertions: UPnP boot authorization must default closed, and runtime revocation stop is distinguished from the ordinary NVRAM-selector stop. The exact-SHA reruns are the acceptance check.
## 2026-12-26 — Reconcile firewall and UPnP contracts with fail-closed boot authorization

- Main source commit `e4d62940a4685e8f4fe3640003932e613153ed00` removes the unsafe default-allow initialization of `upnp_boot_start_allowed`; PID 1 must explicitly grant the immutable boot authorization. Runtime UPnP update now stops an already-running daemon when that authorization is revoked, before reading the ordinary service selector.
- Exact `e4d62940` Actions confirmed the Process lifecycle inventory, RStats policy, AP/router mode, MiniUPnP daemon lifecycle, HTTPD security, wireless and other reached host regressions PASS. Firewall Startup run `51903401499` failed at a stale assertion still requiring the old `= 1` default. MiniUPnP configuration run `51903402347` failed at a stale ordering assertion that did not distinguish authorization revocation from the normal selector-driven stop path.
- This checker repair changes the firewall contract to require the zero-initialized fail-closed gate, and tests the two UPnP stop paths separately: revoked boot authorization stops a confirmed-running daemon before selector access; the normal path reads the selector before stop/signal. Exact reruns are pending.
- XY-C1 firmware run `51903402170` and JCG-Q10Pro/JCG-836PRO DBDC builds `51903402244` were IN_PROGRESS at the last poll. No firmware/trx PASS is claimed here. No local checkout/compile or physical-router L4 is claimed.

## 2026-12-26 — Enforce cgroup lifecycle for Shadowsocks proxy and DNS/watchdog launches

- The Shadowsocks lifecycle work after `e2fcadca83fddf76cfe4b8e97d488a1d65316815` spans `359eb2ee8e53c044900cf485826a3c27f777522c`, `6ab027ff0880be3cca0ffaa2cad20a135021f8c2`, `a647bb2f42f852fcf2c417ecab04b15bbb5d620a`, `f8dd9348066cc57bad2fe42865adb38fb584544f`, `e1ec852379d071ceaabe4e97e0f282bbbe04f577` and `92ea495b3d142bb0ea3279eb3824d6089303dace`.
- Cgroup cleanup attempts every task migration and directory removal while preserving the first error; `ssp_close()` propagates failed cleanup. DNS proxy launches and watchdog restart launches now use the cgroup-enforcing gate and bounded readiness/rollback handling. The initial source-checker failure was corrected without weakening the runtime assertions.
- Exact Shadowsocks lifecycle run `51903402720` and process fail-closed run `51903402477` PASS on main `e4d62940a4685e8f4fe3640003932e613153ed00`. Product-source XY-C1 Build/TRX/artifact had previously passed on `f8dd9348066cc57bad2fe42865adb38fb584544f`; subsequent changes in this series were checker/handoff edits, not firmware product inputs. Physical-router L4 remains NOT VERIFIED.
## 2026-12-26 — Compare the complete process identity during service lifecycle checks

- Source commit `e2fcadca83fddf76cfe4b8e97d488a1d65316815` fixes a concrete process-generation comparison gap: `service_lifecycle_identity_equal()` compared PID, start time, argv[0], argv[1] and comm, but omitted argv[2], while the process inventory validator compares all three argument hashes. The omission could incorrectly accept a PID-file replacement as the original generation during a notification transaction.
- Added argv[2] to the production comparator. The injected regression changes only `argv2_hash` on a replacement generation during notification validation and asserts UNKNOWN/EAGAIN with zero notification, TERM or KILL signals. The fake validator now compares the complete captured identity.
- Exact SHA Actions PASS: Service lifecycle ESRCH `51900350391`; Process inventory/lifecycle `51900350297`; process inventory job `51900350324`; AP/router mode `51900350360`; HTTPD auth/security `51900350307`; Crond lifecycle `51900350293`; NVRAM transaction boundary audit `51900350280`; Inadyn lifecycle `51900350273`; watchdog signal `51900350278`.
- XY-C1 firmware run `51900350308` was still IN_PROGRESS at its last poll: pre-build checks passed, but the firmware build itself and TRX verification had not completed. No firmware PASS is claimed.
- Completed the previous handoff's WDS/APCLI/DBDC review without finding a reproducible defect. Also traced PID1 boot gating and deferred mdev retry; no further source change was justified.
- Verification boundary: no local checkout/compile and no physical-router/L4 validation. The dedicated Actions job compiled and ran the updated C test with GNU89, Werror, ASan and UBSan.

## 2026-12-26 — Firewall cleanup retry and retained staged-hook rollback

- Source baseline: `d57a61875397f2e41e6fd09c0bf0451c782ae373`; the session handoff refresh is committed separately with this log entry in one complete tree on top of that baseline.
- Fixed firewall snapshot cleanup to use the bounded EINTR-aware unlink helper (`220413351d457a0e4846dd9189051a88650cb7a0`), and temporary firewall rule-file cleanup to use the shared bounded retry contract with transient/persistent EINTR regressions (`5f06eb6af06db48210bf07f3a1f59cf79f675d6a`).
- Added staged firewall-hook EINTR cleanup and regressions. The initial `d9aece0` test fixture edit accidentally removed existing test definitions and its action failed compilation; the complete fixture was restored from the original blob before adding new injected unlink tests. Firewall run `51898241078` on `a2e789f9e1023078b47ba3dc57c1353fa13482d9` passed.
- Fixed a second-order cleanup leak: the stage helper now preserves a failed temporary pathname, and a bounded eight-entry registry in `firewall_hook_file.h` tracks deferred failures. `firewall_ex.c` retries those paths before a later ruleset rebuild and refuses the rebuild if any path remains or could not be tracked. Regression covers duplicate tracking, retain-on-failure/retry success, invalid paths, and capacity overflow (`c8b277db7ff0e60bca2aaf2f6f957df5e28c3f04`).
- Reconciled stale workflow source contracts in firewall, HTTPD, and daemon lifecycle checks. The initial C8/149 workflow failures were stale assertions, not ignored; they were updated in `d5bd4240300e6d70799c48475dcc9475cf87783d` and `d57a61875397f2e41e6fd09c0bf0451c782ae373`. The d57 exact-SHA Firewall (`51899388632`), HTTPD (`51899388674`), USB modem (`51899388654`), WAN route (`51899388631`), and WAN DHCP (`51899388697`) runs passed. Process inventory (`51899388726`) and XY-C1 build (`51899388706`) were still in progress at the last poll.
- Other commits in this segment: `9a4e21c` aligned PID1/SSH mode-switch assertions; `a1fb10f` added FRP partial-launch rollback; `b1781bed` preserved failed staged-hook paths; `dc9c760` and `149b746` refined source checkers. All changes used full Git trees and expected-SHA non-forced ref updates.
- Verification boundary: no local checkout/build and no physical-router run. Exact Action outcomes above are the only CI claims.
- Next source task: focused review of WDS/APCLI per-interface stop/restore and DBDC state in `trunk/user/rc/src/net_wifi.c`, with a regression in `tests/wireless_radio_policy.c` or the relevant wireless test; first poll the two exact-SHA runs still in progress.

## 2026-12-25 — Detached-daemon rollback and exact-SHA CI follow-up

- Main before this log entry: `9a4e21cdbb023b38c3cc1d05578fa0034e225a65`; backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Implemented bounded, identity-safe rollback grace handling for Aria2 (`e06134e8`), Transmission (`49c3301c`), iperf3 (`7fc0e100`), vlmcsd (`68b8387f`), and Dropbear (`4c308dd2`). Added regression coverage for late detached children, sticky UNKNOWN states, launch/readiness status preservation, and shell globbing restoration.
- Fixed associated regression expectations: storage grace-sleep accounting (`d2bc3a3a`), SSHD confirmed-absence helper assertion (`789a83de`), and vlmcsd static/dynamic grace expectations (`4acf0eb6`).
- Exact PASS Actions observed: Aria2 `51894310852`; Transmission `51894474681`; storage hotplug `51894632555`; process inventory `51894632557`; iperf3 `51895048673` and inventory `51895048717`; vlmcsd inventory `51895793024`; Dropbear lifecycle `51896719635`, inventory `51896719668`, and fail-closed suite `51896719664`; PID1 queue `51896998077`; HTTPD auth `51896998019`; workflow-size guard `51896998041`.
- XY-C1 runs `51895048668` (iperf3 SHA) and `51896719753` (Dropbear SHA) were still in progress at their last checks; no firmware PASS is claimed.
- AI handoff-doc workflow `51896998002` failed because SESSION_HANDOFF lacked the required mandatory checkpoint section. This commit adds the required heading and exact checkpoint sentence; check its new run against the resulting commit SHA.
- Next: poll the two pending XY-C1 runs, verify the new handoff-doc workflow, then continue the next independently actionable source defect from `REFACTOR_ROADMAP.md`. Never wait idle for a pending workflow.
## 2026-12-26 — Reject leading whitespace in USB modeswitch integer tokens

- Current-main source commit `6216543c50543c226e4a0e99735cd3b425f18f0d` closes a strict-token gap: `strtol()` accepts and skips leading C-locale whitespace, but USB modeswitch numeric CLI/config values must be exact. The parser now rejects a leading byte for which `isspace((unsigned char)text[0])` is true before calling `strtol()`.
- Added C regression cases for leading space and tab, preserving the caller's output value on failure; the Python source contract checks the ctype include and whitespace guard.
- Exact USB modeswitch regression #51893830139 PASS: embedded Tcl generation, Jim Tcl dispatcher syntax, production libusb syntax, GNU89 ASan/UBSan policy binary, shell syntax and source/trigger checker. Process inventory #51893830186 and HTTPD Authentication/Security #51893830075 also PASS on this SHA.
- NVRAM audit #51893830017 remained IN_PROGRESS at raw userland ioctl/kernel API caller review; preceding compiled regressions passed. XY-C1 #51893830052 remained IN_PROGRESS at Build XY-C1; TRX and artifact upload pending. These are not recorded as PASS.
- No local shell/C execution or physical-router validation was performed.

## 2026-12-26 — Shadowsocks INPUT firewall cleanup

- Product commit `7603c358ab64ecfc64150662ecd2b5e1150ef008` replaces four blind `iptables -D` calls with validated SOCKS5 port parsing and exact rule check/delete loops for IPv4 and available IPv6, bounded to 32 removals per family. Missing rules are success; backend/NVRAM/invalid-port errors are returned and logged.
- `ssp_close()` now records INPUT cleanup failure as the first shutdown error if applicable while still attempting DNSMasq restart and PPPoE detection. Regression coverage includes duplicates, absent rules, invalid/injected/out-of-range ports, NVRAM errors, family failure continuation, bounded retries and shutdown propagation.
- First Actions run #51890893655 failed in a stale source-check literal (expected a missing space in the zero-trim shell condition), not because the source behavior was found failing. Checker-only commit `748d780e36c7406333114714088b3601f9927d79` fixes the literal. Corrected exact-head run #51891084417 PASSed all lifecycle steps; HTTPD Authentication/Security #51891084416 also PASSed.
- No local shell test execution or physical-router validation. L4 remains NOT VERIFIED.

## 2026-12-26 — HTTPD HTTPS fallback port collision

- Product commit `6a6ec05157dc355554ce44140a40432907998d3c` fixes the bundled HTTPD equal-port behavior: if HTTP and HTTPS both resolve to 443, the daemon disables HTTPS. RC now chooses HTTPS fallback 8443 when HTTP is already on 443; otherwise it uses 443. Valid distinct ports remain unchanged, and normalization precedes NVRAM publication.
- Added GNU89 policy tests for invalid/missing HTTPS values, HTTP/HTTPS collisions, valid distinct ports, HTTPS-only defaults and invalid arguments. Workflow checks assert the actual bundled HTTPD collision branch and helper-before-publication ordering.
- First lifecycle run #51888829866 failed only because the PR path filter omitted `trunk/user/httpd/src/httpd.c`; the C policy compile/run passed. Checker-only commit `98cd22b0417c7db6be760f255519870b68bd8d4e` fixed the PR filter. Exact HTTPD lifecycle #51889126297 PASS; HTTPD Authentication/Security #51889126272 PASS; AI handoff #51889126237 PASS; size guard #51889126318 was IN_PROGRESS at last poll.
- Exact product SHA `6a6ec051...` fanout observed PASS: Process inventory #51888829597, AliDDNS #51888829539, AliyunDrive #51888829968, WAN route #51888829903, AdGuardHome #51888829530, Firewall #51888829852, DNSMasq #51888829891, LAN bridge #51888829641 and AP/router #51888829881.
- XY-C1 #51888829893 on product SHA `6a6ec051...` remained IN_PROGRESS at Build, with TRX and artifact upload pending. Previous L3 on `79122d9...` is not transferable. No local C build or physical-router L4 was performed.

## 2026-12-25 — Handoff: LAN DHCP callback and DHCPv6 checked-lifetime fixes

- Carried forward source fix `bd829872c630ca4d2313f872586237c04c504a6f`: RA-only DHCPv6 preparation uses the checked DHCPv6 information-refresh lifetime and fails closed on invalid/missing config instead of falling back to an unchecked static-address read.
- Carried forward source fix `79122d9989b383acd3d81ff472e46ac7ed3e9d5e`: a failure to replay ancillary LAN classless routes after the DHCP lease has committed must not return a lease-rejection status to BusyBox, because the persisted/kernel lease state has already advanced.
- Follow-up `5775d3d317451b53794abeffab6fc0b74225279c` adjusts the HTTPD workflow's embedded source/test assertion after the LAN DHCP regression suite expanded. Exact push results and XY-C1 states were re-fetched for this handoff and recorded in `SESSION_HANDOFF.md`; pending and failed checks are not called PASS.
- Next distinct investigation is PID1 session/signal/child-wait lifecycle, guided by source and test contracts. Previously completed WAN DHCP, DNSMasq cross-process retry, WDS/APCLI/DBDC, and RC boot-result audits should not be repeated absent new evidence.
- No local C test/build or physical router verification was performed.

## 2026-12-26 — Fail closed on unknown RA lifetime and preserve committed LAN DHCP lease

- Product commit `bd829872c630ca4d2313f872586237c04c504a6f` fixes DNSMasq RA-only preferred-lifetime selection: a failed static/dynamic LAN IPv6 selector read can no longer silently publish the dynamic 600-second lifetime. The checked DHCPv6 IRT is obtained before staging, and policy tests pin error propagation plus 600/1800 values. Checker-only descendants `7760145e...`, `3133a2b...` and `7d1b5e...` aligned the exact source contracts.
- Product commit `79122d9989b383acd3d81ff472e46ac7ed3e9d5e` fixes LAN DHCP post-commit consistency: once the new address and ten-key lease tuple are committed, a failed classless-route replay is logged and retried on the next BOUND/RENEW rather than returning an error that makes BusyBox retain its previous in-memory lease. Extended the callback policy test and checker.
- Exact product SHA Actions: WAN DHCP callback #51887582800, LAN bridge #51887582844, WAN route #51887582909, IPv6 service-type #51887582710, DNSMasq #51887582784, Firewall #51887582712, AP/router #51887582720, manual LAN resolver #51887582801, process inventory #51887582669/#51887582729, NVRAM audit #51887582735, and the listed detect_link/detect_internet/Samba/wireless/switch/VLAN workflows all completed SUCCESS.
- The embedded HTTPD DHCP checker on product SHA `79122d9...` exposed a stale expectation for the old single-line ancillary failure array; the actual LAN callback C regression and dedicated WAN DHCP integration checker passed. Workflow-only commit `5775d3d317451b53794abeffab6fc0b74225279c` updates that expectation. Exact corrected HTTPD #51887858640, AI handoff #51887858611 and workflow-size #51887858550 completed SUCCESS.
- XY-C1 #51887582715 is still IN_PROGRESS at Build XY-C1; TRX and artifact are pending. No firmware L3 or physical-router L4 claim. No local checkout/shell/C tests were available.

## 2026-12-26 — Close RC/PID1 boot-result audit; DNSMasq retry fix verified

- Completed the requested boot-result trace: `init_router()` in `rc.c` aggregates first nonzero optional boot statuses and the one-shot `start_services_once()` result; wireless 802.1X cleanup uncertainty is separately fatal. PID1 maps no error to READY, ordinary service errors to DEGRADED and explicit fatal prerequisites/rollback to FATAL; `init_main_loop()` gates router-ready behavior on that result.
- Boot `system()` wait statuses are only tested for zero/nonzero and logged as wait statuses in the audited startup call sites. Callers needing child exit semantics explicitly use `WIFEXITED/WEXITSTATUS`. No wait-status normalization defect or other reproducible boot-result bug was found; no product-source change was made for this audit.
- Exact-source-lineage PASS remains: Process #51884914605 (151/151), Process inventory #51884914512 (5/5), DNSMasq lifecycle #51884914427 (26/26), WAN DHCP callback #51884914624 (35/35), Wireless radio #51884914397 (25/25), NVRAM transaction #51884914620 (25/25); exact-head e04 split-DNS #51885073043 (7/7), HTTPD #51885073079 (59/59).
- Exact docs SHA `6c376abb...` passed AI handoff #51885553157, 802.1x #51885553098 and all six MiniUPnP runs #51885553088/#53090/#53100/#53101/#53108/#53109.
- XY-C1 #51884914420 remains IN_PROGRESS at Build XY-C1 (55/62); TRX and artifact steps are pending. No firmware L3 or physical L4 claim. No local source/test execution was available.

## 2026-12-26 — Validate cross-process DNSMasq reload retry and finish WAN callback audit

- Confirmed the cross-process defect and product fix in `702f487a38a46cc841f2fdc134501c8a22a3c82c`: the local static pending bit could not survive separate BusyBox `udhcpc.script` applet processes. A shared volatile NVRAM marker now spans resolver/split-DNS publication, checked reads, ordered-lock clearing, and restart-failure re-arming.
- Follow-up commit `5375482...` corrected the DNSMasq lifecycle lock-unlock source-check count; `7c76dd8...` fixed a declaration-bound checker contract; `e04b53f...` made the checked shared-key read assertion explicit. Exact PASS: DNSMasq lifecycle #51884914427 (26/26), WAN DHCP callback #51884914624 (35/35), Process lifecycle #51884914605 (151/151), process inventory #51884914512 (5/5), Wireless radio #51884914397 (25/25), NVRAM audit #51884914620 (25/25) on source lineage 7c76dd8; live-head e04 DNS split marker #51885073043 (7/7) and HTTPD #51885073079 (59/59).
- A bounded source review of WAN `udhcpc_deconfig/bound/renew`, route-snapshot/rollback flow and DHCP start argv composition found no additional reproducible defect; no source changes were made in that audit.
- XY-C1 run #51884914420 was IN_PROGRESS at 55/62, in Build XY-C1. No L3 result is claimed until it completes; no physical L4 testing was performed. No local checkout/test execution was available.

## 2026-12-26 — Persist DNSMasq reload requests across DHCP callback processes

- Confirmed that `update_resolvconf()`'s function-local static pending bit was not persistent across WAN DHCP callbacks: `udhcpc.script` is a standalone RC applet invoked for each DHCP event. A first callback could publish changed split-DNS bytes and then fail to scan/restart DNSMasq; on a later unchanged renewal, the new process reset the static bit and regenerated identical files, suppressing the needed retry.
- Commit `702f487a38a46cc841f2fdc134501c8a22a3c82c` adds volatile NVRAM key `dnsmasq_reload_pending`. Split-DNS and resolver publishers mark it before atomic publication. Each callback performs checked read and strict 0/1 validation. Clearing uses `resolv` then `dservers` locks to serialize against both publishers; running-daemon restart failures re-arm the marker, while confirmed ABSENT may clear because the next DNSMasq start reads the latest files.
- Changed `rc.h`, `services_ex.c`, `net_wan.c`, `wan_resolver_refresh_policy.h`, GNU89 policy tests, and the independent source checker in one six-file atomic tree/commit. The focused workflow `#51884626433`, Process `#51884626581`, NVRAM audit `#51884626537`, DNSMasq lifecycle `#51884626513` were QUEUED at last poll; WAN DHCP callback `#51884626408` was IN_PROGRESS. Exact-SHA runs already completed SUCCESS are listed in `SESSION_HANDOFF.md`; the remaining checks are not claimed PASS.
- No local test/build or firmware/hardware validation was run in this connector-only session.

## 2026-12-25 — Align Infosvr restart integration contract with confirmed-absence semantics

- Parent main SHA: `209d749cceae4513a1b250e61078be99046758ad`. Exact Process inventory/lifecycle push run `#51882908746` reached the final integration checker and failed at `scripts/check_process_lifecycle_integration.py:3620`: its Infosvr assertion still required the pre-fix early return for disabled mode.
- Reviewed the current production path: `restart_infosvr_unlocked()` deliberately runs the stop transaction and a complete `process_inventory_scan("infosvr")`, then permits restart only when `infosvr_restart_can_start()` sees ABSENT. STOP_ONLY returns the original stop result/errno; RUNNING and UNKNOWN fail closed. The matching policy and C regression already cover failed stop + confirmed absence, remaining RUNNING, UNKNOWN and invalid process states.
- Corrected the source integration checker to enforce stop → inventory → policy gate → STOP_ONLY status/errno preservation → enabled launch, and to cross-check the policy plus explicit RUNNING/UNKNOWN tests. No product source or C test behavior changed. Exact Actions for the resulting checkpoint SHA are required; no local test or firmware/hardware validation is claimed.

## 2026-12-25 — Confirmed-absence restart recovery for Infosvr and Crond

- Infosvr commit `63a667aa30f4378f6514a4c3c5c70659644dec68`: updated the restart gate so a complete process inventory confirming ABSENT can authorize restart even when the stop command reports a compensated error. RUNNING/UNKNOWN remain fail-closed; disabled STOP_ONLY still returns the stop error/errno. Source, policy, GNU89 tests and source checker were committed atomically. Actions: #51877722933 HTTPD daemon lifecycle stability: completed/success; #51877723136 infosvr packet and signal lifecycle stability regression: completed/success; #51877723039 Process inventory and lifecycle fail-closed regression: completed/cancelled; #51877722904 HTTPD Authentication and Security Regression: completed/cancelled.
- Crond source commit `1074cdb156569756c35783e5800e3fdaa8657dc9`: added complete post-stop inventory and equivalent gating, retaining STOP_ONLY error visibility. Updated source, policy, GNU89 tests and checker. The first workflow's compiled test step completed, then source-contract validation failed because the checker incorrectly searched for RUNNING/UNKNOWN enum tokens inside the caller body. A follow-up checker-only commit is current main `a1001a754092668c6e6ece14d31d81daeb7cd84b`; the checker now inspects the policy and explicit RUNNING/UNKNOWN test assertions. Actions: #51878515286 HTTPD Authentication and Security Regression: queued/PENDING; source-SHA run state: #51877926226 LLTD daemon lifecycle stability regression: completed/success; #51877926470 Crond daemon lifecycle stability regression: completed/failure; #51877926399 HTTPD daemon lifecycle stability: completed/success; #51877926414 HTTPD Authentication and Security Regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure.
- Wireless restart-marker and bridge wait checker updates were also integrated: `d258abef...`, `6a95049...`, and `fb25ce8...`. Actions at this checkpoint: wireless #51877926285 Wireless restart NVRAM marker failure regression: completed/success; #51877926397 XY-C1 Firmware Validation: in_progress/PENDING; #51877926302 LAN bridge and wireless settle wait regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure; bridge #51876905580 LAN bridge and wireless settle wait regression: completed/success.
- No local tests, exact-main firmware/TRX verification, or physical router validation were performed. Do not claim L3/L4 from these source-level workflows alone.

## 2026-12-26 — OpenSSH 9.7 host-key startup and regression alignment

- OpenSSH 9.7p1 upstream `ssh-keygen -A` does not generate DSA. `sshd.sh` still configured and required RSA, DSA and ED25519, so a fresh install could generate all supported keys and then fail required validation because DSA was absent. Commit `e1951189d34b40013b3545394861e85f254e676a` removed DSA from active host-key validation/configuration while preserving migration of a legacy DSA file.
- Added an end-to-end startup test with a mock `ssh-keygen -A` that creates RSA/ECDSA/ED25519 and no DSA; SSH starts and generated config only advertises RSA/ED25519. Workflow filters and steps include the test.
- First SSH workflow #51875758124 failed because the test mock produced empty placeholder files; `81e09b36a8ee96d1322aa32d61a35f2384823288` corrected the fixture to be nonempty. Exact SSH run #51875855326 on that commit PASSed.
- The broader process checker #51875758235 then exposed stale test assumptions that DSA was still required. Commit `b2b83276cf775f61b9c6cd44cdb06692ab4f4caf` moved symlink/hardlink checks to ED25519, requires ED25519 when the mock generator omits a key, and explicitly asserts DSA is neither generated nor in a fresh config. Exact process workflow #51876131550 on this SHA was IN_PROGRESS at the checkpoint; #51876131549 HTTPD and #51876131597 LLTD passed.
- XY-C1 run #51875758154 on production-source SHA `e195118...` had completed host checks and was in the firmware build step; TRX verification and artifact upload remained pending. The later b2 changes are test/checker-only. Exact source-SHA `c6b8b7f...` XY-C1 build/TRX/artifact, DBDC, process inventory and DNSMasq focused workflow have all passed. No exact-current-main L3 or physical-router L4 claim.

## 2026-12-26 — Restore the previous DNSMasq daemon after compensated failed-start rollback

- Parent main SHA: `cc9c96e07ce2875a1ba3e0a41ae91e060c05362c`. Confirmed that `dnsmasq_rollback_failed_start()` restored previous generated DNS/ARP state and confirmed the process ABSENT, but a nonzero stop command status was an `else if` that suppressed restarting the previous daemon. This left the last known-good resolver down after a failed refresh even when the complete rollback postconditions were satisfied.
- Commit `c6b8b7f6e2d322f5dff6b23d1352aa0a6980e21e` updates the rollback decision so process ABSENT + successful prior-state restoration + previously-running daemon authorize recovery; stop status is retained as a diagnostic and the primary start failure is preserved. Updated the policy helper, GNU89 tests (including invalid inventory values) and source checker.
- Exact DNSMasq run #51874554948 first failed after all C policy tests passed because the checker searched for the helper signature in a body-only extraction. Checker correction `15c32f7f3a62cbbcf5dd789d0f3f6fd397c517ad` moved signature checking to the whole policy file; exact run #51874656586 on that descendant PASSed the full DNSMasq workflow.
- Current main at this checkpoint: `56e744eff2a25c76131cdaa257390e2ac4158e78`; it is a descendant with only an additional storage checker change after `15c32f7...`. Current-main HTTPD regression #51874748804 PASSed; XY-C1 #51874748785 and USB storage #51874748808 remained IN_PROGRESS. Source-SHA `c6b8b7f...` XY-C1 #51874554943, DBDC #51874554981 and process inventory #51874555016 were also IN_PROGRESS at last poll.
- No local tests or router validation were performed. The DNSMasq C regression and source checker passed in GitHub Actions. Do not claim current-main L3 or physical L4.

## 2026-12-26 — Protect IAPP lifecycle lock from parent-directory replacement

- Parent main SHA: `53a950dabcfcfe8a26daf97f65535e7eb97cee2d`. Previous IAPP hardening created/validated a mode-0700 lock directory and mode-0600 owner file, but its parent `/var/run` is explicitly mode 0777 without sticky bit (`dev_init.sh: required_dir 777 /var/run`). Unprivileged users can unlink/replace the lock directory entry through that parent; child metadata checks do not protect the parent entry.
- Changed default to `/var/lock/ralinkiappd/lifecycle.lock`. PID1 provisions sticky `/var/lock` mode 1777 and a root-owned private child `/var/lock/ralinkiappd` mode 0700 before `mdev -s` coldplug starts unprivileged workers.
- Extended `dev_init_boot_policy.sh` to assert the private directory creation and exact mode; extended `check_iappd_select_fd.py` to enforce the new runtime path and ensure provisioning order precedes coldplug.
- Added `dev_init.sh` and its boot regression to both dedicated IAPP path filters, and added the boot regression step to the IAPP workflow. XY-C1 workflow now also watches and runs the boot regression so the production source change triggers current-SHA build/TRX/artifact verification.
- Local tests were NOT run in this connector-only session. Exact-head Actions are pending at commit creation. Previous L3 is verified on SHA `51fd4dc...` only; no new-SHA L3/L4 claim.

## 2026-12-26 — Match IAPP source checker to path-token text

- Parent main SHA: `aa4896d80ef9fc0e8c450a87d810ea47a39bbc14`. Exact IAPP run `51870195706` on e4 descendant showed POSIX syntax PASS, all lifecycle shell cases PASS (including new existing-lock metadata cases), header dependency PASS and select policy tests PASS; the Python source checker failed at its final IAPP fixture contract.
- Failure cause: checker required quoted standalone tokens (`"insecure-iappd-lock"`, `"insecure-owner-iappd-lock"`, `"pid-link"`), but test paths include directory-prefix strings (`$tmp/insecure-iappd-lock`) and `pid-link` as a suffix. Changed checks to look for the stable token names rather than quote delimiters.
- Production source and runtime tests are unchanged. Exact-head IAPP Actions for this checker-only correction are required. No local test or L3/L4 claim.

## 2026-12-26 — Restore single-copy handoff after lock-test follow-up

- The test-fixture correction commit `e4e979ac2a5207f24ccfdd0861cbe4e3f6f4b072` was created with an unexpected duplicate of the first two handoff sections; this was detected by re-reading the committed file and counting headings.
- Rebuilt `SESSION_HANDOFF.md` from the known-good single-copy file at parent `9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b`, then re-applied the current state, prior completed slices, active IAPP validation, and exact next actions using position-based section replacement. All eight top-level headings are verified unique.
- This is a documentation repair only; no source or regression changes. Exact AI handoff validation on this new SHA is required.

## 2026-12-26 — Correct IAPP lifecycle lock test fixture scope and owner PID

- Parent main SHA: e8400cf7a84ecfac58f30343f8a584c00b481756. Exact IAPP run `51869969724` failed because the world-writable-lock fixture directly called `iappd_lifecycle_lock_acquire()` before its function definitions were sourced.
- Moved the fixture immediately after the LAST `. "$tmp/iappd-functions.sh"` source, not an earlier short-lived subshell source used by the procfs test. Corrected held-lock owner records to write the actual process PID (`$$`).
- No production source changed. Local tests NOT RUN; exact-head Actions on this descendant are required. The previous source-checker quote correction is in parent e8400cf.

## 2026-12-26 — Align IAPP stat source-contract quoting with the shell implementation

- Parent main SHA: 74b8341225e759e3fa2d6121e0c84d139c88a73f. Review caught that `check_iappd_select_fd.py` expected a double-quoted stat format while the production shell deliberately uses single quotes around the format string.
- Corrected the source contract to match `stat -c '%u %a'` and `stat -c '%u %h %a'` exactly. No production source or runtime regression changed in this follow-up.
- This checker correction was caught by direct source review before claiming any Actions result; no local execution is claimed. The exact-head IAPP workflow for the corrected commit must pass.

## 2026-12-26 — Reject insecure metadata on existing Ralink IAPP lifecycle locks

- Parent main SHA: 9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b. Exact IAPP workflow 51869591822 passed its lifecycle test, Python checker, host sanitizer policy test and optional XY-C1 MIPS compile.
- Confirmed upgrade gap: the prior umask fix secures only newly-created lock directories. A pre-fix mode-0777 lock can survive firmware upgrade; old acquisition validated only symlink/type and PID text. Group-readable or hard-linked PID files were also accepted.
- Existing-lock acquisition now requires directory owner/current UID + exact mode 0700, and the regular PID file to be same-owner, single-linked and exact mode 0600. Missing stat/id tools, malformed metadata and mismatches fail closed.
- Expanded iappd_lifecycle.sh with world-writable directory, group-readable PID and hard-linked PID cases; updated check_iappd_select_fd.py to require metadata gates and regressions. Existing workflow already path-filters all changed paths.
- Local tests NOT RUN in this remote-only session; exact-head Actions required. No L3/L4 claim.
## 2026-12-26 — Keep the Ralink IAPP lifecycle lock private under PID 1 umask

- Parent main SHA: f06c8e35e9f804a48fe1576c270f868ff0fe15c6. init_main_loop() sets process umask to 0000, and services.c invokes /usr/bin/iappd.sh restart synchronously from PID 1.
- Confirmed defect: iappd_lifecycle_lock_acquire() used bare mkdir for /var/run/ralinkiappd.lifecycle.lock. With inherited umask 0000 this creates a mode-0777 lock directory. Although its pid owner file is mode 0600, a local user can write the parent directory and unlink/replace that entry, undermining start/stop/restart transaction exclusion.
- Changed lock-directory creation to (umask 077; mkdir ...), preserving the caller mask. Added a lifecycle regression that acquires the lock inside a zero-umask subshell and requires mode 0700 for the directory and 0600 for its owner file. Updated check_iappd_select_fd.py to require both fix and regression.
- iappd-lifecycle.yml already path-filters all three changed files and runs the lifecycle script and checker. Local tests were NOT RUN in this remote-only session; exact-head push Actions are PENDING at commit creation. No L3/L4 claim.
## 2026-12-26 — Make CA trust-store directory creation independent of PID 1 umask

- Parent main SHA: `5fb74001d23ea6c5e1dd101a6d5e6c348afa6dd7`. Startup sets `umask(0000)` in PID 1 before `init_router()` synchronously runs `/usr/bin/copyscripts.sh`.
- Confirmed defect: `ensure_trusted_child_directory()` used bare `mkdir`, so on a fresh image without `/etc/ssl`, it created `/etc/ssl` and `/etc/ssl/certs` as 0777 under the inherited zero umask. The subsequent CA path policy rejects group/world-writable directories, preventing CA bundle installation before autostart.
- Changed the trusted-child helper to run `(umask 022; mkdir "$copyscripts_child_path")`, without changing the caller mask. Added a fresh-destination regression to `copyscripts_ca_status.sh`: invoke the installer under `umask 0000` and require both directory modes to be 0755.
- Updated `scripts/check_aliddns_api_transport.py` to require the explicit restrictive mkdir mask and the zero-umask regression. The existing AliDDNS API transport workflow already path-filters the production script, test and checker.
- Local shell execution was NOT RUN in this remote-only session. Exact-head push Actions are PENDING at commit creation; no firmware L3 or physical L4 claim.

## 2026-12-26 — Correct OpenVPN argv2 source-contract dependency

- Base main SHA: `0d8c1c3ee6c8c10ceeeb854d70ffc11dfdd9994e`; product-source baseline remains `a1763bf383741d354398b5efb8f1b5ea4f2a28cf`.
- Exact push run `51868173239` on the base SHA compiled and passed both GNU89/`-Werror` ASan/UBSan C regressions, then failed at the final Python contract. The checker expected `process_inventory_argument_hash` inside `openvpn_process_stop_policy.h`, but that policy correctly delegates argv matching to `process_identity_argv2_matches`; the hash helper is implemented in `process_inventory.h`.
- Corrected `.github/workflows/openvpn-pidfile-authority.yml` to assert the role-policy helper call and the shared-header hash implementation. No production C or C regression behavior changed. Local compilation was NOT RUN in this remote-only session; exact-head push Actions for THIS COMMIT are required.
- AI handoff documentation `51868173195`, workflow-size guard `51868173180`, HTTPD authentication/security `51868173210`, 802.1X `51868173175`, and the other 0d8c exact-push suites completed SUCCESS; OpenVPN PID authority was the sole failure. No L3/L4 claim.

## 2026-12-26 — Correct OpenVPN role-authority source-check ordering

- Parent source SHA: `a1763bf383741d354398b5efb8f1b5ea4f2a28cf`. The OpenVPN PID-file authority Actions run `51868007272` passed both compiled C regressions: the stop-policy test and the shared procfs argv[2] capture/revalidation test, using GNU89, `-Werror`, ASan and UBSan.
- The final Python source contract failed because it compared the role-check offset against the first `process_identity_validate()` call in the function, which belongs to an earlier missing-pidfile branch. The actual direct PID-file identity validation occurs after the role match. Adjusted the checker to search for that call starting at the role-check offset; no production code changes.
- OpenVPN client-secret `51868007311`, Process lifecycle `51868007195`, XY-C1 `51868007281`, HTTPD `51868007277` and workflow-size `51868007248` were pending/in progress at last poll. Exact-head rerun is required before marking the source-contract gate green.
- No L3 claim for current source SHA; physical-router L4 remains NOT VERIFIED.
- Rolling root log retains its newest 20 complete records; its oldest entry is appended to `part-083.md`.

## 2026-12-26 — Bind OpenVPN PID-file authority to the daemon role argv

- Parent main SHA: `76c51bff379912232be447c43da8c60a2d1ed5cd`. The server and client exec with `--daemon openvpn-srv` / `--daemon openvpn-cli`. OpenVPN 2.5.10 uses the progname as a syslog label; POSIX `daemon(3)` does not rewrite argv, so the role remains visible in procfs argv[2].
- The defect: shared inventory recorded argv[0]/argv[1] only, so an opposite-role PID from the other writepid file could pass generic `openvpn` identity checks and authorize a signal. The same generic identity was used to recognize the opposite role during missing-PID-file recovery.
- Added argv[2] hashing to process identity, capture and revalidation. Added fake-procfs regression proving server/client argv[2] differs and a same-PID role change invalidates the saved identity.
- Bound server PID file to `openvpn-srv` and client PID file to `openvpn-cli` before stop authority is returned. Unknown PID-file mappings and wrong-role processes fail closed; missing-PID-file role comparison includes argv[2]. Added policy tests and made PID-authority Actions compile/run procfs inventory tests under GNU89, `-Werror`, ASan and UBSan.
- Parent exact Actions: PID1, mdev, Process lifecycle, HTTPD, 802.1X, NVRAM, workflow-size, AP/router, MiniUPnP and handoff checks passed. Parent XY-C1 run `51866963480` remained IN_PROGRESS at Build XY-C1; TRX/artifact pending, so no L3 claim for parent. Exact-head Actions for this role-identity commit are pending at creation; physical-router L4 remains NOT VERIFIED.
- Rolling root log: previous root contained 20 records. Its oldest complete record is appended chronologically to `part-083.md`; newest 20 remain in root.

## 2026-12-25 — Preserve PID 1 shutdown on both synchronous child-wait backoff paths

- Exact parent main SHA: `01148652c3fe25744bf6ec5c14a45159a1d660f6`. PID 1 emergency wait run `51866371864` failed in its GNU89/Werror/ASan/UBSan regression: the shutdown-during-backoff test set shutdown from the backoff callback after WNOHANG returned zero, but production code entered blocking wait and the fixture rejected the unexpected second wait. The hard-WNOHANG-error branch already checked shutdown; the ordinary empty-poll branch did not.
- Added the missing shutdown-pending check before the ordinary polling branch switches to blocking wait. On shutdown, the exact child is marked reap-pending and `EINTR` is returned to PID 1's normal shutdown/reaper path.
- Added a second regression for shutdown during failed backoff after a hard WNOHANG error, and updated the mdev workflow's stale inline-`waitpid` contract to check the extracted PID 1 helper, shutdown handling and both tests.
- On parent `01148652c3fe25744bf6ec5c14a45159a1d660f6`, mdev run `51866371834` failed at the obsolete source assertion (not a C failure); Process lifecycle `51866371839`, HTTPD `51866371776`, 802.1X `51866371845`, NVRAM transaction audit `51866371860`, AP/router checked-consumer `51866371995` and handoff docs `51866371910` passed. Parent XY-C1 run `51866371817` remained in Build with TRX/artifact pending.
- PID 1 L3 is verified on SHA `b21741187b4cd4b95a8d9e9fec1f42588b66f734` (run `51864838092`, Build/TRX/artifact PASS); RADIUS L3 is separately verified on `244b7d285e1412d4962629e69b74206be1e05688` (run `51863924028`). Neither result transfers to this newer source SHA. L4 remains NOT VERIFIED.
- Rolling log window: the root had 22 complete records; the two oldest have been appended to `part-083.md`, leaving the newest 20 in the root.

## 2026-12-25 — Do not block PID 1 after shutdown interrupts child-wait backoff

- A follow-up race review found that the fallback introduced for repeated backoff interruptions could consume the shutdown signal itself: after a failed sleep, the policy immediately switched to blocking `waitpid()`. If the interruption was caused by a shutdown signal and no further signal arrived, PID 1 could block indefinitely waiting for a still-running recovery shell instead of returning to shutdown handling.
- Added a shutdown-pending check after a failed backoff and before enabling blocking wait. When shutdown is pending, the policy records the exact child as reap-pending, returns `EINTR`, and leaves the normal PID 1 reaper responsible for it.
- Added a regression that injects shutdown during the backoff callback and proves there is no second (blocking) wait, the child is retained for reaping, and `EINTR` is returned. The previous hard-WNOHANG-error-to-blocking-wait fix and its regression remain in place.
- Exact-head PID1 Actions and fresh XY-C1 Build/TRX/artifact validation are required for this source update. No L3 or physical-router L4 claim is made.

## 2026-12-25 — Trigger XY-C1 validation for PID 1 wait-policy dependencies

- Exact-head mdev boot-contract validation on the PID 1 source lineage reported that `trunk/user/rc/src/pid1_sync_child_wait_policy.h` was included directly by `init.c` but was absent from the XY-C1 firmware workflow's changed-path filters. This meant changing the new wait policy could run the source checker without scheduling a matching production firmware build.
- Added both the policy header and its GNU89/ASan/UBSan regression source to every XY-C1 push/pull-request path-filter block adjacent to the existing `init.c` entry. No product C behavior changed; the change ensures future policy/header or unit-test edits trigger the relevant CI.
- Current head before this workflow-only commit: `dab19902910afe468a7caedd592213787b5b64ff`. Exact-head XY-C1 must now run on the policy source lineage; require Build, TRX verification and artifact upload on one identical SHA before claiming L3. PID 1 source tests passed on their original product SHA; L4 physical-router validation remains NOT VERIFIED.

## 2026-12-26 — Finish PID 1 helper contract cleanup and move HTTPD source checks below workflow size budget

- Parent main SHA: `55cc53381f4a42fcd4ca1990cab6ce8d68e663f2`. Exact mdev run `51865374142` / job `160349747299` and Process lifecycle fail-closed run `51865374126` / job `160349772384` passed their preceding C and shell regressions, then failed in `scripts/check_dev_init_boot.py:1108`: duplicate legacy checker sections still required the removed inline `waitpid(WNOHANG)` loop in `run_shell()`. The same stale block remained at line 1955.
- Updated both duplicate checker sections to assert the existing `pid1_sync_child_wait_with()` integration while retaining the SIGCHLD mask-before-fork ordering checks. The first checker block still validates the helper implementation, production callback table and regression cases.
- HTTPD security run `51865374267` passed on `55cc53381f4a42fcd4ca1990cab6ce8d68e663f2`; workflow-size guard `51865374216` found `.github/workflows/httpd-security.yml` at 488049 bytes, above its 486400-byte cap. Moved the full 168-line PID 1 source-contract checker to `scripts/check_pid1_signal_contract.py` and retained its workflow invocation. The standalone contract checks its scripts/** trigger and both new synchronous-wait policy paths.
- No production C changed. Local compile was unavailable in this remote-only session. Exact-head Actions for this correction are pending at commit creation.
- XY-C1 run `51864838092` for product SHA `b21741187b4cd4b95a8d9e9fec1f42588b66f734` remained in progress at Build XY-C1; TRX and artifact upload pending, so b217 L3 is not verified. RADIUS source SHA `244b7d285e1412d4962629e69b74206be1e05688` completed Build, TRX and artifact upload PASS in exact run `51863924028`; L3 is VERIFIED for that SHA only. L4 remains NOT VERIFIED.
- Rolling-window rotation: root held 121 dated records before this entry. Oldest 102 are archived chronologically in `docs/dev-log/2026/12/part-083.md`; newest 20 remain in `dev_log.md`.

## 2026-12-25 — Normalize PID 1 adapter source contracts before matching C statements

- Exact checker-fix SHA `9262158fcce0c3573db8a532d99115c4257bf1b0` re-ran the mdev hotplug boot checker, and the updated contract progressed past the removed inline-WNOHANG assertions. It then failed only because it matched a C callback statement with a whitespace-sensitive Python substring: the actual adapter calls `pid1_signal_record_child_reaped(&signal_state, (sig_atomic_t)pid)` with a space after the comma, while the contract used a compact spelling.
- Updated both mdev and HTTPD embedded source checks to normalize adapter function bodies with `"".join(body.split())` before checking the child-reaped and reap-pending calls. This preserves semantic assertions and avoids whitespace-only false failures; product source and regression logic are unchanged.
- The mdev unit-test step on `9262158` had passed before the checker reached this line. HTTPD exact job `51865246982` was still running at the last poll. PID1 focused tests passed on the original product-source SHA `b217411`; XY-C1 build for b217 was still running, so L3/L4 remain NOT VERIFIED.

## 2026-12-25 — Update PID 1 boot and HTTPD source contracts for supervised synchronous wait

- Exact b217 PID 1 emergency-shutdown wait workflow `51864838248` passed, including the new GNU89/Werror/ASan/UBSan synchronous child-wait regression. The 802.1X event-loop job `51864838147` also passed.
- Two integration contracts still assumed the old inline WNOHANG loop: `scripts/check_dev_init_boot.py` and HTTPD security run `51864838124` expected direct `waitpid(pid,NULL,WNOHANG)` and reap handling inside `run_shell()`. The implementation intentionally moved synchronous wait/reap into `pid1_sync_child_wait_with()` and its callbacks, while retaining asynchronous child tracking/mask ordering in `run_shell()`.
- Updated both source contracts to assert the new policy integration, bounded-backoff-to-blocking-wait transition, blocking EINTR retry, reap-pending propagation and callback wiring. Added the new policy/test files to the mdev workflow's push/PR path filters; HTTPD already monitors the full RC source tree.
- No runtime source behavior changed in this checker/workflow-only commit. Exact-head mdev and HTTPD workflows must rerun these contracts. PID1 focused test passed on b217; XY-C1 build run `51864838092` remained in progress at last poll. L3 for the new PID1 source and L4 hardware validation remain NOT VERIFIED.

## 2026-12-25 — Keep PID 1 synchronous recovery-shell reaping bounded under signal storms

- Confirmed a concrete PID 1 wait-loop bug in `init.c`: when SIGCHLD supervision is unavailable, `run_shell()` polls the exact recovery-shell PID using `waitpid(WNOHANG)`. All three no-child/EINTR/error branches discarded the return from `init_sync_recovery_shell_wait_backoff()`. That helper deliberately returns failure after the bounded `SERVICE_WAIT_MAX_INTERRUPTS` retry budget is exhausted, but the caller immediately restarted WNOHANG polling anyway. Under a sustained signal storm the documented bounded backoff therefore failed open into a CPU-intensive poll loop.
- Added a testable synchronous child-wait policy. Normal operation retains WNOHANG plus the full one-second bounded sleep; if sleep backoff fails, it switches to blocking `waitpid(child_pid, ..., 0)` for the same tracked child and handles EINTR without returning to WNOHANG. A shutdown request or hard blocking-wait error schedules PID 1's reap pass before returning, so the child is not silently dropped.
- Added GNU89/Werror/ASan/UBSan regression coverage for normal polling, interrupted backoff fallback, WNOHANG EINTR fallback, blocking EINTR retry, shutdown/reap-pending propagation, hard blocking wait error, ECHILD and invalid inputs. Extended the PID 1 workflow path filters and source contract to exercise the new policy.
- Local compile: NOT RUN in this remote-only editing session; exact-head Actions must compile and run the focused regression. The 802.1X checker-only commit `bd5a223a59128d9755e9f8291b9ef1967cea8475` was created to select the real reload implementation instead of its prototype; its exact-head 802.1X run is pending at commit time. The RADIUS source XY-C1 job `51863924028` was still building at the last poll. RADIUS L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-25 — Extract the 802.1X reload implementation instead of its prototype

- Exact Actions on main `86c8c40c829325572c72a5a32ecddb143dc06100`: the RADIUS transaction regression and deferred-signal/FD-set regressions passed; the source checker failed at `AUTH_RELOAD_WRAPPER` because it selected the earlier forward declaration of `auth_reload_configuration()` and then extracted the wrong brace block. The actual definition is later in `rtdot1x.c` and invokes `auth_config_reload_with_rollback()`.
- Replaced first-occurrence extraction with `RTO.rindex()` so the contract inspects the implementation body. This is checker-only; runtime RADIUS reload logic and tests are unchanged.
- The XY-C1 source build on `244b7d285e1412d4962629e69b74206be1e05688` remains IN_PROGRESS at Build XY-C1; TRX verification and artifact upload are pending. This build SHA includes both transactional reload entry points. L3 remains unverified until all three steps pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Remove obsolete global RADIUS teardown call-count assertion

- Exact Actions for checker follow-up `863d3e88699943b26e80e3e6ad7605e6cc2ef275`: all GNU89/Werror/ASan/UBSan tests passed, and the source checker passed its deferred-signal/FD_SET and RADIUS UDP prefix contracts. It then failed only on a leftover global count assertion requiring exactly three direct `Radius_client_clear(rtapd)` occurrences.
- The second live reload path is now transactional too: direct RADIUS teardown in both handlers is delegated to the typed callback; on current source there is one unrelated direct legacy call plus one adapter call using `Radius_client_clear((rtapd *)context)`. The checker already inspects both reload bodies to prohibit direct lifecycle calls, and verifies the adapter itself contains the RADIUS clear. The global count has no additional coverage value and is brittle to call-site refactors, so removed it rather than replacing it with another magic count.
- Exact XY-C1 run for source commit `244b7d285e1412d4962629e69b74206be1e05688`, `51863924028`, remained in Build XY-C1 at the last poll; TRX and artifact upload pending. That source includes both transactional reload entry points and requires a fresh full build. L3 remains NOT VERIFIED for this RADIUS source; L4 remains NOT VERIFIED.

## 2026-12-26 — Anchor 802.1X reload contract to the function definition, not its prototype

- Exact 802.1X Actions on source/checker commit `244b7d285e1412d4962629e69b74206be1e05688` passed the complete GNU89/Werror/ASan/UBSan regression suite, including the new transactional RADIUS reload test, then failed in the source checker at `auth_config_reload_with_rollback(` not found in `reload_wrapper`.
- The source change correctly added a forward declaration before the earlier driver-triggered handler. The checker helper `body(source, marker)` uses the first marker occurrence and then searches forward for the next opening brace, so it matched the prototype rather than the later function definition. Updated the checker to slice from the last exact function marker (`RTO.rindex`) before extracting the wrapper body. Production source and runtime semantics are unchanged by this checker-only follow-up.
- The new source commit `244b7d2` now routes both signal and driver internal-command reloads through the common rollback transaction; the exact-head XY-C1 build for that source SHA was in dependency setup at the last poll, with Build/TRX/artifact still pending. Exact-head 802.1X contract must pass on this checker follow-up. L3 for the RADIUS fixes remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Route driver-triggered 802.1X reload through transactional RADIUS rollback

- Exact-head Actions for checker commit `13d01514e2c12fb2530e6dc86fbdb818b0f464e2` ran all RADIUS and event-loop GNU89/Werror/ASan/UBSan regressions successfully, then failed in the source checker at the old `Handle_reload_config()` ordering assertion.
- Inspection established this was not dead code: `Handle_read()` dispatches the driver's `DOT1X_RELOAD_CONFIG` internal command to `Handle_reload_config(rtapd)`. Unlike signal-driven `Handle_usr1()`, that second live reload path still cleared RADIUS, freed the active `rtapd->conf`, and installed the candidate before checking whether `Radius_client_init()` succeeded. A candidate initialization failure therefore left the driver-triggered path with no active RADIUS configuration and no rollback.
- Reworked `Handle_reload_config()` to call the shared `auth_reload_configuration()` transaction. It releases a candidate only on pre-adoption INVALID, returns safely when the previous config was restored or rollback failed, and logs the active socket set only after the candidate is fully initialized. The checker now verifies the internal-command dispatch and enforces that both signal- and driver-triggered reload entry points delegate lifecycle ownership to the same rollback-safe helper.
- The `13d0151` source checker run had no C test failures; this is a second-path runtime source correction and requires exact-head Actions plus a fresh XY-C1 firmware build. The older PPP-only source commit `64b75c1` is already fully built/TRX-verified/artifacted; that result does not validate these RADIUS changes. L3 for the RADIUS reload remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Update 802.1X RADIUS clear-count contract for adapter refactor

- Exact `cf8b6837c1ac1042a2bd8c1eb681dd24c58a58b7` umbrella Actions run `51863409588` re-ran every GNU89/Werror/ASan/UBSan test successfully, including the transactional RADIUS reload, event-loop signal/FD safety, retry timer, RADIUS bounds, MPPE and frame tests. The source contract then stopped at the old hardcoded `RTO.count("Radius_client_clear(rtapd);") == 5` assertion.
- The transaction moved two direct signal-handler teardown calls behind the typed `auth_reload_clear_radius(void *context)` adapter, where the call is deliberately cast as `Radius_client_clear((rtapd *)context)`; the remaining direct production call sites now correctly total three. Updated the source contract from five to three; adapter wiring is separately asserted. No C source/runtime behavior changed.
- The exact XY-C1 build for RADIUS source SHA `ad2236087c3ca00826348c713d420df9917cce22` remains in progress at the last poll (`51863064248`, job `160342319839`, Build XY-C1 running; TRX/artifact pending). The previous independent PPP C-source SHA `64b75c1` already has a full XY-C1 Build/TRX/artifact PASS. Do not transfer that result to the newer RADIUS source.
- This checker-only fix requires exact-head 802.1X Actions. L3 for `ad223` remains NOT VERIFIED until its production build, TRX and artifact pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Allow freeing an unadopted 802.1X reload candidate

- The callback-aware checker correction on `e25aeaa16bf26cfaecc3c72f5a7239b73cce1838` re-ran the transactional RADIUS unit test successfully, then stopped at the new negative assertion for direct `Config_free()` calls inside `Handle_usr1()`.
- Inspection of the exact handler showed the remaining call is only `Config_free(newconf)` on the `AUTH_CONFIG_RELOAD_INVALID` path, where the candidate was rejected before adoption. That free is required to avoid leaking the unadopted candidate; it does not free the active `rtapd->conf` and does not bypass rollback. Narrowed the contract to forbid direct active-config free and direct RADIUS/station lifecycle operations, while explicitly requiring release of this rejected candidate. Production C code remains unchanged.
- The ad223 transactional test, event-loop test, retry-timer policy, Radius bounds tests and frame bounds tests all passed before the checker assertion. The e25 checker-only follow-up is pending exact-head Actions. The XY-C1 build for source SHA ad223 is independently still pending at its last observation; L3 for the RADIUS change remains NOT VERIFIED. The earlier XY-C1 full Build/TRX/artifact pipeline on 64b source SHA passed. L4 remains NOT VERIFIED.

## 2026-12-26 — Align 802.1X reload source contract with transactional callbacks

- Exact Actions for source commit `ad2236087c3ca00826348c713d420df9917cce22`: the new GNU89/Werror/ASan/UBSan transactional RADIUS reload regression compiled and PASSed. The umbrella 802.1x workflow then failed only in `scripts/check_rtdot1x_eloop_safety.py` at the pre-existing assertion block which still expected `Radius_client_clear()`, `Config_free()`, `Apd_free_stas()` and `Radius_client_init()` to be called directly inside `Handle_usr1()`.
- The production fix intentionally delegates those operations to `auth_reload_configuration()` and its typed callback adapters so candidate/previous config ownership is transactional. Updated the source contract to verify the wrapper call and status handling in the signal callback, and separately assert each underlying production operation is wired through its corresponding callback. No runtime source or test behavior changed in this checker-only correction.
- The XY-C1 production build attached to source commit `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` (run `51861851772`, job `160338439764`) has now completed Build, TRX verification and artifact upload PASS. That exact SHA includes the VPN PPP rollback-grace prototype fix. This closes the pending XY-C1 build gate for that source SHA; this does not yet validate later unrelated 802.1X reload changes on `ad223`.
- The `ad223` XY-C1 job `51863064248` was still in dependency installation / pre-build at the last poll. Exact-head CI for this checker correction and the `ad223` firmware build remain to be checked. L3 is verified only for `64b75c1`; L4 physical-router validation remains NOT VERIFIED.

## 2026-12-26 — Make RADIUS configuration reload transactional

- Confirmed a runtime 802.1X reload failure path in `trunk/user/802.1x/src/rtdot1x.c`: `Handle_usr1()` closed the active RADIUS sockets/timer, immediately freed the active configuration, installed the candidate and freed all stations; if `Radius_client_init()` then failed, it cleared the partial candidate and returned while the long-running authenticator remained alive with no initialized RADIUS client and no previous configuration to restore.
- Added a reusable transactional reload policy. It keeps the old config alive, clears the old RADIUS runtime and sessions, attempts the candidate, and on candidate failure clears partial state and reinitializes the old config before freeing the candidate. A successful restore preserves service while reporting the rejected candidate; if both initializations fail, it terminates the event loop and makes the daemon exit nonzero rather than continue in a broken state.
- Added GNU89/ASan/UBSan regression coverage for candidate success, candidate failure with successful restore, double failure, ownership/free order, preserved errors and invalid inputs. The local standalone test was compiled with `-Wall -Wextra -Werror -fsanitize=address,undefined` and passed. Integrated the test and source contract into `rtdot1x-eloop-safety.yml`; the XY-C1 workflow already includes the complete `trunk/user/802.1x/**` tree.
- Full firmware compile and the integrated workflow for THIS atomic commit are pending. The separate XY-C1 build on source-fix SHA `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` was still in progress at the last poll; build/TRX/artifact status remains unverified, and L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Correct VPN client source-check string escaping

- Review of the exact diff for `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` caught that the new Python contract encoded newline/tab matchers as double-escaped text. It would compare literal backslash sequences instead of matching the C declaration, causing the source checker to fail before validating the forward declaration.
- Corrected the matcher text to use Python's single-escape `\\n` and `\\t` literals. The production forward declaration in `vpn_client.c` is unchanged. The preceding exact-main VPN server checker correction on `a89d304` completed all 10 attached workflows successfully, including VPN server lifecycle and AI handoff documentation.
- This checker-only correction is included with the log and handoff in one atomic main commit (THIS COMMIT). Full checkout/source-check execution is unavailable in this runtime; require the exact-head VPN client contract and fresh XY-C1/DBDC target builds before closing the compile issue. L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Declare the VPN client PPP rollback-grace callback before use

- Exact XY-C1 run `51860876346` failed its production MIPS build, and DBDC run `51860876455` failed both MT7615 and MT7915 board builds. The first fatal compiler diagnostic in both logs was `vpn_client.c:879:29: error: 'vpn_client_pppd_start_rollback_with_grace' undeclared`. The callback existed later in the same file (around line 977), but only the non-grace callback had a forward declaration before `start_vpn_client_locked()`.
- Added the missing static forward declaration before the startup function and strengthened the already-invoked `scripts/check_vpn_client_pppd_start.py` contract to require that declaration before the callback's first use and verify that the later wrapper still uses the shared bounded detached-daemon rollback helper. No behavior or cleanup policy was changed.
- The exact builds did not reach TRX verification or artifact upload; L3 remains NOT VERIFIED for `e36f15f`. This fix is included with the source contract, log and handoff in one atomic main commit (THIS COMMIT). Local MIPS build and full checkout test are NOT RUN in this runtime; exact-main XY-C1/DBDC Actions must recompile the changed C source.

## 2026-12-26 — Fix VPN server lifecycle checker NameError

- Exact push SHA `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b` completed 58 of 61 workflows successfully; the VPN server lifecycle run `51860876198` failed only when its final source-contract script reached line 2241 and referenced undefined `vpn_server`. The file had already loaded `trunk/user/rc/src/vpn_server.c` into `vpn`.
- Corrected the checker to extract `start_vpn_server_locked()` from the existing `vpn` source buffer. The earlier GNU89/ASan/UBSan OpenVPN rollback, TUN/TAP presence, and dependent VPN policy regressions in that run passed; this is a checker-only fix and does not weaken or remove coverage. No firmware C source changed.
- Local full-checkout execution: NOT RUN (the 94-file checker input tree is not present locally). Exact-head Actions for THIS COMMIT are required. At last inspection, XY-C1 run `51860876346` was building and DBDC run `51860876455` was still in progress; L3 remains NOT VERIFIED until Build, TRX verification and artifact upload all pass on one production SHA. L4 remains NOT VERIFIED.

