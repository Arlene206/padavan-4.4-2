## 2026-12-31 — Restore shell test fixture after clean-boot case

- Parent `main`: `a2c7a2aa2f3582caf635a8c34a5f0cc887644a81`; atomic test-fixture correction: THIS COMMIT.
- Exact-head PPPoE-MWAN and WAN-interface-teardown runs showed the new clean-boot preflight case itself passed, but the test harness then attempted to write the next case's options fixture after the intentionally removed `$OPTIONS` directory had not been restored. Restore the directory only after all clean-boot assertions have confirmed preflight did not create it.
- No production source changed. The separate PPPoE and WAN-teardown Actions should be rechecked on this commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Keep clean-boot dependency preflight independent of /tmp/ppp

- Parent `main`: `229f9f87dc0cd4604d0e1c905344f38353b4c261`; atomic shell/C/test/source-checker/handoff correction: THIS COMMIT.
- Lifecycle ordering review found `ppp_options_directory_ready("/tmp/ppp")` is called by RC only after the old-session stop and callback-generation update. The preceding shell preflight therefore must not require this directory, which may not exist on a clean boot.
- Moved the private-directory guard behind the `--preflight` early exit. Dependency-only mode checks required PATH applets and absolute PPPD only; ordinary startup still validates the private directory before NVRAM/reconciliation. Added a clean-boot regression that removes the test PPP directory and requires preflight to succeed without recreating it or causing side effects.
- Moved C's shell dependency invocation after both regular-executable checks (`/usr/sbin/pppd` and `/usr/bin/mwan.sh`) while keeping it before process stop and callback fencing. Updated source contracts for this complete order.
- Parent `229f9f87dc0cd4604d0e1c905344f38353b4c261` CI exposed the over-escaped printf fixture and a stale VPN source-order offset; both were corrected in `229f9f87dc0cd4604d0e1c905344f38353b4c261`. This clean-boot case still requires exact-head Actions verification.
- No local full shell harness, firmware build, TRX artifact or router validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Correct CI regressions for read-only PPPoE-MWAN preflight

- Parent `main`: `df091c8d0cc2949ec44d0f62f4af7c26da2a6aa1`; atomic test/source-checker correction: THIS COMMIT.
- Exact-head Actions exposed two related integration issues. The new shell test wrote literal `\\n` because its fixture format string was over-escaped, so the test falsely reported the preserved options file changed. Corrected both fixture format strings to emit ordinary newlines.
- The new RC preflight inserted an earlier `if (launch_status != 0)` in `launch_wan_pppd_locked`; `check_vpn_server_lifecycle.py` still selected the first such condition when checking the later xl2tpd launch rollback. Its source-order lookup now starts after `safe_start_xl2tpd_locked()`, so it validates the actual daemon-launch failure path instead of the earlier PPPoE dependency preflight.
- Parent `df091c8d0cc2949ec44d0f62f4af7c26da2a6aa1` Actions failures: PPPoE multi-WAN lifecycle (#52925917822) and IPv6 service-type checked-read (#52925917896) both stopped at the same shell regression assertion; VPN server lifecycle (#52925917826) failed the stale source-order checker. No production compile/runtime failure was reported in those logs. This correction's exact-head runs are still pending.
- No local execution of the full test harness is claimed. The correction is limited to the two test format strings and the source-checker search anchor.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.

## 2026-12-31 — Preflight PPPoE-MWAN applets before stopping the active WAN

- Parent `main`: `4fe919fe17e24606acc7c802e1b215cb29507dc3`; atomic shell/C/test/checker/log/handoff commit: THIS COMMIT.
- The C caller validates both executable paths, but the shell orchestrator itself discovered missing PATH applets only after RC had stopped the old PPPD set. A damaged image missing `nvram`, `ip`, `ifconfig`, `awk`, or another required command could still strand the WAN.
- Added RC-only `--preflight` mode to `mwan.sh`. It checks the required applet set, absolute PPPD path and private `/tmp/ppp` directory, then exits without checked NVRAM reads, interface changes, launches, or credential cleanup. RC runs it before stopping PPPD or advancing callback generation; ordinary launch repeats full validation.
- Shell regressions assert successful preflight has no side effects and missing `nvram` returns 127 while preserving an old macvlan and its options file. Source checker enforces shell preflight < first NVRAM read and RC preflight < PPPD stop < generation update.
- Parent exact-head `4fe919fe17e24606acc7c802e1b215cb29507dc3`: WAN route #52925379354 PASS, WAN DHCP #52925379369 PASS, Process lifecycle #52925379427 PASS, AI handoff #52925379395 PASS and workflow-size #52925379520 PASS. XY-C1 #52925379335 remained in progress at last poll. Poll this commit's exact-head PPPoE, WAN route, WAN DHCP, Process, AI handoff, XY-C1 and workflow-size runs.
- No local run of this new shell/C integration or full firmware/hardware validation is claimed. Prior generic executable C policy test passed in parent WAN-route Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; not modified.

## 2026-12-31 — Preflight the PPPoE-MWAN launcher before replacing WAN sessions

- Parent `main`: `2e9742b13c3e25d2652141b181f98f911399d82d`; atomic source/test/checker/workflow/handoff commit: THIS COMMIT.
- Follow-on call-path review found a second destructive gap: the PPPoE-MWAN branch executes the packaged `/usr/bin/mwan.sh`, installed by `trunk/user/pppoe/Makefile`, only after the old PPPD set is stopped and its callback generation is fenced. A missing, non-regular or non-executable helper would therefore still strand the WAN even though PPPD itself is valid.
- Generalized the regular-executable policy and now preflight both `/usr/sbin/pppd` for non-L2TP launches and `/usr/bin/mwan.sh` for PPPoE-MWAN launches before either stop or generation change. The launcher check is conditional on non-L2TP multi-WAN mode; L2TP and single-WAN paths do not gain a new dependency.
- Renamed the policy/test to describe generic WAN PPP executable validation; its GNU89/ASan/UBSan regression exercises executable, non-executable, directory, missing, symlink, NULL and empty paths. The WAN route source contract verifies both checks and their guards precede teardown.
- Previous exact-head `2e9742b13c3e25d2652141b181f98f911399d82d`: WAN DHCP callback #52925121571 PASS; Process lifecycle #52925121556 PASS; WAN route #52925121858 and XY-C1 #52925121800 were still in progress at last poll. This SHA's Actions must be checked independently.
- Full repository checkout/firmware build/hardware test is not available in this connector environment; no such result is claimed. The prior generic-equivalent C policy regression was compiled/run in a temporary host scratch directory with GNU89, Werror, ASan and UBSan.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified.

## 2026-12-31 — Preflight PPPD before replacing an existing WAN session

- Parent `main`: `2910848e1c9117eea405839cada7db3ec85d4e37`; atomic source/test/checker/workflow/handoff commit: THIS COMMIT.
- End-to-end lifecycle review found the absolute PPPD guard in `mwan.sh` was only local to the shell helper: RC had already stopped the current PPPD set and advanced its callback generation before executing that helper. A missing binary or an executable directory therefore still destroyed the old working WAN session before returning a launch error.
- Added a shared C preflight policy matching the helper's `-f` plus `-x` contract (including normal symlink dereference). Every non-L2TP WAN PPP start now validates `/usr/sbin/pppd` after read-only option snapshot validation but before any prior-session stop or callback-generation change. The shell helper keeps its own last-moment check; cleanup-only still does not require PPPD.
- Added GNU89/ASan/UBSan regression coverage for executable, non-executable, directory, missing, symlink, NULL and empty paths. The WAN route workflow compiles/runs it; the PPPoE-MWAN source checker verifies RC preflight ordering against stop/fence and requires the regression label.
- No local checkout/test execution was available in this connector session. Exact-head Actions for THIS COMMIT are PENDING until queried; no compiler, firmware/TRX or hardware result is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified. Continue with another independent PPPoE-MWAN lifecycle edge after exact-head CI.

## 2026-12-31 — Repair PPPD checker condition syntax before exact-head validation

- Parent `main`: `849b8022f21921dcc34e9aefe68096c26f4f205a`; checker/docs repair commit: THIS COMMIT.
- Final source inspection caught a malformed comma in the new `scripts/check_pppoe_mwan_status.py` `require(...)` condition: the non-regular-path test assertion had been placed after the argument separator instead of inside the boolean condition. Corrected the condition so all three PPPD regression labels are checked in one expression.
- The production `-f` plus `-x` preflight and both new shell scenarios are unchanged. Exact-head Actions for THIS COMMIT must verify checker syntax and all PPPoE paths. Parent `849b802...` runs were queued at last poll, so no failure is attributed to an observed CI result; this repair is made before their final result is known.
- Exact parent `2a2b45087791eed3740fe52c36707062bf79e764` passed PPPoE #52922148773, WAN DHCP #52922148850, WAN route #52922148744, Process #52922148908 and AI handoff #52922148819. XY-C1 #52922148788 remained `in_progress` at last poll.

## 2026-12-31 — Require PPPD path to be a regular executable file

- Parent `main`: `2a2b45087791eed3740fe52c36707062bf79e764`; atomic source/test/checker/checkpoint commit: THIS COMMIT.
- Tightened the normal-start preflight from `-x` alone to `-f && -x`. POSIX `test -x` also returns true for an executable directory, which is not a runnable PPPD program; that corrupted path could otherwise pass preflight and fail only after old PPP state was removed.
- Added a regression with an executable directory at the substituted PPPD path. It requires status 127 and preservation of old macvlan/options state with no NVRAM or launch/network operations. The existing absent-file regression and cleanup-only-without-PPPD regression remain.
- Updated the source-contract checker to require both regular-file and executable checks plus the new test. Exact-head PPPoE, WAN DHCP, WAN route, Process, XY-C1 and documentation Actions for THIS COMMIT must be checked.
- Parent `2a2b45087791eed3740fe52c36707062bf79e764` exact-head results: PPPoE multi-WAN #52922148773 PASS (includes both missing-PPPD and cleanup-only-without-PPPD tests); WAN DHCP #52922148850 PASS; WAN route #52922148744 PASS; Process inventory #52922148908 PASS; AI handoff #52922148819 PASS. XY-C1 #52922148788 was still `in_progress`; other non-PPPoE workflows were still running. On parent `c92cb0a...`, PPPoE/WAN DHCP/WAN route failed only on the malformed test fixture newline (the source preflight itself was not implicated); corrected fixture SHA `2a2b450...` passed all three.
- No local shell test or firmware build is claimed.

## 2026-12-31 — Correct PPPD preflight test fixture and cover cleanup-only without PPPD

- Parent `main`: `c92cb0aed8619aac389f4ce658aeaba3f71e697e`; test/checker/docs commit: THIS COMMIT.
- Review of the newly added fixture caught an escaped-format typo: its `printf` format contained two literal backslashes, so the preserved options-file content comparison would fail even though the production preflight was correct. Corrected the fixture to write a real newline.
- Extended the same regression to prove cleanup-only mode continues to work while the PPPD executable is absent: it removes the already-stopped session's managed macvlan and credential file, performs no NVRAM read and does not try to launch PPPD. The executable is restored before later test cases.
- Strengthened the source-contract checker to require both normal-start preflight and cleanup-only independence assertions.
- Exact-head Actions for prior SHA `c92cb0a...` were queued at last poll: PPPoE multi-WAN #52922015206, WAN DHCP #52922015248, WAN route #52922015383, XY-C1 #52922015285, Process #52922015284, AI handoff #52922015260. Recheck those exact runs for their outcome; this fixture correction will be exercised on the next main SHA. No local test/build or hardware result is claimed.

## 2026-12-31 — Preflight the absolute PPPD executable before PPPoE-MWAN state cleanup

- Parent `main`: `8beec75e1c11f5de2a8229ba9bb444472c884c55`; atomic source/test/checker/checkpoint commit: THIS COMMIT.
- The normal multi-WAN startup path checked PATH applets but did not validate its actual absolute launch target `/usr/sbin/pppd` until after old macvlan interfaces and credential-bearing options files had already been removed and replacements created. If the firmware image lacked an executable PPPD, the first launch returned 127 only after destructive reconciliation.
- Added an explicit `-x /usr/sbin/pppd` preflight after the cleanup-only early return and required-applet validation, but before NVRAM reads and old-state cleanup. Cleanup-only mode intentionally remains independent of PPPD because its contract is to run after PPPD has already been stopped.
- Regression renames the fixture's substituted absolute PPPD target, verifies status 127, no command/NVRAM operations, and preservation of an existing macvlan plus credential file; the executable is restored before subsequent cases.
- Added a source-contract check proving normal startup order and preserving cleanup-only independence. The exact-head Actions for THIS COMMIT must be checked; no local shell test/build or hardware result is claimed.

## 2026-12-31 — Update PPPoE-MWAN lifecycle checker for fail-closed peer probe regression

- Parent `main`: `6f32c20c14dd916628ab61b5586be75112dafa29`; checker-only commit: THIS COMMIT.
- Exact-head WAN route operation run #52921607215 failed at `scripts/check_pppoe_mwan_status.py`, after the updated consolidated PPPoE peer-probe regression itself passed. The checker still demanded the previous test label `PPPoE-MWAN reports ifconfig errors ...`, which belonged to the removed duplicate case. The retained regression now has a stronger name and asserts independent ppp1 probing, first-error propagation and zero route/rule/firewall publication.
- Updated the source-contract checker to require the new regression label and explicitly assert that the `MWAN_STATUS` inventory guard follows the full probe loop and precedes the first private route publication, refreshes the route cache and exits with the first probe status.
- No production behavior changed. The exact-head WAN route Actions for THIS COMMIT and the pending XY-C1 firmware validation on the previous SHA must be checked. No local test or firmware result is claimed.

## 2026-12-31 — Remove duplicate PPPoE-MWAN assertion that expected partial policy after probe failure

- Parent main: `787f0a905c54883ab1f1f17414b445cdb42b2416`; resulting test/checkpoint commit: THIS COMMIT.
- Exact-head PPPoE multi-WAN lifecycle run #52921333389 and WAN DHCP callback run #52921333261 both reached the new regression and all preceding checks passed, then failed in a second, older duplicate `FAIL_PPP0` scenario at the bottom of `detect_status.sh`. That duplicate still expected PPP1's address to appear in route-policy logs when PPP0's interface probe failed, contradicting the newly-required fail-closed behavior.
- The earlier consolidated `FAIL_PPP0` regression in the same test file passed on both runs: PPP1 was probed independently, error 44 was preserved, and no private tables, selectors, routes or firewall rules were published. Removed only the obsolete duplicate failure-case and duplicate absent-PPP1 case; no production code changed.
- The separate PPP callback identity C regression, PPPoE-MWAN lifecycle shell tests, and preceding detect-status cases passed on the failed run. Re-run exact-head Actions for THIS COMMIT; do not treat the parent failures as a production-source regression.
- Process inventory/lifecycle #52921333260 was still in progress on `787f0a905c54883ab1f1f17414b445cdb42b2416`; predecessor checker fix #52921123950 was also pending. XY-C1 #52921333204 remained in progress on current main. No local shell test/build or hardware result is claimed.

## 2026-12-31 — Correct VIPTV stop-helper definition anchor in Process lifecycle checker

- Parent `main`: `ada32085d5f402a435a9b1e801084b94ba54184b`; checker-only commit: `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`.
- Exact-head Process inventory/lifecycle run #52920605822 on the parent failed at the final source-contract assertion after C regression/build steps had passed. The definition signature matched the forward declaration as a substring; the checker now requires the function-opening brace in the definition anchor, distinguishing the real definition from the prototype.
- This commit changed only `scripts/check_process_lifecycle_integration.py`; the subsequent exact-head Process run #52921123950 and HTTPD #52921123900 were `in_progress` at last poll. LLTD #52921123936 and Service lifecycle ESRCH #52921123941 passed.
- No production C change. No local checkout or test runtime was available; exact-head Actions remain the validation source.

## 2026-12-31 — Fail closed on incomplete PPPoE-MWAN peer inventory

- Parent `main`: `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`; resulting atomic source/test/checkpoint commit: THIS COMMIT.
- Root cause: while collecting PPP local addresses, `mwan_get_ppp_ipv4()` records an error if a PPP interface still exists in sysfs but `ifconfig` fails. The loop deliberately probes later peers, but the script previously proceeded to install all discovered private tables, fwmark rules and firewall classifiers/NAT before a final `MWAN_STATUS` check rolled the newly published policy back. This briefly exposed a partial policy from an incomplete peer snapshot.
- Fix: keep probing independent peers, then check `MWAN_STATUS` immediately after the inventory loop. If any still-present peer was unreadable, refresh the route cache and exit with the first error before publishing any new route, selector, classifier or NAT rule.
- Regression: the `FAIL_PPP0` fixture now proves PPP1 is still probed, the original ifconfig error is returned, no private route table/fwmark selector is written, and no route/iptables policy-add command is issued.
- The existing WAN DHCP callback workflow path filters already include `detect.sh` and `tests/detect_status.sh`, and its job runs `bash trunk/user/pppoe/tests/detect_status.sh`; no workflow file change was needed.
- The exact-head Actions for THIS COMMIT must be checked. At the last poll, Process checker repair #52921123950 and HTTPD #52921123900 for parent `6e9b3967...` were pending; DBEF source's XY-C1 #52920519113 and DBDC #52920519099 were also pending. No local shell test, firmware build, TRX/artifact, or hardware test is claimed.

## 2026-12-31 — Continue PPPoE-MWAN audit and reconcile NVRAM Actions

- Continuity parent `main`: `cdce75fcdb4eca4cd2bf42c9140d491e65bfb3f1`; production source remains `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`.
- Rechecked exact-source Actions: NVRAM transaction boundary audit #52919387238 is now completed SUCCESS (24/24 steps, including legacy migration preflight, checked-get CLI, ioctl/close/errno, descriptor CLOEXEC, value-cache erasure, concurrent commit snapshot order, unlocked snapshot and flash rehash/rollback). Earlier exact-source WAN DHCP callback #52919387239, Process inventory #52919387180, HTTPD #52919387173, AP/router #52919387188, workflow-size #52919387226 and AI handoff #52919387248 are PASS.
- XY-C1 Firmware Validation #52919387179 and Wireless DBDC production cross-build #52919387121 remain `in_progress` at this checkpoint on the same source SHA. No failure observed; recheck before making firmware/DBDC claims.
- Read-only continuation through PPPoE-MWAN `detect.sh`, `mwan.sh` and RC `net_ppp.c`: verified owner-tagged lock identity/reclamation, bounded wait, exact iptables comment ownership, safe iptables-save tokenization, reserved policy route-table discovery and flush-before-selector-delete, failure-preserving cleanup/retry, staging/permission checks for options.wanN, callback generation fence before partial PPPD termination, PID-file/argv[2] process identity. Existing tests already exercise many rollback and error cases. No new source defect was established; no product code or tests were changed.
- No local checkout was available, so no standalone shell/C tests or local build were run. Do not conflate Actions jobs with local build or hardware validation. Backup branch remained untouched.
- Next: poll the two still-running exact-source Actions, then continue the PPPoE-MWAN callback/lifecycle and remaining launch/cleanup failure-boundary review. Change code only for a concrete defect with a focused regression.

## 2026-12-31 — Reject non-unicast PPP IPCP WAN endpoints

- Production parent: `c7eeb05926f126eb1073b329cf5309f68241c372`.
- Source commit: `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7` (`fix(ppp): reject non-unicast IPCP WAN endpoints`).
- Root cause: `ppp_wan_ipup_apply_address()` previously accepted any canonical nonzero IPv4 literal for local and peer IPCP endpoints. Because these values are installed on the WAN interface and published to NVRAM before route setup, class-zero, loopback, multicast and class-E addresses could become live WAN endpoints.
- Fix: require `wan_ipv4_literal_is_usable_unicast()` for both local and remote IPCP addresses. This reuses the existing shared WAN endpoint contract and preserves private/link-local unicast.
- Regression: test both local and peer positions for `0.1.2.3`, `127.0.0.1`, `224.0.0.1`, `240.0.0.1`, and `255.255.255.255`; each must return `EINVAL` without applying or publishing. Add a positive link-local case.
- Workflow contract updated to require the unicast guard and all regression vectors. Exact-source WAN DHCP callback run #52919387239 PASS; the PPP IPv4 callback publication compile/run step passed. The whole WAN DHCP callback job succeeded.
- Additional exact-source Actions: HTTPD #52919387173, Process inventory #52919387180, workflow-size #52919387226, AP/router #52919387188, and AI handoff #52919387248 PASS. XY-C1 #52919387179, Wireless DBDC #52919387121, and NVRAM audit #52919387238 remained IN_PROGRESS at log time.
- No local build, XY-C1 Build/TRX/artifact result, MIPS runtime or hardware/router test is claimed. No change to the frozen backup branch.
- Next source task: continue PPPoE-MWAN/multi-WAN review from this committed baseline, without reopening the now-fixed IPCP validation slice.

## 2026-12-31 — Reconcile Process Actions and continue Firewall/NAT source audit

- Parent `main` SHA: `b449a6c82704f5d6653349dce502726d2c9d003c`; resulting commit: THIS COMMIT (continuity-only).
- Exact push-triggered Actions for the parent SHA: 12 runs; 12/12 completed SUCCESS. Process inventory/lifecycle #52917306206 completed SUCCESS. Per-run states:
- MiniUPnP options parser whitespace and pointer safety #52917306241: completed/success
- Service lifecycle ESRCH race regression #52917306277: completed/success
- MiniUPnP UDP datagram receive framing regression #52917306294: completed/success
- MiniUPnP SSDP M-SEARCH header bounds regression #52917306198: completed/success
- LLTD daemon lifecycle stability regression #52917306231: completed/success
- MiniUPnP select descriptor bounds regression #52917306295: completed/success
- AI handoff documentation contract #52917306209: completed/success
- MiniUPnP NFQUEUE SSDP packet framing regression #52917306244: completed/success
- 802.1x event-loop, descriptor and RADIUS safety #52917306329: completed/success
- MiniUPnP network and lease text input safety #52917306341: completed/success
- HTTPD Authentication and Security Regression #52917306228: completed/success
- Process inventory and lifecycle fail-closed regression #52917306206: completed/success
- The prior handoff described the Process checker as pending and referenced the earlier 11 PASS / 1 FAIL state on `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`. The checker correction was already committed as `b449a6c82704f5d6653349dce502726d2c9d003c`; its exact-head Actions are now fully reconciled.
- Reviewed the firewall restore transaction state machine, table snapshot fd helpers, private rule-file lifecycle, staged privileged hook copy/cleanup registry, lifecycle lock and rp_filter compare/restore boundary. Files inspected include `firewall_ex.c`, `firewall_restore_transaction.h`, `firewall_snapshot_file.h`, `firewall_rule_file.h`, `firewall_hook_file.h`, `firewall_lifecycle_lock.h`, and the rp_filter policy/test/checker. No new production defect was confirmed. No production source or regression file was changed.
- No local C tests or build were run in this session because no checkout/runtime is available. Do not infer local host, MIPS, TRX, artifact, or router/hardware validation from Actions on this parent SHA.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; no backup or PR changes.
- Next: continue the Firewall/NAT/Netfilter review by validating the actual sequencing and callers for boot-time standalone default table restores versus the locked full rebuild path; only change code if a concrete concurrency or lifecycle defect is established. Then proceed to other independent partial source-backed work.

## 2026-12-31 — Align process integration guard with interface-scoped DHCP teardown

- Parent `main` SHA: `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`; resulting commit: THIS COMMIT.
- Exact-head Actions for `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d`: 11 PASS, 1 FAIL. Process inventory/lifecycle #52916663759 completed 131 preceding steps, including shared PID-file regression builds/tests and process lifecycle fail-closed checks, then failed at `scripts/check_process_lifecycle_integration.py:2793`.
- The sole failure was a stale integration assertion for legacy name-only DHCP signal/stop calls. Current `stop_wan_locked()` correctly scopes WAN and IPTV DHCP clients separately to `man_ifname` and `viptv_ifname`, waits 300 ms for deconfig cleanup, then performs argv[2]-scoped stops before stopping ordinary WAN daemons. The helper `stop_udhcpc_pidfile(path, expected_ifname)` applies the same interface identity to RELEASE and termination.
- Ported the already passing WAN teardown contract from `scripts/check_lan_dhcp_deconfig.py` into the Process integration checker, retaining strict call ordering and explicit rejection of generic name-only calls. No product source changed.
- All other 11 exact-head workflows on `05271a1015ab44d2748a5fcf08e4ca02d6f5cd2d` passed. This new checker-only commit must be validated on its own exact-head Actions. No local checkout/compile is available; no local firmware build, TRX artifact or hardware/router test is claimed.
- Next: inspect exact-head Process inventory/lifecycle and all related Actions for THIS commit; fix any further log-backed assertion mismatch without weakening interface/PID identity requirements.

## 2026-12-31 — Update shared PID batch source integration for separate argv2 revalidation

- Parent main SHA: a2d5ce46a4c0ac9efe4323bbed8917e841dbe9ef; resulting commit: THIS COMMIT.
- Exact-head results for 0a0ff2b5a82b07aa93021c22119cccda0e61f14b: 10 PASS, 2 FAIL, no pending. VPN lifecycle #52916146529 failed its final source assertion because the extracted C function body excludes the signature; fixed and exact SHA a2d5ce46a4c0ac9efe4323bbed8917e841dbe9ef VPN lifecycle #52916348926 PASS. HTTPD #52916146235 PASS.
- Process lifecycle #52916146429 compiled and passed every C regression, then failed scripts/check_process_lifecycle_integration.py:1397: the integration checker still expected exactly two substring occurrences of state=ops?. The new argv[2] revalidation assignment adds a third occurrence while the two procfs inventory scan assignments are unchanged.
- Updated the integration checker to count only raw source lines whose left-trimmed text begins with state = ops ?, requiring exactly two, and independently require one validation_state = ops ?. All existing inventory scan, ENOENT refresh, PID-file recheck and absence-confirmation ordering constraints remain in place.
- This is checker-only; no production behavior changes. The new exact-head Process lifecycle run for THIS commit must validate the source integration contract. No local checkout or compilation is available; no firmware/TRX or hardware test is claimed.
- Next: inspect exact-head Process lifecycle and related workflows for THIS commit. If another assertion fails, use the job log and preserve the lifecycle invariants.

## 2026-12-31 — Check VPN batch API declaration in the complete source file

- Parent `main` SHA: `0a0ff2b5a82b07aa93021c22119cccda0e61f14b`; resulting commit: THIS COMMIT.
- Exact-head Actions for `0a0ff2b5a82b07aa93021c22119cccda0e61f14b` at last poll: 9 PASS, 1 FAIL, 2 PENDING. VPN server lifecycle #52916146529 failed only at the final Multi-WAN batch validator assertion; its OpenVPN/PPTP and direct WAN PPP identity/rollback tests all passed. Process lifecycle #52916146429 and HTTPD authentication #52916146235 were still IN_PROGRESS.
- Root cause is in the checker, not production: `body()` deliberately returns only the contents inside a C function's braces, excluding its signature. The checker looked for the `expected_argv2[]` parameter declaration inside `pidfile_batch`, so it could never match. Changed that one declaration-presence check to search the complete `process_pidfile` source file, while all implementation checks remain against the extracted batch body.
- No product code changed. The earlier Multi-WAN fake-proc regression remains PASS on exact production SHA `83fd5f7`; this source-contract correction needs its own exact-head Actions validation.
- Next: inspect exact-head VPN and Process lifecycle runs for THIS commit; then repair only further log-backed assertion mismatches.

## 2026-12-31 — Distinguish batch scan assignment from argv2 revalidation in source guards

- Parent `main` SHA: `be34f74cbce6981c782df31e1cf1255392dbdab1`; resulting commit: THIS COMMIT.
- Exact-head Actions for `f1fe9171fb834d016f3b1867f511e59d9a376587` completed 13/13 workflows: 11 PASS and 2 FAIL. WAN DHCP callback #52915856792 PASS; unrelated 802.1X, HTTPD, MiniUPnP, docs and workflow-size checks also passed.
- Process lifecycle fail-closed #52915856831 compiled and passed its preceding C regressions, then failed the workflow assertion for `batch.count("state = ops ?") == 3`. The source checker’s raw substring accounting is ambiguous because `validation_state = ops ?` contains the suffix `state = ops ?`; the intended invariant is two actual scan assignments and one separate argv[2] identity revalidation.
- VPN server lifecycle #52915856915 passed its OpenVPN, PPTP and WAN PPP identity/rollback checks, then failed a related compacted-string assertion expecting only two occurrences of `state=ops?`. The validation assignment is a third substring occurrence, not a third scan.
- Replaced both fragile substring counts with line-based checks requiring exactly two lines whose left-trimmed text begins with `state = ops ?`, and separately require exactly one `validation_state = ops ?`. Existing assertions for two initial ordinary scans, three instrumented inventory scans, one ENOENT refresh, and scan/recheck ordering remain intact.
- This is checker-only; production C is unchanged. Exact-head Actions for THIS commit must validate it. No local checkout or compilation is available; no firmware build, artifact or router test is claimed.
- Next: inspect exact-head Process lifecycle and VPN lifecycle runs for THIS commit; then address any further concrete log-backed failures without weakening the inventory/identity invariants.

## 2026-12-31 — Correct process batch source-check escape handling

- Parent `main` SHA: `f1fe9171fb834d016f3b1867f511e59d9a376587`; resulting commit: THIS COMMIT.
- Exact-head push runs for `f1fe9171fb834d016f3b1867f511e59d9a376587` were still active at the last poll: 7 completed PASS, 0 completed FAIL, 6 PENDING. The directly relevant Process lifecycle, WAN DHCP callback and VPN lifecycle runs were all IN_PROGRESS.
- Re-reading the YAML after the previous checker repair revealed its two indentation assertions were emitted with doubled backslash escapes (`"\\\\n\\\\t..."` in the stored Python source). Python therefore searched for literal backslash sequences rather than newline/tab characters. Replace the fragile indentation-sensitive checks with exact substring accounting: the batch implementation has two plain `state = ops ?` scan assignments plus one `validation_state = ops ?` identity revalidation assignment, while the latter is also separately required exactly once.
- This changes only the Process lifecycle source-contract assertion; no product source or behavior changes. The pending exact-head run for `f1fe9171fb834d016f3b1867f511e59d9a376587` may expose the bad assertion, but the correction is committed proactively based on direct source inspection. Exact-head Actions for THIS COMMIT must still be checked.
- No local checkout or local compile is available. Do not claim a firmware build, TRX artifact or router test.
- Next: inspect the exact-head Process lifecycle, WAN DHCP callback and VPN lifecycle Actions for THIS COMMIT, then reconcile any real source-contract/test failure from job logs.

## 2026-12-31 — Fix remaining lifecycle workflow source-contract mismatches

- Parent `main` SHA: `55e91cbef40f14030e9f8d7d5548774bcf23d6e6`; resulting commit: THIS COMMIT.
- Exact-head results for `55e91cbef40f14030e9f8d7d5548774bcf23d6e6`: 9 PASS, 2 FAIL, 1 PENDING among 12 returned workflows; the only pending run was XY-C1 Firmware Validation `#52915592293`.
- WAN DHCP callback `#52915592332` failed only at its final ordering assertion (embedded workflow line 1094): `stop_ipv6` used an offset into the un-compacted C function while every DHCP signal/wait/stop offset used the whitespace-compacted copy. The comparison mixed coordinate systems. All preceding C and DHCP source assertions passed. Changed the IPv6 anchor to use the same compacted source string; kept the required ordering unchanged.
- VPN lifecycle `#52915592309` passed its prior restart, OpenVPN, PPTP and direct WAN PPP identity/rollback checks, then failed at the Multi-WAN options mapping check because the expected call string still contained spaces while the right-hand source had already been compacted. Corrected the expected compacted string.
- Earlier Process inventory/lifecycle fail-closed run `#52915172476` on `83fd5f7ed0d5ed4d0d27de37ca7d93d3611eaf92` compiled and passed all C regressions, then failed an inline source-count assertion: `"state = ops ?"` also matched the new `"validation_state = ops ?"`. Tightened the assertion to count the two indented state-scan assignments separately and require exactly one validation-state assignment.
- These are checker-only fixes; no production source changed. The new argv[2]-paired Multi-WAN C regression had already passed Process lifecycle inventory `#52915172555` and PPP options file stability `#52915172747` on `83fd5f7`.
- For the older SHA `83fd5f7`, last Actions state was 19 PASS, 3 FAIL (the two stale WAN/VPN assertions plus the process count assertion), 2 PENDING (Wireless DBDC `#52915172460`, XY-C1 `#52915172567`). For current parent `55e91cbef40f14030e9f8d7d5548774bcf23d6e6`, 9 PASS, 2 FAIL as above, 1 PENDING XY-C1 `#52915592293`. Do not carry these results onto this commit.
- No local checkout or compilation is available. Exact Actions are the available compile/test evidence; no full firmware build, downloadable artifact or hardware/router test is claimed.
- Next: inspect exact-head Process lifecycle fail-closed, WAN DHCP callback and VPN lifecycle Actions for THIS COMMIT. Resolve further concrete failures from their logs; poll XY-C1 separately.

## 2026-12-31 — Reconcile WAN DHCP and VPN lifecycle source contracts with scoped PPP/DHCP identity

- Parent `main` SHA: `83fd5f7ed0d5ed4d0d27de37ca7d93d3611eaf92`; resulting commit: THIS COMMIT.
- Exact-head Actions for `83fd5f7ed0d5ed4d0d27de37ca7d93d3611eaf92`: Process lifecycle inventory `#52915172555` PASS; PPP options file stability `#52915172747` PASS. The paired Multi-WAN PID/options fake-proc regression compiled and passed under the Process lifecycle suite, and the PPP workflow caller contract passed.
- Two separate source-contract suites still described superseded production call signatures:
  - WAN DHCP callback `#52915172693` failed at `scripts/check_lan_dhcp_deconfig.py:972`, expecting two name-only `"udhcpc", 0, 30, 0` calls. Current production code correctly scopes WAN to `man_ifname`, IPTV to `viptv_ifname`, and LAN to `IFNAME_BR` through argv[2]. The preceding USB-modem, interface-name, lease and LAN DHCP regressions passed.
  - VPN server lifecycle `#52915172823` passed all C regressions and earlier source checks, then failed at `scripts/check_vpn_server_lifecycle.py:3920`, still expecting name-only PPPD identity and rollback. Direct WAN PPPD already verifies `start->options_file` through argv[2]; its rollback is likewise options-file scoped. The same checker still expected Multi-WAN's old set API and did not require the new options-file side of each link pair.
- Updated both checkers to assert exact current scoped arguments, preserving strict counts/order and explicitly rejecting generic name-only calls. Expanded VPN source checks to require Multi-WAN options-file path pairing, unique PID/options authorities, per-process argv[2] matching/revalidation, and the new fake-proc regression. No production behavior changed in this checker-reconciliation commit.
- On `83fd5f7ed0d5ed4d0d27de37ca7d93d3611eaf92`, the two failing checks were the only completed failures among 24 returned workflows at last poll: 17 PASS, 2 FAIL, 5 PENDING. PENDING: Wireless DBDC cross-build `#52915172460`, NVRAM transaction audit `#52915172752`, XY-C1 Firmware Validation `#52915172567`, Process inventory/lifecycle fail-closed `#52915172476`, WAN route operation `#52915172762`. These results are exact to `83fd5f7ed0d5ed4d0d27de37ca7d93d3611eaf92` only.
- No local checkout or compilation is available in this session. The preceding exact-head Actions compile/test evidence is genuine; no local firmware build, artifact or hardware test is claimed.
- Next: inspect exact-head WAN DHCP callback and VPN server lifecycle Actions for THIS COMMIT. If either fails, retrieve the failing job log and fix the precise stale contract or real defect. Reconcile pending firmware/build Actions for the parent SHA separately; do not attribute parent results to the new SHA.

## 2026-12-31 — Bind Multi-WAN PPPD readiness to each private options file

- Parent `main` SHA: `8239431610fbd69fc7303e990b4d453fe3e9e181`; resulting commit: THIS COMMIT.
- Source review found Multi-WAN PPP readiness only called `process_pidfile_read_identity_set(..., "pppd", ...)`. The collector already discovered contiguous root-owned `options.wanN` files and generated corresponding `ppp-wanN.pid` paths, but discarded the options-path side of each pair. A live PPPD from another link could therefore satisfy the aggregate process-name/PID set without proving its argv[2] selected the matching private options file.
- Added `process_pidfile_read_identity_argv2_set()`: it validates distinct non-empty PID/options path pairs, rejects duplicate PID generations, rejects same-name processes outside the complete link set, verifies each process argv[2] against its paired options path, and revalidates the process identity after the PID-file pathname check. It retains the existing shared procfs inventory (one scan in the normal all-running case); the legacy name-only API remains unchanged for callers that do not need argv[2] binding.
- Multi-WAN context now retains both PID-file and options-file path arrays at the same index; readiness uses the new paired batch API. Multi-WAN rollback is unchanged: the broad stop remains after its callback-generation fence.
- Added fake-proc regression cases for a correct two-link bijection, swapped argv[2] mapping, an untracked extra PPPD, duplicate options paths, duplicate PID-file paths, and duplicate PID generations. Extended the PPP workflow's source-contract checks to require the paired arrays/API and regression.
- This environment has no working local checkout/compile. The code and tests are committed atomically; Process lifecycle regression and PPP options workflow exact-head Actions must be checked for this SHA. No local C compilation, full firmware build, artifact or hardware test is claimed.
- Separate active blocker: WAN DHCP callback checker commit `8239431610fbd69fc7303e990b4d453fe3e9e181` is awaiting exact-head Actions; its parent `1e2c3b53159cb10fb2e1403b099afde901011695` failed only on stale name-only WAN DHCP teardown assertions.
- Next: check exact-head Process lifecycle and PPP options Actions; also inspect the WAN DHCP callback run for `8239431610fbd69fc7303e990b4d453fe3e9e181`. Fix any concrete failing assertion or compile/test defect before taking the next source slice.

## 2026-12-31 — Align WAN DHCP teardown checker with interface-scoped argv2 lifecycle

- Parent `main` SHA: `f996e9a5e2066eddd1e0316485644c75fa3afa02`; resulting commit: THIS COMMIT.
- Exact-head WAN DHCP callback run `#52914124912` on `1e2c3b53159cb10fb2e1403b099afde901011695` passed USB modem WAN selection, WAN interface-name bounds, DHCP lease policy, and LAN DHCP callback metadata tests, then failed in `scripts/check_lan_dhcp_deconfig.py:892`. The failing checker still expected legacy name-only `signal_services_with_pidfiles()` / `kill_services_with_pidfiles()` calls.
- Production `stop_wan_locked()` correctly uses argv[2]-scoped WAN and IPTV PID-file operations, separated by the DHCP deconfig grace wait, and then stops ordinary WAN daemons separately. `stop_udhcpc_pidfile()` likewise scopes both RELEASE and termination to its validated `expected_ifname`. Replaced the stale assertions with those exact interface-scoped contracts and enforced their ordering.
- This is a checker-only repair; no DHCP or teardown production behavior changed. The prior run log proves the C regressions before the Python source contract passed. No local checkout or local compile was available. Exact-head WAN DHCP Actions for THIS COMMIT are pending and must validate the updated contract. No firmware build or hardware test is claimed.
- The intervening `f996e9a5e2066eddd1e0316485644c75fa3afa02` commit normalized PPP options checker whitespace; its exact-head PPP options workflow `#52914198597` passed, as did the other 10 runs returned for that SHA.
- Next: inspect this commit's exact-head WAN DHCP callback run; then implement argv[2] pairing between every Multi-WAN `ppp-wanN.pid` and its exact `/tmp/ppp/options.wanN` file, with shared PID identity regression coverage.

## 2026-12-31 — Normalize multiline PPP identity and rollback assertions

- Parent `main` SHA: `1e2c3b53159cb10fb2e1403b099afde901011695`; resulting commit: THIS COMMIT.
- PPP options-file run `#52913788256` on `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5` reached the production-caller source contract and failed at inline Python line 36. The assertion compared a single-line call string against C code whose argv[2] helper call is intentionally split across lines.
- Updated the checker to compact whitespace for both the readiness helper and rollback helper, then assert the full argv[2] argument order without depending on C formatting. The previous parent already corrected its function-boundary newline escaping.
- No production source changed. This is a test-contract correction, not a compiler regression; exact-head Actions for this commit remain to be checked.

## 2026-12-31 — Match LAN DHCP readiness source contract to multiline argv2 call

- Parent `main` SHA: `e7a1024c3aafe39299ca8b1bf7432f1421df4aa5`; resulting commit: THIS COMMIT.
- Exact-head WAN DHCP callback run #52913630733 on `a951698b505e12631c1d6dcb718919fc4d2f697b` compiled and passed the USB modem, interface-name, DHCP lease, LAN callback and WAN NVRAM policy regressions, then failed in `scripts/check_lan_dhcp_deconfig.py:466`. The assertion searched for `argv2(pidfile`, but `udhcpc_start_readiness.h` deliberately breaks the call after the opening parenthesis; the checker’s `compact()` joins whitespace with a single space, producing `argv2( pidfile`.
- Corrected that single stale source-contract assertion. Production `udhcpc_start_and_verify()` already calls `process_pidfile_read_identity_argv2(pidfile, "udhcpc", ifname, &identity)`, so the interface-scoped PID/start-time authorization and its fail-closed behavior remain unchanged. This is a checker-only repair; no product source changed.
- No local checkout/compilation was available. The fix is committed atomically with the log and handoff; exact-head WAN DHCP Actions for THIS COMMIT are pending and must validate the corrected checker. No firmware build or router test is claimed.
- Next: inspect the exact-head WAN DHCP run; then implement the separate Multi-WAN PPP readiness gap by binding every `/var/run/ppp-wanN.pid` identity to its matching `/tmp/ppp/options.wanN` argv[2], with regression coverage.

## 2026-12-31 — Make PPP startup checker function boundaries independent of escaped newlines

- Parent `main` SHA: `a951698b505e12631c1d6dcb718919fc4d2f697b`; resulting commit: THIS COMMIT.
- Corrected two boundary searches in the PPP options-file workflow's inline Python checker. The prior strings encoded a literal backslash+n rather than a newline, which would make the source checker raise `ValueError` when locating the next function. They now locate the unique following function names directly, without relying on newline escaping.
- Production code is unchanged. The exact-head PPP options workflow from `a951698b505e12631c1d6dcb718919fc4d2f697b` is still queued; this correction must be checked on its own SHA.

## 2026-12-31 — Scope detached single-WAN PPPD readiness and rollback to its options file

- Parent `main` SHA: `9764031a10898f8e4ec945ab6407931573db8073`; resulting commit: THIS COMMIT.
- Review found the direct single-WAN PPP start path launched `pppd file /tmp/ppp/options.wanN`, but its detached-child readiness and rollback only matched the process name `pppd` plus the PID-file path. A stale link PID file aliasing another WAN PPPD could therefore satisfy readiness or authorize stopping the wrong link.
- Added a synchronous stack context carrying both the WAN link PID-file path and exact options-file path. Startup readiness now uses `process_pidfile_read_identity_argv2(pidfile, "pppd", options_file, ...)`; failed-start rollback uses `kill_services_with_pidfiles_argv2(..., "pppd", options_file, ...)`. The public/other PPP launch APIs are unchanged. Multi-WAN startup continues through its existing complete PID-file-set workflow and is not changed in this slice.
- Extended the PPP options-file workflow source contract to require the matching `argv[2]` options path in readiness and rollback, and to ensure the direct launcher still invokes `pppd file <options>`.
- Exact-head PPP options/Process Actions are pending after publication. No local MIPS build, full firmware build or router test is claimed.
- Next: inspect exact-head PPP and Process Actions; then review the separate Multi-WAN PPP identity-set path for per-link options-file binding.

## 2026-12-31 — Align HTTPD security workflow WAN teardown checks with scoped DHCP authority

- Parent `main` SHA: `8e46b9eb4345380b88778168c0a5de1cc500f43c`; resulting commit: THIS COMMIT.
- HTTPD Authentication and Security Regression run `#52912166136` on `b2ad1de7621bc290034f8fc44fb1bf53406d5170` failed in its final bounded-service/WAN-stop checker: `ValueError: substring not found` in the inline Python script. Inspection found this job had a second independent copy of the old generic `signal_services_with_pidfiles()` and `kill_services_with_pidfiles()` assertions, although `stop_wan_locked()` now uses separate WAN and IPTV argv[2]-scoped calls.
- Updated both duplicated checker sections in `.github/workflows/httpd-security.yml` to require the WAN `man_ifname` and IPTV `viptv_ifname` RELEASE/stop calls, the grace wait, and the existing IPTV-lock/proxy/interface ordering. The workflow now explicitly rejects the old name-only selector calls.
- No production source changed. This addresses a stale source-contract failure rather than changing HTTPD authentication behavior. The exact-head HTTPD Action for this commit remains pending; no local compile or router test is claimed.

## 2026-12-31 — Normalize whitespace in WAN DHCP selector source-contract assertions

- Parent `main` SHA: `dcd945117627e7c6a1156b448136e12579f89039`; resulting commit: THIS COMMIT.
- Tightened the just-added Process lifecycle checker assertions to compare the multiline C argv[2] release/termination calls against the existing whitespace-compacted helper body. This is required because production deliberately formats the function arguments across lines; assertions now match syntax without depending on line wrapping.
- This is a checker-only follow-up to `dcd945117627e7c6a1156b448136e12579f89039`; exact-head Actions for the preceding SHA had not yet appeared in the run listing when inspected. The current commit's Actions must be checked separately.

## 2026-12-31 — Align DHCP lifecycle checkers with argv[2]-scoped PID identity

- Parent `main` SHA: `e4b9258a04d290c60a415019029712eca8a2d686`; resulting commit: THIS COMMIT.
- Reconciled three stale test contracts exposed by exact-SHA Actions after interface-bound DHCP identity changes:
  - `scripts/check_lan_dhcp_deconfig.py` now requires the detached-client readiness probe to match `ifname` through `process_pidfile_read_identity_argv2()`, rejecting the old name-only reader.
  - `scripts/check_process_lifecycle_integration.py` now requires WAN stop/release helpers to use the expected interface with argv[2]-scoped PID inventory, and requires public renew/release wrappers to use the checked-interface signal helper rather than `process_pidfile_signal()`.
  - `.github/workflows/wan-teardown-stability.yml` now verifies `stop_udhcpc_pidfile(path, expected_ifname)` uses scoped RELEASE, bounded grace wait and scoped no-force termination in that order.
- Causal failures: WAN DHCP callback run `#52911904878` asserted the pre-change name-only startup readiness probe; Process inventory run `#52911904902` asserted generic WAN pidfile signalling/termination; WAN teardown run `#52912166097` failed at the stale private stop-helper contract after its preceding DHCP policy and LAN IPv6 checks passed.
- This commit changes checker contracts only; production source is unchanged. Exact-head WAN DHCP, Process, WAN teardown and Workflow Guard Actions remain to be checked. No local cross-build or router validation is claimed.
- Next: inspect exact-SHA results, repair any distinct remaining workflow assertion, then continue reviewing non-DHCP lifecycle edges.

## 2026-12-31 — Restore complete repository tree after commit-tree construction error

- Parent `main` SHA: `89b4a508212dcc0ba0df93e752ed8116f651d29e`; intact source tree restored from parent `b2ad1de7621bc290034f8fc44fb1bf53406d5170`.
- The preceding checker-only commit accidentally supplied an undefined base-tree SHA because the flattened commit connector response was read as though it had the raw Git commit nesting. GitHub therefore accepted a root tree containing only the two intended changed files rather than the full repository.
- Rebuilt a complete tree from the intact `b2ad1de7621bc290034f8fc44fb1bf53406d5170` tree, carrying forward the checker and dev-log blobs from `89b4a508212dcc0ba0df93e752ed8116f651d29e`. The new commit is a child of `89b4a508212dcc0ba0df93e752ed8116f651d29e`, so history remains linear and all files from the prior tree are restored. No source files or branches were force-updated.
- Verification required: confirm root tree contains the repository's normal top-level entries and that the restored WAN route workflow files are readable; then inspect exact-SHA Actions.

## 2026-12-31 — Update WAN VLAN regression for private interface-bound IPTV rollback

- Beijing time: 2026-12-31 13:56 (UTC+8). Parent `main` SHA: `b2ad1de7621bc290034f8fc44fb1bf53406d5170`; resulting commit: THIS COMMIT.
- WAN route operation status run #52911904888 on `a0cd18f15ab454152818f43c4b908f37bd989776` passed 45 prior compile/policy/source checks, then `scripts/check_wan_vlan_setup.py` failed its dynamic IPTV cleanup source contract. The assertion still required the public no-argument `stop_udhcpc_viptv()` wrapper inside the rollback callback.
- Production intentionally keeps that exported ABI while the dynamic rollback callback calls the private `stop_udhcpc_viptv_on_interface(context->ifname)` helper, binding cleanup to the exact interface used for start. Updated the checker to assert that concrete helper call; the public wrapper remains separately preserved and checked by WAN teardown.
- No production source changed. The a0cd failure is a stale source contract, not a compiler or policy-test failure. The checker fix's exact-head WAN route Actions are pending until queried. No local compile or router test is claimed.
- Next: inspect exact-head WAN route, WAN teardown, WAN DHCP, and Workflow Guard Actions; fix any actual source failure before another interface-bound lifecycle slice.

## 2026-12-31 — Repair WAN teardown workflow's legacy DHCP selector assertions

- Beijing time: 2026-12-31 13:55 (UTC+8). Parent `main` SHA: `a0cd18f15ab454152818f43c4b908f37bd989776`; resulting commit: THIS COMMIT.
- Exact WAN interface teardown run #52911676640 on `07d348d55952ac9529309458b647c62dd26cac2b` failed inside the workflow's inline Python source-contract check (stdin line 92). The first failure was a stale search for generic `signal_services_with_pidfiles()`; its downstream stop-order assertion also expected the generic PID-file kill.
- Updated `.github/workflows/wan-teardown-stability.yml` to require separate WAN `man_ifname` and IPTV `viptv_ifname` argv[2]-scoped RELEASE/stop calls, the deconfig grace wait, and IPTV lifecycle-lock acquisition only after both scoped clients have been stopped. Its subsequent client-stop ordering gate now matches the scoped helper.
- The preceding PPPoE-MWAN reconciliation step passed. No production source changed in this checker repair. The exact-head run on `a0cd18f15ab454152818f43c4b908f37bd989776` was queued and is superseded by this commit; this commit's run must be inspected. No local build or router test is claimed.
- Next: verify the exact-SHA WAN teardown, WAN DHCP, Firewall and Process checks; repair any remaining stale test contract before continuing lifecycle review.

## 2026-12-31 — Scope WAN DHCP renew and release notifications by interface

- Beijing time: 2026-12-31 13:53 (UTC+8). Parent `main` SHA: `07d348d55952ac9529309458b647c62dd26cac2b`; resulting commit: THIS COMMIT.
- Caller inspection found `renew_udhcpc_wan()` and `release_udhcpc_wan()` still used name-only `process_pidfile_signal()`. The link-restored renewal call is reached only after checked WAN configuration reads, but the final PID-file signal itself did not verify that the target `udhcpc` had the configured WAN interface in argv[2].
- Added one internal WAN signal helper that resolves the checked `wanN_ifname`, validates it, then sends SIGUSR1/SIGUSR2 through `signal_services_with_pidfiles_argv2()`. Both public APIs preserve their signatures and now refuse unknown or foreign-interface PID-file targets; unsupported signal numbers are rejected.
- Extended `scripts/check_wan_ifname_bounds.py` to require scoped helper usage and reject legacy name-only signalling. Its existing WAN DHCP workflow path filter already includes this checker and `net_wan.c`. The lower-level argv[2] PID-file inventory regression is covered by the Process suite.
- Exact-head Firewall and WAN teardown Actions for `07d348d55952ac9529309458b647c62dd26cac2b` were queued at this checkpoint. This commit's WAN/Process/Firewall runs must be inspected after publication. No local compile or router test is claimed.
- Next: verify the exact-SHA WAN and Process regressions; then inspect any remaining PID-file-only service-control call sites that act on interface-bound processes.

## 2026-12-31 — Align IPTV lifecycle-lock checker with per-interface DHCP teardown

- Beijing time: 2026-12-31 13:52 (UTC+8). Parent `main` SHA: `04d56513d1b634d28f43af828f047fe5b96de960`; resulting commit: THIS COMMIT.
- Firewall Startup Stability run #52911389934 on `79e7f51909e58d798533f3bda73edb10f1862395` failed at `scripts/check_iptv_proxy_lifecycle_lock.py:338`: its WAN teardown assertion still searched for the old generic `signal_services_with_pidfiles()` and `kill_services_with_pidfiles()` calls, while production had been converted to separate argv[2]-scoped WAN and IPTV transactions. Earlier IPTV NVRAM and ZeroConf stop checks passed; later compile/regression steps were skipped after the checker exception.
- Updated the checker to require WAN argv[2]=`man_ifname` and IPTV argv[2]=`viptv_ifname` signal/stop transactions, deconfig grace wait, and acquisition of the IPTV proxy lock only after both client stops. It now rejects generic name-only signal/stop helpers.
- No production source changed in this repair. Exact-head Firewall, WAN and Process Actions on parent `04d56513d1b634d28f43af828f047fe5b96de960` were queued/pending; this commit's runs must be checked independently. No local test, cross-build or router test is claimed.
- Next: inspect exact-head Firewall and WAN teardown checks; fix any new causal failure, then review remaining path-based DHCP renew/release selectors.

## 2026-12-31 — Preserve the legacy IPTV stop API while enforcing interface-scoped authority

- Beijing time: 2026-12-31 14:0x (UTC+8). Parent `main` SHA: `79e7f51909e58d798533f3bda73edb10f1862395`; resulting commit: THIS COMMIT.
- Kept the existing exported `stop_udhcpc_viptv(void)` ABI intact instead of changing its signature. The public wrapper now obtains and validates the checked/published `viptv_ifname`; the rollback callback uses a private interface-explicit helper with the exact interface it launched.
- Updated the WAN workflow's source contract for the private helper and preserved public wrapper. The underlying interface-scoped PID-file selector and per-interface WAN teardown from parent `79e7f51909e58d798533f3bda73edb10f1862395` remain unchanged.
- Exact-head WAN DHCP and Process Actions are PENDING until queried. No local compile or firmware/router test is claimed.
- Next: verify the WAN/Process CI for the scoped teardown and then review remaining path-based DHCP renew/release entry points.

## 2026-12-31 — Bind WAN and IPTV DHCP teardown to their published interfaces

- Beijing time: 2026-12-31 14:0x (UTC+8). Parent `main` SHA: `106a65029b163b893d9cd4eeeefbac0193aa1746`; resulting commit: THIS COMMIT.
- Caller review found the main `stop_wan_locked()` path still passed the WAN and IPTV PID files as one name-only `udhcpc` set. If one stale PID-file path referred to a live client on the other interface, the generic process-name selector could release and terminate the wrong DHCP client.
- Changed WAN and IPTV RELEASE/stop operations to separate `signal_services_with_pidfiles_argv2()` and `kill_services_with_pidfiles_argv2()` transactions, bound respectively to the exact configured WAN interface and the checked/published `viptv_ifname`. Empty/unconfigured interface identities are not used as stop authority; a foreign-interface process is left untouched. The checked IPTV identity is read before teardown side effects.
- Also made the single-PID-file stop helper interface-scoped, pass the producer interface from the IPTV rollback context, and resolve WAN unit stop identity through the checked `wanN_ifname` setting. Updated the WAN DHCP workflow's source-contract ordering and selector assertions. Existing Process PID-file regression verifies that a PID-file alias to a live foreign-interface process is ABSENT for the expected interface.
- Exact-head Process and product Actions for `106a65029b163b893d9cd4eeeefbac0193aa1746` are still running at this checkpoint; this commit's Actions are pending. No local compile, firmware build or router L4 is claimed.
- Next: inspect exact-head WAN DHCP/Process Actions for the per-interface teardown; then continue the next unfinished network lifecycle slice.

## 2026-12-31 — Scope detached LAN DHCP startup readiness to its interface

- Beijing time: 2026-12-31 13:5x (UTC+8). Parent `main` SHA: `565aab1727da81253fe65409bcdc2aff49c5a7ab`; resulting commit: THIS COMMIT.
- Caller review found that `start_udhcpc_lan()` supplies the correct interface in argv[2], but shared `udhcpc_start_and_verify()` validated only the PID file and process name. A stale LAN PID file that still names a live WAN `udhcpc` could therefore satisfy startup readiness even when the new LAN child failed to publish its own identity.
- Changed the post-launch readiness probe to `process_pidfile_read_identity_argv2(pidfile, "udhcpc", ifname, &identity)`; foreign-interface clients no longer qualify as the requested LAN child. UNKNOWN/EAGAIN remains retryable under the existing bounded policy; other uncertainty remains fail-closed.
- Updated the Process lifecycle workflow's source contract to require the interface-scoped call and reject the name-only reader. The adjacent Process PID-file regression covers a stale LAN PID-file path containing the exact live WAN PID/start-time record and requires br0 lookup to return ABSENT after two scans.
- Earlier regression commit `565aab1727da81253fe65409bcdc2aff49c5a7ab` is currently running Process Actions #52910704471 and umbrella #52910704502. This commit's exact-head Actions are pending until queried. No local compile, firmware build or router L4 is claimed.
- Next: inspect exact-head Process/umbrella Actions for this scoped-start change, then continue a distinct P1 network/service lifecycle defect.

## 2026-12-31 — Cover stale LAN PID-file aliases to live WAN udhcpc instances

- Beijing time: 2026-12-31 13:46 (UTC+8). Parent `main` SHA: `6a83c2d70d617d843acc5b206e385cb70054c1cf`; resulting commit: THIS COMMIT.
- Extended `test_process_pidfile_argv2_scopes_interface_identity()` with the authority-path collision case: the LAN PID-file path contains the exact PID/start-time generation of a live `udhcpc -i eth3`, but a `br0` lookup must still return ABSENT with cleared errno after the complete two-snapshot recheck. This guards against accidentally treating a foreign-interface process as LAN ownership.
- Existing adjacent cases continue to require ABSENT for a foreign-interface process with no PID file, UNKNOWN/EAGAIN for an orphaned `br0` process, and RUNNING only for a matching published `br0` PID/start-time identity.
- The test is part of `.github/workflows/process-lifecycle-regression.yml`; exact-head Process Actions are PENDING until queried. No production source changed and no local compile is claimed.
- Prior validation: exact Detect Internet run #52910365086 PASS on `6a83c2d70d617d843acc5b206e385cb70054c1cf`; Process integration run #52910279070 PASS on checker descendant `a83161f38e0f6399df4084af34f50fec35e64be7`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Next: inspect exact-head Process run for the new foreign-interface PID-file regression, then continue a distinct P1 caller-backed lifecycle or network-state defect.

## 2026-12-31 — Align detect-internet LAN DHCP teardown contract with interface-scoped PID identity

- Beijing time: 2026-12-31 13:42 (UTC+8). Parent `main` SHA: `a83161f38e0f6399df4084af34f50fec35e64be7`; resulting commit: THIS COMMIT.
- The exact-head Detect Internet Signal run #52909767989 on the LAN argv[2] lifecycle change failed in its embedded source-contract check: it still required the former unscoped `process_pidfile_signal()`, ENOENT/ESRCH exception branch and name-only stop helper. The production `stop_udhcpc_lan()` had already moved to `signal_services_with_pidfiles_argv2()` / `kill_services_with_pidfiles_argv2()` and `IFNAME_BR`.
- Updated only the inline checker in `.github/workflows/detect-internet-signal-stability.yml` to assert br0-scoped signal and stop, fail-closed identity error/errno restoration, mandatory grace wait, and ordering; explicitly reject the legacy name-only calls. No production source changed.
- The LAN deconfig checker and Process integration checker have already been aligned in preceding commits `77c01bbd6af41e86500677b0139829fa11165096` and `a83161f38e0f6399df4084af34f50fec35e64be7`. Their exact-head WAN DHCP and Process workflows are tracked separately; the latter was IN_PROGRESS at this checkpoint. This commit's exact-head Actions are PENDING until queried.
- No local checkout, full local test execution, MIPS firmware/TRX build or router L4 is claimed. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Next: inspect exact-head Detect Internet and Process Actions; fix the first causal failure, then continue the next unfinished P1 source item.

## 2026-12-31 — Restore the required verification-boundary heading in the handoff

- Beijing time: 2026-12-31 13:22 (UTC+8). Parent `main` SHA: `f3ee337e1502fb63a28e77a7e0d37ddc481eb4de`; result: THIS COMMIT.
- AI handoff documentation run #52907283021 on `f3ee337e1502fb63a28e77a7e0d37ddc481eb4de` failed because the refreshed handoff changed the heading to `## Historical verification boundary`, while the validator requires the canonical `## Verification boundary` section.
- Restored the required heading and kept the source SHA explicitly labelled historical/not-current. Updated the checkpoint with exact same-SHA run states; no production source or test code changed.
- Exact-head AI documentation and Process lifecycle checks for THIS COMMIT are PENDING until inspected. The focused Process source-order regression on the previous checker commit passed; its Actions run was still in progress. No MIPS L3 or router L4 claim.
- Next: inspect the new exact-SHA Process and AI handoff runs; fix the first actual failure without repeating repository bootstrap.

## 2026-12-31 — Scope the firewall status aggregate assertion to the normal router path

- Beijing time: 2026-12-31 13:12 (UTC+8). Parent `main` SHA: `b78114860762d295647b4db873fb4e0563d6a992`; resulting commit: THIS COMMIT.
- Exact Process inventory/lifecycle run #52905250336 on `88bd38ad8c33ec6899a3a471870412117d623ca5` failed only in the final integration checker. The unscoped first-match lookup found the AP/unknown-mode containment aggregate before the normal router path’s UPnP refresh.
- Changed `scripts/check_process_lifecycle_integration.py` to locate the normal-path aggregate starting at the already-identified `update_upnp_locked(1)` refresh offset. This retains the strict lock → process inventory → preflight → firewall restore → UPnP refresh → status aggregation → unlock ordering. No production C changed.
- Targeted source-relative ordering regression against live `services_ex.c`: PASS; it reproduces the earlier AP-mode aggregate and verifies the scoped lookup selects the later router aggregate. Full Python integration script was NOT RUN locally (no repository checkout).
- Exact-head Actions for THIS COMMIT: PENDING until queried after publication. MIPS L3 and router L4 are NOT VERIFIED.
- Next: inspect the exact-SHA Process inventory/lifecycle run; repair its first causal failure if any, then continue the P1 queue.

## 2026-12-30 — VPN authorization, IPTV launch gates, DHCP and process-inventory follow-up

- Updated the process-inventory static integration checker after the VPN runtime authorization changes. The checker now requires revoke and regrant status propagation, the regrant fail-closed condition, and first-error/errno selection instead of the superseded firewall/UPnP-only aggregate.
- Main commit: `88bd38ad8c33ec6899a3a471870412117d623ca5` (`test(rc): align process inventory firewall checker with VPN gate`), parent `6d0d844fa401aa2504aba390b5c3845b5f37155b`.
- The exact Actions statuses at this handoff are recorded in `SESSION_HANDOFF.md`; any non-completed run remains PENDING.
- The source fixes covered in the preceding session entries include VPN runtime/boot authorization error propagation, immediate IPTV protected-listener revalidation before daemon exec, safe and size-bounded udhcp lease-file reads, DHCPv6 retry floors and message identity validation, and PPPoE MWAN lock-owner regression coverage.
- Next: recheck Process Inventory #52905250336 on the exact main SHA, fix any remaining failure from its job log, then proceed to the next unfinished P1 task without repeating bootstrap.

## 2026-12-30 — Make PPPoE-MWAN live-lock regression independent of the test shell

- Parent main SHA: `486678f650b6d97de7428f6bab22e7d727471b9b`; source/test follow-up commit: THIS COMMIT.
- Run #52900667510 passed syntax checks and the dead-owner/PID-reuse cases, then reported `reconciler stole matching live-owner lock`. The original test used the regression script's own shell PID as the lock owner; the CI environment did not provide a stable independent owner fixture.
- Replaced that fixture with a dedicated `/bin/sleep 60` process. The regression records that process's PID/start time, requires the detector to preserve the exact owner record while it remains alive, confirms the bounded wait timeout, then kills/reaps the helper. EXIT cleanup also reaps it on assertion failure or signal.
- No local test result is claimed. The next exact-SHA PPPoE workflow will determine if an additional production fix is required.
- Exact-SHA checker failures from the same previous head are separately tracked: stale `dst_conf` assertion in `check_udpxy_startup.py`; stale IPTV per-variant marker contract in `check_iptv_nvram_status.py`.

## 2026-12-30 — Reclaim stale PPPoE-MWAN detector locks

- Parent `main` SHA: `d2e6a4b3f8de08247977def7d00c13fc2ace3d42`; resulting source/test checkpoint: THIS COMMIT.
- Concrete defect: `detect.sh` used an empty atomic `/tmp/lock` file and a 30-second wait timeout but no owner identity or stale-lock recovery. After SIGKILL, the file remained and later PPPoE-MWAN reconciliations kept timing out.
- Added an owner-tagged PID/start-time record, stale detection for exited/zombie owners and PID reuse, serialized/rechecked reclamation via an adjacent recovery directory, and owner validation before exit cleanup. Foreign/legacy records and matching live owners are not stolen.
- Added regression cases for exited-owner recovery, PID-reuse recovery, matching live-owner preservation, and legacy/unverifiable-lock preservation. Existing `.github/workflows/pppoe-mwan-lifecycle.yml` already runs detector regression and `bash -n`.
- Upgrade limitation: pre-existing empty lock files cannot be safely attributed and remain fail-closed; a stale empty file left by an older version may need one-time manual removal. No local test or router result is claimed.
- Exact-SHA Actions are pending until publication. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-31 — Verify DHCPv6 poison survives RUNNING and UNKNOWN start preflight

- Beijing time: 2026-12-31 session checkpoint. Parent main SHA: `1ac9344d4913f6014eb978cfed8efae294014734`; resulting test/checker SHA: THIS COMMIT.
- Extended `test_poison_marker_survives_owner_process_exit_and_owner_recovery`: after a forked one-shot owner exits with the persistent marker set, a later owner confirms both RUNNING (`EBUSY`) and UNKNOWN (`EACCES`) DHCPv6 start-presence decisions leave the marker set before generation recovery.
- Strengthened `scripts/check_dhcp6c_start_presence.py` to require the RUNNING/UNKNOWN preflight failure branch to unlock and return before generation advancement, forbid generation advancement inside that failure branch, and verify that lock-file mode normalization occurs only after lock ownership while preserving the marker bit.
- Production C is unchanged. The previous DHCPv6 poison implementation exact-source WAN DHCP callback run #52896804446 passed. This new test/checker commit's GNU89/ASan/UBSan run and AI docs contract are pending; no local C build or hardware L4 is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and was not modified.

## 2026-12-31 — Restore full development log history and pin DHCPv6 correction SHA

- Beijing time: 2026-12-31 session checkpoint. Parent main SHA: `7750858428cc39f1d55747ac95b1e46642b77a08`; this documentation-only result is THIS COMMIT.
- Restored the complete historical `dev_log.md` from the parent of the source-checker correction and retained the newest-first records. The previous correction commit had unintentionally replaced the historical log body with only its new entry; this commit restores that history rather than archiving or deleting it.
- Resolved the persistent-poison source commit to `7750858428cc39f1d55747ac95b1e46642b77a08`. Its exact-source WAN DHCP callback workflow #52896804446 was IN_PROGRESS at handoff refresh (job #163761804010). AI handoff docs workflow #52896804439 was also IN_PROGRESS.
- The failed precursor `10bdc22c891b959a23cf973a209da65a2a39f7a0` and its stale checker failure remain documented. Correction commit `7750858428cc39f1d55747ac95b1e46642b77a08` removes the duplicate declaration and extends the checker for the two marker-gate exits.
- No production source changed in this restoration commit. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged.

## 2026-12-31 — Persist DHCPv6 callback poison across short-lived rc applet exit

- Beijing time: 2026-12-31 session checkpoint. Parent main SHA: `981b61f04f8035432ea4f37ee2d3da1a3f1ab75a`; resulting code SHA: `10bdc22c891b959a23cf973a209da65a2a39f7a0`.
- Concrete defect: generation-write and fallback-unlink failure retained the sidecar lock only in process-local state. PPP IPv6-up/down callbacks execute through short-lived rc applets; applet exit releases the fcntl lock and destroys its poison flag, but the old generation record can remain. A later DHCPv6 callback could then acquire the lock and pass the stale generation check.
- Added persistent poison read/write helpers using the stable lock inode's `S_ISUID` bit, with regular-file/owner/link validation, `fchmod`, `fsync` and verification. Moved lock-file permission normalization under the fcntl lock and preserved the marker bit, preventing a waiter from clearing poison before it owns the lock.
- The DHCPv6 generation-advance wrapper now writes the marker before a poisoned owner can exit, clears it only after a fresh generation is published or the old token is removed, and retains/retries the lock if marker persistence fails. `dhcp6c_main()` checks the persistent marker after lock acquisition and before generation validation or lease side effects.
- Added `test_poison_marker_survives_owner_process_exit_and_owner_recovery`: a forked one-shot owner exits without unlocking; another process reacquires the lock and still observes poison; a later owner advances the generation, clears poison, and verifies the old generation is rejected. Extended `.github/workflows/wan-dhcp-callback-stability.yml` source-contract assertions.
- Validation: exact source run #52896546298 failed in a stale source-contract count (4 expected unlock errno paths versus 5 after adding the poison-read failure path); the duplicate local declaration was found and removed in correction commit `7750858428cc39f1d55747ac95b1e46642b77a08`. No local compilation or physical-router result is claimed.
- Parent SHA `981b61f04f8035432ea4f37ee2d3da1a3f1ab75a` AI handoff documentation contract #52895452729 PASS. Prior source SHA `7dca3a6df241cad5e7d86f29c060399325771268` passed its IPv6, WAN route, WAN DHCP, process/security and XY-C1/DBDC firmware runs. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged.
- Next: poll the exact new SHA, fix any failing static contract/host regression, then inspect DHCPv6 start preflight recovery while poison is present.

## 2026-12-31 — Correct exact cross-session handoff heading required by validator

- Beijing time: 2026-12-31 11:31 (UTC+8). Parent main SHA: `b691313ccec87e3b4d46ce949456d23495faebcd`; resulting SHA: THIS COMMIT.
- The exact-head AI handoff contract run #52895198373 failed at the handoff execution-rule assertion: expected heading `# Cross-session execution mandate`; the prior heading said “Session Handoff — execution rules”. The previous mandatory checkpoint assertions now pass far enough for this next heading to be reported.
- Replaced the heading with the exact validator-required heading, retaining the existing atomic-commit and before-context-exhaustion rules. No production code changed.
- Poll the new exact-SHA handoff contract run. Backup remains read-only.

## 2026-12-31 — Repair mandatory end-of-session handoff checkpoint contract

- Beijing time: 2026-12-31 11:23 (UTC+8). Parent main SHA: `a0b07eeac08bbbddcacce3e17101d18ee72235cb`; resulting documentation SHA: THIS COMMIT.
- The exact-head AI handoff documentation workflow #52894939022 failed because the current handoff did not require the mandatory end-of-session accuracy checkpoint. Its validator reported: `current handoff does not require an end-of-session accuracy checkpoint`. No source/build tests failed in this run.
- Updated `SESSION_HANDOFF.md` to include the required current-state, verification-boundary, active-task, next-GPT action and mandatory checkpoint contract. Included the exact statement that the checkpoint is mandatory while an edit is conditional, and retained the no-op anti-churn rule.
- This is a validator-driven documentation correction; no production source changed. The new exact-SHA AI handoff contract run must be polled before this checkpoint can be marked PASS. Backup remains read-only.

## 2026-12-31 — Always tear down the authenticated PPP IPv6 session

- Beijing time: 2026-12-31 11:19 (UTC+8). Parent main SHA: `63a61e7b219388347d1270eec4ec7f5d7c9bbf6e`; resulting source SHA: `7dca3a6df241cad5e7d86f29c060399325771268`.
- Defect: `ipv6down_main()` returned early when mutable `ip6_wan_if` no longer selected PPP, although the callback's authenticated PPP generation still owned the previous link. The old `ifname6` runtime state could therefore escape teardown after a configuration change.
- Removed the selector gate only from IPv6-down; the callback-generation lock remains first, and `wan6_down()` resolves the persisted interface identity. IPv6-up retains the checked selector gate. Changed `trunk/user/rc/src/net_ppp.c` and `scripts/check_ipv6_service_type_status.py`.
- Both files were committed in one complete Git tree. Exact-SHA IPv6 service #52893983153, WAN route #52893983131, WAN DHCP callback #52893983266, Process inventory #52893983189/#52893983441, NVRAM #52893983093, VPN lifecycle #52893983235, PPP options #52893983473/#52893983167, HTTPD #52893983141 and AP/router #52893983245 completed PASS. Exact SHA XY-C1 #52893983151 and DBDC #52893983182 were still in progress at last poll. No direct local host compile or physical-router L4 is claimed.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remained unchanged. Next: poll the two exact-source firmware runs, then audit DHCPv6 callback retained/poisoned lock recovery.

## 2026-12-31 — Refresh handoff after PPP IPv6 teardown checkpoint (THIS COMMIT)

- Beijing time: 2026-12-31 11:19 (UTC+8). Parent main SHA: `7dca3a6df241cad5e7d86f29c060399325771268`; this documentation commit records the new continuation checkpoint.
- Updated `SESSION_HANDOFF.md` with the PPP IPv6-down defect/fix, exact-source host Actions PASS list, pending XY-C1/DBDC firmware boundaries, and the precise next DHCPv6 callback-lock recovery task. No production source changed in this documentation commit.
- The resulting SHA is intentionally recorded as THIS COMMIT; resolve it during the next recovery. Its AI handoff contract workflow must be checked on that exact SHA. No test, build or artifact result is claimed for this documentation-only commit.
- Frozen backup remains unchanged.

## 2026-12-31 — Update boot checker for errno-safe switch preflight

- Parent main SHA: `3cfe806ca44d4d9cccb2b60938147623c34c6c3d`. Process inventory/lifecycle run #52887553811 failed in `scripts/check_dev_init_boot.py`, not in the process inventory runtime tests. The source-contract checker still required `int status = rtl8367_node_status();` and the equivalent MediaTek declaration, while the committed P1 preflight fix now deliberately declares first, clears errno immediately before the call, and restores the normalized failure errno after logging.
- Replaced the stale initializer-shape assertions with source checks for declaration-before-statement GNU89 order, isolated errno reset, one probe call, and failure-path errno restoration. Production source is unchanged.
- No local execution of this checker is claimed in this remote GitHub-only workspace. Exact-head Process lifecycle Actions must rerun this source contract; previous SHA `66323cf546e76e009eda2b2d44d7d833783f6393` remains FAIL until a new passing exact-head run completes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Retry networkmap refresh after any target disappears

- Parent main SHA: `66323cf546e76e009eda2b2d44d7d833783f6393`. `networkmap_signal_snapshot()` previously returned success when one captured daemon returned `ESRCH` (or disappeared during second validation) as long as another captured daemon accepted SIGUSR1. The caller only performs its bounded full-inventory rescan on `ESRCH`, so a replacement generation could be omitted from an otherwise successful refresh.
- Any disappearance in the captured group now invalidates that snapshot and returns `ESRCH`, even when other targets were already signalled. The existing caller then rescans the complete inventory on its bounded retry path. Added regressions for both syscall-level ESRCH and disappearance between validation and signal, and tightened the source contract.
- Tests execute through the networkmap signal workflow. No local compile, firmware/TRX, or hardware validation is claimed. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Revalidate complete service inventory after ESRCH notifications

- Parent main SHA: `65e0b657f6be1802c574e4833dac372f8581b28d`. A failed identity-bound signal with `ESRCH` previously treated an absent captured PID/start-time identity as proof that the service selector was absent. For process-name targets that validation checks only the captured PID; it does not detect a replacement daemon already running under the same name. Notification callers could therefore report success while silently missing the replacement generation.
- Added a fresh, selector-aware inventory check before accepting ESRCH as benign. Any identity outside the original target snapshot now returns `SERVICE_LIFECYCLE_CHANGED/EAGAIN`; an unknown or malformed inventory remains fail-closed; only a complete inventory with no replacement can confirm absence. PID-file targets retain their authoritative PID-file read path.
- Added a deterministic notification regression that injects `kill(...)=ESRCH` while a replacement generation is present, plus a CI source contract requiring the full rescan. The GNU89/ASan/UBSan service-lifecycle workflow is the exact-head execution path.
- No local compilation or firmware/TRX/hardware validation is claimed. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Match errno-reset contracts to assignment-call boundaries

- Parent main SHA: `9088ce3b1a75516a721eb4f994df59a7dd35ba42`. Production errno resets are correctly positioned immediately before the operations, but the source contract incorrectly expected the call token to follow the reset without its required assignment lvalue. Updated assertions to allow only the appropriate assignment token between reset and operation; the block-local declarations remain before the reset for GNU89 compatibility.
- The concurrent USB-modem/WAN reset errno fix at `9088ce3b1a75516a721eb4f994df59a7dd35ba42` is preserved. This checker-only correction triggers new exact-head CI. No compiler PASS or firmware/TRX/hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve errno at USB-modem and WAN-reset boot gates

- Parent main SHA: `b583739d8ede2b4539b1b89b252f183bf6047fbc`. The mandatory USB-modem selection writer returns a positive errno-style status and publishes it through errno; the WAN reset helper stores its positive failure status and exposes it through `get_wan_vars_reset_status()`. The surrounding boot diagnostics logged these failures and returned without restoring errno, so the PID 1 normalizer could receive a logger-generated errno instead of the original NVRAM cause.
- Both gates now restore errno from their authoritative status after logging. Extended the process-lifecycle source contract to verify diagnostic → restore → return ordering for both failures. The existing WAN NVRAM policy regression remains active in the same workflow.
- No local compiler or firmware/TRX/hardware validation is claimed. Exact-head Actions will be checked after the atomic commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Keep isolated errno resets GNU89 declaration-safe

- Parent main SHA: `5985d0d9e18a11f1771e8cb5b87ff16429c77b13`. Follow-up review found that the errno-reset lines for the defaults commit and wireless configuration calls preceded their block-local declarations. Moved the declarations to the top of each GNU89 block and left `errno = 0` directly before the operation assignment, avoiding mixed declaration/statement ordering while preserving the isolated errno snapshot.
- The source-contract reset-order checks are unchanged and still require immediate adjacency to each call. This is a source compatibility correction; no compiler PASS is claimed until Actions run.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Isolate errno before mandatory router setup operations

- Parent main SHA: `462a8677007f8bc5cec436b2835a36f1149456d1` (retaining the intervening WAN0 boot errno fix at `462a8677007f8bc5cec436b2835a36f1149456d1`). Added clean errno boundaries before legacy migration, factory EEPROM publication, NVRAM defaults commit, both wireless configuration writers, and checked router-mode NVRAM publication. Without clearing errno, a successful earlier stage could leave a stale positive value that gets mistaken for a later raw `-1` failure's cause.
- Extended the process-lifecycle source contract to require each reset to be immediately adjacent to its operation call. These resets do not change success/failure decisions; they isolate each operation's errno side channel.
- Prior exact-head `1d5b810e2e22bcd981eeb00e97a025c8a56188e1` had 12 push checks queued at last inspection. This rebased commit's exact-head Actions are pending. No local compiler, firmware/TRX build, or hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve WAN0 boot setup errno across diagnostics

- Parent main SHA: `1d5b810e2e22bcd981eeb00e97a025c8a56188e1`. The checked WAN0 default-copy helper and runtime-value setters return positive errno-style statuses, but both failure paths logged and returned without restoring that status to errno. The PID 1 startup gate prefers a positive errno side channel over the returned status, so diagnostic logging could replace the actual NVRAM failure cause.
- Both paths now restore errno from the authoritative positive status after logging. The process-lifecycle source contract verifies log → errno restore → return ordering for the default-copy gate and runtime-value callback; the existing WAN0 NVRAM regression continues to cover first-failure behavior and is wired into that workflow.
- No local compiler or firmware/TRX/hardware validation is claimed. Exact-head Actions will be checked after the atomic commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Fix switch-node assertion snapshot range

- Parent main SHA: `f01d8689c77613bead87149ea5f310e0fbb5d65e`. The new device-node source contract searched for the pre-call `errno = 0` reset only in text after the function call. Corrected the test range to begin at the nearest reset preceding each probe and include the call, diagnostic, and restore. Production code is unchanged.
- The production fix is `f01d8689c77613bead87149ea5f310e0fbb5d65e`; its Actions were queued at last inspection. No PASS is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve errno across switch device-node preflight diagnostics

- Parent main SHA: `fcf5f63fc3173f94fad49e966cce2e7044cda401`. The first two mandatory `init_router()` probes (`rtl8367_node_status()` and `mtk_esw_node_status()`) returned fatal on an unavailable/unsafe device node but their diagnostics could overwrite the original errno. Both probes now start with a clean errno snapshot, normalize positive errno / negative errno / raw `-1` conventions, and restore the captured cause after logging before returning fatal.
- Added source-contract assertions for the isolated snapshots, status normalization, and restore ordering. No runtime policy or hardware access behavior changes.
- Prior exact-head `fcf5f63fc3173f94fad49e966cce2e7044cda401` had the process-lifecycle checker and eleven other check runs queued at last inspection. This commit's exact-head Actions are pending. No local compiler, firmware/TRX artifact, or router hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Fix EEPROM gate source assertion condition token

- Parent main SHA: `9c227b1b84842f6e5583e9b5d15fe4bcd3195984`. Manual verification of the new mandatory-gate contract found the EEPROM assertion omitted the closing parenthesis emitted by whitespace compaction for `if (eeprom_params_status != 0)`. Corrected the expected token; the production code is unchanged.
- Exact-head Actions for `9c227b1b84842f6e5583e9b5d15fe4bcd3195984` were queued at last inspection, so this correction precedes the process-lifecycle run where possible. No PASS is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve errno at remaining mandatory router configuration gates

- Parent main SHA: `968ec1ceb2eb1619e669b478e29644f589fffea8`. Continued tracing mandatory `init_router()` setup gates after the NVRAM migration/default paths. Factory EEPROM publication, the 2.4/5 GHz generated wireless configuration, and the defaults commit each returned failure directly after a diagnostic; these results can be positive errno or negative errno-style/raw syscall failures, and the outer log could discard the concrete cause.
- Each gate now snapshots a normalized cause with `rc_service_start_status_errno()`, logs the fatal stage, restores errno, and returns `INIT_ROUTER_RESULT_FATAL`. Wireless config calls are evaluated once and their existing negative-result fatal semantics are unchanged. Added source-contract checks for all four gates (EEPROM, both radios, and commit).
- Prior exact-head `968ec1ceb2eb1619e669b478e29644f589fffea8` had 12 checker/docs runs queued; this commit's exact-head Actions are pending. No local compilation, firmware/TRX build, or router hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Correct legacy migration source-contract block boundary

- Parent main SHA: `b39dbef6012759ef6181863169860417618d02c5`. Manual compact-source verification caught an assertion boundary typo in the newly added legacy migration contract: the failure errno restore is followed by the closing brace of the local scope before the helper returns. Updated the expected sequence to include that brace. Production code is unchanged.
- Exact production commit `b39dbef6012759ef6181863169860417618d02c5` has its process-inventory run pending; this correction will trigger a fresh exact-head run. No PASS is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve errno through legacy NVRAM migration cleanup and boot gate

- Parent main SHA: `1b7ebdb11242517849cd67d05ede0b18d3a6bf0d`. The legacy migration policy returns either a positive errno status or a negative `-errno`/raw `-1` result. `nvram_convert_old_params()` logged each obsolete-key cleanup failure and then logged the aggregate failure, and `init_router()` logged again before returning fatal; those diagnostics could replace the original cause. The cleanup loop now snapshots the first failed key's normalized errno, restores it after each diagnostic, and retains it with the first status. The helper and boot gate also restore errno after their own diagnostics.
- Added integration assertions for cleanup ordering, first-failure errno retention, helper logging, and the fatal boot gate. Existing legacy migration policy regression covers source-key retention and status conventions.
- Prior exact-head `1b7ebdb11242517849cd67d05ede0b18d3a6bf0d` Actions were queued when last checked; this commit's Actions are pending. No local compiler run, firmware/TRX build, or hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve NVRAM defaults failure errno at init_router boundary

- Parent main SHA: `3eefda36cc8f93b01a193d48151540e35f85254d`. P1 startup propagation review found that `nvram_restore_defaults()` carefully restores the primary errno after its own failure diagnostics, but `init_router()` immediately emits a second diagnostic and returns `INIT_ROUTER_RESULT_FATAL` without preserving it. This outer `logmessage()` could overwrite the exact backend failure before PID 1 observes the fatal initialization result.
- `init_router()` now snapshots the positive errno (falling back to EIO) before its diagnostic and restores it before returning fatal. Added a source-contract ordering check to the existing process-lifecycle checker. Internal default-reset policy behavior is unchanged.
- The previous exact-head checker correction is `3eefda36cc8f93b01a193d48151540e35f85254d`; its push workflows were queued at last inspection. This commit's exact-head Actions are pending. No local compiler run, firmware/TRX build, or hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Align source-contract strings with whitespace compaction

- Parent main SHA: `8b9ff67ebd235e64ab4ed3365fb4475510efe5d0` (the concurrent LAN restart stop-errno commit `8b9ff67ebd235e64ab4ed3365fb4475510efe5d0` is retained). The source contract compacts C bodies with `''.join(body.split())`, which also removes spaces from string literals. Corrected only the expected router-mode and SSID diagnostic tokens to use the same normalization.
- Production errno-preservation changes remain in `81bb5b288d14b224a3bdbcc45c3c42d4b5ee5943`; the process-lifecycle Actions for exact heads are still being checked. No PASS is claimed for the new assertions until the corrected checker runs in Actions.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve errno on all logged early exits in router NVRAM setup

- Parent main SHA: `b430038471e890d977af4d282dfa49387178b669`. Continued the P1 startup-result review through `nvram_convert_misc_values()`. In addition to the WLAN setter case fixed in the parent, the checked router-mode read, router-mode publication, and both SSID `char_to_ascii()` failure branches logged before returning without restoring their primary errno. The read helper returns a positive normalized status; the publication callback can return `-1/errno`; SSID conversion saves errno into a positive status before logging.
- These four failure paths now restore their exact normalized failure errno after diagnostics. The process-lifecycle checker asserts all branches, including normalization of the router-mode publication callback result. Runtime boot remains fail-closed; this change corrects the propagated errno cause.
- Exact-head Actions for the preceding commit `b430038471e890d977af4d282dfa49387178b669` had 64 push runs queued; three sampled runs have since completed PASS, while others were still running. This commit's Actions are pending. No local compiler run, firmware build, TRX artifact, or router hardware validation is claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-30 — Preserve checked WLAN NVRAM setter errno across diagnostics

- Parent main SHA: `390bc4a9991655928c24d9a9cbf843c515f7764f`. P1 startup-result propagation review found an errno side-channel mismatch in the checked WLAN NVRAM setter wrappers: the shared write helper returns a positive errno-style status and sets `errno`, but each RC wrapper logged the failure without restoring `errno`. Since `logmessage()` may overwrite it, `init_router()` could receive the correct fatal status but a misleading errno.
- Both string and integer setter wrappers now restore `errno` from their already-normalized positive status after logging and before returning. Added source-contract checks for both wrappers to `scripts/check_process_lifecycle_integration.py`; the existing shared WLAN write-policy executable already covers backend errno preservation.
- This slice changes only `trunk/user/rc/src/rc.c`, the process-lifecycle integration checker, and this log. No local GNU89 test, firmware build, TRX artifact, or router hardware test is claimed; exact-head Actions validation is pending after commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged.

## 2026-12-31 — Repair handoff section contract and complete PPPoL2TP channel audit

- Parent main SHA: `dbb1de9689c38cc3ef9dfb9e738bcefbb046c7cf`. Exact AI handoff docs run #52876664917 failed because the prior handoff replacement omitted the required `## Active task` heading. Restored the required section and corrected the checkpoint's live-main SHA; this commit changes only `SESSION_HANDOFF.md` and `dev_log.md`.
- PPPoL2TP audit: xl2tpd kernel mode creates/connects the AF_PPPOX socket with the active L2TP tunnel/session IDs before passing the FD to `pppol2tp.so`; its userspace fallback uses a PTY. A second device assignment is rejected. The openl2tp callback plugin consumes tunnel/session IDs for events, but Padavan's package recipe copies only `pppol2tp.so`, not `openl2tp.so`; no shipped callback consumer makes those config IDs a demonstrated custom-text override. Existing policy reserves plugin loading, `pppol2tp_ifname`, and LNS mode. No speculative ID deny rule added.
- Prior exact source/test SHA `4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf`: PPP #52875911373 and AI docs #52875911407 PASS; all 17 returned push workflows completed success. Its XY-C1 job was host-only; target Build/TRX/artifact were skipped.
- Next: continue the live roadmap's P1 RC/PID 1 startup-result propagation review. No product source changed in this documentation-contract repair.

## 2026-12-31 — Verify PPP domain-scanner repair and close option-argument audit

- Main SHA at start: 4730c5d861dde85fdda707b28fd7e7b9b3ff7eaf; frozen backup unchanged at 72f4f157a084f8184b9597ca5bf334b8080e5807.
- PPP policy #52875911373 PASS for exact head: tokenization regression and RC callback/identity checker succeeded. AI handoff contract #52875911407 PASS; process inventory #52875911354 PASS; XY-C1 validation #52875911385 PASS.
- The preceding domain-fix parent PPP run #52875828952 failed only while compiling malformed generated C test escapes. Commit 4730c5d corrected quote, NUL and newline literals; the exact-head PASS validates the production domain deny rule and regression.
- All 17 push workflows returned for this SHA completed success. XY-C1 workflow was host-only: target build/TRX/artifact steps were skipped; no firmware image or hardware validation is claimed.
- Audited active pppd general/protocol tables and configured PPTP, PPPoE and PPPoL2TP plugins for additional free-form values that could prime the IPv6 colon exception. domain was the only further active case found. PPPoATM is excluded from plugin SUBDIRS; IPXCP and multilink are disabled by the shipped Makefile. No speculative deny rules added.
- Next: audit xl2tpd PPPoL2TP kernel socket versus PTY fallback and pppd option-priority handling for channel/callback identity overrides before making further changes.

## 2026-12-31 — Correct C escaping in domain/IPv6 regression

- Parent main SHA: `8044de1c5d1aad6d60e136be1ce009518efc76a6`; it contains the production `domain` deny rule and source contract. Review caught malformed generated C literals in its new test: doubled quote escapes, doubled NUL escape and a literal backslash-`n`.
- Corrected those C literal sequences only. Tests now compile as intended: split-quoted `domain` must reject, error output must be NUL-cleared, comments are inert, and valid IPv6CP address pairs remain allowed.
- Parent PPP run #52875828952 was queued at last observation. This correction's exact-head PPP and AI docs workflows are pending; no PASS claimed.
- No local compile, MIPS build, firmware artifact, or hardware validation performed.

## 2026-12-31 — Close domain-value priming of the IPv6 colon exception

- Parent main SHA: `7365de4893d38c078c062e0756cccc1506becc40`; exact PPP option policy #52875194158 PASS and AI handoff docs #52875194164 PASS on this parent.
- Audit found `domain ipv6 :peer.example` can fool the unsafe-token scanner: `domain` consumes the word `ipv6` as its arbitrary string value, but the scanner marks the next colon token as an allowed IPv6CP argument. PPPD instead resolves it through IPCP's wildcard `IP addresses` handler, which can set `remote_name` and change CHAP secret lookup.
- Added `domain` to the shared WAN/VPN custom-text denylist; regression covers whitespace, equals, split-quoted and comments, and retains valid `ipv6` identifier options. Workflow asserts the actual PPPD `domain` option declaration and deny rule.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `SESSION_HANDOFF.md`, `dev_log.md`.
- New exact-head CI pending publication. No local compile, MIPS build, firmware image or router hardware test claimed.

## 2026-12-31 — Correct C escaping in PPP auth-negotiation regression

- Parent main SHA: `4072f0835701684355d6ede0045e5ffe1e2cf6fa`. Source review caught two-backslash quote fragments, literal backslash-`n`, and a double-backslash NUL character constant in the new regression before accepting its CI result.
- Corrected the embedded-quote fixtures to valid C string escapes and the comment case to a real C newline and NUL assertion. The test checks split-token rejection while comment text and the following ordinary option remain valid.
- Test-only correction; the shared PPP auth denylist and focused workflow assertions are unchanged.
- Previous PPP run #52874957882 for the parent SHA was in progress at last poll. Exact-head PPP policy/AI docs for this correction are pending. No local compile, firmware build, or hardware test claimed.

## 2026-12-31 — Reserve PPP peer-authentication negotiation for RC

- Parent main SHA: `da8e510083f7a22cacecbb0ff0fcd14b009e21f7`. The previous retry-policy fixture correction `da8e510083f7a22cacecbb0ff0fcd14b009e21f7` passed exact-head PPP option policy #52874587983 and AI handoff docs #52874588080.
- Audit confirmed the RC WAN/VPN writers emit `noauth` and UI-selected `refuse-*` controls before custom text. PPPD's later same-priority auth suboptions can change `auth_required` and LCP peer-auth requests; custom refusal aliases can also conflict with the selected outbound method. The shared policy now rejects the complete auth/noauth/require/refuse option family.
- Added GNU89 token regressions for all aliases, embedded quote fragments and comments; workflow source contract verifies the corresponding `auth_options[]` entries and both RC writers.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `SESSION_HANDOFF.md`, `dev_log.md`.
- Exact-head Actions for THIS COMMIT: pending verification. No local compiler, MIPS firmware build, artifact or physical-router test performed.
- Next: exact-head PPP and docs Actions, then inspect remaining PAP server-side controls under generated `noauth`.

## 2026-12-31 08:54 UTC+8 — Repair PPP reconnect-policy comment regression fixture

- Main parent: `cc0a703e189ee6b7da6baaac62e79a22e2699186`; last PPP production-source baseline: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`.
- The retry-policy comment fixture used a literal backslash-`n` instead of a newline, so it never tested parsing after a comment. Corrected both input and expected C strings and added after-comment rejection cases for `persist`, `nopersist`, `maxfail`, and `holdoff`.
- Paths: `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `SESSION_HANDOFF.md`, `dev_log.md`. Production source unchanged.
- Prior exact-head PPP run #52872036260 (`930c9f23d2ac23f47f43501106b7e2b57e6dbf36`; https://github.com/Arlene206/padavan-4.4-2/actions/runs/52872036260) failed at the test assertion after successful compilation; the callback/identity source checker was skipped. Exact-head PPP policy and AI handoff docs runs for THIS COMMIT: pending verification.
- No local host compile, target firmware build, artifact, or router hardware test was run.
- Next: verify this commit's exact-head PPP policy run, then audit auth/noauth and PAP/CHAP/MSCHAP/EAP controls against RC-owned policy.

## 2026-12-30 — PPP custom-option lifecycle and reconnect policy

- Code snapshot: `930c9f23d2ac23f47f43501106b7e2b57e6dbf36`.
- Blocked custom `nodetach`, `-detach`, and `updetach` to ensure pppd detaches promptly when launched through synchronous RC `eval()`.
- Added raw/quoted-token regression coverage and workflow source assertions for option-table definitions, pppd detach logic, and synchronous child waiting.
- RC-generated reconnect controls also protected: persist, nopersist, maxfail, holdoff.
- Actions for this exact SHA: PPP option value policy: failure (run 52872036260)

## 2026-12-30 — PPP daemon lifecycle options

- Code SHA: `826a232aee7c461f28cb6c81ddb6350f95330604`.
- Rejected custom PPPD `nodetach`, `-detach`, and `updetach`; these can prevent the synchronous RC launcher from returning promptly.
- Added regression cases for raw and quoted tokens, with comments retained as inert text.
- PPP workflow now checks the pppd option-table definitions, detach condition, and synchronous wait path.
- Actions at this SHA: GitHub Actions Workflow File Size Guard: success (run 52871483779); AI handoff documentation contract: success (run 52871483791); PPP option value policy: success (run 52871483805)

## 2026-12-30 — Verify firmware-update service snapshot/rollback coverage

- Compared `stop_services_internal(0, 0)` hooks with `firmware_update_snapshot_background_services()`, snapshot enum slots, and `firmware_update_restore_background_services()`. The regular service stop set is represented in the complete snapshot; separately stopped VPN endpoints, UPnP, USB printer group and PPPoE relay have explicit snapshot and restore paths.
- Confirmed `stop_misc()` members are handled by `firmware_update_restore_misc_services()`, including watchdog, GPIO button, optional SkipDBv2 and only originally-running detect_wan. Complete snapshot policy and reverse teardown restore order are enforced.
- No concrete rollback mapping defect found, so no production change or speculative test added. The full storage-abort call graph was also traced in the preceding entry and had no missed/double snapshot consumption.
- Exact XY-C1 L3 run #52868419489 on `dd859f1ee46d52e57d9a9bb76d33e3a6b0a6d325` PASS, including TRX validation and artifact upload; DBDC both board builds PASS; PPP option policy PASS. No physical L4 claim.
- Parent main SHA: `887985b0f7b1c96095051787834ccc5e4a61c35a`.

## 2026-12-30 — Complete firmware-abort storage snapshot caller trace

- Traced `rc.c::flash_firmware()` from the return of `safe_remove_all_stor_devices_with_snapshot()` through every subsequent failure branch. If eject itself fails and returns a snapshot, that snapshot is restored immediately once; the local pointer is then cleared before the function returns.
- Once eject succeeds, all five later aborts (IPTV daemon stop, miscellaneous stop, storage persistence, pre-flash settling wait, and `mtd_write` failure) invoke `firmware_update_restore_storage_devices(storage_snapshot)` once. Successful flash frees the snapshot without restore because reboot is requested.
- Pre-eject failures occur before storage snapshot ownership/eject, so there is no storage rollback to perform. The wrapper delegates to `restore_storage_devices_after_firmware_update_abort()`, frees the snapshot once, and restores the caller's primary errno.
- No missed or double restore was found in this call graph; no speculative production change made.
- Exact XY-C1 descendant `dd859f1ee46d52e57d9a9bb76d33e3a6b0a6d325` #52868419489 PASS: Build, TRX verification and artifact upload all succeeded; artifact #18290557337 (13,076,190 bytes). DBDC #52868226672 both boards PASS; PPP #52868226858 PASS.
- Parent main SHA: `0b2026591dacf23ce000905189f908a3fd813d3e`. No physical-router L4 claim.

## 2026-12-30 — Reconcile PPP, storage fallback CI and firmware-abort restore audit

- PPP ECP-disable aliases remain reserved in shared custom WAN/VPN PPP text; exact PPP option policy #52868226858 PASS. The exact 7f1 DBDC run #52868226672 later completed PASS for both MT7915 and MT7615 board builds.
- HTTPD checker-only commit `56381d2a5cd61cfa85bec748eb0919c9d4b21e5d` fixes the second duplicate stale assertion for verification-only storage fallback. Exact HTTPD #52869149470 and workflow-size guard #52869149450 PASS; all 10 exact-head push workflows queried for 56381 completed PASS.
- Audited storage firmware-abort restore implementation and existing host regressions. No concrete defect found in identity checks, fresh pre/post-ADD activity confirmation, independent whole-disk/partition restore, missing snapshot-active partition rejection, or first-error aggregation. The remaining integration gap is to trace every firmware updater caller/abort branch and prove snapshot transfer/consumption exactly once.
- XY-C1 #52868419489 on descendant `dd859f1ee46d52e57d9a9bb76d33e3a6b0a6d325` was still `in_progress` at last poll; no L3 PASS claimed. No physical-router L4 test performed.
- Main parent for this handoff-only commit: `56381d2a5cd61cfa85bec748eb0919c9d4b21e5d`.

## 2026-12-31 — Close the second stale storage fallback checker

- HTTPD #52868754666 on `ff7aa650101b96986199e6365336d846ef607419` passed the updated safe-eject assertion at step 27, then failed at step 30 because a separate storage-swap checker still demanded `umount_all_storage()` invoke `swapoff()` and `umount()`. The same SHA's workflow-size guard #52868754693 found the previous edit 37 bytes over the 486,400-byte limit.
- Replace the stale step-30 assertions with complete inventory/open/read/close checks, removable-swap classification, the verification-only fallback helper, and proof that the generic function has no destructive calls. Compact the block to restore size headroom.
- No production source change or firmware validation claim in this checker-only repair. Parent main SHA: `ff7aa650101b96986199e6365336d846ef607419`; exact-head Actions are pending.

## 2026-12-30 — Keep PPP ECP disable aliases RC-owned

- Source review of bundled pppd found the ECP option table was not yet covered by the custom-text policy: `noecp` and `-ecp` both write `ecp_protent.enabled_flag`. The protocol is currently shipped as an inert stub (`enabled_flag` 0 and NULL negotiation callbacks), so this is a preventive/future-enable guard, not a claim of an active ECP downgrade path.
- Reject both aliases at the shared WAN/VPN custom-text boundary; add GNU89 token regressions for direct, embedded and quote-fragment forms while preserving comment text. Extend the focused workflow's push and pull_request path filters and source contract to track the actual `ecp.c` option table and protocol registration.
- Parent main SHA: `6e8c83cbb12b2770682ed27e2fc38781f94fc072`. Exact-head PPP policy and dependent Actions are pending publication; no local compiler, firmware cross-build, or physical-router test is claimed.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`.

## 2026-12-30 — Reconcile exact-head CI and close verified P1 slices

- Main `32174ea95132f48df02b0b0fc2f07d310108a044`: exact push Actions 8/8 PASS, including AI handoff docs #52844045052. This fixes the earlier #52842209809 128-KiB roadmap guard failure; current roadmap is checked below the 131,072-byte limit. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Verified source slices now reflected in the module matrix: Aria2 identity/build ordering, USB modeswitch, IPv6 cleanup, Dogcom, DHCPv6 IA, WAN DHCP/route, USB printer markers and RStats. Exact current product evidence includes WAN DHCP #52782235485 + XY-C1 #52782236367 + DBDC #52782235361; ccb4 storage/USB/RStats/IPv6 host checks and XY-C1 #52839764074; Process lifecycle #52841313267 PASS (158/158).
- USB-printer coalesced-marker path is already implemented and its current source/test blobs match ccb4; storage/hotplug #52839764107 and DBDC #52839764308 pass. Do not repeat this investigation. Overall LAN DHCP and broader storage integration remain PARTIAL.
- No local compiler or physical-router L4 was run. Next source slice: trace firmware-abort storage snapshot restore from `storage_hotplug_restore_policy.h` to production call sites; require fresh mount/swap confirmation after ADD and preserve independent whole-disk/partition restores. Add a targeted regression only for a proven gap.
## 2026-12-30 — Close wireless 802.1X boot rollback with exact XY-C1/DBDC evidence

- Production source chain: `4fcff551104595d6761800b858e8c8f13cf1a4c5` (fatal rollback status/errno propagated to PID 1) and `02115b8593417f4b33e65717e7db540c8c3408d0` (errno preserved for the selected radio-stop retry result). The four relevant production files have identical blob SHAs at 02115 and exact firmware build source SHA `ccb4f56bc53e0ed53c9d9769ccc2f01471a82710`; subsequent 960097 changes are workflow/checker/docs only.
- XY-C1 #52839764074 on ccb4 PASS: Build XY-C1, TRX verification and artifact upload. Artifact #18278166813 (13,074,088 bytes, SHA-256 `b8b35923f7b4a2e5b810f610b37472d845715d9dea60016a5b2ff2c7804b3f43`). Wireless DBDC #52839764308 on the same source SHA PASS: JCG-Q10Pro/BOARD_MT7915_DBDC and JCG-836PRO/BOARD_MT7615_DBDC.
- Exact current main 960097 Process lifecycle #52841313267 PASS, all 158 job steps; all 11/11 exact-head push workflows PASS with no failures or pending runs. Wireless rollback firmware L3 is VERIFIED; no physical-router L4 test was run.

## 2026-12-30 — Fix final Process lifecycle workflow boot API marker

- Exact aa2 Process lifecycle #52840539976 completed FAIL after 157 job steps. Its 150+ preceding lifecycle, GNU89, ASan/UBSan and integration checks passed; the final embedded `Verify LAN startup error propagation through PID 1 and LAN restart` source check raised `ValueError: substring not found` at `.github/workflows/process-lifecycle-regression.yml:3530`.
- The inline checker still extracted `start_services_once()` using the removed two-argument marker. The standalone checker migration in `aa2baccfc2140a430fe4a0b8327b296eb6847fac` was correct; this workflow had a separate final marker. Update it to the current three-argument prefix with `fatal_rollback_errno`. Production C and test behavior are unchanged.
- The Process job had reached the final LAN/PID 1 aggregation check; all preceding listed steps passed, including optional-app, OpenSSH/Dropbear, IAPPD, PPP/L2TP, process inventory and many GNU89/ASan/UBSan regressions. Exact corrected-head Process run is pending.
- PPPoE-MWAN remains separately L3 VERIFIED on `0c18150731cf2af3e609943fa987d40320aa8be4` (#52825454867 Build/TRX/artifact PASS); this does not validate wireless rollback. Wireless XY-C1/DBDC L3 still pending.

## 2026-12-30 — Close PPPoE-MWAN route/rule cleanup with exact XY-C1 firmware evidence

- Production slice `0c18150731cf2af3e609943fa987d40320aa8be4` passed XY-C1 #52825454867: Build XY-C1, TRX verification and artifact upload all PASS. Artifact #18271049400 is 13,074,628 bytes with digest `sha256:bcb0e5e58c93aadab6806c2107dfe01277cc725f0356f00039b3d91f8d864624`.
- Checker descendant `03f79a35334cac92e7a742ba5b86addf4b9433d8` passed XY-C1 #52825669484. The roadmap entry is now closed for firmware L3; no router L4 claim. These results validate the PPPoE-MWAN product slice only, not the newer wireless rollback tree.


## 2026-12-30 — Align remaining RC boot source checkers with three-output startup API

- Exact ccb4 main push runs exposed three stale consumers of the now three-argument `start_services_once()`: Crond #52839764499 failed at `scripts/check_crond_lifecycle.py:255` after both crontab shell regressions passed; GPIO #52839764550 failed at `scripts/check_gpio_btn_lifecycle.py:138` after its ASan/UBSan policy test passed; AliyunDrive WebDAV #52839764099 failed at `scripts/check_aliyundrive_webdav_lifecycle.py:632` after the detached-script launch/errno checks passed. All three tracebacks are exact missing-substring errors for the removed two-argument marker.
- A targeted sweep found eight old function markers across five scripts: Crond (1), process lifecycle integration (3), AliyunDrive WebDAV (1), GPIO button (2), and WireGuard boot (1). Update all to the current signature including the third `fatal_rollback_errno` argument. No production C or behavior assertions change.
- Exact ccb4 Wireless 802.1X boot rollback regression #52839764219 PASS and process lifecycle inventory #52839764279 PASS; the full Process lifecycle regression #52839764296 was IN_PROGRESS at last observation. The previous Firewall Startup Stability run #52839658370 on f38 PASS after the workflow body marker was fixed; ccb4's fresh run #52839764301 was queued.
- Exact ccb4 XY-C1 #52839764074 and Wireless DBDC #52839764308 remained IN_PROGRESS on the updated documented API tree. No local compiler, firmware cross-build, TRX artifact or router hardware test was run here; firmware L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-30 — Refresh wireless rollback source/CI handoff

- Recorded the current branch SHA `ccb4f56bc53e0ed53c9d9769ccc2f01471a82710` and frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The latest wireless production source chain remains `4fcff551104595d6761800b858e8c8f13cf1a4c5` → `02115b8593417f4b33e65717e7db540c8c3408d0`. Its earlier exact XY-C1 run #52837254044 failed at a stale source-contract assertion; DBDC #52837254080 was pending at last observation. Later checker updates require a fresh exact-head run before any L3 claim.
- Root log rotation had already left a 23-entry current window at the prior inspection. No archive rotation repeated here.
- No local cross-build or router hardware validation was performed.
- Paths: `SESSION_HANDOFF.md`, `dev_log.md`.

## 2026-12-30 — Document the boot rollback status/errno API contract

- Add the missing `rc.h` contract for `start_services_once()`: its normal return is the first boot-service start status; both rollback outputs are mandatory; incomplete 802.1X cleanup reports the primary cleanup status and normalized positive errno (EIO fallback); PID 1 must restore that errno before returning fatal.
- The header change also triggers the XY-C1 and DBDC firmware builds after the wireless rollback status/errno implementation and source-contract repairs. Earlier XY attempts stopped before Build/TRX on stale source assertions, so a fresh exact-head compile is required before marking this C path build-verified.
- Parent main SHA: `f38e99a7779f7eae0c2daea2b8c7934996aceae5`.

## 2026-12-30 — Finish firewall workflow alignment with boot rollback errno API

- Exact Firewall Startup Stability run #52839347169 on SHA `5bd070443968ea989b53cb74e2b8ec26d15153a7` passed the required NAT/DMZ, IPv4 source, and workflow path assertions before failing at the embedded `body()` extraction for `start_services_once()`: it still requested the removed two-argument signature. The current production declaration/definition and PID 1 call use both fatal rollback status and errno outputs.
- Prior corrections had updated the `rc.h` prototype assertion (#9256) and the PID 1 call-site assertion (#5bd), but this separate function-body marker remained stale. Update its exact three-argument signature; no production source changes.
- The optional-app lifecycle checker was repaired in parallel by exact main SHA `d3161fde1e6272a54d7be126ef68d4329cf53109` (four markers); its Process lifecycle run #52839488739 was IN_PROGRESS at checkpoint. AI handoff documentation and workflow-size checks on #5bd passed; current exact-head runs remain to be reconciled.
- Wireless production builds #52838677387 (XY-C1 Build) and #52838677548 (both DBDC boards) were still running on the unchanged production-source tree. No firmware L3 or router L4 claim; no local compile/build or hardware test was performed.

## 2026-12-30 — Align optional-app source checker with the boot rollback ABI

- Exact process-inventory/lifecycle run #52838677530 on `bbac5767eb323830b2d5c70ba689909eba2ef2bd` had passed SCUT credential parsing, ttyd lifecycle, and autostart checks, then failed in `scripts/check_optional_app_start_status.py`: four DNS Forwarder, Ralink IAPPD and ttyd source-body extractions still matched the removed two-output-argument `start_services_once()` signature.
- Update all four function markers to the current three-argument signature; behavioral assertions remain unchanged. This is the last stale marker found in that checker. Exact process-lifecycle rerun is triggered by this checker path change.
- Parent main SHA: `5bd070443968ea989b53cb74e2b8ec26d15153a7`.

## 2026-12-30 — Update firewall boot contract for rollback errno output

- Exact current-head Firewall Startup Stability run #52839048620 on `9256b03e8ffeaee263ee0c95333a02dc57d532f7` reached the embedded init_router contract and failed at its stale `start_services_once()` call assertion (Python line 124). The production call now correctly passes both `wireless_auth_rollback_status` and `wireless_auth_rollback_errno`; the earlier header-only assertion fix did not update this second call-site expectation.
- Require the third argument in the firewall startup contract. The same SHA's RC hardware module-load preflight, HTTPD, AI handoff docs, 802.1x event-loop, MiniUPnP suite, and workflow-size guard passed. This is a workflow-contract correction only; no production code change.
- Parent main SHA: `9256b03e8ffeaee263ee0c95333a02dc57d532f7`; exact-head firewall rerun pending.

## 2026-12-30 — Correct remaining embedded module-load and firewall API contracts

- Exact bbac SHA 52838677547 RC hardware module-load run failed because its embedded .github/workflows/wireless-module-load-policy.yml source-contract step independently extracted start_services_once() using the old two-output-argument function marker. Update that embedded body marker to the current three-argument ABI.
- The 253aa Firewall Startup Stability failure #52837743132 was also an embedded-workflow contract, not scripts/check_firewall_remote_service_revocation.py: .github/workflows/firewall-startup-stability.yml still expected the old one-line rc.h prototype. Update its header assertion to require both rollback outputs.
- The standalone module-load checker in scripts/check_rc_boot_module_loads.py was separately aligned in bbac; the failed workflow step above shows why the embedded contract needs its own correction. Parent main SHA: bbac5767eb323830b2d5c70ba689909eba2ef2bd.

## 2026-12-30 — Fix remaining wireless rollback errno source contracts

- Exact XY-C1 run #52837254044 on `02115b8593417f4b33e65717e7db540c8c3408d0` stopped in `scripts/check_rc_boot_module_loads.py` before the firmware build: its init-router source contract still expected the old two-output-argument call. Update it to require the fatal rollback errno output.
- Exact wireless restart marker run #52837254122 on the same source SHA failed at its embedded retry-order check, which still expected the old one-line early return and return-expression shape. Update it to verify both stop-attempt errno captures, successful first-stop errno reset, the selected retry status/errno policy, and restore-after-diagnostics ordering.
- The process-lifecycle wireless rollback checker also still expected one output pointer and contained a malformed old one-line `rc.h` prototype assertion from the initial API marker replacement. Correct it to validate both outputs, primary-error selection, both stop errno captures, the actual three-argument prototype, and PID 1 errno restoration.
- Exact process lifecycle run #52837254090 and dedicated wireless rollback run #52837253988 had PASS on the prior exact source SHA; this follow-up closes adjacent checker/API consistency gaps. No firmware L3 claim: XY had not reached Build/TRX because its pre-build source contract failed. Physical-router L4 remains NOT VERIFIED.

## 2026-12-30 — Align lifecycle source contracts with the expanded boot rollback API

- The new `start_services_once()` contract now has both `fatal_rollback_status` and `fatal_rollback_errno` outputs. Exact 4fc Actions exposed stale two-argument function-body markers in unrelated host source contracts; their production tests had reached those source checks without reporting C runtime regressions.
- Update the old function marker in AdGuardHome, Shadowsocks, networkmap, MiniUPnP, SQM, LLTD, DNS forwarder, SkipDBv2, VPN server, bridge wait, firewall revocation, IPTV teardown, and process lifecycle checkers; also update the embedded PID 1 notification and watchdog workflow source contracts. Preserve the existing behavioral assertions and let the dedicated wireless rollback checker validate the new errno path.
- Exact failing source-contract steps on 4fc: AdGuardHome #52836701487, Shadowsocks #52836701454, notification #52836701417, networkmap #52836701399, MiniUPnP #52836701380, SQM #52836701285, LLTD #52836698370, DNS Forwarder #52836698362, SkipDBv2 #52836698339, VPN server #52836698256, bridge waits #52836698245, process lifecycle #52836698233, firewall revocation #52836698217, WAN teardown #52836698158, watchdog #52836698016. These are compatibility assertion updates, not production changes.
- Parent main SHA: `02115b8593417f4b33e65717e7db540c8c3408d0`; exact-head reruns pending.

## 2026-12-30 — Preserve the selected radio-stop errno across retry diagnostics

- Follow-up inspection found that capturing errno around `wireless_restart_stop_band_with_retry()` was insufficient: the helper logs after the individual stop attempts, and `logmessage()` can overwrite errno. When both full-band stop attempts fail, the retry policy deliberately returns the first status; the helper must therefore restore the first attempt's errno after logging, rather than expose a diagnostic or second-attempt errno.
- Capture errno immediately around both attempts, add `wireless_restart_stop_retry_errno()` alongside the existing status selector, and restore errno selected by the same policy before returning. A successful retry clears errno. Add GNU89 policy regression cases for first-failure selection, successful retry and retry-only fallback, and extend the 802.1X boot checker plus wireless restart workflow contract for the new out-parameter signature.
- Production follow-up is on top of `4fcff551104595d6761800b858e8c8f13cf1a4c5`; exact Actions pending. Parent main SHA: `782f3ad7a80ec006edd49810022e56587fad7f75`.

## 2026-12-30 — Scope HTTPD DNSMasq snapshot assertion to the internal stop helper

- Exact HTTPD run #52836453051 on `6d871cc25f37a750c98d1400cee1eabe640b92ca` passed all preceding DNSMasq file safety, restart policy, lock and WAN resolver checks, then failed at the assertion that searched for `arpbind_ethers_snapshot_read()` inside the public stop wrapper slice. Snapshot acquisition lives in `stop_dns_dhcpd_locked_internal()`, before the public wrapper, so that slice intentionally excludes it.
- Point the assertion directly at the internal helper body. The separate lifecycle checker already verifies that public stop enables compensation and rollback/restart disable duplicate compensation. Workflow-only fix; no production source change.
- HTTPD workflow remains below the 486400-byte guard: 486400 UTF-8 bytes (was 486360). Parent main SHA: `4fcff551104595d6761800b858e8c8f13cf1a4c5`; exact-head rerun pending.

## 2026-12-30 — Preserve the primary wireless rollback errno through PID 1

- Traced the 802.1X boot rollback from `services.c:start_services_once()` through `rc.c:init_router()` into PID 1. The out-parameter propagated rollback status but not its associated errno. The fatal caller logged the status and returned `INIT_ROUTER_RESULT_FATAL` without restoring errno; radio/authenticator stop helpers and diagnostics can overwrite errno, so callers could observe an unrelated or stale cause. Other fatal boot gates already restore their captured errno.
- Add a second validated output for fatal rollback errno. Capture errno immediately around each radio-stop retry and authenticator-stop hook; select the errno belonging to the policy's primary failure (radio shutdown takes precedence over skipped authenticator cleanup), normalize with `rc_service_start_status_errno()`, and retain the first incomplete rollback. PID 1 now logs and restores that errno before returning fatal.
- Add a policy decision-table regression for radio-vs-auth errno selection and extend the dedicated GNU89/ASan/UBSan workflow/source contract to cover both outputs and caller errno restoration. Parent main SHA: `6d871cc25f37a750c98d1400cee1eabe640b92ca`.
- No local compiler, firmware cross-build or router-hardware test was run; exact-head Actions pending.

## 2026-12-30 — Align Dnsmasq restart source contracts with three-argument stop helper

- Exact current-main DNSMasq run #52835708114 and HTTPD run #52835708046 both reached their source-contract checks and failed only because assertions still expected the pre-refactor two-argument call `stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0)`.
- The production helper now takes the explicit `restore_arp_on_cleanup_failure` policy flag, and restart correctly calls `stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0, 0)` so its wider generated-state rollback remains the sole compensation path. Update both workflows' direct-call and ordering assertions to match the actual three-argument call; no production behavior changes.
- Exact-head DNSMasq, HTTPD and workflow-size verification pending. Parent main SHA: `10115b09f104e12c2b6f88d8dd18de532e2fb54d`.

## 2026-12-30 — Align both broad source contracts with the internal DNSMasq stop helper

- Exact DNSMasq run #52835318654 on `d517f885ff0ea0296f91c8ca7a365de6533a600c` passed the updated caller-status checks and then failed later in the same embedded contract at line 604: it still expected the ARP ownership snapshot to be inside the public stop wrapper. Correct that second extraction to inspect `stop_dns_dhcpd_locked_internal()`.
- The HTTPD security job on `c8e662483ec55c9f55fb30f4ac8b674674fd098f` had the same stale assumption at line 90. Point its snapshot assertions at the internal helper as well; the focused DNSMasq checker continues to verify that the public wrapper enables compensation and the rollback adapter disables duplicate compensation.
- Compact the HTTPD workflow edit back below its 486400-byte guard (UTF-8 size 486354 bytes). Workflow-only correction; production source/tests unchanged. Parent main SHA: `c8e662483ec55c9f55fb30f4ac8b674674fd098f`.

## 2026-12-30 — Align HTTPD workflow DNSMasq caller contract with stop wrapper

- The HTTPD authentication/security run #52835014972 (and prior #52834614872) stops in its embedded DNSMasq generated-file contract at line 90. The assertion still looked for the ARP ownership snapshot inside public `stop_dns_dhcpd_locked()`.
- The implementation intentionally extracted snapshot acquisition into `stop_dns_dhcpd_locked_internal()`, with the public wrapper selecting compensation and the rollback adapter disabling duplicate compensation. Update the workflow contract to assert the public wrapper's selector and check snapshot read/selection on the internal helper.
- No HTTPD or DNSMasq production behavior changes. This is the second workflow that held the pre-refactor stop-function shape. Exact current-head HTTPD and DNSMasq checks will be re-run. Parent main SHA: `d517f885ff0ea0296f91c8ca7a365de6533a600c`.

## 2026-12-30 — Follow DNSMasq stop snapshot ownership through the internal wrapper

- The corrected DNSMasq run #52835015033 on `12c6dd4220ef72ab8b597c718e25de800aec6d00` passed its dedicated rollback source checker, then failed in the workflow's larger embedded RC caller contract at line 318.
- Production refactor intentionally moved `arpbind_ethers_snapshot_read()` and the trusted-snapshot pointer selection into `stop_dns_dhcpd_locked_internal()`; the public `stop_dns_dhcpd_locked()` is now only a policy wrapper. The old workflow assertion still extracted the public wrapper while expecting internal snapshot operations.
- Correct the embedded contract to inspect the internal helper. This is workflow-only; the production direct-stop, rollback-adapter and restart behavior are unchanged. Exact-head DNSMasq rerun pending. Parent main SHA: `12c6dd4220ef72ab8b597c718e25de800aec6d00`.

## 2026-12-30 — Scope DNSMasq stop-signature contract to the full source

- Exact source SHA `75eb681bb230f9fa6e8947250decce9eb7e5c9d9` passed the GNU89 DNSMasq restart policy regression and the earlier 8 lifecycle/rollback host steps, then failed the Python source contract at line 79.
- The new checker incorrectly searched for the helper's parameter declaration inside `body()`, which intentionally returns only the function body. Move the signature assertion to the whitespace-normalized complete `SERVICES` source; keep body-scoped ordering assertions for clear → compensation → result aggregation unchanged.
- This is a checker-only correction. Exact corrected-head DNSMasq lifecycle and documentation Actions are pending; production source was not altered. Parent main SHA: `75eb681bb230f9fa6e8947250decce9eb7e5c9d9`.

## 2026-12-30 — Restore static ARP generation after partial DNSMasq stop cleanup

- Found a direct-stop rollback gap: `arpbind_clear()` deletes matching owned rows while scanning `/proc/net/arp`, so a later malformed row, read error, or failed delete can return an error after earlier entries were already removed. `stop_dns_dhcpd_locked()` previously propagated that failure without restoring the captured pre-stop ARP generation.
- Add a checked compensation gate requiring a successful daemon stop, a complete `/etc/ethers` ownership snapshot, and a nonzero ARP cleanup result. The public direct-stop path restores the captured set on partial cleanup and preserves the original cleanup error; restart and failed-start rollback paths keep their existing broader transaction and disable the duplicate local compensation.
- Add a GNU89 decision-table regression and extend the DNSMasq lifecycle source contract to verify the direct-stop compensation wiring and the separate no-duplicate-rollback callers.
- Exact-head Actions pending publication; no local compiler or firmware build was run. Parent main SHA: `2a1f224044372844a7910ca204ec6958158e573a`.
- Paths: `trunk/user/rc/src/services_ex.c`, `trunk/user/rc/src/dnsmasq_restart_policy.h`, `trunk/user/rc/src/tests/dnsmasq_restart_policy.c`, `scripts/check_dnsmasq_start_rollback.py`.

## 2026-12-30 — Read legacy pppd sources using their repository encoding

- Exact PPP option-value run #52833946171 compiled and passed all GNU89/ASan/UBSan token regressions, including the new RC-owned callback and environment tests, but the Python source-contract step failed while decoding bundled `ipv6cp.c`: byte 0xe9 is legacy Latin-1, not valid UTF-8.
- Change only the source-contract reader to decode these legacy pppd C files as Latin-1 before checking option-table entries. The assertion logic and production C are unchanged.
- Exact corrected-head PPP workflow is pending publication. Parent main SHA: `7fd83e7cf6bb7985f710e0a25b35e3f47513c617`.

## 2026-12-30 — Protect RC-owned PPP hook paths and callback environment

- Follow-up review found two further pppd override paths in the root-owned generated options file. Protocol options `ip-up-script`, `ip-down-script`, `ip-pre-up-script`, `ipv6-up-script` and `ipv6-down-script` are all accepted as privileged options and can redirect the RC's required lifecycle callbacks. In addition, pppd's `set`/`unset` options are applied by `update_script_environment()` immediately before script execution, after pppd has published `IFNAME` and `LINKNAME`; a custom `set LINKNAME=wan7` or `unset IFNAME` can therefore misroute or suppress RC callback handling. The same mechanism can forge `IPLOCAL`, `IPREMOTE`, `DNS1` and `DNS2` consumed by the WAN ip-up callback.
- Extend the user-option token denylist to cover all five RC-owned IP/IPv6 script path options plus pppd `set`/`unset`. These directives are intentionally unavailable in the custom `ppp_pppd` string so callback paths and environment remain RC-owned; ordinary PPP transport/authentication options remain supported.
- Add GNU89/ASan/UBSan regressions for each script override and environment mutation, plus exact source contracts tying the protected names to pppd's option tables and the environment variables actually consumed by RC callbacks. Trigger the PPP regression when `ipcp.c` or `ipv6cp.c` changes.
- Exact-head Actions and target builds are pending publication. No local compiler or firmware build was run; no physical-router test result is claimed.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`. Parent main SHA: `1b97a9e56e74f26a3a2abe9381fc3942a9658d8f`.

## 2026-12-30 — Restore HTTPD workflow size guard headroom

- Exact workflow-size guard #52832775086 failed because the broad HTTPD workflow reached 486,622 bytes, 222 bytes over its 486,400-byte safety budget. This was caused by the expanded PPP protected-option assertions, not by production source or host regressions.
- Compact the repeated option-name and test-name assertions into short loops while retaining checks for all six protected directives and all three PPP regressions. No behavior or assertion coverage was removed.
- Exact-head workflow-size and HTTPD Actions are pending publication. Parent main SHA: `47c1c6ca9892ade1af8aa786332d58fbf39310fa`.

## 2026-12-30 — Close PPP custom nested-option-file unit override

- Follow-up source review found a bypass of the new PPP `unit/minunit` scanner: pppd's `file` and `call` directives recursively parse another options file at the point the directive is processed. A custom `ppp_pppd` value could therefore include a separate file containing `unit N`, which is not visible to the outer text scanner and overrides the generated `minunit <wan-index>` because Linux pppd prefers `req_unit`.
- Reject `file` and `call` directives in user-supplied PPP option text, including equals and quote-fragment spellings. The RC-generated options file remains unaffected; unrelated custom options continue to be accepted. This deliberately closes recursive file inclusion at the untrusted custom-text boundary because all protected PPP selectors must remain auditable.
- Added GNU89/ASan/UBSan token regression cases and extended the focused PPP and broad HTTPD security contracts to verify pppd's recursive directive table entries and the new deny rules.
- Exact-head Actions and target builds are pending publication. No local compiler or firmware build was run; no router hardware result is claimed.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `.github/workflows/httpd-security.yml`. Parent main SHA: `ae7c7ff86f162788415ddca9e76ff75366f07bf1`.

## 2026-12-30 — Correct PPP unit-floor regression C string escaping

- During post-commit source review of `ee43bf43422269e2e06ba31ef1b6eec7f447b598`, caught malformed C quote escaping in the newly added quoted-fragment test before accepting its Actions result. The test is rewritten with the exact pppd token spelling `u\"nit` / `min\"unit`, and the comment fixture now contains a real newline escape so the second option line is parsed.
- Production policy, workflow contracts and generated config remain unchanged; this is a test-source correction. The original exact-head workflow was queued but is superseded by the corrected head.
- Paths: `trunk/user/rc/src/tests/ppp_option_value_policy.c`. Parent SHA: `ee43bf43422269e2e06ba31ef1b6eec7f447b598`.

## 2026-12-30 — Protect RC-owned PPP interface-unit allocation from custom options

- Found an additional single-WAN PPP option-order bypass: generated `minunit <wan-index>` was written before user-controlled `ppp_pppd` text, but custom text could set `unit N`. Bundled Linux pppd's allocator uses `req_unit` whenever nonnegative and only consults `req_minunit` otherwise, so `unit` bypasses the RC-generated minimum completely. That can force the wrong `pppN` interface or make a WAN fail when the requested unit is occupied.
- Extend the existing pppd-token scanner to reject both `unit` and `minunit` from custom text, including `key=value` and quoted-fragment spellings. This preserves the generated WAN unit floor while retaining all unrelated user options.
- Add GNU89/ASan/UBSan token regressions and make the focused source contract read `sys-linux.c`, verify the `req_unit > req_minunit` precedence, and ensure generated `minunit` precedes custom options. Extend HTTPD's broad PPP source contract too.
- Exact-head Actions are pending publication. No local compile or firmware build was run; the prior source SHA 985 remains pending XY-C1 #52829856415 and both DBDC board jobs #52829856508. No firmware L3 or router L4 claim.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `.github/workflows/ppp-option-value-policy.yml`, `.github/workflows/httpd-security.yml`. Parent main SHA: `43953549d539e990cbfbb22121cdc78236e65b5a`.

## 2026-12-30 — Refresh PPP policy checkpoint with exact-head Actions

- Current `main` is `1923756b9d393aa23e37479c61475bb232f66b3e`; latest production source remains `985235d2ea926ffbc0ae8de53e10a0ad283e03e7`. The e252 PPP IPv6CP policy regression #52829123358 and PPP options file regression #52829123332 PASS.
- On source SHA 985: IPv6 service type #52829856302, PPP options file #52829856360, process inventory #52829856693 and #52829856991, and NVRAM transaction audit #52829856374 PASS. XY-C1 #52829856415 is still at Build XY-C1; both DBDC jobs #52829856508 are still cross-building.
- PPP protected-option token regression and focused source contract PASS on exact corrected run #52830079605. The preceding failed source-contract check was fixed by `1d4b4b9656d9442b081db092929e54b7c026fc59`. Broad HTTPD PPP contract now passes on current main #52830297926 after updating its old helper-name assertion. Current-main AI docs #52830297940, workflow-size guard #52830297904, 802.1x and all triggered MiniUPnP checks PASS.
- Earlier PPPoE-MWAN orphan-route cleanup SHA `0c18150731cf2af3e609943fa987d40320aa8be4` now has exact XY-C1 #52825454867 SUCCESS, including `Build XY-C1`, `Verify TRX output` and artifact upload. L3 is verified for that earlier source chain.
- No local compiler or board build was run. Latest PPP source SHA 985 is not L3 verified until its XY-C1 and both DBDC runs pass; physical-router L4 remains NOT VERIFIED.

## 2026-12-30 — Align HTTPD security contract with generalized PPP protected-option scanner

- Exact `985235d2ea926ffbc0ae8de53e10a0ad283e03e7` and checker-only `1d4b4b9656d9442b081db092929e54b7c026fc59` HTTPD security run #52829856204 / #52830079900 failed in the existing PPP credential-file source contract at the stale assertion `ppp_option_text_reject_ipparam`; the production helper was intentionally generalized to `ppp_option_text_reject_option` when RC-owned `linkname` protection was added. The preceding C PPP options, tokenization, callback identity and generation tests passed in #52830079900.
- Update the broad HTTPD contract to require the generic parser and both protected names (`ipparam`, `linkname`), and pin the new linkname token regression. No production source changes in this checker-only repair.
- Exact-head HTTPD and remaining affected Actions pending publication; no local compile or firmware build was run. Firmware L3 and physical-router L4 remain NOT VERIFIED.
- Paths: `.github/workflows/httpd-security.yml`, `dev_log.md`. Parent main SHA: `1d4b4b9656d9442b081db092929e54b7c026fc59`.

## 2026-12-30 — Correct PPP link-identity checker source boundary

- Exact SHA `985235d2ea926ffbc0ae8de53e10a0ad283e03e7` PPP option-value workflow #52829856539 compiled and ran the GNU89 ASan/UBSan token regression successfully, then failed only in the new Python source contract. The trace was `ValueError: substring not found` in the brittle C-function slicing delimiter, before the ordering assertions ran.
- Replace the escaped-newline function boundary with the stable production `ppp_options_file_finish(fp, options)` boundary and construct the C backslash-newline tokens with `chr(92)` to avoid Python/YAML double-escaping errors. This is a checker-only correction; the production implementation and sanitizer-tested C policy are unchanged.
- Corrected exact-head checker validation is pending publication. No local compiler run or firmware build was performed; XY-C1/DBDC L3 and physical-router L4 remain unverified.
- Paths: `.github/workflows/ppp-option-value-policy.yml`, `dev_log.md`. Parent main SHA: `985235d2ea926ffbc0ae8de53e10a0ad283e03e7`.

## 2026-12-30 — Keep PPP callback link identity RC-owned

- Found another custom-option override in the single-WAN PPP path: `ppp_pppd` was serialized after the generated `linkname wanN`. pppd exports that value as `LINKNAME` and uses it for link PID-file identity; RC's ip-up/down and IPv6 callbacks parse `LINKNAME` back into the logical WAN unit. A custom `linkname wanM` could therefore redirect a PPP interface's callbacks and PID identity to another WAN.
- Generalize the PPP custom-text token scanner to reject RC-owned `linkname` alongside `ipparam`, including pppd quote-fragment tokenization. Also write the canonical `linkname wanN` after custom text so a nested `call`/file cannot replace it.
- Add GNU89/ASan/UBSan token regressions and a production source contract tying the RC-owned line to pppd's LINKNAME export and RC callback consumers. Exact Actions pending at publication; no local compile or firmware build was run.
- Paths: `trunk/user/rc/src/ppp_option_value_policy.h`, `trunk/user/rc/src/tests/ppp_option_value_policy.c`, `trunk/user/rc/src/net_ppp.c`, `.github/workflows/ppp-option-value-policy.yml`. Parent main SHA: `e25249e838509d183f277b4eb98d14a0a8cecbd9`.

## 2026-12-30 — Keep checked WAN IPv6CP policy authoritative over custom PPP options

- Found a single-WAN policy bypass: generated PPP options previously wrote the checked IPv6CP decision before the user-controlled `ppp_pppd` text. That text accepts both `+ipv6` and `noipv6`; bundled pppd processes equal-priority options in file order, so the later custom option could override the checked WAN service/interface decision in either direction.
- Move the authoritative IPv6CP setting after custom option serialization and explicitly emit `+ipv6` or `noipv6` for every checked result. Invalid selector values fail closed. Multi-WAN already validates the selector and emits only the selected option in its private files.
- Add GNU89 policy tests for the final option mapping and extend the IPv6 source contract to require custom options before the final checked setting and callback `ipparam` after it.
- Exact source commit Actions are pending at publication. No local compiler/test run or firmware build was performed in this environment; do not claim firmware L3 or physical-router L4.
- Paths: `trunk/user/rc/src/net_ppp.c`, `trunk/user/rc/src/ppp_wan_option_policy.h`, `trunk/user/rc/src/tests/ppp_wan_option_policy.c`, `scripts/check_ipv6_service_type_status.py`. Parent main SHA: `b051540708c651a699d69a64dce939d57c44a855`.

## 2026-12-30 — Repair handoff guard after roadmap-size failure

- The docs-only checkpoint 4d465208211e8ddcf3479d53b90eea07f597de8a failed AI handoff workflow #52825895884: REFACTOR_ROADMAP.md measured 131405 bytes against its 131072-byte hard limit. The log showed no other failure.
- Removed the duplicate historical PPPoE-MWAN top entry and compressed the new active summary while retaining commit chain, host Action status and pending XY-C1 validation. Require the next exact-head AI handoff run to PASS.
- Product code is unchanged from source SHA 03f79a35334cac92e7a742ba5b86addf4b9433d8. Exact 03f WAN route #52825669549 and HTTPD #52825669651 PASS; XY-C1 #52825669484 remains IN_PROGRESS at Build. No firmware L3 or physical L4 claim.

