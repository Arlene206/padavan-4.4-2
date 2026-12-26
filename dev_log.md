## 2026-12-26 — Label lifecycle lock failures as errno

- Inspected the service lifecycle lock diagnostics across logger, infosvr, crond, networkmap, telnetd, SSH, HTTPD, rstats and LLTD. Their `%d` arguments are captured lock-acquisition or lock-release errno values, not daemon operation statuses; the old `status=%d` labels were misleading.
- Changed 37 lifecycle lock diagnostics to `errno=%d` and updated the rstats lifecycle-lock source contract. The Process lifecycle checker now rejects stale status labels and explicitly requires representative acquire/release messages to expose errno.
- No lock behavior, failure return, or retry semantics changed. Exact-SHA Process lifecycle and XY-C1 Actions are pending; no local firmware/router test is claimed.
## 2026-12-26 — Correct process-inventory diagnostic labels

- The syslogd, klogd, telnetd and SSH startup probes convert process inventory scan failures into a stable errno (using `EIO` when no concrete errno is available), then pass that normalized errno to the logger. Their messages incorrectly called the value `scan_error`, even though it was no longer the raw scan result.
- Renamed those four placeholders to `errno=%d` and strengthened both process-lifecycle and SSH source checkers to verify the corresponding normalized errno argument.
- No launch, retry, rollback or startup policy changed. Exact-SHA Actions remain the validation gate; no local firmware build or physical-router run is claimed.
## 2026-12-26 — Label readiness errno accurately for rstats and LLTD

- The rstats and LLTD readiness-probe failure messages passed the saved errno value but labeled it `status=%d`. This could mislead diagnosis because the wait status and the positive errno are distinct.
- Renamed those two placeholders to `errno=%d`; the numeric arguments and failure/rollback behavior are unchanged. Tightened the Process lifecycle checker to verify the updated label and saved errno argument.
- Exact-SHA Process lifecycle validation is pending. No local firmware build or router runtime is claimed.
## 2026-12-26 — Preserve detect_link and detect_internet boot failure diagnostics

- Both detached-monitor start functions restore their original launch/readiness errno after rollback. `init_router()` then logged only the integer return status, discarding the errno that the callees deliberately preserved and making exec/readiness failures less diagnosable.
- The boot caller now snapshots errno immediately after each start operation and includes it in the corresponding detect_link/detect_internet failure log. Boot readiness aggregation and network service ordering remain unchanged.
- Extended the Process lifecycle source checker to require immediate snapshots before logging and both status/errno arguments. No local firmware build or physical-router test is claimed.
- Exact-SHA Process lifecycle and XY-C1 Actions are pending after push.
## 2026-12-26 — Preserve SSH launcher errno across failure logging

- `start_sshd_with_mode()` called `logmessage()` before `sshd_start_failure_recover()` captured errno. Since the recovery helper treats its entry errno as the primary launcher failure, logging could replace the original exec/wait cause and make rollback report a logging-side error.
- The caller now converts the launcher failure into a stable errno immediately, restores it across the diagnostic, logs status plus that errno, then restores it again before entering the rollback helper.
- Extended `check_sshd_firewall_status.py` to enforce capture → restore → log → restore → recovery ordering and both diagnostic arguments. The SSH workflow already runs this checker and watches `services.c`.
- Exact-SHA SSH/Process Actions must validate the change. No local cross-compile, firmware image or router runtime is claimed.
## 2026-12-26 — Expose saved errno in optional-daemon launch diagnostics

- Auditing errno-aware start/rollback paths found several launch failures that already captured errno before logging and passed it to rollback, but emitted only the status: crond, networkmap, telnetd, rstats and LLTD. Telnetd's process-inventory preflight abort also restored its error but omitted it from the message.
- Updated these six diagnostics to include the captured errno without changing startup, retry, rollback or daemon-presence policy.
- Extended the Process lifecycle source checker to assert capture-before-log, both logger arguments and rollback ordering for all affected launcher paths. The existing workflow watches both `services.c` and the checker.
- Exact-SHA Actions are pending after push. No local cross-build, firmware image build or router runtime is claimed.
## 2026-12-26 — Capture syslogd launcher errno before logging

- The syslogd failure branch called `logmessage()` before reading `errno`; logging can overwrite errno, so the subsequent rollback received an unrelated or zero cause. It now maps the launcher failure with `rc_service_start_failure_errno()`, restores that errno, logs status and saved errno, then performs rollback.
- The klogd path already saved errno before logging, but omitted it from the diagnostic; its launcher log now includes the captured errno too.
- Extended the Process lifecycle integration checker to assert exact call → capture → restore → log → rollback ordering for syslogd and capture-before-log/errno arguments for klogd. The existing workflow tracks the modified source and checker.
- No cross-compile or router runtime test is claimed; exact-SHA Actions will provide the available regression verification.

## 2026-12-26 — Preserve errno for ttyd boot startup and containment

- The notification queue workflow caught a boot path where PID 1 captured `ttyd_start_errno` from both `start_ttyd()` and the firewall-rejected `stop_ttyd()`, and aggregated it with `rc_service_start_status_with_errno()`, but the failure diagnostic printed only status.
- Updated the ttyd failure log to include saved errno. Replaced the workflow's retired single-status/first-status source check with assertions for the paired declaration, independent clear/capture on start and containment branches, both-value logging and errno-aware aggregation.
- Exact-SHA Actions must verify the updated source contract. No local firmware build or router test is claimed.

## 2026-12-26 — Fix whitespace normalization in MiniUPnP source checker

- The first MiniUPnP revalidation after the log improvement failed inside the checker itself: it removes all whitespace from the C source into `compact`, then searched that normalized string for a message literal that still contained spaces. The source log and saved errno arguments are correct.
- Updated the expected literal to the whitespace-free form produced by the checker. The existing assertion still checks that status and the captured errno are both passed to the log.
- Checker-only correction; exact-SHA MiniUPnP workflow remains to be rerun.

## 2026-12-26 — Align SSH firewall checker with shared timeout-errno restoration

- Exact-SHA process inventory/fail-closed run on 38782 passed the SSH tri-state policy unit test and firewall shutdown source check, then failed only because `check_sshd_firewall_status.py` still expected a direct `errno = ETIMEDOUT` assignment.
- The SSH start path calls `rc_service_lifecycle_restore_errno(ETIMEDOUT)` before rollback so the timeout errno survives cleanup/logging. Updated the checker assertion and its ordering lookup to the shared helper contract; production code was already correct.
- The next exact-SHA process lifecycle run must validate this checker-only correction. No local firmware build or router run is claimed.

## 2026-12-26 — Remove duplicate stale Copyscripts declaration checks

- Exact-SHA 38782 run failures in both PID 1 mdev security and AliyunDrive WebDAV lock provisioning reduced to the same duplicated assertion in `check_dev_init_boot.py`: three later sections still demanded `int copyscripts_status = system(...)`, despite the errno-preserving declaration/capture/normalize block already being asserted earlier in that checker.
- Updated all three duplicate declaration expectations to the current status/errno pair. The full call → saved errno → normalization → diagnostic → boot aggregate ordering check remains in place; no production code change was necessary.
- The checker runs in both workflows, so a new exact-SHA push will retest both paths. Earlier dev_init shell policy cases passed on 38782; only this duplicate source assertion failed.

## 2026-12-26 — Correct IPTV proxy errno declaration source assertion

- The earlier Firewall Startup Stability run passed the VLAN, IGMP proxy, IPTV NVRAM and ZeroConf regressions, then failed because `check_iptv_proxy_lifecycle_lock.py` looked for a standalone `int udpxy_start_errno;` declaration. The actual function correctly declares it in the combined local declaration `int lock_fd, status, readiness_status, udpxy_start_errno;`.
- Updated the checker to validate the real declaration while retaining its existing checks for saved errno capture, status normalization, and serialized proxy starts.
- No production behavior changed. The checker is already in the firewall workflow path filter; exact-SHA workflow validation is pending.

## 2026-12-26 — Make infosvr launcher errno visible and align its source contract

- The infosvr daemon launcher already mapped a failed `eval()` to a stable errno with `rc_service_start_failure_errno()` and passed that errno into rollback. Its failure message displayed only the raw launcher status, hiding the cause. Updated the log to include the normalized/saved errno.
- The previous lifecycle checker expected a direct `start_errno = errno` assignment, but the real implementation deliberately distinguishes positive wait statuses (mapped to `EIO`) from a negative launch result (mapped from the saved errno). Updated the checker to assert that mapping and the errno-bearing log arguments.
- Rollback and optional-daemon failure semantics are unchanged. Exact-SHA infosvr workflow must validate the checker update; no local firmware/router test is claimed.

## 2026-12-26 — Include captured errno in VPN server boot failure diagnostics

- PID 1 already clears/captures errno around `start_vpn_server()` and preserves it in `rc_service_start_status_with_errno()`, but the boot diagnostic omitted the captured value. Updated the message and arguments to report both status and errno.
- Updated the VPN lifecycle source contract to require the errno-bearing log while retaining its existing checks for the immediate capture, errno-aware aggregation and no legacy first-status merge.
- This addresses the earlier VPN workflow failure at the matching stale logger contract and makes launch failures diagnosable. No VPN lifecycle semantics changed; exact-SHA VPN Actions must confirm. No local build/router test is claimed.

## 2026-12-26 — Include saved errno in rejected-boot MiniUPnP containment log

- The firewall/WAN-rejected boot path calls `stop_upnp()`, snapshots its errno, and includes it in the errno-aware first-error aggregate, but the diagnostic displayed only the status. Updated the log to include the captured errno as well.
- Updated `check_miniupnpd_boot_errno.py` to require both values and preserve the capture → diagnostic → aggregation order. This also fixes the ValueError in the earlier MiniUPnP workflow run, which expected the shorter obsolete message.
- No lifecycle policy changed. Exact-SHA MiniUPnP Actions must confirm the new source contract; no local firmware/router test is claimed.

## 2026-12-26 — Update notification queue HDD tuning contract for errno normalization

- Exact-SHA PID 1 notification queue run failed in its embedded production-source assertion because it still expected the removed inline `int hddtune_status = system(...)` and raw status-argument form. `RCN_RESTART_HDDTUNE` already captures errno immediately, normalizes negative launcher failures, and logs both status and errno.
- Replaced that stale workflow assertion with ordering checks for clear → system call → errno capture → normalization → diagnostic → notification-result merge. It also retains the invariant that page-cache reclaim follows the notification action result.
- This is checker-only; the production path is unchanged. The workflow watches itself, so a new exact-SHA run will re-evaluate the contract. No local workflow execution is claimed.

## 2026-12-26 — Update PID 1 boot checker for errno-preserving system helpers

- Exact-SHA run `52004202598` ("PID 1 mdev hotplug configuration security regression") passed all eight compiled policy tests, then failed in `scripts/check_dev_init_boot.py:821` because it still required the old inline `int copyscripts_status = system(...)` declaration. The production implementation now declares a status/errno pair, captures errno immediately, normalizes the result, and only then logs and aggregates it.
- Updated the dedicated boot checker to enforce the new CA preparation sequence and to cover the early `dev_init.sh` and emergency MTD reboot helper errno snapshots/normalization. Existing readiness gates remain unchanged. No production behavior changed in this checker-only commit.
- The mdev security workflow directly runs `check_dev_init_boot.py`; its next exact-SHA run will revalidate the updated source contract. The eight policy test PASS results are from SHA `df725241ef97cd2b3529ac53546b7a0a678191da`, whose overall workflow still had this checker failure. No local build or device test is claimed.

## 2026-12-26 — Align AdGuardHome boot contract with errno-aware fail-closed aggregation

- Exact-SHA run `52003920837` ("AdGuardHome config security regression") passed shell syntax, config permission/publication, lifecycle lock, DNS rollback, process identity and launcher tests, then failed its final source contract because `check_adguardhome_config.py` still expected the retired `rc_first_service_start_status()` call and a declaration containing only one status variable.
- Current `start_services_once()` already captures errno separately from both `start_adguardhome()` and the containment `stop_adguardhome()` path, then merges via `rc_service_start_status_with_errno()`. Updated the checker to validate both guarded branches, immediate errno snapshots, firewall gate ordering, diagnostics and the errno-aware first-error aggregate. No production behavior changed.
- The AdGuardHome workflow watches this checker, so a new exact-SHA run will revalidate the contract. The other passing shell regression results above are from the failed 9285 SHA; no local firmware or router test is claimed.

## 2026-12-26 — Align GPIO button lifecycle checker with errno-aware service aggregation

- Exact-SHA run `52003920829` ("GPIO button daemon startup and press timing stability regression") compiled and passed all four GNU89/ASan policy tests, then failed its source checker at `check_gpio_btn_lifecycle.py:209`. The assertion still expected the retired `rc_first_service_start_status(start_status, start_gpio_btn())` form.
- Current `start_services_once()` correctly clears errno, calls `start_gpio_btn()`, captures its errno immediately, and aggregates with `rc_service_start_status_with_errno()`; this preserves a negative launcher failure's actual errno while retaining the first failure. Production code was already correct; updated the checker to assert the current sequence and saved errno.
- The GPIO workflow watches `scripts/check_gpio_btn_lifecycle.py`, so this checker-only commit schedules an exact-SHA rerun. No local C compile or router test is claimed.

## 2026-12-26 — Preserve errno from PID 1 device initialization and emergency MTD helper

- PID 1's early `dev_init.sh` result and the conditional emergency `mtd_write -r unlock` fallback both came directly from `system()`. A shell-launch failure therefore surfaced as raw `-1`, while the logs lacked the saved errno; the device-init readiness gate correctly failed closed but its status was needlessly opaque.
- Both call sites now clear/capture errno immediately, normalize negative `system()` returns through `rc_service_start_status_with_errno()`, and log status plus the saved errno. Positive shell wait statuses remain authoritative. The existing router-ready and emergency reboot fallback decisions are unchanged.
- Extended the Process lifecycle checker to enforce capture/normalize/log ordering for both call sites. The workflow already path-filters `init.c`; the shared status helper's GNU89 regression covers errno normalization. No local compile, firmware build, or physical-router test is claimed.
- Parent main: `9285bfd42a8509d62951d4c7c2fdac1db732a716`. Inspect exact-SHA Process lifecycle and XY-C1 Actions after push.

## 2026-12-26 — Report saved errno in wireless and boot IAPPD system diagnostics

- The 5 GHz/2.4 GHz wireless radio restart paths already normalized a failed `system()` call into negative saved errno, but their log messages still mislabeled that value as a shell wait status. PID 1's initial IAPPD restart, `xt_TPROXY` module load, and IAPPD post-start test also captured errno for aggregation while omitting it from diagnostics.
- Updated all five log messages to report both status and the immediately saved errno. No restart policy or aggregation semantics changed: wireless still uses its negative-error fail-closed convention, and boot still uses the errno-aware first-error aggregate.
- Extended the Process lifecycle checker to verify each diagnostic passes the saved errno. The existing workflow already tracks both source files and runs this checker. No local compile, firmware build, or physical-router test is claimed.
- Parent main: `835c33a3a98fd40d3c7457153ef68b9bc010b67a`. Inspect exact-SHA Process lifecycle, wireless and XY-C1 Actions after push.

## 2026-12-26 — Preserve errno in post-commit LAN DHCP IAPPD restart diagnostics

- After a BOUND/RENEW transaction commits the lease to kernel state and NVRAM, `udhcpc_lan_bound()` runs `system("/usr/bin/iappd.sh restart")` as an ancillary roaming notification. A shell launch/wait failure returned `-1`, which the old message mislabeled as a wait status and did not associate with the underlying errno.
- The callback now clears/captures errno immediately and normalizes the result through `rc_service_start_status_with_errno()` before logging both status and errno. It intentionally does not fail the already-committed DHCP callback: BusyBox's in-memory lease must remain aligned with the committed kernel/NVRAM lease.
- Extended the Process lifecycle checker to enforce capture/normalization-before-log and the successful post-commit callback contract. No local compile or router test is claimed.
- Parent main: `861f6f2b9a22054813794732cb8a2a82e3b19ddc`. Exact-SHA Process lifecycle and WAN DHCP callback Actions must be checked after push.

## 2026-12-26 — Repair stale SSH readiness timeout source contract

- Exact-SHA run `52003102978` ("PID 1 notification queue stability regression") failed in its production-source contract step, after all seven compiled C policy regressions passed. The traceback identified an obsolete checker expectation for `errno = ETIMEDOUT;`.
- `start_sshd_with_mode()` now correctly calls `rc_service_lifecycle_restore_errno(ETIMEDOUT)` before invoking `sshd_start_failure_recover()`; that helper snapshots/restores the failure cause around rollback and logging. The production behavior was already correct; only the workflow assertion had drifted.
- Updated the workflow to assert the shared errno-restoration contract instead of the removed direct assignment. Revalidation is required on the next exact SHA; no source code change or local workflow execution is claimed.

## 2026-12-26 — Preserve errno from deferred HDD tuning system call

- The `RCN_RESTART_HDDTUNE` handler uses `system("/sbin/hddtune.sh")` and merges the result into the notification action. A shell launch/wait failure returns `-1`; the old code logged that as a wait status, discarding the immediately available errno.
- The handler now clears and captures errno, normalizes negative `system()` results with `rc_service_start_status_with_errno()`, and logs the normalized status plus saved errno before merging the result. Page-cache reclaim still runs independently and the notification remains pending on any failure.
- Extended the Process lifecycle checker to enforce call/capture/normalize/log/merge ordering. Existing GNU89 policy coverage verifies negative-status errno mapping and first-error preservation.
- Parent main: `1d637223cf1a408f19be2119757dc3eb36e1d23a`. Exact-SHA Process lifecycle and XY-C1 runs must be checked after push; no local compile or target runtime is claimed.

## 2026-12-26 — Preserve CA trust-store preparation errno during PID 1 boot

- `init_router()` installs the firmware CA trust store with `system("/usr/bin/copyscripts.sh")` before user autostart. The old caller merged the raw `system()` result: a shell-launch/wait failure returned `-1`, so the boot first-error state lost the underlying errno even though later diagnostics and startup work continued.
- The call now clears and captures errno immediately, normalizes negative system results through `rc_service_start_status_with_errno()`, and only then logs and merges into `boot_services_status`. Positive shell wait statuses remain unchanged; negative launch failures preserve errno or fall back to `EIO`.
- Extended the Process lifecycle source checker to assert clear → call → capture → normalize → log → aggregate order. The shared GNU89 `service_start_status.c` regression already exercises first-error/errno normalization; no workflow edits were needed because `rc.c` and the checker are already path-filtered.
- Parent main: `21c86895ee810eeef5fc85b2d3e173953688a600`. Exact-SHA Process lifecycle and XY-C1 validation must be inspected after push; no local compile, firmware build or physical-router result is claimed.

## 2026-12-26 — Preserve IAPPD system errno during wireless radio restarts

- Both `restart_wifi_wl()` and `restart_wifi_rt()` call `system("/usr/bin/iappd.sh restart")` after radio restart and feed the raw result into `wireless_radio_restart_status()` after logging. If the system call fails to spawn/wait, it returns `-1` with errno; the old path kept only `-1` and diagnostics could overwrite the underlying error.
- Added `wireless_restart_system_status()`: nonnegative wait statuses are unchanged, while negative system results become negative saved errno (or `-EIO`) to preserve wireless restart's negative-error/fail-closed convention. Both band call sites now clear/capture errno immediately and normalize before logging/aggregation.
- Added GNU89 regression cases for success, positive wait status, negative errno mapping, and fallback. Extended the Process lifecycle source checker and workflow to compile/run the test with ASan/UBSan and watch its path.
- Parent main: `7e68eb61a60f8d188984c4fc7d0f166a783c89ee`. Exact-SHA Process lifecycle inventory/fail-closed, Wireless radio state, XY-C1 and related lifecycle Actions must be checked after push. No local test, firmware build or physical-router result is claimed.

## 2026-12-26 — Preserve IAPPD shell-launch errno during LAN restart

- `full_restart_lan()` used `system("/usr/bin/iappd.sh restart")` as the final LAN-restart operation. POSIX `system()` can return `-1` with errno when it cannot start or wait for the shell; the old first-error recorder stored raw `-1`, and subsequent HTTPD notification work could replace errno before the caller observed the result.
- The call now clears/captures errno immediately and normalizes the status through `rc_service_start_status_with_errno()` before logging/recording. Normal positive shell wait statuses are unchanged; negative launcher failures become the saved errno or `EIO`.
- Extended the existing Process lifecycle checker to assert the call/capture/normalize/record ordering. The workflow already runs this checker and watches `net_lan.c`; the GNU89 service-start regression exercises the normalization helper.
- Parent main: `9c975a1150eb8ea383d057b779c48f71c31d19b2`. Exact-SHA Process lifecycle/fail-closed and XY-C1 results must be checked after push. No local test, firmware build or physical-router result is claimed.

## 2026-12-26 — Harden LAN bridge STP and forward-delay status boundaries

- PID 1 now clears/captures errno around the boot-time `br_set_stp()` and `br_set_fd()` setters and uses the shared errno-aware aggregate; the Process lifecycle checker asserts the ordering.
- Later inspection showed `fput_string()` returns positive errno for `fopen()` failures, while these callers pass fixed validated bridge/interface names. No negative sysfs-write failure was demonstrated. Record this as defensive status-boundary hardening, not a confirmed reproduced failure.
- The checked `service_nvram_match_status()` path returns positive errno-style status, so it did not require the same change.

## 2026-12-26 — Repair compact-source assertions in 802.1X lifecycle checker

- The 802.1X production fix `9521ba3bbb070570319eb9d911546931a6411e27` was pushed and the exact-SHA Actions query showed 51 queued and 3 pending, with no completed run. Its Process lifecycle and XY-C1 checks had not reached a conclusion.
- Review of the newly extended checker found that its whitespace-compaction helper also removes spaces inside C string literals. Corrected the expected compact forms for the authenticator failure diagnostic and `iwpriv` command format strings; no firmware source changes were needed.
- This is a test-contract correction only. Validate its own exact SHA and then resume the 802.1X/Process lifecycle run inspection. No local script execution, local compile, firmware build or physical-router test is claimed.

## 2026-12-26 — Preserve 802.1X authenticator errno through radio startup and PID 1

- Confirmed a result-loss path in both `start_8021x_wl()` and `start_8021x_rt()`: the `eval()` authenticator launch could return a negative legacy result with errno, then logging and two subsequent RSSI `doSystem()` calls ran before the wrapper returned. The first-error merge retained the negative value but not the launcher errno.
- Both band launchers now clear/capture errno around `eval()` and normalize the result before logging. The two RSSI `doSystem()` results per band are also captured and normalized before diagnostics, preserving each operation's cause and the first-error result.
- PID 1 now snapshots errno immediately around each 5 GHz/2.4 GHz wrapper, keeps the existing authenticator/radio rollback order, and aggregates using `rc_service_start_status_with_errno()`.
- Extended the existing Process lifecycle integration checker to enforce both bands' launch/RSSI capture ordering and PID 1 aggregation. The existing GNU89 `service_start_status.c` regression covers the errno-aware aggregator; the workflow already runs the checker and tracks all touched source paths.
- Parent main: `f463162f4fef225f03714437f81b9f81b725d199`. Exact-SHA Process lifecycle/fail-closed, XY-C1, GPIO, MiniUPnP, WireGuard, VPN and IPTV workflows must be checked after push. No local test, firmware build or physical-router result is claimed.

## 2026-12-26 — Preserve IPTV proxy launcher errno across nested boot aggregation

- `start_udpxy_locked()` and `start_xupnpd_locked()` return a failed `eval()`/daemon readiness result unchanged after rollback while restoring the launch errno. The old combined `start_iptv_proxies()` wrapper raw-merged UDPXY and XUPnPD; if the first failed and the second succeeded/failed, the first negative status could survive while its errno did not. The PID 1 caller also raw-merged the combined result.
- Both child starts now clear/capture errno and aggregate through `rc_service_start_status_with_errno()`, preserving the first error while still trying the second independent service. PID 1 captures the combined wrapper result and uses the same errno-aware aggregate.
- Fixed `net_iptv_proxy_lifecycle_lock_finish()` to restore the captured lock-release errno after logging before returning `-1`; otherwise diagnostics could replace the release cause. Extended the existing IPTV source checker and GNU89 service-start policy test for nested aggregation and first-error preservation.
- Parent main: `f704de5c640aab8e2e07eed87ad5941bf98f6b56`. Exact-SHA Process lifecycle/IPTV source-contract and XY-C1/GPIO/MiniUPnP/WireGuard/VPN Actions must be checked after push. No local test, firmware build or physical-router result is claimed.

## 2026-12-26 — Preserve GPIO button startup errno through PID 1 boot aggregation

- A failed `eval("/sbin/gpio_btn")` enters the detached-daemon rollback helper, which intentionally returns the original negative launch status while restoring the saved startup errno. `start_gpio_btn()` then logged and returned that negative value; diagnostics could also overwrite errno. PID 1 previously merged the raw result and discarded the cause.
- Added `gpio_btn_start_failure_status()` to normalize a negative status to its captured errno (or `EIO`) before logging/return. Positive statuses and success remain authoritative. The PID 1 boot call now captures errno and aggregates with `rc_service_start_status_with_errno()`.
- Extended `gpio_btn_daemon_policy.c` for errno mapping/fallback and `check_gpio_btn_lifecycle.py` for normalize-before-diagnostic and boot aggregation ordering. The existing GPIO workflow already runs both under GNU89/ASan/UBSan/source-contract validation.
- Parent main: `97f267d5b0c27245a0dd0859ec6df060fc30afff`. Exact-SHA GPIO, Process lifecycle/fail-closed, MiniUPnP, WireGuard, VPN and XY-C1 Actions must be checked after push. No local test, firmware build or physical-router result is claimed.

## 2026-12-26 — Preserve MiniUPnP boot errno through PID 1 start and containment

- `start_upnp_locked()` can return the raw negative `_eval()` status with its captured errno restored; the lifecycle-lock finish wrapper preserves a nonzero operation status. PID 1 previously merged that value with `rc_first_service_start_status()`, losing the concrete errno. The firewall/WAN-rejected `stop_upnp()` branch also logged before the raw merge. Both branches now clear/capture errno around the public lifecycle wrapper and use `rc_service_start_status_with_errno()`, retaining first-error and firewall-gate semantics.
- Added `scripts/check_miniupnpd_boot_errno.py` to assert both start/stop capture paths, capture-before-diagnostic ordering, and errno-aware aggregation; the MiniUPnP daemon lifecycle workflow now runs this checker on the existing services.c path.
- The separately traced WAN `notify_run_detect_internet(60)` call was already safe: its helper snapshots and normalizes NVRAM/launch/signal failures to positive errno before returning, so no source change was warranted there.
- Parent main: `f0db316c1a80ea21d77efe7a6aef8f11ba8ac2da`. Exact-SHA MiniUPnP, Process lifecycle, WireGuard/VPN and XY-C1 Actions must be checked after push. No local compile, firmware L3 or physical-router L4 result is claimed.

## 2026-12-26 — Preserve VPN stop lock errno through PID 1 containment

- `stop_vpn_server()` restored the errno from the locked teardown path, but its public lifecycle-lock acquisition failure logged the ambient errno before returning `-1`. A logging call could overwrite the original error. The wrapper now normalizes and snapshots the lock error before logging, then restores it immediately before the return.
- The firewall/WAN-rejected boot containment branch also passed `stop_vpn_server()` directly to `rc_first_service_start_status()`, discarding a negative result's saved errno. PID 1 now clears/captures errno immediately around the stop, before the failure diagnostic, and uses `rc_service_start_status_with_errno()`. Positive wait/status results and the existing first-error rule are preserved.
- The VPN lifecycle source checker now verifies both the stop-wrapper diagnostic/restore ordering and the boot containment capture/aggregation. Parent main: `692506ef2932422a1c91ba97271d6ae89371e768`; exact-SHA VPN, Process lifecycle and firmware Actions are pending after commit. No local compile, firmware or router validation is claimed.

## 2026-12-26 — Preserve WireGuard launcher errno in PID 1 boot aggregation

- `start_wireguard()` and `stop_wireguard()` return the WireGuard shell-launcher result. A fork/wait failure can be `-1` with its cause in `errno`; the PID 1 boot caller previously logged and merged the raw status, losing that cause. Both firewall-authorized startup and firewall-rejected containment now clear/capture errno immediately around the launcher call and aggregate through `rc_service_start_status_with_errno()`. Existing firewall gating and first-error behavior remain unchanged.
- The dedicated WireGuard boot checker now verifies both capture-before-diagnostic paths and rejects raw aggregation. The existing GNU89 service-start policy regression covers negative status to saved errno mapping and preservation of the first failure.
- Parent main: `b51998e6a5f162f0e3f1697e2fc59a3469484533`. Exact-SHA WireGuard lifecycle, Process lifecycle and XY-C1 Actions for the resulting commit must be checked after push. No local compile, firmware L3, or physical-router L4 result is claimed.

## 2026-12-26 — Restore Process checker and add management-stop errno regression

- A previous management-stop source-check insertion truncated the final TPROXY regex assertion and duplicated the checker tail. Rebuilt `check_process_lifecycle_integration.py` from the verified intact `be591e4` blob; inserted the HTTPD/telnetd/SSH firewall-containment assertions with a line-index splice, avoiding broad text replacement. The current source has one copy of each downstream checker section and a complete TPROXY assertion.
- Production management-stop capture changes remain in `11b05b5`; this commit only restores/extends static regression coverage. Exact descendant Process lifecycle Actions are the verification source.

## 2026-12-26 — SSH errno restoration and cross-session handoff

- Commit `4b72d60e54e1e702637c1f1aa416d11a1175e139` restores saved SSH process-inventory, mode-switch/stop verification, and readiness-timeout errors after `logmessage()`, before returning or invoking startup recovery. Extended `check_sshd_start_rollback.py` with ordered source assertions for seven paths. This is a source-level reliability change; no hardware result is claimed.
- Exact push runs queried for this SHA: 50; state totals {"queued":40,"cancelled":10}. Do not mark the commit fully verified until all required exact-SHA workflows complete.
- Live main at handoff preparation: `11b05b534f5527ae583e0c3f7645b9ed7804a835`; Compare `4b72d60e` to live `main`: status=ahead, ahead_by=4, behind_by=0. Next: poll latest live-head Actions, then continue targeted inspection of lifecycle errno capture/restore paths.

## 2026-12-26 — Preserve stop errno when firewall rejection contains management listeners

- When firewall initialization is unverified, PID 1 actively stops HTTPD, telnetd and (when built) SSH. These public stop functions can return legacy `-1` when their lifecycle lock cannot be acquired/released, with the concrete error in `errno`. The containment branch logged each status and fed it to `rc_first_service_start_status()`, discarding the actionable cause.
- The three stop calls now clear and capture errno immediately before diagnostics and aggregate through `rc_service_start_status_with_errno()`. The Process lifecycle source checker verifies each call/capture/aggregate pair and ensures the previous raw helper is absent. Earlier boot errors still win; positive stop statuses remain unchanged.
- Parent main: `be591e43b0ebb8d3527c4123d347b9e84abe34b1`. Exact-SHA Process lifecycle Actions pending; no local compile or router test is claimed.

## 2026-12-26 — Repair IAPPD checker block after malformed replacement

- The first IAPPD/TProxy errno commit correctly changed the three C call sites, but a faulty text replacement duplicated the downstream portion of `check_process_lifecycle_integration.py` and left an unterminated regex assertion. Reconstructed the checker from the verified parent blob, then reapplied the complete IAPPD block with exact capture, aggregate, and negative-call assertions. The duplicate tail is removed.
- Production changes in `services.c` are unchanged. Exact-SHA Actions for `1ff4395` must be treated as untrusted/expected to fail at the Python checker; this repair commit is the first valid checker candidate.

## 2026-12-26 — Preserve errno from IAPPD and TPROXY system() boot commands

- PID 1 runs three synchronous commands during router startup: IAPPD restart, loading `xt_TPROXY`, and IAPPD post-start test. Each used `system()` and fed its result into the generic first-status helper. POSIX `system()` returns `-1` with errno on process creation or wait failure; the old caller retained only `-1` and then could further overwrite errno while logging.
- Each command now resets and snapshots errno immediately after `system()`, before diagnostics, then merges through `rc_service_start_status_with_errno()`. Positive shell wait statuses remain unchanged, and the first boot failure still wins. The Process lifecycle source checker validates capture/order/helper usage for all three commands and rejects raw first-status aggregation.
- Parent main: `0720c1a4f9c0ed5a55e3ea477ac88420f4d75d88`. Exact-SHA Process lifecycle and firmware Actions pending; existing generic boot errno regression covers negative-status mapping. No local compile or router validation is claimed.

## 2026-12-26 — Preserve errno for firewall-gated optional listener boot paths

- Four additional protected listeners had the same lossy PID 1 aggregation: AdGuardHome, AliyunDrive WebDAV, Shadowsocks, and ttyd. Their start/stop entrypoints include shell `eval()` launchers, so a fork/wait failure can return legacy `-1` with the concrete cause in `errno`.
- Each feature-gated boot block now clears and captures errno immediately in both the firewall-approved start branch and firewall-rejected containment stop branch, before diagnostics, then merges through `rc_service_start_status_with_errno()`. Process lifecycle checks all four branch pairs and rejects raw aggregation; AliyunDrive and Shadowsocks dedicated checkers were updated to verify the new contract.
- Parent main: `4b72d60e54e1e702637c1f1aa416d11a1175e139`. Exact-SHA listener, Process lifecycle and firmware Actions pending; no local compile, MIPS firmware build or hardware validation is claimed.

## 2026-12-26 — Preserve SSH process-inventory and mode-switch errno after diagnostics

- Reviewed `start_sshd_with_mode()` and `restart_sshd_unlocked()` after the boot aggregation changes. Several fail-closed inventory and stop-verification paths set `errno`, called `logmessage()`, then returned `-1` or entered rollback; this could replace the process-scan/stop error with a logging-side errno before PID 1 captured it.
- Snapshot the computed error in local variables where the branch has multiple possible causes; restore it with `rc_service_lifecycle_restore_errno()` after diagnostics and immediately before returning or calling `sshd_start_failure_recover()`. This covers initial and post-launch inventory failures, failed mode-switch absence verification, readiness timeout, and equivalent explicit-restart gates.
- Extended `check_sshd_start_rollback.py` with ordered source checks for all seven paths. Exact parent was `6ae8152fbfa03747e1b7aca6ff695e7e189e20ea`; run the SSH lifecycle regression and Process inventory workflow on the descendant exact SHA.

## 2026-12-26 — Preserve SCUT and MentoHUST launcher errno at boot

- `start_scutclient()` and `start_mentohust()` delegate to their shell launchers through `eval()`, which can return `-1` with an actionable `errno` when process creation/wait fails. Their PID 1 call sites previously logged first-error statuses and used the raw first-status helper without capturing errno.
- Both optional-service boot callers now clear/capture errno immediately after their respective launchers and aggregate with `rc_service_start_status_with_errno()`. The Process lifecycle checker now asserts the errno-capture-before-diagnostic contract and rejects the old lossy aggregation.
- Parent main: `b05449dbe17a0d55a4c39320aa6b6ecf11dd0313`. Exact-SHA Process lifecycle and firmware Actions pending; no local firmware or hardware validation is claimed.

## 2026-12-26 — Preserve SQM launcher errno in boot aggregation

- `start_sqm()` delegates to `eval("/usr/lib/sqm/run.sh")`, so a launcher/wait failure can return `-1` with the cause in `errno`. PID 1 logged the status and aggregated the raw negative value without preserving that errno.
- The SQM boot caller now clears and captures errno immediately after `start_sqm()`, keeps the existing diagnostic, and merges with `rc_service_start_status_with_errno()`. Updated the SQM normal-boot source checker to enforce the exact capture and reject the old raw aggregator.
- Parent main: `97b833586380d1149ed822fa66893522ae4c791a`. Exact-SHA SQM and shared Process lifecycle Actions pending; no local firmware or hardware test is claimed.

## 2026-12-26 — Preserve protected listener startup and containment errno

- Three firewall-gated services had the same lossy PID 1 aggregation. DNS Forwarder can return the `-1` result of its script launcher; vlmcsd and iperf3 can return legacy `-1` when optional-daemon process inventory is unknown. Their boot callers logged these statuses and used `rc_first_service_start_status()`, discarding a concrete errno. The firewall-rejected containment-stop branch also lacked explicit errno capture.
- DNS Forwarder, vlmcsd and iperf3 now clear/capture errno immediately in both the allowed start branch and the blocked-firewall stop branch, before any failure diagnostic, then merge through `rc_service_start_status_with_errno()`. Process lifecycle and DNS-forwarder source contracts verify both branch captures and reject raw aggregation.
- Parent main: `fea3c84c3b2c135efee5a96aafbcf533aac2bf2b`. Exact-SHA DNS Forwarder and Process lifecycle Actions pending; no local compile, firmware, or hardware validation is claimed.

## 2026-12-26 — Align Crond and networkmap lifecycle checkers with checked boot status

- Exact `41da7fe` Actions revealed two stale source-contract assertions: Crond lifecycle (`#51997334196`) still expected direct `rc_first_service_start_status(..., start_crond())`, and networkmap signals (`#51997334053`) still expected the old one-variable declaration. Both GNU89/ASan/UBSan policy tests in the failing jobs had passed before these checker-only assertions.
- Updated both checkers to require the current `errno=0` → start call → immediate errno capture → `rc_service_start_status_with_errno()` aggregation, and explicitly reject the old lossy direct aggregation. Production source is unchanged in this commit.
- Exact parent `e6a30f0c0220cb8893be9138b283ce9e2f163317` already has 51 Actions runs queued/pending at the last poll; re-check the descendant exact SHA for Crond, networkmap, Process lifecycle and firmware results.

## 2026-12-26 — Capture Crond and infosvr launcher errno before diagnostics

- A focused review of daemon launcher error paths found the same ordering defect in two boot-critical starts. Crond called `logmessage()` before saving `errno` from `_eval()`; infosvr also logged first, then read errno for a negative launcher result. The subsequent rollback wrapper therefore received a potentially overwritten error.
- Both paths now snapshot/normalize the launch error before logging, then pass that saved value to `optional_daemon_rollback_failed_start()`. Infosvr retains its prior rule that positive launcher statuses map to `EIO`; negative statuses preserve their actual errno, falling back to `EIO`.
- Extended the Process lifecycle source integration checker with explicit capture → diagnostic → rollback ordering for both launchers. Existing GNU89 service-status tests cover the normalization helper. Parent: `e7b29841f14c57a7107644e6263540c299094d9d`; validate exact-SHA Process, Crond, infosvr and firmware Actions before claiming completion.

## 2026-12-26 — Preserve SkipDBv2 process-inventory errno in PID 1 boot status

- `start_skipdbv2()` propagates an unknown optional-daemon process inventory as legacy `-1` with the concrete failure in `errno`. Its `APP_SKIPDBV2` boot caller previously logged that negative status and passed it to `rc_first_service_start_status()`, discarding the actionable errno.
- PID 1 now clears and captures errno immediately around `start_skipdbv2()`, retains the existing diagnostic, and aggregates via `rc_service_start_status_with_errno()` so the first-failure rule and positive status behavior remain unchanged. Added exact source contracts to both the Process lifecycle checker and SkipDBv2 daemon-readiness checker; both workflows already watch the changed source/checker paths.
- Parent main: `41da7fe55d733095f6d8b2af8727ea6c9af2a865`. Existing `service_start_status.c` covers negative-status errno mapping and first-error preservation. No local compile/CMake/firmware/hardware validation is claimed; exact-SHA Actions are pending after commit.

## 2026-12-26 — Preserve networkmap startup and refresh errno across diagnostics

- The networkmap controller already snapshots errno around its lifecycle-lock wrappers, but three inner paths still logged before preserving the operation error: initial process-inventory rejection, a failed `eval()` launch (errno was captured after `logmessage()`), and restart/refresh inventory or signal failures. The wrapper therefore could receive a stale diagnostic errno rather than the real failure.
- Capture launch errno with `rc_service_start_failure_errno()` before logging, use the scanner's recorded `snapshot.error` as the post-launch inventory source, and restore inventory/signal/`EAGAIN` errors after diagnostics. Keep detached-start rollback responsible for returning the captured primary startup status.
- Added ordered source assertions to `check_networkmap_signals.py`; its workflow already covers `services.c` and the checker, so no workflow path expansion was needed. Parent `0296db5`; validate the exact descendant networkmap and process-lifecycle Actions. This is source-level verification only, not router/hardware testing.

## 2026-12-26 — Preserve VPN startup errno across lease diagnostics and timeout logs

- Audited the complete `start_vpn_server_locked()` error paths after the boot caller began capturing VPN startup errno. Found two lease-inventory failure branches that logged the current errno then returned `-1` without restoring it, plus the PPTP readiness timeout path that set `ETIMEDOUT` before its log call.
- Both lease-clear branches now snapshot a positive errno (or `EIO` fallback), log the snapshot, restore errno and fail. The timeout path logs first and then sets `ETIMEDOUT` immediately before returning. Added VPN lifecycle source assertions covering both lease branches and timeout ordering.
- Parent `26bb9863`; validate the new VPN lifecycle exact-SHA run. This is a source-level failure-propagation correction, not hardware validation.

## 2026-12-26 — Preserve infosvr boot errno and repair LLTD source contract

- `start_infosvr()` can return legacy `-1` when its serialized optional-daemon startup cannot establish a trustworthy process inventory; its lifecycle wrapper preserves the originating errno, but PID 1 previously discarded it through `rc_first_service_start_status()`. The LAN-readiness-gated caller now clears/captures errno immediately and aggregates with `rc_service_start_status_with_errno()`.
- Updated Process lifecycle and LAN bridge source contracts to require the guarded errno-aware infosvr and LLTD startup blocks (LLTD's call-site change came from `e52641b`). The `26bb986` LLTD job then exposed an assertion-format mistake: `finish_compact = "".join(finish.split())` removes whitespace inside C string literals too, so the expected message must be `LLTD%sfailed:cannotreleaselifecyclelock(status=%d)`. This commit corrects the compact expectation.
- Exact LLTD run `51996587177` / job `160766754357` failed only in that source-check step; its GNU89 ASan/UBSan cross-process lock test passed. The new descendant job must confirm the checker-only correction. No local compile, firmware, or hardware run is claimed.

## 2026-12-26 — Restore RStats lifecycle unlock errno after diagnostics

- A follow-up scan of RC lifecycle-lock finish helpers found that `rstats_lifecycle_lock_finish()` still set `errno` before `logmessage()` then returned `-1` without restoring it. This bypassed the new boot caller's immediate errno capture whenever the RStats lifecycle lock could not be released after a successful start.
- Restore the release error after logging, matching the checked LLTD, telnetd, SSH and crond patterns. Added an ordered source assertion to the process-lifecycle integration checker; the existing GNU89/ASan/UBSan status policy cases already verify conversion of negative statuses into captured errno.
- Exact parent: `e52641b19cf9326d607f003f404d18c5dc8c80c3`. Validate the new Process, RStats and XY-C1 exact-SHA workflows; no physical-router result is inferred.

## 2026-12-26 — Preserve LLTD lifecycle-lock release errno through PID 1 startup

- Found another concrete boot-result propagation hole: when `lltd_lifecycle_lock_finish()` failed to unlock after a successful LLTD start, it logged the release error then returned `-1` without restoring errno after `logmessage()`. The boot path also fed `start_lltd()` directly to `rc_first_service_start_status()`, losing a negative-status operation's errno.
- Restored the saved release errno after the diagnostic and wrapped the LAN-readiness-gated boot call with immediate errno capture plus `rc_service_start_status_with_errno()`. Extended the process lifecycle and LLTD source checkers to enforce both orderings.
- This is a production C fix plus checker coverage. Verify LLTD and Process lifecycle exact-head Actions on the new commit; no firmware or hardware validation is inferred.
 
## 2026-12-26 — Synchronize VPN and LAN boot source contracts with errno-aware aggregation

- Exact `a4808ada` Actions found two stale source assertions after earlier boot-start errno fixes. VPN lifecycle #51995530835 failed because its checker still expected the old inline `int vpn_start_status = ...` declaration; LAN bridge #51995530456 still expected networkmap's old direct `rc_first_service_start_status` call.
- Updated both semantic checkers to validate the current compact call-site contracts: clear/capture errno, preserve existing failure diagnostics, and merge via `rc_service_start_status_with_errno()` without the old lossy aggregation. The corresponding workflows already watch these scripts for push and pull_request.
- These are checker-only corrections. At discovery, all compiled/runtime policy steps in both jobs passed; only the final source-contract assertion failed. The next descendant exact-SHA Actions must be checked before closing either regression.

## 2026-12-26 — Preserve watchdog startup errno through diagnostics and PID 1 aggregation

- `start_watchdog()` returns legacy `-1` for existing-daemon inventory/readiness failures. Several branches set `errno` before `logmessage()`, allowing diagnostics to overwrite the cause before PID 1 received it. The boot caller also aggregated the negative result without its saved errno.
- Error branches now restore the normalized original errno after logging; `start_services_once()` captures errno immediately and aggregates via `rc_service_start_status_with_errno()`. GNU89 status-policy cases cover EAGAIN/ETIMEDOUT; Process and watchdog source contracts verify the boot capture and every diagnostic/restore/return ordering. The watchdog workflow declares its included status header in both push and pull_request dependencies.
- Parent main: `f57711435620e3c431821623f26c527301ecf7b7`. Exact-head host Actions pending; no firmware L3 or physical-router L4 claim.

## 2026-12-26 — Preserve management HTTPD and VPN lock acquisition errno

- Extended the checked startup result aggregation to `start_httpd(0)`, which shares the protected-management listener boot gate. Its return value is now paired with an immediately captured errno, with positive status values and existing first-error ordering preserved.
- The VPN listener exposed a second half of this contract: `start_vpn_server()` logged the lifecycle-lock acquisition errno and then returned `-1` without restoring it. Captured the error before logging and restored it before returning; the process-lifecycle source checker now guards this ordering.
- This completes the known direct boot-call coverage for HTTPD, telnetd, SSH, VPN server, crond, networkmap and rstats. Verify the descendant's exact-SHA Process lifecycle, VPN, HTTPD and XY-C1 runs before claiming CI success.

## 2026-12-26 — Extend boot errno propagation to management and VPN listeners

- Follow-up to `c26032f`: the same lock wrappers for `start_telnetd()`, `start_sshd()` and `start_vpn_server()` also return `-1` on lifecycle-lock acquisition/release failures while preserving the actual errno. Their direct boot aggregation had the same lossy behavior as crond/networkmap/rstats.
- Extended the status capture helper to these three boot start call sites. Captured errno is saved before the existing diagnostics, while positive status-returning implementations and first-error ordering remain intact. The source integration contract now checks all six lock-backed boot-start calls.
- Exact `c26032f` Process lifecycle regression was still running when this descendant was prepared; the new commit's exact-SHA Actions must be used for final validation. The separate XY-C1 build on unchanged production C at `05fb4bad76a4a80c798200cfc3cf8ddbce439874` completed successfully, including Build XY-C1 and TRX output verification.

## 2026-12-26 — Preserve errno from serialized optional daemon boot starts

- `start_crond()` and `start_networkmap()` can return `-1` on lifecycle-lock acquire/release failure while preserving the actionable error in `errno`; `start_rstats()` can return either a positive lock status or `-1` from lock release. `start_services_once()` previously passed those raw results through `rc_first_service_start_status()`, so the boot aggregate could retain only `-1` and discard the concrete lock error.
- Added `rc_service_start_status_with_errno()` to preserve the first boot failure, keep positive-status APIs authoritative, ignore stale errno on success, and normalize negative-status wrappers to their captured errno (or `EIO`). The crond, networkmap and rstats boot call sites now clear/capture errno immediately around each start before any diagnostics.
- Extended the existing GNU89/ASan/UBSan service-start policy test and process-lifecycle source integration checker. The current exact parent is `a03eae87588de064369416e79dc8162817bdc1d7`; verify the descendant's Process lifecycle regression and exact-SHA Actions before treating this slice as complete.

## 2026-12-26 — Normalize embedded detached-start aggregation assertion

- Exact notification queue run `#51994389479` on `393816e` passed all sanitizer-backed notification and queue-policy C tests, then failed one source assertion at embedded Python line 356. The production C call spans multiple lines, but the workflow assertion searched the raw source for a single-line spelling.
- Changed the assertion to check the whitespace-free `boot_script_launcher_compact`, matching the canonical detached-start checker and retaining the same launch/cleanup first-error contract. The other ordering, errno fallback, and restoration assertions passed.

## 2026-12-26 — Synchronize notification-queue workflow with detached-start cleanup propagation

- Exact notification queue run `#51993434152` failed its embedded PID-1 source contract with `ValueError: substring not found` at Python line 332. That independent workflow still searched for the old `saved_errno=errno>0?errno:launch_status` and `returnlaunch_status` strings after `start_detached_script()` began preserving cleanup failures.
- Updated its duplicate contract to enforce launch/cleanup first-error aggregation, the two errno-restoration branches, the EIO fallback, and `returnresult_status`, matching `scripts/check_dev_init_boot.py`.
- Timezone checker fix in descendant `5b31eb4` is confirmed by exact Actions run `#51994206205` PASS; the unrelated HTTPD security run `#51994206172` was still in progress when recorded. The notification workflow needs its own exact-SHA rerun after this correction.

## 2026-12-26 — Remove the last whitespace from normalized timezone return assertion

- Exact Actions run `#51993907035` on `8edbc3a` passed both GNU89/ASan/UBSan policy binaries but failed the source checker at its final-result assertion: the checker normalized all C whitespace, while that single expected string still retained a space between `return` and the helper name.
- Corrected that assertion to the actual whitespace-free spelling. The extraction was verified against the checked-in `rc.c` source: the global `main()` is unique and contains the capture, FRP/app applet wrappers and final return.
- Run `#51993907035` remains a FAIL; verify the next exact-SHA descendant before claiming the regression suite passes.

## 2026-12-26 — Normalize whitespace in timezone command dispatch checker

- Exact Actions run `#51993738394` on `2594035a` confirmed the global `main()` anchor now resolves correctly. Both GNU89/ASan/UBSan C regression executables PASS, but the checker next failed because `" ".join(...)` preserved a space immediately after the multi-line C call's opening parenthesis.
- Changed only this extracted-function comparison to remove all whitespace and expressed the expected dispatch calls in the same normalized form. This checks the command-result wrapping independent of formatting.
- The exact run on `2594035a` is a FAIL from this checker assertion. Re-check the next descendant SHA; no production compile/build result is claimed from that failure.

## 2026-12-26 — Correct newline escape in timezone main() checker anchor

- The follow-up checker commit `9bcdcf9` anchored to the main entrypoint, but its Python literal contained a double-escaped `\\n`; that searches for the two characters backslash+n instead of the newline before the function.
- Corrected the literal to `\nmain(...)` (one escaped newline) so `body()` selects the actual global `main()` rather than `storage_file_ops_main()`.
- The descendant timezone workflow `#51993661312` is queued; re-check the exact commit result. Earlier SHA `05fb4bad` timezone job remains a FAIL caused solely by the checker assertion after both C policy binaries passed.

## 2026-12-26 — Fix timezone checker entrypoint anchor collision

- Exact Actions run `#51993433652` showed the GNU89/ASan/UBSan timezone policy regression and shared timezone mapping regression both PASS, but the source checker failed at its new `main()` assertion. The generic signature search had matched `storage_file_ops_main()` first because `main(int argc, char **argv)` is also its suffix.
- Anchored the checker on the newline-prefixed actual `main()` definition. Production source and policy test were correct; this is a regression-checker locator correction.
- Re-run the timezone check on the descendant exact SHA; do not carry the earlier failed run forward as a PASS. XY-C1 and Process jobs on `05fb4bad` were still queued at the last poll.

## 2026-12-26 — Propagate per-process timezone setup failure through RC command results

- Found a result-propagation hole in the common `rc` entrypoint: it invoked checked `setenv_tz()` before dispatching every RC applet and service command, but discarded the returned status. A command could therefore report success even when it ran with stale/inherited timezone state after an NVRAM read or environment update failure.
- Capture the timezone status and combine it with the dispatched command result: return the command's own failure first, otherwise report the timezone setup failure and restore its errno. Apply the same rule to the FRP notification dispatch and applet table path; preserve terminal reset/reboot handling.
- Added GNU89 policy regression for successful command + failed timezone, both-success, and command-failure precedence, plus source integration assertions in the existing timezone workflow. Exact-head Actions are pending after the atomic source/test commit; no firmware or hardware validation is claimed.

## 2026-12-26 — Synchronize Process integration checker with WAN remote-readiness output

- The Process lifecycle workflow on `4819810` had one remaining stale contract in `scripts/check_process_lifecycle_integration.py`: its AP/router-mode regression still attempted to extract `full_restart_wan_with_start_status(int *wan_start_status_out)`, so the integration check stopped before validating WAN mode behavior.
- Updated the function signature and added compact source assertions for the fail-closed `EIO` default, publication of `wan_remote_service_status`, and L2TP gating on that same readiness value. The actual remote-readiness change and LAN/VPN caller contract are covered by the adjacent WAN route regression checks.
- The Process workflow is path-filtered for this script; the new commit must be checked on its exact SHA.

## 2026-12-26 — Normalize WAN firewall readiness assertions

- Exact XY-C1 run `#51991957582` on `32ad8d8` passed its earlier build/test steps and failed only in `scripts/check_wan_firewall_status.py`: the new `EIO` out-parameter check expected an inline C `if` statement, while production intentionally places the assignment on the following line. Changed the checker to strip whitespace and verify the same fail-closed default semantically.
- The subsequent main advance `99f7c67` repaired the separate WAN VLAN checker variable-order issue and added the router-mode/teardown checker migration. Its exact-head WAN and HTTPD workflows were still running at the last poll.

## 2026-12-26 — Repair WAN readiness checker ordering and multiline contract assertions

- Exact `32ad8d8` runs exposed two defects in the newly synchronized source contracts. WAN route run `#51991957605` failed because `check_wan_vlan_setup.py` referenced `full_wan_restart` and `full_wan_start` before their later assignments; HTTPD run `#51991957751` failed because its inline checker searched for a single-line initialization that is deliberately split across C lines.
- Hoisted the full-restart body extraction and WAN-start position before the remote-readiness assertions, removing the later duplicate assignments. Normalized whitespace in both HTTPD checks before matching the fail-closed `EIO` initialization and readiness publication.
- These are checker-only corrections; exact-head `d161129` Actions are queued and must not be reported as passed until they complete.

## 2026-12-26 — Finish remaining WAN restart contract alignment

- The follow-up source-contract scan found two additional dormant checks that still named the old `wan_start_status_out` parameter: `scripts/check_router_mode_update.py` and the embedded contract in `.github/workflows/wan-teardown-stability.yml`. They were not among the four failures on `4819810`, but would fail when those checks next ran against the updated WAN restart signature.
- Updated both to parse `remote_service_status_out` and assert that the restart publishes `wan_remote_service_status`. This is test-only synchronization; production code is unchanged.
- The four stale contracts observed on `4819810` were corrected in descendant `32ad8d8`; its Actions were still pending at the last poll. Re-check exact-head status before reporting validation.

## 2026-12-26 — Finish downstream WAN remote-readiness checker migration

- Exact Actions on `4819810` exposed four remaining source contracts still bound to the old full-WAN-restart output parameter. WAN route run `#51991360726` failed in `check_wan_dns_read_status.py`; modem selection run `#51991360733` failed in `check_usb_modem_dev_wan_status.py`; XY-C1 firmware run `#51991360600` failed in `check_wan_firewall_status.py`; and HTTPD security run `#51991360628` failed in its embedded source contract in `.github/workflows/httpd-security.yml`.
- Updated each contract to accept `remote_service_status_out` and assert the `EIO` early-abort default plus publication of `wan_remote_service_status`. No production code changed in this checker-only repair.
- On `4819810`, the workflow-file-size guard and AI handoff documentation contract passed; other unrelated checks also passed. Process lifecycle run `#51991360810` was still in progress at the last poll. The four failures above were stale checker names/contracts, not C compiler/test failures.

## 2026-12-26 — Align WAN restart CI contracts with remote-readiness output

- Updated the modem/WAN checker, WAN VLAN checker, WAN route workflow, and Process lifecycle workflow to use the `remote_service_status_out` parameter and verify that `full_restart_wan_with_start_status()` publishes `wan_remote_service_status` while retaining the `EIO` early-abort default.
- Updated LAN restart checks to require `vpn_server_restart_wan_allows_start(wan_remote_service_status)`; stale assertions still expected the aggregate `wan_start_status` and would otherwise reject the intended fix.
- This is CI-contract synchronization for `da2f59f`; exact-head Actions must be checked on the resulting SHA.

## 2026-12-26 — Gate LAN-restart VPN startup on current WAN remote readiness

- Found a caller-specific readiness propagation gap. `start_wan_with_remote_service_status()` already distinguished a successful aggregate WAN no-op from an actually configured WAN interface, and `full_restart_wan_with_start_status()` used that result for L2TP policy. However, its output parameter still returned only `wan_start_status`. The LAN-restart caller then used that zero aggregate status to authorize `start_vpn_server()`, even when the current remote-service status was `ENODEV` because the WAN interface was unconfigured.
- Changed the output contract to publish the remote-service readiness value (retaining the fail-closed `EIO` default for every early abort), and made the LAN restart caller gate VPN startup on that value. Auxiliary restart diagnostics remain separate, so a detect_link/L2TP diagnostic does not incorrectly suppress a VPN server when WAN route readiness is verified.
- Added a C regression covering unconfigured WAN, configured WAN, static-IPoE optional diagnostics, and a mandatory static route/configuration failure; extended the WAN source checker to enforce the producer-to-caller contract.
- Parent main: `7a0e7f6b4e08065e0862fe1c340d5eb0c9c9f0ff`. Exact-head Process/WAN Actions are pending verification after the commit.

## 2026-12-26 — Normalize detached-start status helper assertion

- Exact Process run `#51989667846` on `15ef789` passed the shared process lifecycle regressions and all earlier PID 1 source checks, then failed in `check_dev_init_boot.py` because the new source contract searched for a multiline C call in raw text while the assertion expected a single line. The checker already creates a whitespace-free `detached_script_compact`; point the helper assertion at that normalized body. The production implementation and unit regression were not the failure source.

## 2026-12-26 — Synchronize PID 1 detached-start checker with cleanup status propagation

- Exact Process workflow `#51989271049` on `f37e8b1` completed with all prior steps passing, but its PID 1 clock/startup integration step stopped in `scripts/check_dev_init_boot.py`: it still required the previous `saved_errno = errno > 0 ? errno : launch_status` and `return launch_status` contract.
- Updated this independent boot checker to assert errno capture immediately after the detached-start operation, first-error aggregation of launch and cleanup statuses, both errno-restoration branches, and `return result_status`. This aligns the checker with the production fix and keeps cleanup-only failures observable to the boot-status accumulator.

## 2026-12-26 — Fix WAN static-readiness whitespace contract

- Exact WAN route run `#51989039763` on `0db2bb4` passed every sanitizer-backed C regression and earlier integration check, but the final `check_wan_vlan_setup.py` step failed because the new static-IPoE call assertion used single-space normalization while the C call wraps after the opening parenthesis. The implementation and regression were present; only the checker expression failed.
- Normalize all whitespace for that helper-call match, consistent with the Process C-source contracts. Re-run WAN on the next exact SHA.

## 2026-12-26 — Normalize the current WAN-start assertion in Process CI

- The exact `0db2bb4` Process run exposed a formatting-sensitive assertion added while removing the stale `start_wan()` contract: production wraps the readiness API's argument onto the next line. Keep the semantic assertion, but normalize C whitespace before matching. The next exact-head Process run must confirm the workflow step.

## 2026-12-26 — Preserve detached startup rollback failures in PID 1

- Found that `start_detached_script()` in `rc.c` logged nonzero `cleanup_status` from `rc_detached_exec_start_report_cleanup()` but returned only `launch_status`. Its persistent-startup and autostart callers aggregate the wrapper's return into PID 1's boot result, so rollback/SIGCHLD-recovery failures could be silently omitted.
- Changed the wrapper to preserve the first nonzero launch/cleanup result via `rc_first_service_start_status()`, matching the existing Shadowsocks detached-worker contract, and restore a useful errno after diagnostics.
- Added a regression to the existing sanitizer-backed detached-exec C test and source-contract assertions to `check_process_lifecycle_integration.py`.
- Also corrected the stale Process workflow assertion that still searched for `start_wan()` instead of `start_wan_with_remote_service_status()` (run `#51988266331` failed at that outdated contract after preceding steps passed). Extended the WAN VLAN source checker to bind the static-IPoE readiness exception to its existing policy regression, so the corrected WAN route workflow is exercised on this SHA.
- Exact-head Process/WAN/firmware runs for this commit remain to be checked.

## 2026-12-26 — Update WAN route contract for explicit remote readiness

- Exact commit `3b0d4f315593a0e33faf028a9f6b8da40e03704c` compiled and ran the new route policy regression, but WAN route workflow `#51988266397` failed in its final embedded source-contract step. The failure was an obsolete assertion that still expected the previous direct `wan_start_status` fallback; no C compile/test step failed.
- Updated that contract to require the explicit `route_status_wan_remote_service_status()` fallback, verify the empty-interface skip precedes name validation and that authorization is enabled only after validation, and bind the `ENODEV` policy to its regression test. The next exact-head run must confirm the checker correction.

## 2026-12-26 — Fail closed remote listeners when WAN interface is unconfigured

- Traced the legacy empty `wan0_ifname` path through `start_wan_internal()` and its remote-readiness consumers. The empty setting intentionally skips per-interface startup without failing the aggregate WAN startup, but the final out-parameter previously reused that zero aggregate status and falsely authorized L2TP/other remote-facing service startup despite there being no validated WAN interface.
- Added a separate readiness policy: an otherwise successful no-interface startup now publishes `ENODEV` to remote-service gates while preserving the legacy aggregate `start_wan()` result; an earlier startup error remains the reported readiness error. The configured flag is set only after the interface name passes validation.
- Added a GNU89 policy regression for the unconfigured, configured, and pre-existing-error cases; extended the WAN VLAN/bridge source checker; and corrected stale Process workflow contracts that still expected the prior one-argument L2TP startup path.
- Exact parent `main`: `5eb18721894f29197ff614ffabb56613ece97371`. Its Process lifecycle run `#51987323594` failed in the final embedded source-contract step because that workflow still asserted `start_wan()` and the old one-argument L2TP merge; all preceding job steps passed. The source checker and workflow corrections are part of this atomic commit. Exact-head Actions for the resulting commit remain to be checked.

## 2026-12-26 — Correct escaped newline in reconnect source assertion

- Review of the `check_process_lifecycle_integration.py` follow-up found the new reconnect assertion contained `\\n`/`\\t` in its Python string literal. Python would therefore search for literal backslash characters instead of the actual newline and tabs in `try_wan_reconnect()`, making the contract fail when reached.
- Changed the source string to single Python escape sequences (`\n` and `\t`) and verified that the resulting assertion text matches the implementation's two-line call. This is a checker-only correction; the production reconnect flow is unchanged.
- Parent `main`: 303859c46e2d17395dcb27da5aff44aabb79fbea. The exact-head Process regression must execute the corrected checker; the earlier run #51986944760 was still running on the parent when inspected.

## 2026-12-26 — Restore indentation for WAN wrapper source contract

- Exact-head WAN route run #51987075345 on `c3874276e5b410511d029a2493bcbedf25734827` again failed before starting any job. The wrapper-body assertion itself was sound, but its multiline insertion repeated the previous patching mistake: only the first line inherited the YAML literal-block indentation, leaving the function-call continuation and assertions at column zero.
- Re-indented every inserted line and scanned every `python3 - <<'PY'` body in the workflow to ensure each nonempty embedded Python line retains the required 10-space YAML block prefix. No production source changed; run #51987075345 is recorded as a zero-job workflow configuration failure.
- Parent `main`: c3874276e5b410511d029a2493bcbedf25734827. Exact-head WAN route Actions must verify the repaired workflow before its source assertions are considered validated.

## 2026-12-26 — Make WAN readiness-wrapper contract insensitive to C signature whitespace

- The indentation-repaired WAN route run #51986847645 on `7137f60d4ba18f6b280a2c1ad47fc181c3e3bedd` executed the full job and passed 69 preceding compiled/source steps; its final embedded contract failed because it searched for the contiguous signature `int start_wan_with_remote_service_status(...)`, while the C file styles return type and function name on separate lines (`int` then `start_wan_with_remote_service_status`).
- Replaced that formatting-sensitive substring assertion with the existing brace-aware function-body extraction and verified the wrapper rejects a NULL output pointer and delegates to `start_wan_internal(remote_service_status_out)`. No production code changed.
- Parent `main`: 5c2b796ebf5ee47026a17ad2250a267b788b9686. A new exact-head WAN route run will validate this checker correction; run #51986847645 remains a checker-contract FAIL.

## 2026-12-26 — Align reconnect lifecycle contract with separate remote readiness

- Process lifecycle run #51986356329 on `6355cc115f8d87d64812dd2b67ef5591859d93fe` passed the WAN-auth implementation-body contract after the preceding checker correction, then failed in the following reconnect contract: it still required `status = start_wan()` and the obsolete one-argument `merge_l2tp_server_start_status(status)`.
- `try_wan_reconnect()` now correctly calls `start_wan_with_remote_service_status(&wan_remote_service_status)`, preserves the detect-link notification's first status with `rc_first_service_start_status()`, then merges the dedicated remote readiness status for L2TP. Updated the process checker to assert this exact flow; verified each token against the implementation body. No production code changed.
- Parent `main`: 7137f60d4ba18f6b280a2c1ad47fc181c3e3bedd. The process-lifecycle regression is expected to rerun because its checker is in the workflow's path filters; previous run #51986356329 remains a checker-contract FAIL.

## 2026-12-26 — Restore indentation of embedded WAN route workflow assertion

- The first exact-head run for `c5a0f2af20ca902d7e722418709a4cd57c6057f9` was created with zero jobs and failed immediately. Inspection showed the previous checker-only edit inserted a second Python line without the 10-space YAML block indentation, so the workflow document itself was malformed; the assertion's whitespace normalization was correct but its YAML indentation was not.
- Restored the embedded Python block indentation and checked that no top-level unindented `assert` lines remain. This is a workflow syntax repair; no production source changes.
- Parent `main`: c5a0f2af20ca902d7e722418709a4cd57c6057f9. Revalidate the WAN route workflow on the exact correction SHA; c5 run #51986561068 is recorded as a zero-job configuration failure, not a test assertion failure.

## 2026-12-26 — Normalize embedded WAN readiness expression before asserting

- WAN route run #51985856624 on `b4139c94a6b551e67d9bbd7aaf2ab3041f98e84c` passed 69 policy/source steps, then failed at embedded workflow line 1118. The check removed all whitespace from `wan_start_internal` but compared against a token that still contained spaces, so the assertion could never match the correctly implemented remote-readiness ternary.
- Updated the embedded contract to compact the source once and compare the whitespace-free ternary `remote_service_status_ready?remote_service_status:wan_start_status`. Confirmed the implementation still selects the dedicated remote readiness status when available and falls back to aggregate WAN status only if it was not published. No production source changed.
- Parent `main`: `6355cc115f8d87d64812dd2b67ef5591859d93fe`. Exact-head WAN route regression must rerun; the prior run remains recorded as checker FAIL.

## 2026-12-26 — Retarget process-lifecycle WAN auth contract to startup implementation

- Process lifecycle regression #51985856297 on exact source SHA `b4139c94a6b551e67d9bbd7aaf2ab3041f98e84c` failed only in `scripts/check_process_lifecycle_integration.py` at line 1735. All 127 preceding source/runtime checks passed; the failure was the stale extraction of `start_wan(void)`, now a three-line compatibility wrapper, while the auth-mode NVRAM/EAPOL gate is inside `start_wan_internal(int *remote_service_status_out)`.
- Replaced the wrapper-based text split with the checker's existing brace/comment-aware `c_function_body()` helper and pointed the same EAPOL/NVRAM ordering assertions at the actual implementation body. No production code changed; the process-lifecycle workflow already watches this checker for push and pull_request.
- Parent `main`: `284a557c91ef029b77d73bbcd6fe47f545d3d2a9`. Exact-head process-lifecycle regression must pass on the correction SHA; this failure is recorded as checker drift, not a runtime failure.

## 2026-12-26 — Include shared lifecycle errno policy in daemon workflow triggers

- The exact `b4139c94a6b551e67d9bbd7aaf2ab3041f98e84c` crond (#51985856560), networkmap (#51985856391), telnetd (#51985856401) and SSH (#51985856656) lifecycle workflows all completed SUCCESS after the shared `rc_service_lifecycle_restore_errno()` fix.
- Their path filters watched `services.c` and the individual daemon tests/checkers, but omitted the newly shared `service_start_status.h`. Added that header to both push and pull_request path lists in all four workflows so future header-only changes cannot silently skip the corresponding regression suites. Existing duplicate-free filter lists remain intact.
- Parent `main`: `b4139c94a6b551e67d9bbd7aaf2ab3041f98e84c`. This workflow-only commit will trigger the four exact-head lifecycle suites again; WAN route (#51985856624) and Logger lifecycle (#51985856353) were still queued at inspection.

## 2026-12-26 — Preserve lifecycle errno across logging for locked daemons

- Found the same caller-visible error loss already corrected for crond acquisition: `logmessage()` could overwrite the errno captured from a failed lifecycle-lock acquisition, while `networkmap`, `telnetd` and `sshd` returned `-1`. The networkmap, telnetd, sshd and crond lock-release failure branches also logged after assigning errno and then returned `-1` without restoring it.
- Added a shared `rc_service_lifecycle_restore_errno()` helper, applied it after logging to all 18 `-1`-returning lock-acquire/release paths across those four daemon families, and removed the duplicate crond-only helper. Extended the crond injected errno-clobber regression and the four source-contract checkers.
- Parent `main`: 3251cf2682e83318cc89b9c1ad87e43d0542cbbd. Exact-head crond, networkmap, telnetd and SSH lifecycle workflows must pass before this slice is considered complete; no local compiler or hardware result is claimed.

## 2026-12-26 — Align WAN reset-abort contract with readiness-aware publisher

- Exact-head WAN route run #51985085745 on `e33fad7232f407fdd85539ee9dc988ba703b4e1b` passed the source/policy suites through the final WAN reset/security ordering checks, then failed at the source contract for `start_wan_internal()`: it still expected the old `wan_start_abort_with_error_state()` return after a configured WAN reset failure. The implementation correctly uses `wan_start_abort_with_remote_service_status()` so the out-parameter is populated on this early abort too.
- Updated only the embedded workflow assertion to require the readiness-aware abort helper and its `remote_service_status_out` argument. No production source or policy behavior changed. A new exact-head WAN route run is required; the previous run is a FAIL, not a PASS.
- Parent `main`: `c44c2f674e861e89807814091143f4bc24e125c3`. No local firmware build or hardware validation is claimed.

---

## 2026-12-26 — Retarget WAN lifecycle contracts to the startup implementation

- Three independent workflow runs on exact SHA `23dc7b941e7273f183b8f611ba440f3d0fa5ff60` completed FAIL: Wireless radio state `#51984705686`, WAN teardown stability `#51984705680`, and detect-internet signal lifecycle `#51984705658`. Their failures were stale source-contract anchors left behind when WAN startup moved from `start_wan(void)` to `start_wan_internal(int *remote_service_status_out)` and its readiness-aware adapter.
- Wireless reconnection assertions now inspect the implementation body where AP-client reconnect status is aggregated. Detect-internet startup assertions now inspect the implementation body where checked sysctl and monitor-start results are accumulated. WAN teardown assertions now expect full restart and deferred reconnect to call `start_wan_with_remote_service_status()`; they also verify both paths pass the resulting readiness to `merge_l2tp_server_start_status()` after the WAN start.
- No product source behavior changed in this checker-only correction. Parent `main`: `e33fad7232f407fdd85539ee9dc988ba703b4e1b`. All three exact-head workflows must be checked on the successor SHA; no local compile, firmware, or hardware result is claimed.

## 2026-12-26 — Align embedded WAN workflow with independent remote-readiness policy

- Exact-head WAN route run #51984849414 on `ded5a11418a65e2a0fde53442edd33d6065d6f32` passed its compiled policy suites, the standalone WAN VLAN/bridge and network-sysctl checks, and related route/firewall assertions, then failed in the workflow's final embedded source contract. That embedded contract still required `static_wan_pre_route_status = wan_start_status`, the aggregate-status coupling intentionally removed by `23dc7b9`.
- Updated the embedded workflow assertion to require the mandatory-prerequisite-only initialization (`int static_wan_pre_route_status = 0`) and reject copying the aggregate WAN diagnostic status. No production source behavior changed.
- Parent `main`: `b36683c3ca4b10c0252f3c28afaa729bb7ec840a`. Exact-head WAN route rerun and the remote-readiness source regression remain required; no firmware/hardware validation is inferred from this checker-only change.

## 2026-12-26 — Preserve crond lock-acquisition errno across logging

- Found a caller-visible error propagation defect in `start_crond()`, `stop_crond()` and `restart_crond()`: each captured the lifecycle-lock acquisition errno, assigned it before `logmessage()`, then returned `-1` without restoring it. Logging may alter errno, so callers could observe an unrelated error while the diagnostic message reported the original lock failure.
- Added a small crond lifecycle helper to restore the captured errno after logging (normalizing a missing errno to `EIO`), applied it consistently to all three public lock-failure paths, and added a regression whose logger stub deliberately clobbers errno. Extended the existing source checker; the existing crond workflow already compiles this test under GNU89, ASan and UBSan.
- Parent `main`: `ded5a11418a65e2a0fde53442edd33d6065d6f32`. Exact-head crond lifecycle Actions are required. No local checkout/compiler or hardware validation is claimed.

---

## 2026-12-26 — Follow network-sysctl checks through the WAN implementation body

- Exact WAN route run #51984565071 on `dd895bffe0d63bc3073ab7b08b15b12012069898` passed all compiled policy suites and WAN VLAN/firewall/IGMP proxy assertions, then failed in `check_network_sysctl_status.py`: it extracted `start_wan(void)`, which is now only a compatibility wrapper. The network sysctl calls and checked SYN-cookie admission logic live in `start_wan_internal(int *remote_service_status_out)`.
- Retargeted those source assertions to the implementation body, explicitly checked the legacy wrapper delegates to it, and aligned both SYN-cookie early-abort expectations with the readiness-aware error publisher. No production source behavior was changed in this checker correction.
- Parent `main`: `23dc7b941e7273f183b8f611ba440f3d0fa5ff60`. Exact-head WAN route checks on this correction must validate the checker; the concurrent remote-service readiness fix on `23dc7b9` also still needs its exact-head checks. No local firmware build or hardware test is claimed.

## 2026-12-26 — Keep remote L2TP readiness independent of earlier best-effort WAN diagnostics

- Found a readiness coupling in the static-IPoE route path: `static_wan_pre_route_status` copied the aggregate `wan_start_status`, which already includes nonfatal IPTV/NAT preparation, conntrack/IGMP tuning and delayed Internet-monitor launch errors. The code explicitly continues after those diagnostics, then may successfully publish the static IPv4 address and verified core route; nevertheless the copied aggregate suppressed L2TP server startup.
- The aggregate WAN status remains unchanged for PID 1/degraded reporting. Static remote-service readiness now gates on the actual required per-unit setup (required failures abort or skip the route branch), static configuration errors (`wan_err`) and the route result. Extended the policy regression to cover an earlier best-effort startup failure, renamed the test accordingly, and added a source contract against reintroducing aggregate-status coupling.
- Parent `main`: `dd895bffe0d63bc3073ab7b08b15b12012069898`. Exact-head WAN route/remote-service and dependent Actions must be inspected. No local compilation, firmware build, or router L4 test is claimed.

## 2026-12-26 — Remove duplicate WAN workflow path trigger

- Exact WAN route run #51984287330 on `c1194f514fdcd2e832a1e10b292447d299b6fd5b` reached the final path-governance assertion and failed because `scripts/check_ppp_wan_options.py` appeared twice in each event filter: once in the initial checker list and once beside its policy/test inputs.
- Removed the redundant initial entry from both `push` and `pull_request`; the script remains covered by its adjacent dependency group. The path-set equality and duplicate-free assertions remain enabled.
- Parent `main`: `c1194f514fdcd2e832a1e10b292447d299b6fd5b`. All compile/runtime policy tests in the failed run passed; exact-head Actions must re-run after this workflow correction.

## 2026-12-26 — Correct remaining WAN VLAN startup-helper anchors

- Exact SHA `2fc99c066eeef437ed70974cbb185cd1a2c76710` WAN route run #51984040245 failed only at `scripts/check_wan_vlan_setup.py:581`: two late full-restart checks still searched for `start_wan()` after the production implementation had moved to `start_wan_with_remote_service_status()`. The earlier abort/ordering check had already been migrated, leaving these two VLAN-specific anchors stale.
- Updated both remaining full-restart call-site anchors. The production WAN, route-policy and regression-test changes were not altered. The same SHA's workflow-file-size guard passed; WAN route and dependent workflows need fresh exact-head verification. No target/hardware validation is claimed.

---

## 2026-12-26 — Align WAN route workflow event path filters

- Compared current WAN route workflow dependencies: `push` contained 6 paths absent from `pull_request`; no paths were present only on the PR side. Added every missing push dependency to the PR filter without removing any trigger.
- Strengthened `check_wan_vlan_setup.py` to reject duplicate path entries, require its own checker plus bridge IPv6 policy/test in both event filters, and enforce exact push/PR path-set equality.
- Parent `main`: `ad44d8e93bd304ebc759b76ca33a25511be2ac6f`. Exact-head WAN route run #51984138850 was QUEUED at inspection; no result is inferred from another SHA.

## 2026-12-26 — Point AP-client association regression at the WAN implementation body

- WAN route run #51983861752 on exact SHA `9bed02e70e5413c8cadc355f51acb90dc8a13977` passed the WAN VLAN/bridge and service-result checks, then failed only in `scripts/check_apcli_wait_status.py`. The checker extracted `start_wan(void)`, which is now a thin compatibility wrapper, so the three actual USB-RAS/regular-PPP/IPoE association gates were invisible to the test contract.
- The source still contains all three gates and requires marker publication plus WAN runtime restoration on timeout. Updated the checker to inspect `start_wan_internal(int *remote_service_status_out)`; the existing gate/order assertions are unchanged.
- Parent `main`: `2fc99c066eeef437ed70974cbb185cd1a2c76710`. Exact-head WAN route/AP-client Actions must validate this correction. No local execution is claimed.

## 2026-12-26 — Align L2TP route-readiness source contracts

- Updated the modem startup, deferred reconnect, VLAN restart and WAN route workflow checks for the dual-status L2TP path. The checks now require each reconnect caller to use `start_wan_with_remote_service_status()`, verify the remote-readiness argument reaches the L2TP gate, and independently verify that the aggregate WAN status remains the result returned to the caller.
- The full restart source contract still asserts the original WAN error-marker abort ordering. No source/test result is claimed until exact-head Actions complete.

---

## 2026-12-26 — Keep L2TP server readiness independent of optional WAN diagnostics

- Followed the startup-status contract into runtime reconnect paths. `full_restart_wan_with_start_status()`, `try_wan_reconnect()` and `deferred_wan_connect()` previously passed the aggregate WAN result into `merge_l2tp_server_start_status()`. That aggregate also contains best-effort post-route actions and `detect_link` reset notifications, so an unrelated notification/script error could suppress a remote-facing L2TP server despite a verified static-IPoE route.
- These paths now obtain the separate readiness result from `start_wan_with_remote_service_status()` and gate only L2TP authorization on that result. Public return values and `wan_start_status_out` still preserve the full diagnostic result, and L2TP selector/daemon failures remain chronologically merged. The policy regression covers aggregate `EIO` with successful route readiness.
- Dependent source contracts and exact-head Actions are the next verification step; no local firmware toolchain or hardware test is claimed.

---

## 2026-12-26 — Scope WAN readiness-abort contract to the startup helper

- Source inspection after the exact-head checker update confirmed that `wan_start_abort_with_remote_service_status(failure, out)` is intentionally limited to the six early failures in `start_wan_internal()`. Full WAN restart/reconnect and LAN bridge recovery still call the legacy one-argument error-marker helper; their source behavior was not changed.
- Corrected the remaining source-contract assertions to match those actual call boundaries, and added an explicit check that the readiness wrapper preserves the marker helper's first error and copies the same status to the optional output pointer. This avoids both false failures and silently omitting coverage of the new output contract.
- Parent `main`: `fcd31a8a03bda05c8df75c2a202eab74def32b65`. The WAN route workflow on that parent was still pending when this correction was prepared; exact-head Actions on the new commit remain required.

## 2026-12-26 — Follow WAN VLAN startup abort checks through readiness adapter

- WAN route Actions on exact SHA `59efef6fd7c213639eefa48bb67a0b02ca8bb77c` passed DNS-mode checked reads, PPPoE/manual-mode, WAN MTU, EAPOL, route flush, and other earlier checks, then failed only in `scripts/check_wan_vlan_setup.py`. The six early aborts inside `start_wan_internal()` now publish the WAN error marker through `wan_start_abort_with_remote_service_status()`, but the checker still expected the removed direct `wan_start_abort_with_error_state()` call.
- Updated all six early-path assertions and the exact call-count assertion to validate the readiness-aware adapter; the lower-level error-state publisher itself remains separately validated, and the six pre-unit abort paths remain individually ordered.
- Parent `main`: `59efef6fd7c213639eefa48bb67a0b02ca8bb77c`. Exact-head WAN route Actions must re-run; no local firmware build or hardware test is claimed.

## 2026-12-26 — Repair secondary WAN startup contract fallout

- Follow-up exact-head failures on `29800014bc06afa8e62be6f56e2222d5ce7de92e` exposed three remaining assertions tied to the pre-refactor abort/call shape: WAN DNS SYN-cookie validation still expected `wan_start_abort_with_error_state()`; the HTTPD firewall preflight contract still searched for the legacy `start_wan();` invocation; and the DHCP callback workflow still expected the legacy abort adapter in the AP-client WISP failure path.
- Updated those checks to the implementation's remote-readiness-aware abort adapter and `start_wan_with_remote_service_status()`. The primary DNS read check, firewall gate, and WISP fail-before-follow-up ordering remain asserted.
- Parent `main`: `139ce4cd1dca68e9190577846a276224f45cb314`. Exact-head WAN route, HTTPD security, and WAN DHCP Actions must pass on this correction; earlier runs on `29800014` remain FAIL and are not reclassified.

## 2026-12-26 — Update remaining WAN route source probes to the implementation body

- Parent `main` `29800014bc06afa8e62be6f56e2222d5ce7de92e` retained three exact-source probes in `.github/workflows/wan-route-status.yml` that still extracted `start_wan(void)`. That public function is now only the compatibility wrapper; the PPP demand-connect, TCP-syncookie preflight, and DHCP callback checks must inspect `start_wan_internal(int *remote_service_status_out)`.
- Updated all three probes. The adjacent `29800014` commit already corrected the firewall/HTTPD/USB-modem/ifname contracts and removed an unnecessary firewall-policy include from the focused route test to keep its strict `-Werror` compile clean.
- Exact-head WAN route Actions must be checked on this commit; the run on `29800014bc06afa8e62be6f56e2222d5ce7de92e` was still in progress at inspection. No local toolchain, firmware, or hardware result is claimed.

## 2026-12-26 — Repair exact-head CI contracts after WAN startup split

- Exact `f2b5d100a1c340494414a61169ef0a11a3860e8a` Actions exposed source/test contract failures after the `start_wan_internal()` extraction: the route-policy test pulled unrelated static firewall helpers into a `-Werror` translation unit (unused-function errors); firewall-startup still expected the old boot gate argument; HTTPD switch/VLAN and USB modem workflow probes extracted the compatibility wrapper instead of the implementation; and the DHCP workflow plus standalone interface-name checker still located the old definition.
- Removed the firewall-header dependency from the focused route test while retaining first-error route-readiness assertions; the WAN route workflow separately verifies that PID 1 passes readiness to VPN and UPnP gates. Updated identified workflow/checker extraction points and the firewall contract to use the checked readiness out-parameter, while retaining full WAN status for DEGRADED boot.
- Exact-head reruns are required. The prior f2 SHA had failures in WAN route #51982517134, Firewall Startup #51982517147, HTTPD security #51982517231, USB modem #51982517252 and WAN DHCP callback #51982517277. These are not PASS results. No local checkout/compiler run or hardware validation is claimed.

---

## 2026-12-26 — Follow WAN startup implementation split across source-contract checkers

- The new static-WAN readiness out-parameter keeps the public `start_wan()` as a compatibility wrapper and moves its implementation body to `start_wan_internal()`. Exact-source checkers that intentionally inspect the implementation still anchored to the wrapper and would consequently validate an empty function or fail to find the early-abort, firewall, MTU, DNS, and VLAN setup paths.
- Updated the modem/WAN, DNS-read, WAN-firewall, initial-MTU and VLAN-setup checkers to inspect the implementation body, and updated the init-router caller contract for the new out-parameter while preserving the full `wan_start_status` boot aggregation. The IPv6 service-type checker already received the same anchor adjustment in `c98dede020b9c282561d8b812fdd1b485281731d`.
- Parent `main`: `c98dede020b9c282561d8b812fdd1b485281731d`. Exact-head WAN, IPv6, modem, DNS, firewall, MTU and VLAN Actions must verify these contracts; no local execution is claimed.

---

## 2026-12-26 — Follow WAN startup refactor in IPv6 source contract

- IPv6 service-type run #51982007658 on `bae39b3f0b15dd435a0d6094bb33bd33f9e80c3a` passed all six GNU89 ASan/UBSan policy binaries, then failed only because `scripts/check_ipv6_service_type_status.py` still extracted the IPoE IPv6 block from `start_wan(void)`. The static IPoE implementation now lives in `start_wan_internal(int *remote_service_status_out)`; the public `start_wan()` wrapper only delegates, so the old source-check anchor was stale.
- Updated the checker to inspect the implementation body, preserving the existing service-type error/cleanup ordering assertions. No product source changed in this correction.
- The WAN startup implementation boundary and duplicate-tail syntax issue were separately repaired in parent `e5b5734bc80447867a95b99f202a85b397d7cd94`; rerun the IPv6 service-type and WAN-route checks on this exact new head.

## 2026-12-26 — Repair WAN startup helper boundary before CI acceptance

- Diff review of `bae39b3f0b15dd435a0d6094bb33bd33f9e80c3a` caught a source-edit boundary error: the new `start_wan_internal()` wrapper split had left a duplicate fragment of the PPPoE passthrough tail after the public wrapper and omitted the abort-status adapter definition. The existing complete passthrough block remained in the internal body, but the trailing fragment made the translation unit invalid.
- Restored the abort-status adapter before `start_wan_internal()`, removed only the stray duplicate tail, and rechecked that PPPoE passthrough remains inside the implementation before the readiness output and return. This corrective commit must pass the same exact-head WAN route workflow before the original readiness fix is accepted.
- Parent `main`: `bae39b3f0b15dd435a0d6094bb33bd33f9e80c3a`. No local compiler run is available; exact-SHA Actions provide the next compiler/test result.

---

## 2026-12-26 — Separate static WAN route readiness from optional post-route failures

- Found a startup-gate mismatch: static IPoE already exposes its core IPv4 route result separately and uses it to decide whether UPnP may be refreshed, but `init_router()` gated both VPN server and UPnP startup on the full `start_wan()` diagnostic status. A later best-effort post-route failure (for example, a custom post-up hook or optional service) therefore denied remote listeners even when static IPv4 configuration and routing had succeeded. The full WAN status remains important for reporting DEGRADED boot and is not discarded.
- Added `start_wan_with_remote_service_status()`: static IPoE derives remote-listener readiness from prior WAN preparation, static configuration and the core route phase; dynamic WAN and pre-route aborts retain the prior strict full-status gate. The legacy `start_wan()` API and full diagnostic return remain unchanged. VPN/UPnP boot authorization now consumes the distinct readiness result.
- Added GNU89-compatible route-policy regressions proving later optional failures do not revoke a ready static IPv4 path, while prior preparation, configuration and route failures remain fail-closed. Extended the WAN route workflow's embedded source contract; its existing GNU89 ASan/UBSan step executes the policy test.
- Parent `main`: `b1951c16f7272b5addd7865f403a1947b6ffc788`. Exact-head WAN route Actions are required. No local checkout/toolchain run, target firmware build, or physical-router validation is claimed.

---

## 2026-12-26 — Make required iNIC bridge source contract formatting-tolerant

- LAN bridge workflow #51980207719 on exact SHA `c4d416f75f70952cf05914b3c1f24dc697987eea` passed all three GNU89 ASan/UBSan policy binaries and the LAN DHCP-stop integration checker, then failed at the generic bridge required-operation string matcher for `required iNIC MII module`. The production status merge was present and correctly ordered, but its multiline call had a space after the opening parenthesis that the generic single-line capture template did not allow.
- Removed this block-wrapped required module from the generic capture tuple and added a dedicated ordered source contract for load → record → merge into `bridge_setup_status`. No product source changed in this checker-only correction.
- Parent `main`: `c4d416f75f70952cf05914b3c1f24dc697987eea`. Rerun LAN bridge/wireless wait Actions on the new exact SHA; no local execution or hardware validation is claimed.

## 2026-12-26 — Correct LAN bridge regression marker after exact-SHA test failure

- LAN bridge/wireless wait run #51980016771 on `a6c8f963f6e6b901e75a2ec4b845b13d6781eacf` compiled and passed both GNU89 policy binaries plus the LAN restart source contract, then failed in `scripts/check_bridge_init_waits.py:80`: the new regression invocation was split across lines, while the source checker expected a single-line argument prefix. This was a checker formatting mismatch, not a production or C-test failure.
- Relaxed only that assertion to match the distinctive argument/result fragment while retaining the exact `ENODEV` bridge-gate expectation. Parent `main`: `2808531378eb16fc76d34ad975ef528929dfeeb1`; the LAN bridge workflow must be rerun on the new exact head.

## 2026-12-27 01:08 CST (UTC+8) — Align LAN DHCP teardown regression with first-error preservation

- Exact-head WAN DHCP callback run #51979753591 on `3b2882f902586b7e3d314625ba89025dbcfb3811` passed the USB modem and WAN interface policy regressions and compiled/ran the LAN DHCP policy tests, then failed in `scripts/check_lan_dhcp_deconfig.py:610`. Its source contract still required the old direct `return ap_dhcp_stop_status;`.
- The production caller on that SHA retains a failed pre-stop LAN address snapshot in `conntrack_status` and returns `rc_first_service_start_status(conntrack_status, ap_dhcp_stop_status)` when AP DHCP shutdown also fails. Updated the shared callback checker to require the earlier error capture and chronological aggregation, and reject the obsolete direct return. The dedicated LAN restart checker and policy regression cover the same runtime contract.
- Parent `main`: `a6c8f963f6e6b901e75a2ec4b845b13d6781eacf`. Fresh exact-head WAN DHCP callback and AI handoff Actions are required. No local full-checkout execution, firmware L3, or physical-router L4 result is claimed.

---

## 2026-12-26 — Block LAN bridge startup when required iNIC MII module loading fails

- Found a required-prerequisite gating gap in `init_bridge()`: under `USE_RT3352_MII`, `init_bridge_load_module_verified("iNIC_mii", ...)` was explicitly logged as a required module and recorded in the aggregate bridge diagnostics, but its status was not merged into `bridge_setup_status`. A module-load failure could therefore leave the later `lan_bridge_start_block_status` gate at success and allow `br0` startup despite the required MII backend being unavailable.
- Folded the module result into the existing first-error required-setup accumulator. Added a GNU89 policy regression proving an iNIC module error blocks bridge-up even when guest rollback succeeds, and strengthened the bridge source contract to distinguish this required module from the optional guest VLAN.
- Parent `main`: `3b2882f902586b7e3d314625ba89025dbcfb3811`. Exact-head LAN bridge/wireless wait Actions must verify the source contract and GNU89 ASan/UBSan test; no local execution, firmware L3, or hardware L4 result is claimed.

## 2026-12-26 — Preserve the first router LAN teardown failure

- Found a caller-visible first-error loss in `stop_lan_with_teardown_state()`: router mode snapshots `lan_ipaddr_t` before stopping the previous AP DHCP client. A failed snapshot was retained in `conntrack_status`, but a later `stop_udhcpc_lan()` failure returned directly and hid the earlier status. The teardown still correctly aborts before changing bridge/address state when the DHCP client cannot be stopped.
- The abort now returns `rc_first_service_start_status(conntrack_status, ap_dhcp_stop_status)`. Added a policy regression for both the earlier-snapshot-failure and DHCP-stop-only cases, plus a source-contract assertion that the real caller aggregates them in order.
- Parent `main`: `6142a9345175256a4d705ac6cd069b8eb2e01d46`. Exact-head LAN bridge/wireless wait, source-contract and GNU89 ASan/UBSan Actions must be checked for the new commit; no local execution, firmware L3, or physical-router L4 result is claimed.

## 2026-12-27 00:50 CST (UTC+8) — Align deferred reconnect abort source contract

- WAN teardown Actions run #51977367949 failed on exact SHA `1fcaac58057b3ce8c19326e3eb5f7d87ecd1a3fc` after the runtime policy regressions passed. The embedded source contract still searched for `return status;` after `try_wan_reconnect()` had correctly changed the deferred-reconnect failure path to `return wan_start_abort_with_error_state(status);`; the resulting `ValueError: substring not found` was a stale test assertion, not a production runtime failure.
- Updated the embedded workflow contract to require the actual fail-closed abort return before watchdog startup. No product source changed in this correction.
- Base `main`: `53b18a9695781201f651c21c94454e576f56206e`. The exact-parent WAN teardown run #51977667111 was queued when this correction was prepared; this new commit supersedes that run for validation. Exact-head push Actions for THIS COMMIT must be inspected.
- Local checkout/tests were unavailable; no local execution, firmware L3, or hardware L4 result is claimed.

## 2026-12-26 — Close WAN callback and iNIC contracts; XY-C1 L3 completed

## 2026-12-26 - WireGuard cleanup probe hardening and lifecycle snapshot validation

- Hardened WireGuard route teardown against ambiguous rule enumeration, foreign-rule ownership probe errors, and default-route inspection failures; probe errors now abort cleanup rather than being treated as no-match.
- Added WireGuard regression cases for route candidate inspection errors, policy-rule enumeration/ownership errors, and route-presence inspection errors. Repaired the orphan-state fixture by removing grep-shim diagnostic writes from the event log and ordering specific injections before generic route-pattern matching.
- WireGuard orphan-state lifecycle checks passed on descendant `c40234346d5bd7fce5bd1e0791259f3c20a52c2f`. Process aggregate and XY-C1 exact-head completion were not yet established at the last poll; recheck before reporting.
- Earlier slices in this continuation: cgroup v1 cleanup writes one PID per operation and preserves first failure; service lifecycle validates consistent process snapshots; PID 1 child-mask restoration failures activate polling reaping.


- Exact `a8b5d9a40a36e2c4b30343daeb7fe8a5579b42fa` Actions: WAN route #51960318175, HTTPD #51960318151, AI handoff #51960318185, MiniUPnP select #51960318184, M-SEARCH #51960318166, UDP #51960318191, NFQUEUE #51960318334, options #51960318402, network/lease #51960318223, 802.1x #51960318219 and workflow-size #51960318196 — SUCCESS.
- Process inventory/lifecycle fail-closed #51960110031 on `a6519ada5b908e4906ce38310f39d1e198798b2a` — SUCCESS, closing the iNIC diagnostic contract correction.
- XY-C1 Build, TRX verification and artifact upload all completed SUCCESS on production-source SHA `9bb7954149078c4619763e2985a92e8d507344bc` (run #51959493608). Artifact #17916881445 is `XY-C1-firmware-9bb7954149078c4619763e2985a92e8d507344bc`, 13,043,215 bytes. Only post-build ccache cleanup remained in progress at last poll. Descendant commits through a8 changed no firmware inputs; exact-a8 detector correctly skipped redundant Build/TRX/upload.
- WAN callback product regression #51959493448/#51959493574 and WAN route source contract #51960318175 passed. The regular-file/foreign-symlink callback collision is closed. Physical-router L4 remains NOT VERIFIED.
- Base `main` SHA: `a8b5d9a40a36e2c4b30343daeb7fe8a5579b42fa`. No local toolchain execution is claimed.

---

## 2026-12-26 — Align WAN route workflow with managed deferred callback identity

- The WAN route operation run #51959884422 on exact SHA `608b41f9dfc0803c52925e318ca83042f29c2b7e` passed the updated standalone checker, then failed at line 1395 in the workflow's embedded source contract. A duplicate assertion still required the old generic `check_if_file_exist_status(SCRIPT_UDHCPC_WAN,...)` call.
- Updated the embedded `wan-route-status.yml` contract to assert exact `/sbin/rc` callback symlink inspection, errno preservation, normalization via `wan_deferred_reconnect_callback_ready()`, failure return before the already-published no-op, and the adversarial regular-file/foreign-symlink regression.
- The Process fail-closed run #51959493548 exposed a separate stale “optional iNIC isolation reset failed” assertion; `a6519ada5b908e4906ce38310f39d1e198798b2a` aligns it with the production fail-closed diagnostic. Exact a651 run #51960110031 was IN_PROGRESS at the last poll.
- Parent `main` SHA: `a6519ada5b908e4906ce38310f39d1e198798b2a`. New WAN route workflow Actions must verify the duplicate contract correction. No firmware L3 or hardware L4 is claimed.

---

## 2026-12-26 — Align process-lifecycle contract with required iNIC isolation failure

- Exact-9bb Process inventory and lifecycle fail-closed run #51959493548 failed in the embedded LAN startup source contract at the stale assertion `"optional iNIC isolation reset failed" in switch_vlan`. The production code on parent 4d intentionally changed this path to a required gate and emits `"required iNIC isolation reset failed (status=%d); VLAN restart remains fail-closed"`; this is a test-contract mismatch, not a runtime failure.
- Updated `.github/workflows/process-lifecycle-regression.yml` to require the new error text and the fail-closed diagnostic, preserving the intended regression coverage. The earlier ASan/UBSan lifecycle tests and LAN bridge policy checks in the failed job had passed before the assertion.
- Parent `main` SHA: `608b41f9dfc0803c52925e318ca83042f29c2b7e`. WAN route checker alignment commit `608b41f9dfc0803c52925e318ca83042f29c2b7e` has AI handoff SUCCESS; exact WAN route operation #51959884422 was still IN_PROGRESS on that SHA. XY-C1 #51959493608 remained at Build on 9bb; no L3/L4 result is claimed.

---

## 2026-12-26 — Align deferred WAN watchdog checker with managed callback ownership

- Exact-9bb WAN route operation run #51959493338 failed at `scripts/check_wan_deferred_watchdog_status.py:192`: its source checker still required the deleted generic `check_if_file_exist_status(SCRIPT_UDHCPC_WAN,...)` call. This is a stale contract assertion; the same source/test commit already passed WAN interface teardown #51959493448 (including GNU89 ASan/UBSan policy test and embedded source contract) and WAN DHCP callback #51959493574.
- Updated the watchdog checker to require the new sequence: inspect `SCRIPT_UDHCPC_WAN` with `ppp_callback_link_state_with("/sbin/rc",...)`, preserve errno, normalize through `wan_deferred_reconnect_callback_ready()`, return errors before the “already published” no-op, and only then select modem/consume the deadline. Added explicit assertions for the ownership policy and registered adversarial regression test, and for absence of the generic existence guard.
- Exact-9bb AI handoff #51959493362, Process inventory #51959493366, Workflow size #51959493553, DNSMasq lifecycle #51959493357 and router-mode NVRAM #51959493658 — SUCCESS. XY-C1 #51959493608 was still building; Process fail-closed #51959493548 and NVRAM transaction audit #51959493416 were still running at the last poll. No L3/L4 claim.
- Parent `main` SHA: `9bb7954149078c4619763e2985a92e8d507344bc`. This is a checker/handoff/log correction only; new WAN route operation Actions must validate the updated exact SHA.

---

## 2026-12-26 — Require exact ownership for the deferred WAN callback marker

- Found a deferred reconnect state-confusion defect in `deferred_wan_connect()`: `SCRIPT_UDHCPC_WAN` is the fixed `/tmp/udhcpc.script` callback symlink created by `create_cb_links()` with exact target `/sbin/rc`. The consumer used only generic file existence and returned success when any filesystem object occupied that path. A regular file or foreign symlink in sticky `/tmp` could therefore masquerade as the active callback namespace and suppress deferred WAN startup indefinitely while leaving the deadline pending.
- Replaced the existence check with the existing `ppp_callback_link_state_with()` ownership/target validation and a tri-state normalizer: missing permits reconnect; only the exact owned callback is considered already published; unsafe object/lookup errors are returned so the request is not consumed. Added GNU89 regression cases for missing path, planted regular file, exact symlink, wrong target, unknown state and invalid output; extended the WAN teardown source contract.
- Parent `main` SHA: `4d5170eb7f6701414df6deb1463b5feb8e330653`. The preceding iNIC bridge slice's exact-head LAN bridge regression #51959169012 passed. Its other WAN DHCP callback, switch CLI, NVRAM and XY-C1 checks were still pending at the time of this handoff update. The new callback-marker slice requires its own exact-SHA Actions. No local firmware or router test is claimed.

---

## 2026-12-26 — Propagate required iNIC switch-isolation reset failures

- Found a runtime VLAN status-loss defect in `switch_config_vlan(0)`: checked interface/radio state marks the iNIC isolation reset as required, but a failing `phy_isolate_inic(0)` was logged as “optional” and then converted to a successful return. This could let `restart_switch_config_vlan()` continue through WAN PVID/forwarding restoration despite the required iNIC switch operation failing.
- Confirmed both switch backend contracts: RTL8367 returns positive errno from the ioctl wrapper; the MTK ESW backend explicitly returns positive `EOPNOTSUPP` for unsupported iNIC isolation and documents that callers must not treat it as a successful no-op.
- The bridge policy now preserves positive backend errno and normalizes negative errno-style failures to `EIO`. The runtime caller returns the required reset error, allowing the existing restart path to keep WAN forwarding quiesced and preserve first-error reporting. Added GNU89 unit assertions and source-contract checks for active/unavailable, success, failure and malformed status cases.
- Parent `main` SHA: `964b9ed86b25839817f94be64f0ed5eea5d033b1`. Exact-head LAN bridge regression and any triggered Actions must be inspected after this atomic commit. No local firmware build, TRX, or physical-router result is claimed.

---

## 2026-12-26 — Complete handoff validator checkpoint wording and record Optware CI closure

- AI handoff run #51958332334 on `d0c3dd644b3c03c294cb29efd18e98468695de5c` passed its earlier checkpoint/header checks, then failed because the current handoff lacked the exact phrase `Before context exhaustion`. Added the required timing statement.
- Exact-head Process fail-closed #51958057743 and Storage Hotplug #51958057771 on `8b1bd8dd4c4dbd8d1463abe3f120502003a09075` both completed SUCCESS. This validates the Optware resolved-hook contract and BusyBox ash startup/teardown/symlink regression; the obsolete checker assertion and malformed fixture are closed.
- Exact-head d0c3dd6 MiniUPnP M-SEARCH #51958332331, select #51958332370, UDP #51958332390, options #51958332361, 802.1x #51958332351, network/lease #51958332343 and NFQUEUE #51958332337 completed SUCCESS. AI docs was the only observed failure on d0c3dd6.
- Base `main` SHA: `d0c3dd644b3c03c294cb29efd18e98468695de5c`. Revalidate the new head's AI workflow and continue XY-C1 L3 polling; no physical-router L4 is claimed.

---

## 2026-12-26 — Restore required current-handoff checkpoint contract

- AI handoff documentation run #51958093415 on exact SHA `1dd3654a64d47c513218b776bd9c5ee34ec16e61` failed in `scripts/check_ai_handoff_docs.py`: `current handoff does not require an end-of-session accuracy checkpoint`.
- The handoff described the checkpoint under a different heading and omitted the validator's exact mandatory checkpoint statement. Restored the canonical section name, explicit conditional-edit statement, and required canonical headings for current repository state, active task, verification boundary, and exact first action. The source baseline and active Optware task remain unchanged.
- Base `main` SHA: `1dd3654a64d47c513218b776bd9c5ee34ec16e61`. This documentation-only repair addresses a concrete exact-head CI failure; no firmware or router result is implied. Re-run AI handoff validation on the new exact SHA.

---

## 2026-12-26 — Align Optware source contract with resolved hook execution

- Exact Process fail-closed run #51957692217 on `685e6c83239d5fcaa431a1911aeed846901f86b7` reached and passed the Optware shell regressions, including the new in-tree/external hook-symlink case, then failed in `scripts/check_optware_lifecycle_lock.py` with `missing explicit service fd-handoff rule: sed -n '2p' "$1"`.
- The checker still expected the pre-resolver runner to inspect/execute the original `$1`. The corrected runner first canonicalizes an in-tree symlink into `$_optware_service_exec`, then inspects the second-line lock marker on that resolved executable and closes fd 9 for ordinary hooks. Updated the contract to assert this ordering and resolved-path use instead of the obsolete argument spelling.
- Exact-head Storage Hotplug #51957692264 was still running its firmware BusyBox ash lifecycle suite at the last poll; its earlier shell syntax, startup, teardown and symlink-hook tests passed. XY-C1 #51957297681 on production source SHA `1d6284b4ec49b6f6e4baca50ff827d53884c995e` was still building; no L3 result is claimed.
- Base `main` SHA: `685e6c83239d5fcaa431a1911aeed846901f86b7`. This is a checker/test-contract correction only. New Process and Storage Actions must validate the corrected tree. No local test execution, firmware L3, or router L4 is claimed.

---

## 2026-12-26 — Remove duplicate terminator in Optware startup fixture

- Follow-up inspection after reordering the hook-symlink test found the original missing-directory guard's closing `fi` was retained twice. Removed the duplicate terminator; the complete missing-directory guard now precedes the symlink test as a balanced block.
- Base `main` SHA: `1d897f873f98b6876a7561a66537b5ce69fc967b`. The previous exact-head Storage Hotplug / Process lifecycle runs failed on earlier fixture structure. New Actions must be validated on this commit's own SHA.

---

## 2026-12-26 — Repair Optware hook-symlink regression placement

- Exact-head Storage Hotplug #51957297678 failed at shell parsing: the new in-tree/external symlink regression had been inserted immediately after the missing-directory `then`, concatenating the first comment to the `if` line and placing its diagnostic body after the regression. This was a test-harness placement defect, not a firmware result.
- Moved the regression after the complete missing-directory assertion, restored valid `if/then/fi` structure, and normalized hook event format strings to produce actual newline-delimited records.
- Base `main` SHA: `ea36d2c4f2ed08a2ff4bd37a57f4f8f1fa8f4b43`. Previous source commit `1d6284b4ec49b6f6e4baca50ff827d53884c995e` is superseded for CI purposes. New exact-head Storage Hotplug and Process lifecycle Actions are required.

---

## 2026-12-26 — Fix exact function-signature assertion in Optware source contract

- The helper is now a standalone resolver, but inspection of the Process static checker found its signature assertion encoded a literal backslash-n rather than a newline. Replaced that fragile escape with Python `chr(10)`, so the contract counts the actual function definitions and verifies their order.
- Base `main` SHA: `1d6284b4ec49b6f6e4baca50ff827d53884c995e`. Storage Hotplug, Process lifecycle and XY-C1 Actions on the preceding helper correction remain pending at last poll; this checker-only correction supersedes the prior Process run. No local test execution or firmware result is claimed.

---

## 2026-12-26 — Correct Optware hook resolver function placement

- Follow-up to `91a95fedef18601f0785d6d48154a62622b60d5e`: source inspection caught a malformed insertion where the resolver text was placed inside the runner body and the previous runner tail remained at top level. The new root-aware path therefore had no standalone resolver; that SHA is not considered verified.
- Rebuilt the helper section with a standalone `optware_lifecycle_resolve_service_hook()` before `optware_lifecycle_run_service()`, removed the duplicate stale body, and tightened the Process source contract to require exactly one standalone resolver and runner in the correct order.
- Base `main` SHA: `91a95fedef18601f0785d6d48154a62622b60d5e`. Exact-head Storage Hotplug and Process Actions for the preceding SHA were still running at inspection; this correction supersedes them. New exact-SHA Actions are required. No local shell or firmware result is claimed.

---

## 2026-12-26 — Keep Optware service-hook symlinks inside the mounted tree

- Found a distinct privileged execution gap after parent-directory validation: the hook loop followed executable leaf symlinks without constraining their target. A link such as `/opt/etc/init.d/S02-foo -> /etc/rc.local` could execute a host-root script.
- Preserve intentional package links (including `S10iptables -> /opt/bin/update_iptables.sh`) while resolving each hook with BusyBox `readlink -f -n`, requiring the canonical executable to remain below the mounted `/opt` root, and executing that resolved target. The root is passed through start, stop and partial-start rollback.
- Added a BusyBox lifecycle regression: an in-tree symlink target containing spaces must start/stop; an external target must never execute. Startup rollback must stop the internal hook after rejecting the external hook. Added source-contract assertions.
- Base `main` SHA: `61e486b1078b8fa3c7b3d6da7d1b6f9ae4ef7fc7`. No local shell execution is claimed; exact-head Storage Hotplug and Process lifecycle Actions are authoritative. Firmware L3/L4 not claimed.

---

## 2026-12-26 — Revalidate Optware service-hook path ancestry before execution

- Found a privileged path-redirection gap: the firewall-revoke path checked only whether the final `/opt/etc/init.d` component was a symlink, and safe-removal relied on mount-time validation. Replacing an ancestor such as `/opt/etc` after mount could redirect root-run stop hooks outside the mounted Optware tree.
- Added `optware_lifecycle_run_services_checked()` to validate every existing path component below the verified `/opt` root and require a readable/searchable real directory immediately before dispatch. Applied it to removable startup, MTD startup, safe removal and firewall-revoke stop.
- Added a functional shell regression that plants an executable hook behind a symlinked `etc` ancestor and proves both start and stop dispatch fail before the outside hook executes. Updated the Storage Hotplug source contract for all four callsites.
- Base `main` SHA: `bbcb2ce0439eee05f87eb8007a6da9c78b325f93`. No local shell/BusyBox execution is claimed; exact-head Storage Hotplug Actions provide runtime evidence. Firmware L3 and physical-router L4 are not claimed.

---

## 2026-12-26 21:07 CST (UTC+8) — Scope WireGuard connmark restore to its routing mark

- Base main SHA: `f191082e506b88de4b5911af5691c123e22ae6f3`.
- Reviewed packet-mark setup, teardown and rollback. The PREROUTING `CONNMARK --restore-mark` rule was global to every UDP conntrack, but WireGuard removed it whenever it found the rule, even when it predated WireGuard and belonged to another routing consumer.
- Scoped WireGuard's restore rule to the reserved `WG_ROUTE_MARK` conntrack mark in setup, cleanup and rollback. This preserves any pre-existing unscoped restore rule and limits the WireGuard operation to its own marked UDP flows.
- Extended the lifecycle fixture with a pre-existing generic restore rule. It distinguishes generic from mark-scoped rules and asserts successful teardown deletes only the WireGuard-scoped rule. Exact-SHA Actions are authoritative; no local shell run is claimed.
- Parent exact-SHA WireGuard lifecycle #51951957046 passed; parent XY-C1 #51951957066 was still in progress at the last check. No target firmware L3 or hardware L4 claim.
- Exact new commit SHA `639a211686258dcda136f854ac3f604c687ef10a`: WireGuard lifecycle #51953453807, private configuration #51953453788, Process inventory #51953453868, Process fail-closed #51953453846, AI handoff docs #51953453881, six MiniUPnP regressions and 802.1x #51953453763 all SUCCESS. XY-C1 #51953453818 remains IN_PROGRESS (Build running; TRX/artifact pending). No firmware L3 or hardware L4 claim.

---

## 2026-12-26 21:43 CST (UTC+8) — Preserve original packet-rule teardown errno across rollback

- Base main SHA: `e8122b30e0b4d957481673059c3abdfb2b145138`; current exact-head WireGuard lifecycle run #51951773328 failed after POSIX shell syntax passed.
- Inspected failing job #160625062644 logs. The SAVE-rule deletion stub correctly returned status 61; rollback then called `wg_packet_mark_up()`, which reused the same global `wg_packet_mark_status` variable and overwrote the saved 61 with status 1 while checking/re-adding the missing restore rule. The source consequently returned 1 and the test observed the unrelated policy-cleanup status.
- Fixed the shared-global collision by using `wg_packet_mark_up_status` throughout setup/rollback and `wg_packet_mark_down_status` throughout teardown, so a nested rollback cannot overwrite the initiating failure. The lifecycle test retains its isolated event log and verifies the foreign-rule fixture is absent before packet teardown injections; temporary per-delete debug printing was removed.
- This is the first confirmed source logic bug in the packet-mark teardown path. Current exact-SHA regression must prove both injected deletion statuses (61, 62) are preserved and later cleanup succeeds. Previous SHA status is not validation of this fix.
- XY-C1 run #51951773371 and AI docs #51951773257 on parent `e8122b30e0b4d957481673059c3abdfb2b145138` were pending at inspection. No local host test or target firmware/TRX L3/L4 claim.

---

## 2026-12-26 21:36 CST (UTC+8) — Isolate WireGuard packet-rule deletion fault injections

- Base main SHA: `f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9`; test-path rewrite fix `f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9`.
- Exact-head WireGuard run #51951404213 passed POSIX syntax and the successful-start checks, confirming the temporary src_valid_mark path was redirected and set to 1. It then failed at packet-rule deletion fault injection (expected 61, got 1).
- The event log shows a foreign policy-rule collision during route teardown; prior foreign-rule test records may be mixed into later diagnostics. This test-only update explicitly asserts the foreign fixture file has been removed, clears the event file before each injected failure, and logs selected iptables delete-injection environment values to verify SAVE/RAW statuses reach the stub.
- Check the next exact-head log for the iptables delete injection diagnostics and either fix the actual rule-kind/environment issue or, if the foreign-fixture assertion fails, repair test-state sequencing. No production source change is justified until the test pinpoints the cause.
- AI docs on parent f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9 and XY-C1 on parent e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f were pending at last observation. No local tests or firmware L3/L4 claimed.

---

## 2026-12-26 21:31 CST (UTC+8) — Make WireGuard src_valid_mark test redirection explicit

- Base main SHA: `e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f`; workflow self-path duplicate was removed in `e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f`.
- WireGuard diagnostic run #51951113643 on `82355d240990cc04630e7ebb2691baf6ae9d68bb` failed after syntax passed: start installed raw/CONNMARK rules then rolled them back, while the fixture's `src-valid-mark` file remained at its initial value. This commit changes the test's sed expression to replace any `WG_SRC_VALID_MARK_PATH` assignment, asserts the temporary path appears exactly in the generated script before execution, fixes the fixture's printf newline escaping, and prints the generated assignment on later status failures.
- The source file itself is unchanged in this diagnostic/fix slice; verify the new lifecycle Actions before assuming the root cause is resolved.
- The XY-C1 self-filter duplicate was exactly the second entry for its own workflow; its removal is committed but the resulting build is pending. Check exact-head XY-C1 for staged-header PASS, target build, TRX validation and artifact upload.
- AI handoff docs #51951113624 on parent `82355d240990cc04630e7ebb2691baf6ae9d68bb` PASS. No local shell tests, firmware L3 or physical-router L4 claimed.

---

## 2026-12-26 21:25 CST (UTC+8) — Remove duplicate XY-C1 workflow self-trigger

- Base main SHA: `82355d240990cc04630e7ebb2691baf6ae9d68bb`.
- Inspected XY-C1 run #51950874160 (head `6636f14284e05a7d62846fd8b58cf89ecfdecd40`): `scripts/check_samba_shared_header.py` failed because `.github/workflows/xy-c1-firmware-validation.yml` appeared twice in its own `push.paths` list (lines 29 and 183). The checker requires exactly one copy. Removed the second duplicate; no Samba code or staged-header contract was changed.
- WireGuard diagnostic run #51951113643 (head `82355d240990cc04630e7ebb2691baf6ae9d68bb`) FAILED at successful startup (expected status 0, got 1). Its new event/state output shows packet rules were installed, then rolled back, and the temporary `src_valid_mark` file stayed at its initial value. The next source/test task is to correct the test fixture's path substitution and add an explicit substitution assertion.
- AI docs run #51951113624 on `82355d240990cc04630e7ebb2691baf6ae9d68bb` PASS. Exact-head XY-C1 after this workflow edit must pass the self-check and continue to Build/TRX/artifact.
- No local checkout or host test. No firmware L3 or router L4 claim.

---

## 2026-12-26 21:20 CST (UTC+8) — Improve WireGuard lifecycle failure diagnostics

- Base main SHA: `6636f14284e05a7d62846fd8b58cf89ecfdecd40`; packet-marking source/test commit `6636f14284e05a7d62846fd8b58cf89ecfdecd40`.
- Exact-head WireGuard workflow #51950874124 FAILED: shell syntax checks passed, but `wireguard_lifecycle.sh` reported `expected status 0, got 1`; downstream private-key/boot steps were skipped. The failure output did not identify which assertion or command caused it.
- Added failure-only diagnostic output to the lifecycle test's shared `assert_status()`: on mismatch it prints the accumulated command event log and relevant interface, firewall, route, mark, rule, raw/mangle and sysctl fixture states. This is a test-only diagnostic improvement; no source behavior changed.
- XY-C1 #51950874160, handoff docs #51950874199, Process inventory #51950874121, fail-closed suite #51950874211 and several unrelated regression suites were still IN_PROGRESS at last observation. No L3 build/TRX evidence yet.
- No local checkout or host regression run; exact new-head Actions required.

---

## 2026-12-26 21:10 CST (UTC+8) — Add missing packet-mark lifecycle to the custom WireGuard launcher

- Base main SHA: `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`; preceding transactional route teardown commit: `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`.
- Confirmed XY-C1 Linux 4.4.198 enables conntrack marks, `NETFILTER_XT_CONNMARK=y`, `NETFILTER_XT_TARGET_CONNMARK=y`, `NETFILTER_XT_MATCH_ADDRTYPE=y`, raw/mangle tables as modules and proc sysctl. DIR-878, EA7500 and JCG-AC860M sampled configurations contain the same relevant options.
- Added raw PREROUTING anti-spoof guard, UDP CONNMARK save/restore for the chosen fwmark, and procfs enablement of `net.ipv4.conf.all.src_valid_mark=1` to the custom `wireguard.sh` startup path. Rules use `iptables -C` before append; repeated start will not duplicate them. The global sysctl intentionally remains enabled on stop.
- Added transactional rollback for partial packet-rule setup and teardown; stop removes packet-mark rules before policy routes and reinstalls them if later route cleanup fails. Lifecycle coverage injects raw/save/restore setup failures and save/raw teardown failures.
- Correction to the older dev-log claim: the sibling `trunk/user/wg-quick/src/wg-quick.sh` already implements CONNMARK/sysctl/raw-source-guard behavior; the custom `trunk/user/wireguard/wireguard.sh` launcher audited here did not.
- Parent exact-head #51949973489 WireGuard lifecycle PASS; #51949973476 AI docs PASS; #51949973465 Process inventory PASS; #51949973466 private config staging PASS. XY-C1 run #51949973495 FAILED before build at unrelated `Verify Samba shared-header staging contract`; TRX/artifact steps skipped. Current-slice Actions need exact-SHA verification.
- No local checkout or local shell test. No target MIPS firmware/TRX L3 or physical-router L4 validation claimed.

---

## 2026-12-26 20:48 CST (UTC+8) — Make WireGuard policy-route teardown transactional

- Base main SHA: `004f1a70648e64bbaa88b4133c26cf0fe3e0b231`; previous product-source/test baseline: `45544a0471877082d2048a13b6227945fedfad24`.
- Changed `wg_route_cleanup_mark()` to delete the managed default route before removing policy rules. A route-delete failure returns immediately with rules and fwmark untouched. If primary/suppress rule deletion or fwmark reset fails after earlier steps succeeded, rollback restores the route and all rules removed by this attempt while preserving the original error status and logging restoration failures.
- Extended `trunk/user/wireguard/tests/wireguard_lifecycle.sh` with independent route-delete (45), primary-rule-delete (46), suppress-rule-delete (47) and fwmark-reset (48) fault injections. Each verifies retained/restored interface, NAT, fwmark, route and both policy rules; final retry verifies complete cleanup.
- Repaired `SESSION_HANDOFF.md` after AI handoff validator failures #51949155302 and #51949468608; inspected logs showed the explicit end-of-session accuracy-checkpoint statement was missing. The handoff now restores the cross-session continuation contract and accurately records the missing CONNMARK/ `src_valid_mark` work as future tasks.
- Main also includes XY-C1 filter expansion commit `004f1a70648e64bbaa88b4133c26cf0fe3e0b231`, adding complete `trunk/user/wireguard/**` and `trunk/user/wg-quick/**` production filters. Exact-head XY-C1 and AI-doc Actions on that parent were in progress; inspect the resulting commit's own runs.
- Exact earlier parent Actions on `45544a0471877082d2048a13b6227945fedfad24`: WireGuard lifecycle #51948601167 PASS; Process inventory #51948601108 PASS; Process fail-closed #51948601164 PASS.
- No local checkout was available; local syntax and host execution NOT RUN. MIPS firmware/TRX L3 and physical-router L4 NOT VERIFIED.

---

## 2026-12-26 — WireGuard IPv4 full-tunnel policy routing

- Main before handoff-doc update: `10943722b7059b6e0b689f8b0aea2ec11960ecff`; source SHA `49fa30ecd068708ed1282d938e6aaf48c1e97418`; lifecycle test SHA `45544a0471877082d2048a13b6227945fedfad24`; exact code verification SHA `45544a0471877082d2048a13b6227945fedfad24`.
- Installed managed fwmark/table policy routing for unmarked IPv4 traffic, with marked WireGuard UDP endpoint traffic bypassing the tunnel default route.
- Added rule-ownership validation so teardown does not delete unrelated rules reusing a managed priority.
- Added CONNMARK save/restore for UDP endpoint connections and enabled `net.ipv4.conf.all.src_valid_mark=1`.
- Lifecycle coverage includes route install/idempotence, table collisions, foreign rule conflicts, route cleanup retry, conntrack cleanup retry, and rollback.
- Exact-SHA Actions: 51948601167 WireGuard lifecycle and key staging regression=completed/success; 51948601108 Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24=completed/success; 51948601164 Process inventory and lifecycle fail-closed regression=completed/success.
- XY-C1 artifact status: no successful artifact found for this code SHA.
- No physical router or target-kernel runtime test was performed.

## 2026-12-26 — WireGuard IPv4 full-tunnel and policy-rule ownership

- Current `main` HEAD: `45544a0471877082d2048a13b6227945fedfad24`.
- Added managed IPv4 full-tunnel policy routing for the custom WireGuard launcher: choose a free fwmark/table and rule-priority pair; route unmarked IPv4 traffic through `wg0`; allow marked endpoint UDP traffic to keep using the physical default route.
- Added conservative teardown: refuse to delete rules whose priority has been reused by unrelated policy; preserve the interface and NAT state when route cleanup fails.
- Added stateful lifecycle regressions for route installation, idempotent start, table collision, foreign rule conflict, teardown retry, and rollback.
- Follow-up work includes validating the exact-head WireGuard/Process Actions and XY-C1 TRX build. No router hardware validation was performed.
- Exact-head Actions: 51948601167 WireGuard lifecycle and key staging regression=completed/success; 51948601108 Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24=completed/success; 51948601164 Process inventory and lifecycle fail-closed regression=completed/success.

## 2026-12-26 — Propagate and normalize RC syslog timezone startup status

- Production change `02eaed6dca187bf120e79d861e40718a8efb8d1f`: `start_syslogd_unlocked()` now captures `setenv_tz()`, preserves the first remote-destination/timezone configuration error, still launches local syslog, and returns the configuration status after its RUNNING postcondition. Added a policy regression and source contract.
- Commit `4e9400d72e5690662fb77bf0ee88dfcc417a08d8` removed two stale source-check assertions that still expected the pre-fix return path.
- Follow-up `fab29067e6d123b69e7057e1817d895d9e60eac0` fixed a second edge case: negative legacy `setenv_tz()` / configuration status must not be assigned directly to `errno`. Negative results now normalize to positive `EIO`; positive errno-style first failures are preserved. Regression covers negative timezone and negative remote status.
- Exact Actions: Logger daemon lifecycle `51941635896` PASS and Process inventory `51941635686` PASS on `02eaed6`; descendant Process fail-closed `51941821087` and service ESRCH `51941821008` PASS on `4e9400d`; handoff docs `51942192367` PASS on `6e4baeb`. On current SHA `fab29067e6d123b69e7057e1817d895d9e60eac0`, Logger regression `51942410429` PASS (policy C regression and source contract), Process inventory `51942410473` PASS; Process fail-closed `51942410417`, XY-C1 `51942410408` and WAN DHCP callback `51942410422` remain IN_PROGRESS at checkpoint.
- XY-C1 `51941635594` on `02eaed6` was still IN_PROGRESS at last observation (Build step 56 active; TRX/artifact pending). No L3 result is claimed for either source SHA. The cancelled Process fail-closed run `51941635893` was superseded by a later push, not a test failure.
- No local checkout/MIPS toolchain or physical router was available; no local build/test or L4 validation is claimed.

---

