# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: b1dea87e60ee3f4159f1f40cda53425ebd2cc13f (`test(rc): pass lifecycle context to notification regression`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Follow-up Process lifecycle source-contract fix: #52603137670 on SHA `c76ab15335774600ac536203ec82867a5bbffd26` passed all service/daemon tests but the integration checker still expected the old bare `system("dev_init.sh")` calls. The live `init.c` had already moved to `/sbin/dev_init.sh`; updated both normal- and low-RAM call strings to match the boot-critical absolute path.

- Service lifecycle regression compile fix: `test_pidfile_only_targets_do_not_require_process_scan()` now passes its `&context` argument to `service_lifecycle_notify_targets()` before `SIGUSR1`, matching the five-argument API. This fixes the GNU89 `-Werror=int-conversion`/too-few-arguments failure from #52603700284.

- Immediate checker follow-up: the new PID-file-only regression name check was inserted before `policy_errno_test` was loaded in the Python integration checker. Moved that assertion directly after the file read so the checker uses the initialized source text.

- P1 service-lifecycle API correction in this checkpoint: `service_lifecycle_stop_targets()` and `service_lifecycle_notify_targets()` rejected a NULL `ops->scan` unconditionally, even when every supplied target had a PID-file authority and `service_lifecycle_scan_target()` therefore only used `read_pidfile`. The callback contract now requires process-name scanning only when at least one target needs it, and requires `read_pidfile` when any PID-file target is present. Added stop and notification regressions with `scan == NULL`; both assert zero scan calls and exactly one authorized signal.

- Small regression-harness hardening after the PID-file targeted-reader change: `main()` now validates `argc/argv/argv[0]` before passing `argv[0]` to the new current-PID identity test, so malformed invocation cannot be dereferenced before its guard.

- P1 Process PID-file publication fix in this checkpoint: `process_pidfile_write()` previously scanned all of `/proc` to recover its own start time. Unrelated concurrent exec/exit churn could turn the global fail-closed scan into UNKNOWN/EAGAIN and block publication. It now calls `process_inventory_read_pid(process_name, getpid(), ...)`, validating only the daemon writing its PID file; a dedicated current-PID/invalid-PID regression was added.

- Exact-head CI repair in this checkpoint: PID 1 mdev #52601651823 and AliyunDrive #52601651780 both exposed duplicated `check_dev_init_boot.py` assertions still expecting bare `system("dev_init.sh...")` even though `init.c` now invokes `/sbin/dev_init.sh`. All seven remaining stale command references are updated to the absolute path.
- The AI handoff run #52601651836 found the roadmap over its 128 KiB hard limit (132465 bytes). Removed only this session's three just-added PID 1 roadmap headings; the actual implementation and regression history remains in `dev_log.md` and this handoff.
- Separate unresolved Process lifecycle failure on #52601651810: the root-run `process_pidfile_write()` test hit UNKNOWN/EAGAIN for procfs PID 111 while scanning `pidfile-test`; investigate the exact procfs read stage before changing production behavior.

- Immediate executable-mode correction in this checkpoint: the previous complete-tree update retained `dev_init.sh` contents but accidentally changed its tracked mode from `100755` to `100644`. That would make PID 1's direct `/sbin/dev_init.sh` execution fail. The current tree restores `100755`; the checker now asserts the script's execute bits.

- Follow-up PID 1 bootstrap hardening in this checkpoint: `dev_init.sh` itself runs `mount`, `mkdir`, `mtd_storage.sh load/fill` and other external commands before PID 1 installs `SYS_EXEC_PATH`. The script now exports `PATH=/sbin:/bin:/usr/sbin:/usr/bin` immediately after its shebang; `check_dev_init_boot.py` requires that exact prologue. Check exact-head Process/PID1 and XY-C1 Actions.

- P1 PID 1 bootstrap path fix in this checkpoint: `init_main_loop()` previously used bare `system("dev_init.sh")` / `system("dev_init.sh -l")` before setting PID 1's controlled PATH. The installed executable is `/sbin/dev_init.sh`; both branches now use absolute paths, and `check_dev_init_boot.py` asserts the exact command pair. Check exact-head Process lifecycle and XY-C1 Actions before claiming PASS/L3.

- WAN teardown callback lifetime fix on `44abbd0bd864418255310cb25947d364d825b57a`: `auth.c::start_auth_eapol()` launches `wpa_cli` with `-a SCRIPT_WPACLI_WAN`; `stop_wan_locked()` may preserve authenticators if interface ifdown or the EAPOL pair stop is unconfirmed. Callback cleanup now retains the WPACLI action link until both conditions are confirmed, while still removing unrelated links. Added a GNU89 policy truth table and source contracts. The first exact-SHA Actions exposed stale dependent checker expectations, now corrected in this checker-only follow-up.

- Process inventory P1 race fix on `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`: negative identity outcomes now re-read cmdline byte-for-byte and revalidate the final `/proc/PID/stat` start-time/comm generation before returning ABSENT. Exact-head Process inventory/lifecycle #52587430553 completed SUCCESS, including the GNU89/ASAN/UBSAN scanner, allocation/procfs fault injection, identity-revalidation and full lifecycle regression steps. Companion Shared procps scan #52587430043 and lifecycle inventory #52587430202 also completed SUCCESS. This is host L2 PASS; same-source XY-C1 #52587430543 and Wireless DBDC #52587429954 were still IN_PROGRESS at last inspection, so L3 remains unverified.

- USB storage hotplug source contract is corrected in `9823442a1264e0d03648da6246a27fa7fc704b62`: it now checks the actual `close_status` identifier, both `fclose`/descriptor-close branches, normalized close and unlink errors, three first-error merges, staged unlink, and restoration of the first persistence errno. Exact-head USB storage #52588303438 was IN_PROGRESS in the BusyBox 1.24.2/Optware ash step at the last inspection; its first 23 regression steps passed. The earlier #52587866020 run on `cf0e0bf...` was cancelled when this checker correction superseded it.

- PID1 fallback WNOHANG liveness fix on `ceb3f5584b0ca68e3a7ad46b461e317989289532`: emergency-shutdown grace wait #52584780632 passed exact-head GNU89/ASAN/UBSAN and source-contract checks.

- PID1 recovery-shell fallback defect: when queued-work signal-mask construction fails, SIGCHLD handler installation has also failed (so normal-context WNOHANG polling is active), and recovery-shell `fork()` fails, the fallback branch previously slept and unconditionally continued its inner wait loop. That skipped the outer loop's child reaper indefinitely while fork continued failing. The current source slice adds a policy gate that breaks to the bounded WNOHANG reaper only when polling is active and no console child was published, plus a GNU89 policy regression and source-order contract. Exact-head PID 1 emergency shutdown grace-wait run #52584780632 completed SUCCESS on `ceb3f558...`.

- VPN server callback error paths have been hardened: `ipup_vpns_main()` checks lifecycle-lock release after peer validation, malformed lease identity, callback-mode snapshot and lease-lock acquisition errors; release errors are normalized/logged while preserving the primary errno. Firewall-add and lease-append cleanup also check lease/lifecycle lock releases.
- VPN lease inventory cleanup now checks close/unlock failures in `clear_vpns_lease_file()` and append/rollback cleanup in `append_vpns_lease_record()`/`rollback_vpns_lease_append()`. The current commit extends the same rule to `vpns_prune_lease_file()`, including source/output stream closes, source/temp descriptor closes and staged temporary-file unlink. Cleanup-only failure is returned; a prior parse/I/O failure remains authoritative.
- Added regressions for first-error precedence through callback lock release, lease clear, append/rollback and prune cleanup. `scripts/check_vpn_server_lifecycle.py` enforces cleanup status, diagnostic and restore ordering.
- AP bridge startup was also fixed on SHA `0b40663a79dc7a9135ffa850110e8ef97a653436`: five 5GHz/2.4GHz main/guest/iNIC guest-VLAN paths now preserve concrete bridge-membership negative status through startup rollback rather than returning aggregate `-EIO` or discarding the result.
- WAN macro link fix on SHA `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c`: moved `RC_WAN_LOGMESSAGE` to unconditional file scope before the GMAC2-only guard, addressing XY-C1's earlier undefined-symbol failure.
- Pre-unit WAN startup aborts now save the first errno before `wan0_err` NVRAM publication and restore it after marker write/logging; the source checker and `service_start_status.c` regression cover this ordering.
- `launch_wan_pppd_locked()` now checks the stream-close result when rejecting unsafe/oversized PPP options, reports a secondary close error, continues deleting the invalid credential-bearing options file and restores the original parser errno. `ppp_options_file_abort_close()` has an injected-EBADF unit regression and an Actions source contract.
- `write_pppd_ras_conf()` also checks the stream close when rejecting unsafe USB-modem credentials; it logs secondary close failure and preserves the validation errno before retrying peer-file removal. Its call site is checked by the PPP options source-contract workflow.
- `launch_wan_modem_ras()` now uses the bounded EINTR-retrying peer-file removal helper for failed pppd launch, node-metadata error and stale-peer cleanup. The PPP source contract requires the shared helper at all three call sites.
- `fill_static_ethers()` now reports failed closes of staged DHCP-host, ethers and static-host streams on preparation failure while preserving the original staging/publish error. Its cleanup errno policy has focused C regression coverage and the DNSMasq lifecycle source checker enforces the checked close and diagnostic. It now also receives and logs close failures for any still-unprocessed staged stream that the set publisher must close after a different member fails publication; the original publication errno remains primary. `start_xupnpd_locked()` now uses the pair cleanup-status companion for its two-file Lua publication and logs the secondary close errno without replacing the primary publication errno.
- `storage_save_time()` now checks temporary stream/descriptor close and staged unlink after write/sync/rename failure, logs secondary cleanup errors and restores the original persistence errno. Its first-error policy regression is extended and the timezone workflow compiles/runs the GNU89/ASAN/UBSAN storage-time test.
- `miniupnpd_lan_interface_check_live()` now checks the probe socket close after both ioctl failures, non-IPv4 validation and a normal readiness read. It logs secondary close failures, preserves primary ioctl/family errno, and downgrades an otherwise READY interface to UNAVAILABLE if close fails; daemon policy tests and the MiniUPnP source checker cover it.
- The first exact-head DNSMasq lifecycle run #52577014143 failed only at the new Python source checker because its function/failure-label delimiters were over-escaped. The checker fix is now anchored on the unique function signature and uses the proper newline literal; rerun required.
- Process lifecycle fail-closed #52584781035 on `ceb3f5584b0ca68e3a7ad46b461e317989289532` failed only in `scripts/check_process_lifecycle_integration.py`: its XUPnP assertion still required the legacy `dnsmasq_file_publish_pair()` call after `start_xupnpd_locked()` correctly moved to the cleanup-status companion. This checker-only correction is the current slice; exact-head rerun is pending.
- PPP options file stability #52577394107 completed SUCCESS on `a456c3c19ebc91ca01d5fc685893eb750f476dfc`; USB modem WDM/NDIS identity #52578603471 completed SUCCESS on `1aa9ef0fc880c9d9fbd61f950422052cc7f507e8`. XY-C1 #52578603630 remained in progress on `1aa9ef...` at last inspection; successor XY-C1 run #52579716220 is queued on `0906ce43be48faea84d1b8e3e6c2f80233413ea2`. The earlier USB/XY contract failures on `e239d26...` and `3c53717...` were stale raw-unlink assertions fixed by the checker update.

- The timezone workflow's push path filter included `storage_time_file_policy.h` and `tests/storage_time_file_policy.c`, but its pull-request filter omitted both. The current checker/workflow slice closes this PR-only test-trigger gap.

- DNSMasq lifecycle #52580664329 on `cd94b828...` passed the staged-file C regression under ASAN/UBSAN and the XUPnP config-pair checker, then failed at the stale inline static-host publisher assertion. This was the next checker updated in the current commit; exact-head rerun is required.


- MiniUPnP LAN probe close checker had a whitespace-normalization defect: it compared a compacted C helper body against an expected token that still contained argument spaces. The production close-error helper and policy regression are already correct; this checker-only slice normalizes the expected token to the same compact form. Exact-head MiniUPnP/HTTPD Actions on the current SHA must confirm the correction.

- WAN DHCP callback and WAN VLAN setup checks still had stale startup-cleanup assumptions after the WAN callback API change: both inline DHCP workflow assertions and `scripts/check_wan_vlan_setup.py` expected `remove_cb_links()`, while startup rollback now calls `remove_cb_links(1)` to remove all callback links. Both source contracts now require the explicit remove-all argument.

- The process-lifecycle integration source contract also retained the obsolete zero-argument `remove_cb_links()` assumption. Its failing exact-b099 assertion at line 2512 is now updated to accept the status-aware call while requiring `wan_teardown_wpacli_callback_remove_allowed()` to remain in the stop path; this does not weaken the EAPOL/interface shutdown gate.

- The WAN route-status inline source contract still assumed unconditional `remove_cb_links()` and the old `remove_cb_links(void)` signature. It now requires the status-aware `wan_teardown_wpacli_callback_remove_allowed(ifdown_status,eapol_stop_status)` call, the `remove_cb_links(int remove_wpacli)` helper, and both startup remove-all invocations.

- The first WAN route workflow edit placed one new Python assertion at column 1 instead of inside the YAML `run: |` block. That made the workflow fail before creating any job on SHA `7dc9e71073d3f0c9980f5de0a7af6d2eaef47c37`; the assertion is now indented consistently with its surrounding block. The semantic callback-policy checks are unchanged.

- The first process-integration checker adjustment left one second assertion in the same WAN teardown section requiring the old exact `callback_cleanup_status = remove_cb_links();` text. The exact-b098 Process lifecycle failure was at this line (2684); the final assertion now checks the status-aware call prefix while the earlier policy-helper assertion guards selective WPACLI retention.

- Watchdog wireless scheduler reload-marker reset now checks back the marker when `nvram_set_int_temp(reload_key, 0)` reports failure. The NVRAM setter can report a late close/transaction-lock release error after its SET ioctl committed (the manual radio/guest path already uses checked readback for this ambiguity). If a checked read confirms the marker is zero, the watchdog invalidates radio/guest notification caches and proceeds; otherwise it preserves caches and retries on the next tick. Added GNU89 policy tests and exact source-order assertions.

- The scheduled-path readback fix above is now verified by exact watchdog run #52593462967 on `5ad6880c3991e114db2de9b285e3d911fe874c27`. A second failure mode was then traced in the signal-driven `watchdog_update_wireless_cache()` caller: it did not confirm whether a failed temporary NVRAM clear had nevertheless committed before publishing the fresh radio/guest cache. The current follow-up reuses the same checked-zero gate for this caller and adds explicit no-cache-mutation cases for unreadable/nonzero readback. Its exact-head watchdog/XY-C1 results remain pending.

- The scheduler-side failed-clear path now retains a per-band pending bit until a later checked marker read confirms zero. If both the initial write and immediate readback fail, a subsequent read of zero still triggers cache invalidation; a still-set marker retries the clear, and read errors retain the pending state. Added GNU89 policy tests and source-order contracts.

- New P1 storage/PID 1 defect: `on_deferred_hotplug_dev()` runs only from the `SIGALRM` branch after PID 1 may already have armed an earlier mdev, Optware or notification retry deadline in that same event-loop pass. Ten raw `alarm(5)` calls reset that shared timer and can postpone the earlier deadline. The current source follow-up switches these ten paths to exported `init_schedule_alarm_earliest(5U)`; it also runs the existing precise PID 1 timer policy regression on the storage Actions SHA and checks all ten call sites in the storage caller-graph contract.

- A call-graph follow-up found two additional raw `alarm(5)` calls below the same PID 1 dispatcher: `umount_ejected()` reaches `storage_schedule_ejected_cleanup_retry()` on lock/cleanup failure and `umount_ejected_locked()` after application restart failure. These execute from both SIGUSR1 notification handling and the SIGALRM hotplug dispatch. Both now use the same earliest-deadline helper, and the storage source contract verifies all three functions are free of raw timer resets.

- Optware's asynchronous result-channel poll in `common_ex.c::rwfs_optware_schedule_result_poll()` also used a lossy `alarm(5)` / remaining-whole-seconds / restore sequence. This runs from PID 1's boot and retry paths and can briefly replace an already armed fractional deadline. Replaced it with `init_schedule_alarm_earliest(5U)`, which uses the existing precise `getitimer()/setitimer()` shared timer policy and bounded fallback. Removed the now-unused integer-second policy helper/test, extended the RWFS integration checker, and aligned the storage workflow plus safe-remove checker with the PID 1 helper in all changed storage retry paths.
- The USB modem WDM/NDIS source contract also had two stale assertions: it omitted the leading `!` in the metadata parser's fail-closed missing-field predicate, then expected raw `alarm(5);` in PID 1 deferred hotplug. The new exact-SHA checker-only fix now requires `!have_pref || !have_devnum || !have_port_id` and exactly ten `init_schedule_alarm_earliest(5U)` calls with no raw alarm.

- Added a focused C regression that writes each incomplete metadata form (missing `pref`, `devnum` or `portid`) and verifies both `modem_node_file_read_identity()` and `modem_node_file_read_node_info()` return `EINVAL` while clearing all output fields. The independent modem/WAN checker now asserts the parser's three-field fail-closed condition and requires this test to be present and invoked. Touching the checker/test paths also causes the corrected USB modem workflow to run on the new source SHA.

- USB modem missing-field regression is closed at host level: exact SHA `318a3cb43187026026ac38294e2c34b56d35b518` WDM/NDIS identity #52598183627 completed SUCCESS; NVRAM #52598183540 and Process inventory/lifecycle #52598183631 also completed SUCCESS. XY-C1 #52598183626 was still building at last inspection; do not claim its TRX/artifact until the same run completes.

- New OpenSSH first-boot defect found and fixed in this checkpoint: `sshd.sh` passed no `-f` prefix to `ssh-keygen -A`, so keys were generated under OpenSSH's default `/etc/ssh` prefix while `sshd_config` points at persistent `$dir_storage`. Production now supplies `$dir_storage/ssh_host`; the host fixture models a distinct default prefix and requires the configured prefix. Inspect the exact-head SSH detached-daemon rollback workflow before treating this as verified.

- Exact SHA `725939e76d4c9a3b05830e59b3367a8aea516281`: DBDC #52597384557 and XY-C1 #52597384699 remained IN_PROGRESS. DBDC's JCG-Q10Pro TRX step had passed and artifact upload was running; JCG-836PRO was still cross-building. XY-C1 was still at Build. Other host regressions, including USB storage #52597384649, Process #52597384570 and NVRAM #52597384578, completed SUCCESS.

- Exact SHA `e10d22a90c2ab6a1211322fe860a365ff8845fc9` SSH detached-daemon run #52599412518 passed GNU89/ASAN/UBSAN daemon policy, detached rollback grace, SSH lifecycle lock and PID executable-identity checks. It failed only when the host-key persistence test directly executed the non-executable `sshd.sh` (exit 126, `Permission denied`); the test is corrected to run `sh "$sshd_script" start`. The production persistent-prefix fix itself was not reached by this first run, so its behavior remains unverified until the follow-up exact-SHA run passes.

- Exact SHA `b065e1c270c3ce4e882cf6eb5dbf1967a94e2b02`: SSH detached-daemon startup/rollback #52599782253 completed SUCCESS after the host-key persistence test was changed to invoke the non-executable shell script through `sh`. Process lifecycle inventory #52599782301 also completed SUCCESS. The XY-C1 run #52599412583 is still tied to production SHA `e10d22a90c2ab6a1211322fe860a365ff8845fc9` and was IN_PROGRESS at last inspection (Build XY-C1 active; TRX verification and artifact upload pending).

- VPN server lifecycle lock release currently retries injected/real `fcntl(F_UNLCK)` EINTR with a bounded retry policy and always attempts descriptor close; it preserves unlock errno over a later close error and returns a close-only error. Existing tests covered acquisition retries but not release unlock/close failure paths. The current follow-up adds injected EINTR, retry-exhaustion, unlock-error precedence and close-only error cases, and runs this GNU89 test under ASAN/UBSAN.

## Verification boundary

- Exact SHA `c76ab15335774600ac536203ec82867a5bbffd26`: Process inventory #52603137715 PASS; NVRAM audit #52603137674 PASS; HTTPD #52603137787 PASS; 802.1x #52603137729 PASS; MiniUPnP NFQUEUE #52603137703, UDP #52603137682, text input #52603137685, options #52603137633, SSDP #52603137836 and select descriptor #52603137819 PASS; AI handoff #52603137627 PASS. The larger Process lifecycle regression #52603137670 failed only at `check_process_lifecycle_integration.py` because two assertions still expected bare `dev_init.sh`; all preceding compile/injected process and service tests in that workflow passed, including PID-file identity tests. Both assertions are corrected here.
- Exact SHA `19f772a3d92a6b3c1eff23ccbb9b43462c1e1ca7`: Process lifecycle inventory #52603701711 PASS, proving the direct PID-file writer identity path; Service lifecycle ESRCH #52603700284 failed only because the new notification regression omitted `&context`, fixed in `b1dea87e60ee3f4159f1f40cda53425ebd2cc13f`. That compile-fix SHA's exact Service/Process workflows were still IN_PROGRESS at last poll.

- The first Service lifecycle ESRCH workflow for the PID-file-only target change (#52603700284, SHA `19f772a3d92a6b3c1eff23ccbb9b43462c1e1ca7`) stopped at GNU89 compilation: the new notification test omitted the required `&context` callback argument, so the signal number was passed in the context slot. Corrected the test invocation; production policy callback validation compiled through syntax parsing but the test suite had not yet executed.

- Exact SHA `9b79e91f040b931244a9a5ddcaf31097dcc61284`: Process lifecycle inventory #52602945039 PASS; shared procps PID scan fail-closed #52602945015 PASS; Service lifecycle ESRCH race #52602945174 PASS; VPN server lifecycle stability #52602945393 PASS. XY-C1 firmware #52602945315 and DBDC cross-build #52602944968 remained IN_PROGRESS at last inspection.
- Exact SHA `c76ab15335774600ac536203ec82867a5bbffd26`: Process inventory upload #52603137715 PASS; Process lifecycle regression #52603137670 was still IN_PROGRESS (checkout complete; process-consumer inventory step active); AI handoff #52603137627 and NVRAM audit #52603137674 were still IN_PROGRESS. 802.1x #52603137729, MiniUPnP NFQUEUE #52603137703, UDP #52603137682, select descriptor #52603137819 and AP/router checked-consumer #52603137585 PASS. New callback-regression commit must be checked on its own SHA.

- Process lifecycle #52601651810 on SHA `31423e25771273a81967816387bc03323ba30c8a` failed at the root-run PID-file regression. `process_pidfile_write()` invoked a full procfs scan and got UNKNOWN/EAGAIN for PID 111 (`pidfile-test`) before it could publish its own record. The implementation now uses a targeted single-PID identity read; the next exact-SHA Process workflow must prove the fix.

- Exact SHA `31423e25771273a81967816387bc03323ba30c8a`:
  - PASS: Process lifecycle inventory #52601651671; 802.1x #52601651816; MiniUPnP NFQUEUE #52601652207, SSDP header #52601651856, UDP datagram #52601651809, network input #52601651778, options parser #52601651773, select descriptor #52601651762; HTTPD #52601651691; IAPP #52601651689.
  - FAIL (stale source contract): PID 1 mdev #52601651823 and AliyunDrive WebDAV #52601651780. Both invoked `check_dev_init_boot.py`; the first stale assertion expected the pre-absolute `dev_init.sh` command. The full seven remaining bare-path checks are corrected in this checkpoint.
  - FAIL (documentation size): AI handoff #52601651836 measured `REFACTOR_ROADMAP.md` at 132465 bytes against a 131072-byte hard cap. The three PID 1 headings added at the start of this session have been removed.
  - FAIL (separate process test): Process lifecycle #52601651810 reached the root-run PID-file identity regression, where `process_pidfile_write(stale_path, "pidfile-test")` failed after procfs scan UNKNOWN/EAGAIN for PID 111. Preserve this as an open investigation; the earlier inventory workflow is not a replacement for this regression.
  - IN_PROGRESS at last poll: XY-C1 #52601651803 and USB storage #52601651769. No firmware L3 claim.

- Exact SHA `6125bd356d18d4d6ba253b094bf7bef6a057e4e1` added the trusted PATH prologue but accidentally changed `dev_init.sh` from executable Git mode `100755` to `100644`. The current follow-up restores `100755` and adds an executable-mode source-checker assertion. Treat SHA 6125 as superseded; validate the repaired follow-up SHA only.

- Exact SHA `d291635901ff6861ca68c826c0e9c1071a5c26f3` triggered 23 push workflows after the PID 1 absolute-entry-path fix. At first inspection, Process lifecycle inventory #52601030655, Process lifecycle regression #52601030715, PID 1 emergency shutdown #52601030654, PID 1 notification queue #52601030644, XY-C1 #52601030793 and dependent host/DBDC workflows were QUEUED or PENDING; no PASS is claimed. The present PATH-prologue follow-up supersedes that source SHA and requires exact-head reruns.

- Exact SHA `ae96669c8465de9ed7be508e37e8b727cda7d6de` added VPN lifecycle-lock release error injection and ASAN/UBSAN coverage. At the last poll, VPN server lifecycle #52600875037, Process inventory #52600875012, XY-C1 #52600874990 and the linked MiniUPnP/DBDC/802.1x/NVRAM/HTTPD/AP-router checks were IN_PROGRESS or QUEUED; no PASS is claimed yet.

- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: WAN route #52595970290, WAN DHCP #52595970161, Firewall Startup #52595970260, Process inventory/lifecycle #52595970153 and AI handoff #52595970191 completed SUCCESS.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: HTTPD Authentication/Security #52595970090 FAILED at the storage safe-eject timer contract because it still expected raw `alarm(5);` in three helpers now using PID 1's earliest-deadline API. The current workflow-only correction checks `init_schedule_alarm_earliest(5U)` and rejects the old raw call in each path.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a`: USB modem WDM/NDIS identity #52595970169 FAILED only in its source-contract step: the checker omitted the leading `!` in the preferred-field guard and still expected raw `alarm(5);` in deferred hotplug. Both stale assertions are corrected in the current checker-only follow-up.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: XY-C1 firmware validation #52595970175 was IN_PROGRESS at the last inspection. No current-SHA Build/TRX/artifact conclusion is claimed.
- Earlier exact SHA `286c8fe3a8b74af304801fea301de11782069bec`: Firewall startup was blocked by the obsolete alarm assertion before the checker-only correction in `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`; no separate runtime failure was reported in that step.
- Earlier exact SHA `c3167265e5332f29249b0862d6a2e807fc6cd5f4`: Watchdog signal lifecycle and process inventory host regressions completed SUCCESS.
- Earlier exact SHA `b0997cf8f87ab53bfa4122cfb964fd976081c10d`: XY-C1 Build/TRX/artifact completed SUCCESS with a 13,070,026-byte artifact; it predates the later watchdog and PID 1 source changes and does not validate them.
- No physical-router L4 test was run.

- Exact SHA `d604a7786cee02d817e910340aefeafb386699be`: storage workflow syntax #52595063629 and Process inventory #52595063620 completed SUCCESS; NVRAM audit #52595063621 completed SUCCESS. XY-C1 #52595063698 failed at a stale modem/WAN source assertion requiring raw `alarm(5);` in the deferred hotplug function; compile/build/TRX were skipped, not failed. USB storage #52595064009 was cancelled when the follow-up commit superseded it.
- No physical-router L4 test was run.

## Exact first action for the next GPT

1. Inspect exact-SHA Process lifecycle and Service lifecycle ESRCH runs after the absolute `/sbin/dev_init.sh` checker correction and the `&context` test fix. Require all GNU89/ASAN/UBSAN policy binaries and the Python source-contract checker to pass.
2. Diagnose any remaining exact-head failure from its job log. In particular confirm the PID-file-only target stop and notification cases execute with `ops->scan == NULL`, and the Process integration checker accepts both PID1 absolute path variants.
3. Continue P1 caller-backed service/PID 1 lifecycle work while independent firmware builds run. Frozen backup remains immutable; physical-router L4 is NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
