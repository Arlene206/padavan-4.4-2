## 2026-12-04 — Serialize IPTV proxy lifecycle transitions

- UDPXY/XUPnPD/IGMPproxy starts and stops relied on process-presence preflight but lacked a shared transaction lock. Concurrent starts could both observe ABSENT; a stop could finish while another start was still preparing config and that start could subsequently launch.
- Add one stable-inode cross-process lock to standalone start/stop APIs and the complete combined IPTV restart path. The internal composite functions use lock-held helpers instead of recursively acquiring the public wrapper.
- Boot-time AP proxy startup now calls a single locked `start_iptv_proxies()` API, preventing bulk stop from interleaving between UDPXY and XUPnPD startup.
- Add GNU89/ASan/UBSan lock contention, hardlink/symlink, invalid path, bounded EINTR and interrupted wait tests; add semantic source assertions for lock coverage and non-recursive internal calls. Extend Process workflow push/PR filters and test steps.
- Parent main `3d26114d63dd742871e99d8d0fd8bc431121dca5`; exact Process run #47415236597 passed AP #100/#101 and integration #119. XY-C1 #47415236539 was still at Build #43 with TRX/artifact pending; require exact new-head validation. Frozen backup unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Prevent AP startup side effects during helper imports

- sh_ezscript.sh's connAPSite() sources ap_script.sh to import its publication helpers. Without a direct-execution guard, this replayed the complete router startup body during each scan, including unconditional NVRAM default resets (ap_check/ap_black/ap_rule) and config/monitor initialization.
- Guard the startup body behind basename(ap_script.sh) while leaving shared helper declarations available to the sourcing worker.
- Add shell syntax/static checks and a sandboxed runtime import test. The sandbox relocates /tmp, /home/root and /etc/storage references into a disposable temp tree, stubs nvram/ps/logger, and asserts helper visibility with no NVRAM set operations.
- Parent main b5e89b5bccdbd3b009cb9cfb35e99655ab610d3c; exact-head validation pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Restore AP offline-network blacklist recording toggle

- The AP worker reads the NVRAM selector into `ap_black` and uses it to filter existing blacklist entries, but its post-connect Internet probe and blacklist append branch tested the unassigned `apblack` spelling. Enabling blacklist mode therefore did not record APs that connected without Internet access.
- Correct the condition to use `ap_black`; add a source regression requiring both the candidate-filter and post-connect-record branches to use the same selector and rejecting the typo.
- Parent main `be1555413d78a5605ec5e305c957eb08b035d971`; exact-head Process lifecycle #47414612764 and XY-C1 #47414612856 were still at initial setup when checked. Require new exact-SHA validation. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Retry AP site surveys using each band's own result

- Both 2.4 GHz and 5 GHz scan blocks checked the never-populated `wds_aplist` variable for `get_site_survey:No BssInfo`; retry output was also stored there, while later parsing consumed `wds_aplist2g` / `wds_aplist5g`. Empty survey responses therefore bypassed retries, and a retry could not update the consumed result.
- Correct both bounded retry checks/assignments to use the matching per-band result variable. Add a regression contract requiring exactly two correct error checks and three fetch assignments (initial + two retries) per band, while forbidding the generic variable.
- Parent main `e28f9fa3a74ed0545f09be77f0ee3374b718f0c7`. Process lifecycle/companion checks passed on this parent; XY-C1 #47414307745 was at Build #43 with TRX/artifact pending. Require exact new-head Process and XY-C1 validation. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Clean AP publisher staging after destination substitution

- Both identical `ap_publish_tmp_config()` copies detected a final-component symlink/non-regular destination after staging but returned without removing the private stage file and directory. A destination replacement at that check could therefore leak the stage directory on each rejected publish.
- On the unsafe-destination branch, clean the process-owned private stage and remove only the still-empty, still-owned initial placeholder; the cleanup helper refuses to remove a symlink or non-regular replacement.
- Add an injected test producer that swaps the destination to a symlink after stage content is written; assert rejection, preservation of the referent and zero leaked stage directories. Move the test EXIT cleanup trap immediately after TMP_DIR creation.
- Parent main `002e7c4062f12761ce5529d0eaf47a90cfbda4ec`; Process lifecycle AP steps #100/#101 and integration #119 passed on that parent. XY-C1 #47413616685 was at Build #43, TRX/artifact pending; the new source SHA needs exact-head validation. Frozen backup unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Enforce sticky /tmp throughout AP scan worker

- The AP scan worker still checked /tmp type and symlinks but did not require sticky-bit protection on config publication, lock allocation, scratch creation or cleanup.
- Reuse ap_script.sh's allowlisted owner-verification helper for /tmp/ap2g5g.txt and /tmp/ap2g5g; reserve missing output exclusively before rename and remove only our empty placeholder after failed first publication.
- Require sticky /tmp for worker publishing, lock, scratch allocation and cleanup. Add non-sticky directory regressions for all four paths.
- Restore the explicit final-component symlink/non-regular check inside both ap_publish_tmp_config() copies before atomic rename to satisfy the shared process-lifecycle integration contract. Move TMP_DIR initialization before the monitor write-status regression's first use.
- Parent main 290b79f71f57e2139b0e96677f78a9ff0aa9913a; exact-head Actions pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Correct the AP monitor write-failure regression parser

- The AP monitor write-status regression now checks production helper results and verifies that a failed heredoc write is handled before chmod and monitor launch.
- Correct its embedded AWK program: cleanup line detection must use pattern/action pairs, not standalone top-level if-statements. This preserves the intended ordering assertion while keeping the AWK source syntactically valid.
- Current parent/source SHA before this regression correction: d019c40bb6d0fecd291199e51acf412e0c73c0cf. Exact Process and XY-C1 Actions are required for the resulting commit; frozen backup stays 72f4f157a084f8184b9597ca5bf334b8080e5807.
## 2026-12-04 — Fail closed when AP monitor script generation is incomplete

- ap_script.sh generated the private sh_apauto monitor via heredoc cat but ignored its exit status. Filesystem exhaustion or another write error could leave a truncated executable that was chmodded and launched.
- Capture the heredoc status immediately after EOF. Only chmod and launch on zero; otherwise log, remove the incomplete script and directory, and skip startup.
- Extend ap_script_lock_cleanup.sh to run the production status helper with success/failure values and statically assert that the guard and cleanup precede chmod and monitor launch.
- Parent main fdd95b7deb9130fb5ae1f073b45831f29dfd6fe5; AP worker tests passed on 1c5a771. The intervening fdd95b7 AP source changes and this new change need exact-head Actions.

## 2026-12-04 — Protect AP relay config destination ownership

- Both top-level and generated sh_apauto.sh copies of ap_publish_tmp_config() lacked sticky-/tmp and existing destination owner validation; a missing target was not reserved before atomic rename.
- Add identical helpers to both copies: restrict targets to ap2g5g.txt/ap2g5g, require real sticky /tmp, reject symlink/non-regular nodes, create missing targets with noclobber + umask 077, verify current uid via BusyBox id/stat, and enforce mode 0600.
- Stage allocation and cleanup also require sticky /tmp. On first-time publish failures, remove only the empty owned placeholder created by this invocation; retain existing published configs.
- Regressions cover initial target reservation, mode/owner, dangling symlink refusal, non-sticky /tmp refusal, simulated foreign ownership, and cleanup of the first blacklist test workspace.
- Parent main 1c5a7713f6695fda6cd0751b00ce5b06f6634d90; exact-head host/firmware validation pending. Frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 unchanged; hardware L4 NOT VERIFIED.

## 2026-12-04 — Require owned sticky-/tmp AP blacklist path

- Review of initial snapshot/atomic-append code in 16d5c9e found a remaining race when /tmp/apblack.txt was a regular file owned by another uid: sticky /tmp would allow that owner to unlink or replace it between validation and cat/mv. A missing path also needed an exclusive initial create before reading.
- Add a shared path-preparation helper requiring sticky /tmp, regular non-symlink destination, exclusive noclobber creation if missing, current-uid ownership verification via BusyBox stat/id, and mode 0600.
- Both snapshot and atomic append now run this guard. Unsafe snapshot validation aborts this scan and releases its lock instead of continuing with an empty blacklist. SSID/BSSID lookup is fixed-string and treats read errors as fail-closed.
- Extend tests for missing-path creation, owner/mode, sticky-directory requirement, prior symlink/dangling-symlink/directory cases, repeated appends, injected rename failure and operator reset.
- Parent main 16d5c9e2d800d5413c9cfb82090f713ec5692d5a; exact-head host/firmware validation pending. Frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807; hardware L4 NOT VERIFIED.

## 2026-12-04 — Protect AP temporary blacklist reads and writes

- Privileged `sh_ezscript.sh` read `/tmp/apblack.txt` for candidate matching and appended with `echo >>`, permitting a planted symlink to redirect a root-owned append. Keep the existing ephemeral location and documented operator reset command (`echo "" > /tmp/apblack.txt`).
- Snapshot the global blacklist into the worker's private mode-0700 directory after rejecting symlinks and non-regular destinations. Match SSID/BSSID against the private mode-0600 snapshot rather than reopening the shared path for each candidate.
- Replace direct append with a private staged copy, one appended record, mode 0600 and final `mv -f` replacement. Recheck destination before rename; rename replaces a final-component symlink instead of following it. Fail closed on symlink, directory, copy, chmod or rename errors.
- Extend private workspace cleanup to validate and remove only four known regular files (site_survey, apc, blacklist, blacklist.update). Add tests for empty and repeated append, mode, injected rename failure, live/dangling symlinks, directory rejection, operator reset and cleanup of all private artifacts.
- Parent main `87878fc3349bcd6ab436acac8416d820de73e24d`; exact-host AP scratch allocator validation was in progress on that SHA (Process lifecycle #47410076331). XY-C1 #47410075407 was in progress before Build #43; older #47407366307 passed Build/TRX/artifact on `808d150`, which predates private scratch changes.
## 2026-12-04 — Correct AP scratch allocator identity and cleanup

- Review of 9fe0473e8635fff304a45e5123abba5fc120416d found the allocator used the literal "$" instead of the shell PID "$$", making all invocations share predictable path prefixes. Its recursive cleanup also lacked a path/child-type guard, and result files inherited the caller umask instead of being explicitly private.
- Use a true PID-qualified bounded-mkdir namespace, exclusive mode-0600 result files inside the mode-0700 directory, and cleanup restricted to the current process's expected attempt paths and two regular files. Avoid recursive rm -rf.
- Extend the regression to assert the PID-qualified retry path, both file modes, and rejection of cleanup paths outside the process-owned namespace.
- Parent main 9fe0473e8635fff304a45e5123abba5fc120416d; exact-head host and firmware validation for the correction pending. Hardware/router runtime L4 remains NOT VERIFIED.

## 2026-12-04 — Isolate AP scan matching scratch files

- After the AP scan-config and exclusive lock regression passed on `22bafaa`, review found further privileged writes to predictable `/tmp/ap2g5g_site_survey` and `/tmp/ap2g5g_apc`. Their fixed global names allowed pre-planted symlinks to redirect worker writes, and concurrent invocations could share intermediate results.
- Add a process-unique mode-0700 scan work directory under `/tmp`, allocated by bounded atomic `mkdir` retries with a PID-qualified name. Restore the caller umask after allocation. Replace all matching scratch reads/writes with files inside this private directory.
- Register an EXIT cleanup trap after directory creation; the worker already runs as a short-lived `sh_ezscript.sh` process from `ap_script.sh`, including success paths that call `exit`, so cleanup covers those exits. Signal handlers exit and therefore run EXIT cleanup.
- Extend AP lock regression to plant a symlink at attempt 0, require allocation to retry to a private directory at mode 0700, prove writes do not affect its target, and check cleanup removes only the owned directory.
- Parent main `22bafaa49e3a51c6bcd492c904fdecae1403852f`; exact AP lock/migration tests and companion workflows passed there. XY-C1 run #47407366307 on `808d150` remains in progress (Build active; TRX/artifact pending); #47408503581 on `22bafaa` skipped firmware steps, so no L3 claim yet. `/tmp/apblack.txt` remains for a separate security slice.
## 2026-12-04 — Restore AP scan config between symlink and lock tests

- The AP worker regression failed because the fixture removed `/tmp/ap2g5g` while testing dangling/live symlink and directory destinations, then ran lock acquisition without recreating the published config. The production lock helper correctly returned failure because its non-empty-config precondition was not met.
- Restore a valid published config after all publication rejection cases and before the lock tests. Remove temporary xtrace instrumentation after isolating the fixture precondition via a local POSIX-shell reproduction.
- Parent main `d970b368eaaddf36dc47ba6970fff6cc17b43778`; its Process lifecycle run was still progressing toward AP step #100. New exact-SHA Process and XY-C1 runs are required; no AP worker pass claimed yet.
## 2026-12-04 — Diagnose AP scan-config/lock regression

- Exact-head Process lifecycle run #47407366380 on `808d1509ff7145cbf65a052ed0d2beefeb829d66` failed at AP test step #100. The source and test passed `sh -n`; existing AP private-config publication and monitor process-count tests passed, but the new scan-config/lock block exited nonzero before its PASS marker.
- Add scoped shell xtrace around only the new scan-config/lock regression to identify the first failing command in the next exact-head run. No pass is claimed for this new block yet.
- XY-C1 #47407366307 on the same SHA remains in progress (Build active; TRX and artifact pending). Companion process inventory, AI handoff, MiniUPnP UDP/NFQUEUE/select and 802.1x checks passed.
## 2026-12-04 — Preserve AP scan-lock ownership under contention

- Finalize the AP worker hardening with a literal process-ID staging suffix `$$`, and make the caller return immediately when exclusive lock creation fails. Without this early return, the function could fall through to its final lock cleanup and delete another worker's lock.
- Extend the regression with static assertions that the legacy `touch /tmp/apc.lock` and direct config redirection are gone, and that the caller returns on lock contention before entering scan work. The concurrent fixture independently requires exactly one `acquired` and one `busy` result.
- Parent main `050b2592fab3beaa925529f1ee10309d3050d5fc`; preceding drafts `dcd294f` were not pushed to main. Earlier Process #47406446644 and XY-C1 #47406446814 were still running on `050b259` at last poll and cannot validate this final correction. Backup remains unchanged; L4 NOT VERIFIED.

## 2026-12-04 — Harden AP worker temporary config and scan lock

- Privileged `trunk/user/scripts/files/usr/bin/sh_ezscript.sh` opened predictable `/tmp/ap2g5g` with a direct `>` redirection and then used `touch /tmp/apc.lock` after a separate `[ ! -f ]` check. A dangling symlink in either path can redirect a root write; the lock check is also a TOCTOU race that permits two simultaneous workers to proceed.
- Add `ap_publish_scan_config()`: reject symlinked/non-regular input or destination, stage filtered config under an atomically claimed mode-0700 directory, chmod the file 0600, then atomically rename it into place. No direct redirection opens the predictable destination.
- Add `ap_acquire_scan_lock()`: verify a real /tmp and a nonempty published config, then create the lock with `umask 077; set -C; : >` in a subshell. Exclusive creation rejects existing files, symlinks and directories; simultaneous workers cannot both win.
- Extend `ap_script_lock_cleanup.sh` with temporary-tree tests for normal config publication, dangling/live symlink preservation, non-regular/missing inputs, lock mode, duplicate acquisition, symlink/directory rejection and a two-worker race. Add `sh_ezscript.sh` syntax and source-path coverage to the Process lifecycle and XY-C1 workflows.
- Parent main `c1504cd477522dd286c086029febc41878ef3e23`; XY-C1 #47405155459 is IN_PROGRESS on that parent SHA and includes the previous AP migrator. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged; no L4 claim.

## 2026-12-04 — Include AP migration helper in XY-C1 build trigger

- The installed AP helper `trunk/user/scripts/files/usr/bin/ap_script_migrate.sh` is part of the firmware image, but the explicit `.github/workflows/xy-c1-firmware-validation.yml` path filter covered `autostart.sh` and `ap_script.sh` without the migration helper. Consequently the helper's production change did not independently trigger a target image build.
- Add the installed helper to the main-only XY-C1 push path filter. The workflow already watches its own YAML, so this filter correction schedules a fresh build from the current tree and covers future changes to the helper.
- AP host regressions are green on `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`: HTTPD #47404453631 PASS; Process lifecycle #47404453639 PASS, 136/136 steps including AP migration; Process inventory #47404453628 PASS; AI docs #47404453942 PASS; MiniUPnP UDP #47404453626, NFQUEUE #47404453664, select #47404453638 and 802.1x #47404453603 PASS.
- Parent main `6d0c871202a0fe865210df073566f30764a73081`; frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`. The older XY-C1 #47403047399 still targets `3af4c53`, not the AP helper. No current-main firmware validation/L3 claim yet; hardware L4 NOT VERIFIED.

## 2026-12-04 — AP migration ash compatibility validated

- The AP migration fixture initially failed on `49ef161` because POSIX `sh`/dash ignores operands supplied to the dot builtin. The production helper correctly requires exactly two positional arguments; the test now uses `set -- "$stored" "$template"` before sourcing the helper in both digest-present and digest-absent subshells.
- Exact-head `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`: HTTPD Authentication/Security #47404453631 PASS, including AP migration and every downstream security regression; Process lifecycle #47404453639 PASS, all 136 steps including AP migration step #101; Process inventory #47404453628 PASS; AI handoff #47404453942 PASS; MiniUPnP UDP #47404453626, NFQUEUE #47404453664, select #47404453638 and 802.1x #47404453603 PASS.
- The earlier #47403929434 HTTPD and #47403929092 Process failures on `49ef161` are superseded by the corrected fixture and passing exact-head runs; keep the historical failure visible rather than relabeling it as a pass.
- Main at this checkpoint: `85cfbf7c3d1a8e8f604c7194a5f84d6ea9710b1f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. WireGuard XY-C1 #47403047399 is still running on `3af4c53` (Build active; TRX/artifact pending) and does not cover AP migrator changes. Hardware/router runtime L4 NOT VERIFIED.

## 2026-12-04 — Make AP migration no-command fixture POSIX-shell portable

- HTTPD auth/security #47403929434 and Process lifecycle regression #47403929092 on `49ef161` both stopped in the AP migration regression after `sh -n` passed. The helper returned its documented argument-count status 2 because the test sourced it as `. "$helper" "$path" "$template"`; Ubuntu `/bin/sh` (dash) does not replace positional parameters from arguments to the dot builtin. That test-only call therefore passed zero arguments, while the real firmware invokes the helper as an executable with two arguments.
- Set the two positional parameters explicitly with `set --` inside each isolated subshell, then source the helper without operands. This preserves the failing `command()` mock, tests the digest-present migration path and the genuinely missing-SHA path under portable `/bin/sh`, and does not change production behavior.
- Parent main: `49ef161ee879a8653c67c0ba243290b0506f6b47`. HTTPD auth/security #47403929434 and Process lifecycle regression #47403929092 failed only at the AP migration step; Process inventory #47403929084 PASS. WireGuard fallback #47403047411 PASS on `3af4c53`; XY-C1 #47403047399 remained pending Build/TRX/artifact at last poll. Frozen backup unchanged; hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Preserve AP stock-script migration without ash command builtin

- Source trace: boot-time `trunk/user/scripts/files/usr/bin/autostart.sh` invokes `/usr/bin/ap_script_migrate.sh` for an existing executable persistent AP script. The helper used `command -v sha256sum`; on BusyBox ash images built without optional `CONFIG_ASH_CMDCMD`, that probe fails even when the SHA256SUM applet is on PATH, so the one-time byte-identical legacy-stock migration is silently skipped.
- Replace the optional shell-builtin probe with a bounded PATH walk that accepts executable applet symlinks and returns unavailable only when the digest command truly cannot be found. The migration remains fail-closed when no strong digest utility exists.
- Extend `trunk/user/scripts/tests/ap_script_migration.sh`: the successful legacy migration sources the production helper with a shadow `command()` returning 127; a separate empty-PATH case verifies the legacy file remains untouched when SHA256SUM is genuinely absent.
- Add helper, test and fixture to both push/PR filters in `.github/workflows/process-lifecycle-regression.yml`, and run syntax plus the migration regression.
- Parent main SHA: `3af4c53dac8966cc843acb7e7d3f459d3cb9efc5`. WireGuard fallback workflow #47403047411 PASS on that SHA. XY-C1 #47403047399 was IN_PROGRESS (Build active; TRX/artifact pending) at last poll. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged; L4 NOT VERIFIED.
- Exact-head AP migration CI is pending until this commit is pushed; do not infer pass from local syntax alone.

## 2026-12-04 — Repair WireGuard wg-quick kernel/userspace fallback

- Shipped `/usr/bin/wg-quick` source `trunk/user/wg-quick/src/wg-quick.sh` has a malformed `[ ! command -v ... ]` expression in `add_if()` (the `command` word is parsed as an operand to `[`; dash reports `unexpected operator`), an inverted kernel-module check, and a status-capture bug (`local RET=$?` occurs after the status test, not immediately after `ip link add`).
- Replace with fail-closed logic: preserve `ip link add` failure status; stop when the kernel module is present or no executable userspace implementation can be resolved; otherwise invoke wireguard-go. The new resolver supports PATH names and explicit executable paths without ash's optional `command` builtin.
- Add test for kernel success, module-present failure, missing userspace implementation, userspace fallback success and exact fallback failure status. Shadow Bash `command` to fail, then wire the test into `.github/workflows/wg-quick-private-config.yml`.
- Parent main: a705ec95c8958648434f5f3337200ff63636f665. OpenVPN exact `a705ec95` host workflow and related regression checks PASS; OpenVPN XY-C1 #47401644080 still building. Frozen backup unchanged; hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Correct OpenVPN lock-mode regression assertion

- OpenVPN ash fix commit `5be7df3` passed `bash -n` but the dedicated workflow failed at test line 310: the newly substituted first successful server run lost the closing `]` from the lock-mode assertion. The two preceding unsafe symlink/hardlink rejection tests emitted their expected errors; failure was a malformed test assertion, not a production lock error.
- Restore the closing bracket. The no-command `run_server` path and new `func_command_available flock` production resolver remain unchanged.
- Parent main: `5be7df3c3c981e2b70c16b77b3c1df39afac2e1e`. On that SHA, VPN server lifecycle #47401643912 and Process inventory #47401643917 completed SUCCESS; MiniUPnP UDP #47401643900 and 802.1x #47401643965 PASS; AI docs #47401644258 PASS. XY-C1 #47401644080 still building with Build/TRX/upload pending, no L3 claim. Frozen backup unchanged; hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Remove OpenVPN certificate shell's optional ash command-builtin dependency

- `trunk/user/openvpn/openvpn-cert.sh` is `#!/bin/sh`, and `func_run_cert_action_locked()` guarded the installed `flock` applet with `command -v`. On BusyBox ash builds where `CONFIG_ASH_CMDCMD` is disabled, certificate generation aborts before taking the private-key serialization lock.
- Add `func_command_available()` using quoted PATH component traversal and executable-file checks, then replace the optional builtin probe. Extend `openvpn_cert_key_permissions.sh` to reject executable `command -v` source lines and run the first successful server-certificate generation with a failing `command()` function; existing symlink/hardlink lock rejection and concurrency checks remain.
- Parent main: `9caa2b63215d790652a303c0304831a02be8fac6`. SCUT workflow #47401304695 PASS after limiting `set +e` to its sourced no-command test subshell; Process inventory #47401304443, AI docs #47401304415, UDP #47401304500, NFQUEUE #47401304925, Select #47401304747 and 802.1x #47401304693 all PASS. SCUT production SHA `908fe411` contains zero executable `command -v` checks. Frozen backup unchanged; L4 NOT VERIFIED.
## 2026-12-04 — Run SCUT sourced no-command fixture with production errexit semantics

- Diagnostic run #47401017105 on `a5536d1` showed status 2 with the original active PID file unchanged and no NVRAM/logger activity. The sourced test inherited the harness's `set -e`; the production script intentionally handles status 2 from `watchcat_claim_pidfile` as the expected “verified live watchdog already owns PID” outcome, but errexit terminated the shell before its status switch. A normally executed `/bin/sh` script does not inherit the test harness option.
- Disable errexit only inside the no-command test subshell before sourcing the production script. Keep `command()` shadowed and leave all production behavior and the active-PID safety assertion unchanged. Parent main: `a5536d11330df336287135bf46a9792715219c28`.
- On exact `a5536d1`, Process inventory #47401017072, UDP #47401017089, NFQUEUE #47401017156, Select #47401017404 and 802.1x #47401017079 PASS; AI handoff #47401017312 PASS. SCUT #47401017105 failed solely in the sourced test invocation described above. Frozen backup unchanged; L4 NOT VERIFIED.
## 2026-12-04 — Expose SCUT no-command failure context

- SCUT exact workflow #47400457956 on `908fe411` passed shell syntax but the new sourced-watchdog/no-command lifecycle invocation returned status 2 before the broader lifecycle cases could run. Add focused diagnostics to the test runner (watchdog logger output, NVRAM calls and remaining PID file) when any invocation returns an unexpected status; this will identify the failing fail-closed gate without weakening the test.
- The production resolver and static source guard are unchanged. Parent main: `908fe411136b576b10e7ca421bf0f816c6a371c2`. On ancestor `6a72f3b`, SmartDNS process-lifecycle #47400004405 PASS, DNSMasq #47400004666 PASS, Process inventory #47400004539 PASS and USB hotplug #47400004272 PASS. XY-C1 job #47400004408 completed success but its Build/TRX/upload steps were skipped, so no firmware L3 claim. Frozen backup unchanged; hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Remove SCUT watchdog optional ash command-builtin dependency

- `trunk/user/scutclient/scripts/scutclient_watchcat.sh` is a firmware `#!/bin/sh` entry point. Its lock acquisition still ran `command -v flock`; BusyBox ash builds without `CONFIG_ASH_CMDCMD` therefore rejected the available `flock` applet before the watchdog could claim/check the PID file.
- Added a POSIX-shell PATH search for an executable regular-file applet and switched the lock gate to `watchcat_command_available flock`. The lifecycle regression now sources the real watchdog with a failing `command()` function during the active-instance/lock test; the static workflow contract rejects a remaining `command -v` in production source. The host test's separate `command -v flock` prerequisite remains intentionally host-only.
- Parent main: `6a72f3b396745cbda2ecea60bd6096281501dbff`. Exact SmartDNS DNSMasq lifecycle #47400004666 PASS; process-lifecycle regression #47400004405 was still running in shared lifecycle regression, process inventory #47400004539 PASS, and XY-C1 #47400004408 plus USB hotplug #47400004272 were still running at last poll. Exact SmartDNS test fixture repair #6a72 moved the missing-command checks before later procfs fixtures and corrected checker marker parsing. Frozen backup unchanged; firmware L3 requires Build + TRX + artifact upload on the same production SHA; hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Scope SmartDNS no-command tests to a clean procfs fixture

- Exact SmartDNS/DNSMasq run #47399550116 and process-lifecycle run #47399550058 on 77c6255 failed in the new no-command test after the direct SmartDNS procfs scan passed. The shared pl_process_state scanner returned UNKNOWN because it runs stricter validation over every numeric proc entry, and the regression had been appended after later fixtures that left incomplete proc metadata. Move all three missing-builtin probes to the clean procfs checkpoint immediately after the test confirms complete absence.
- Correct two over-escaped static-checker expressions: split the shared loader by literal function markers rather than escaped-newline extraction, and detect executable command -v lines using lstrip().startswith().
- Parent main: 77c6255a7f717fb99edf9f9e1fcdf915d8d70ff9; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807. On 77c6255, MiniUPnP select #47399550162, NFQUEUE #47399550041, UDP #47399550082, AI docs #47399550061, 802.1x #47399550076 and Process inventory #47399549982 PASS. USB storage #47399550032 and XY-C1 #47399550004 were in progress. Hardware/runtime L4 NOT VERIFIED.
## 2026-12-04 — Remove SmartDNS optional ash command-builtin checks

- Runtime scan found three executable `command -v` preflights in `trunk/user/smartdns/smartdns_process_lifecycle.sh`, a `#!/bin/sh` helper. Two probe whether `pl_process_state` has been loaded before sourcing `/usr/lib/process_lifecycle.sh`; the third probes `ls` before the direct procfs listing. BusyBox firmware omits `CONFIG_ASH_CMDCMD`, so these checks can misclassify the shared helper as unavailable and process state as UNKNOWN.
- The shared process lifecycle library contains only function definitions. Add a small loader that safely sources it on demand, replace both function-presence probes with that loader, and remove the redundant `ls` check. Add shell regressions shadowing `command` with a function that always fails while exercising procfs scan, named process fallback and confirmed-absent fallback; update the checker to prohibit executable `command -v` lines.
- Parent main: `a5301bb6081d4aec34688826a8f8398a0325013f`. IAPP exact source `a5301bb`: IAPP lifecycle #47399010821 PASS; AI docs #47399010692, MiniUPnP UDP #47399010590, NFQUEUE #47399010606 and 802.1x #47399010912 PASS; Process inventory #47399010774, Process lifecycle #47399010683, MiniUPnP select #47399010600 and XY-C1 #47399010722 pending at last poll. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Remove the final IAPP ash command-builtin preflight

- Follow-up review of `680c482` found one remaining executable `command -v sysctl` in the optional neighbor-tuning path. The five required-applet checks had been converted, but this guard still made a valid sysctl utility appear unavailable when ash omits `CONFIG_ASH_CMDCMD`, silently skipping all IAPP neighbor timing updates.
- Reuse `iapp_command_available sysctl` and extend the no-command lifecycle case to assert the expected `sysctl -wq` call is actually reached. The existing static source guard also rejects any remaining executable `command -v` in the service script.
- Parent main: `680c482b0e32831fbd23a60e702665d650591c82`. IAPP lifecycle #47398784764 and XY-C1 #47398784753 were still running when this follow-up was prepared; inspect their exact results and the new exact-head Actions. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Remove IAPP dependence on optional ash command builtin

- Runtime review found five executable `command -v` preflights in `trunk/user/ralinkiappd/iappd.sh`, which is a `#!/bin/sh` service script. On the firmware BusyBox build with `CONFIG_ASH_CMDCMD` disabled, these checks can reject valid applets before firewall cleanup, process inventory or startup.
- Add `iapp_command_available()` to resolve named external applets through PATH using regular-file/executable checks, replace the required-tool preflight sites, and remove the redundant `ls` preflight because the subsequent procfs listing already returns UNKNOWN on failure. Add a regression that shadows the shell's `command` builtin only while sourcing the production script and exercises a complete start/firewall reconciliation; add a static guard against executable `command -v` lines.
- Parent main: `11b7053a59ddc42812063639406fc0b54706340a`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Redsocks lifecycle exact run #47397861051 and its test/checker all PASS on source/test descendant `11b7053`. Redsocks XY-C1 #47397504290 on production source `1a84d69` was still building at last check; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Scope Redsocks missing-command test double and correct source regex

- Exact Redsocks workflow #47397504411 on `1a84d69d43dca28476c9d1072fd4f09c1689d6d6` passed shell syntax, then the lifecycle regression failed at the config publication-race fixture with status 127. The simulated missing-`command` function was global and intercepted later test-fixture uses of `command ln` and `command mv`; this was a test harness scope error, not a production failure.
- Restrict the failing function to the procfs inventory and marker-parent probes, then restore Bash's builtin with `unset -f command` before remaining tests. Also correct the Python checker regex so it recognizes leading spaces or tabs on executable `command -v` lines.
- Parent main: `940eb9d99440897cd840570bc374cf933744430d`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. On exact `1a84d69`, AI docs, Process inventory, MiniUPnP UDP/select/NFQUEUE and 802.1x were PASS; XY-C1 was still in progress. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Load PPP lease-lock regression fixture in OpenVPN checker

- Exact OpenVPN workflow #47397215760 on commit 84d37d2 reached all credential/config runtime checks and the shared OpenVPN lease lock runtime test, then failed in the source checker with `NameError: lease_lock_ppp_test is not defined`. The static assertion had been added without loading the new PPP-only lock test into the checker namespace.
- Add the missing read() binding beside the existing lock test bindings. The checker continues to assert the PPP-only branch calls the factored trusted-/tmp predicate and its dedicated test covers metadata rejection. No production behavior changes.
- VPN server lifecycle #47396887064, Process inventory #47396886776, HTTPD security #47396886876 and NVRAM transaction audit #47396886798 on the production source SHA 68c2946 all completed SUCCESS. OpenVPN exact checker rerun is pending on this commit. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Remove Redsocks optional ash command-builtin preflights

- Source review found two executable `command -v` calls in `trunk/user/redsocks/redsocks.sh`: one before the procfs `ls` scan, another before marker-parent `stat`. The firmware BusyBox configuration omits `CONFIG_ASH_CMDCMD`; ash therefore lacks this optional builtin. Both preflights could force valid Redsocks process/marker checks to fail even though the following external applet invocation already reports missing tools.
- Remove the redundant preflights while retaining direct `ls`/ `stat` failure handling. Extend the lifecycle test to shadow Bash's `command` builtin with a failing function and explicitly verify complete procfs inventory plus trusted marker-parent validation; extend the source checker to reject executable `command -v` lines (comments remain allowed).
- Parent main: `84d37d297505cf387b7effdba47f9c9aa7dba27a`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Exact-head Actions for this change are not yet available until the atomic commit is pushed; hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Align OpenVPN credential checker with shared VPN lock predicate

- Exact VPN server stability workflow #47396887064 on source SHA 68c2946 completed SUCCESS, including the PPP-only trusted-/tmp policy test and lifecycle source checker. The independent OpenVPN credential staging workflow #47396886811 failed only in its static contract step because it still expected `tmp_stat.st_uid != (uid_t)0` to be implemented inline inside the lock header.
- The production change intentionally factors owner/type/sticky validation into `vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat)` and applies it to both OpenVPN and PPP-only variants. Update the second checker to assert the shared predicate, and explicitly keep a check that the PPP-only branch calls it. No runtime behavior change.
- Exact Process inventory #47396886776 had completed all upload steps; run final status before recording. NVRAM transaction audit #47396886798 and HTTPD security #47396886876 were still active at last poll. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Apply the trusted /tmp boundary to PPP-only VPN lease locks

- The OpenVPN shared lease lock already required /tmp to be a root-owned sticky directory, but the PPP-only lock variant opened /tmp/.vpns.leases.lock without checking the parent. File-level owner/mode/no-follow checks rejected attacker-owned replacement files, but a non-sticky writable /tmp would still let an unprivileged user unlink the lock pathname and disrupt subsequent serialized callbacks.
- Factor the root-owned sticky-directory predicate and require it before opening either lock variant. Add a PPP-only regression for non-directory, non-sticky and non-root-owned parent metadata; update the VPN source checker to assert the PPP branch actually performs the same preflight.
- Parent main: ab25c9330ef76420ca54355c464f1e2ab4f5b75b. Prior exact-head host results on ab25c93: PPPoE lifecycle #47394326507 PASS, WAN route status #47394326629 PASS, Process inventory #47394326525 PASS. XY-C1 workflow #47394326568 had its host contract pass but Build XY-C1, TRX verification and artifact upload were SKIPPED, so it is not an L3 result. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Define PPPoE lifecycle test failure helper before use

- Exact PPPoE-MWAN workflow #47393264313 on source/test SHA 14483d7 and WAN route status workflow #47393264113 both passed preceding policy regressions, then failed immediately in `trunk/user/pppoe/tests/mwan_lifecycle.sh:54` with `fail: command not found`. The static production no-command assertion called fail() before the function was defined later in the file, so the intended PPPoE ash regression never ran.
- Move the existing fail() test helper above its first use. No production behavior changes; this unblocks both workflows so they can exercise the actual no-command and startup/rollback cases.
- Current legacy-wrapper exact-head run after the lock API mock update is pending on SHA 0806b397. MentoHUST Process regression #47392165116 remains PASS on source SHA 2fec93cc; exact XY-C1 #47392165092 on that source SHA was still building at last check.
- Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Complete the legacy wrapper lifecycle test double

- Exact legacy-wrapper run #47392977683 on 9a1b8ef passed both initial stale-PID assertions, then failed at the later transient SCUT NVRAM case. Its replacement process_lifecycle_mock.sh predated the current wrappers and lacked pl_lifecycle_lock_acquire/release; the wrapper returned 1 before reaching the intended NVRAM assertion.
- Add no-op success lock acquire/release functions to this test double. The private owned mode-0700 lock root remains necessary for the initial invocations that use the real helper; production lock policy is unchanged.
- Exact Process lifecycle #47392165116 on MentoHUST source SHA 2fec93cc completed SUCCESS, with the no-mktemp MentoHUST case printed PASS. XY-C1 #47392165092 on that source SHA remained in Build XY-C1 at the last poll. Exact legacy-wrapper validation of THIS commit is pending. Hardware/runtime L4 NOT VERIFIED.

## 2026-12-04 — Isolate legacy wrapper lock tests from host /tmp ownership

- The exact-head legacy wrapper workflow #47392165269 on MentoHUST source SHA 2fec93c failed at the first stale-PID test without a diagnostic. The wrapper acquires the real shared lifecycle lock before the stale-PID assertion. The helper intentionally requires its lock root to be owned by the calling UID, while hosted CI /tmp is a root-owned sticky directory; the test therefore failed at lock setup before exercising stale-PID behavior.
- Give the test a private mode-0700 lock root under its own mktemp workspace and export PL_LIFECYCLE_LOCK_ROOT. This keeps the production lock ownership policy unchanged and makes the regression independent of host /tmp ownership.
- MentoHUST Process lifecycle regression #47392165116 on exact source/test SHA 2fec93cc3025191a2fc75af1454982424f1bfd3d completed SUCCESS. XY-C1 #47392165092 on that same SHA was still building at last poll (TRX/artifact pending). Hardware L4 NOT VERIFIED.

## 2026-12-04 — Remove MentoHUST dependency on disabled BusyBox mktemp

- The shared firmware BusyBox config explicitly has CONFIG_MKTEMP unset. MentoHUST's first-start config generation still called mktemp, and the existing auth regression deliberately restored the host PATH before MentoHUST because of that known gap. A clean first install could not generate its private config on the target.
- Replace mktemp with bounded exclusive mkdir allocation of a private mode-0700 sibling staging directory, create the config mode 0600, retain same-filesystem atomic rename, and clean the staged file/directory on every error path. Refuse group/world-writable non-sticky config parents to prevent external replacement of staged paths.
- Extend auth_client_nvram_read_failure.sh to keep its failing mktemp stub active during MentoHUST startup, assert no mktemp invocation or staging leak, and reject an unsafe shared-writable parent. The existing Process workflow already executes this test.
- Parent main: 20600dd853af3b349f62ae761b45fc9e40f2731f. Exact-head Process and XY-C1 Actions for THIS COMMIT pending; no physical router test has been run (L4 NOT VERIFIED).

## 2026-12-04 — Decouple Dropbear stat mock from ash command builtin

- Dedicated Dropbear lifecycle run #47389252344 on 4c7c7a6 failed when the test deliberately shadowed command() but its own stat() wrapper still delegated to command stat. That caused host-side process-fixture stat calls to return 127; the production scanner itself invokes stat directly.
- Capture the host stat executable before installing the deliberate command() failure and use the captured path throughout the fixture. The test still verifies Dropbear process inventory under ash without CONFIG_ASH_CMDCMD.
- Parent main: b5bd28563df4b00426eedad1d63a34580d548d34; exact-head dedicated Dropbear and Process Actions for THIS COMMIT are pending. Entware fixture root-cause diagnostics were added separately in b5bd28563df4b00426eedad1d63a34580d548d34; Process run #47389854028 was in progress at this checkpoint. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Remove optional ash builtin dependency from Entware bootstrap

- `trunk/user/optware/opt-opkg-upd.sh` preflighted wget/openssl/awk/sed/grep/wc/mountpoint/mkdir/rm using optional `command -v`, breaking bootstrap on ash configurations without `CONFIG_ASH_CMDCMD`.
- Removed the preflight loop. Actual mountpoint/mkdir/wc/wget operations retain explicit fail-closed status handling; HTTPS transport and installer validation are unchanged.
- Added an offline integration fixture for the real updater: isolated /opt and CA paths, mountpoint stub, failing wget stub, and `command() { return 127; }`. It requires the updater to reach wget and log the expected HTTPS download failure without network access.
- Updated the static security checker to forbid the probe and pin the integration test. Existing Process workflow filters already cover source, test and checker.
- Parent main: `8d89b59eed67f1850d47391a8316c087d8d9cb8e`; exact-SHA Process and XY-C1 checks pending. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Remove optional command -v dependency from crontab registration

- `check_crontab.sh` preflighted `flock` through optional `command -v` even though the script subsequently invokes `flock -x 9` and already fails closed on the real command's status.
- The repository's Optware lock test documents firmware ash may omit `CONFIG_ASH_CMDCMD`. On that target configuration the crontab updater exits 2 despite a usable flock applet, preventing crontab entries from being registered.
- Removed the redundant probe while retaining the checked real flock call. Added a regression copy that defines `command()` to return 127, then verifies append, duplicate detection, one exact row and lock permissions.
- Parent main: `0990e5259285bb88ab83593bce53e43a2acd5f72`; exact-SHA Crond lifecycle Actions pending. Previous iperf3 SHA `0990e525` exact lifecycle #47382865030 PASS. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Remove optional command -v dependency from iperf3 lifecycle

- Found a target compatibility defect in `trunk/user/iperf3/iperf3.sh`: process inventory preflighted `ls`, `awk`, `readlink`, `tr` and `busybox` using `command -v`; startup separately preflighted `start-stop-daemon` the same way.
- The repository's Optware lifecycle regression explicitly notes that firmware ash may be built without `CONFIG_ASH_CMDCMD`, making the optional `command -v` builtin unavailable. On that configuration iperf3 always reports UNKNOWN and startup aborts even when its required applets are present. The host `/bin/sh` tests previously masked this.
- Removed all `command -v` probes and the redundant startup preflight. Required commands now report errors at their actual invocation points; `start-stop-daemon` failures still propagate directly.
- Added a source-function regression that shadows `command` to return 127 while a valid iperf3 server exists; startup must detect RUNNING and not launch a duplicate. Parent main: `d2464f2abe437aac0604032e8f04bc82d9f28dcd`. Exact-SHA iperf3 Actions pending. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Firmware-update NTP rollback contract verified

- Source/checker commit: `3793c87fb661173edeadf0e3e42a8321b56716a9`. The watchdog workflow's path filter now includes BusyBox `ntpd.c` for both push and pull requests.
- Exact-SHA watchdog signal lifecycle #47379975412: PASS; all job steps completed successfully, including the NTP stop-before-start integration step that runs `scripts/check_watchdog_ntp_lifecycle.py`.
- The 52 Actions runs triggered by that source SHA were 23 SUCCESS, 18 IN_PROGRESS, 11 QUEUED, zero failures at last poll. XY-C1 #47379975596 remained QUEUED. Parent XY-C1 #47377057451 has since completed SUCCESS (build, TRX verification and artifact upload).
- Lifecycle conclusion remains: BusyBox `ntpd -qt` is a watchdog-owned one-shot child. Firmware abort restores the watchdog scheduler, not a standalone NTP daemon. Hardware L4 NOT VERIFIED.

## 2026-12-04 — Prove firmware-update NTP rollback is scheduler-owned

- Audited `stop_misc()`, `refresh_ntp()`, BusyBox `ntpd_main()` and the two `OPT_q` completion branches. `stop_misc()` kills `ntpd`, but production only launches it as `/usr/sbin/ntpd -qt`; BusyBox exits after a successful clock-setting attempt (and its one-shot alarm bounds a failed attempt). It is not a persistent daemon.
- Firmware-update abort already calls `start_watchdog()`. The restarted watchdog owns the initial and periodic, network-gated `ntpc_timer` retry path. A separate NTP restart would bypass the owner and risk overlap; no new NTP process snapshot/restart was warranted.
- Added an explanatory rollback comment and extended `check_watchdog_ntp_lifecycle.py` to pin the stop order, sole `-qt` launcher, BusyBox one-shot exits, and watchdog timer retry path. Added BusyBox `ntpd.c` to both push and pull-request path filters for the watchdog regression.
- Parent main `01c28eebe9a1a845b69ac02c99c355543075d052`; production source `3e3ad2e78819dac5ceeddcf136dadc7c9a25cf01`. Parent exact-SHA Process/AP-router/WAN-route/NVRAM checks passed. XY-C1 #47377057451 had Build, TRX verification and artifact upload PASS; overall run was still IN_PROGRESS in post-run cleanup at last poll. New exact-SHA regression status pending. Hardware L4 NOT VERIFIED.

## 2026-12-04 — VPN stop restoration and USB endpoint fail-closed follow-up

- `607e04f03631fdf43b15c9707f104b605b31bc61` consolidates firmware/public VPN-server stop under one shared-xl2tpd restoration barrier. Restoration runs after partial teardown as well as full success; the stop’s primary error is preserved. Follow-up source-contract commits: `3aa7166d7c8ffc63e4fd1ed0f16cabfe8ee60c21` and `76e7117174945d0fda57029ba4cf7df437d2f7d7`.
- `ee55cac5d80489701daac3bc0babb4de347a38b2` strictly validates sysfs endpoint directory names and rejects malformed `bmAttributes` line endings. `50d7c317d3ab07c32f1178c716a884eb34a6c934` preserves UNKNOWN for unreadable/malformed endpoint counts and prevents stale USB modem TTY metadata from being republished.
- Verification: VPN Server Lifecycle #47369898864 PASS; Process Lifecycle Inventory #47370290280 PASS; USB modem WDM/NDIS #47373726581 PASS (38/38); Process #47373726542 PASS; NVRAM #47373726950 PASS. The USB storage workflow’s stale port-range assertion failed on #47373726532 and was corrected by test-only commit `0f08fb2`; USB storage #47374497410, AI handoff #47374497417 and workflow-size guard #47374497709 then PASSed.
- Main before this log update: `3e3ad2e78819dac5ceeddcf136dadc7c9a25cf01`. Exact-main Process #47377057453, AP/router #47377057545, WAN route #47377057761 and NVRAM #47377057529 PASS. XY-C1 #47377057451 remained IN_PROGRESS at Build XY-C1, with TRX verification and artifact upload PENDING. No physical-router L4 test was run.
- Next audit: verify whether `stop_misc()` stopping `ntpd` requires restoring a persistent NTP daemon after an aborted firmware update. Trace launch semantics and snapshot the pre-stop state before changing production code; do not assume `ntpd` is a persistent service.

## 2026-12-04 — Reject unterminated firewall snapshot callback output

- `firewall_restore_transaction_apply()` initialized only `snapshot_path[0]` before invoking its snapshot callback, then called the `strlen()`-based safe-path validator. A callback that filled all 256 bytes without NUL termination could trigger an out-of-bounds read; unsafe success output could leave an artifact unknown to retry/reset protection.
- Poison the complete output buffer, require a NUL within its declared capacity using `memchr()`, and only then run path validation. A non-empty unsafe path or successful callback without a valid path now sets `cleanup_failed` and `cleanup_untracked`, preventing unsafe unlink attempts and transaction reset.
- Added regressions for a fully overwritten nonterminated buffer and an unsafe successful path. Both assert no firewall command or unsafe remove is attempted and reset remains blocked.

## 2026-12-04 — Persist paired Ralink dat and SKU-link publication

- The dat contents were fsynced before atomic rename, and the SKU symlink was renamed from its staging directory, but no shared-parent directory fsync followed the pair. Returning a durability error directly after the dat rename would be unsafe because the previous caller rollback could restore only the SKU link while leaving the new dat installed.
- The SKU transaction now syncs its parent directory after commit cleanup and after rollback restoration. Commit marks the transaction inactive before the post-publication barrier; a barrier failure cannot trigger an SKU-only rollback. gen_ralink_config() propagates the durability uncertainty while leaving the already-consistent new pair visible.
- Added deterministic directory-fsync failure injection and a regression proving a second-fsync error leaves both the new dat content and new SKU target in place. The standalone symlink commit also verifies its parent-directory fsync.

## 2026-12-04 — Align duplicated PID 1 contracts after SIGCHLD fallback

- Exact SHA `0a7712c9fd348d99d58c2e40dd54bd7ba17e08c5` passed the compiled PID 1 signal policy regression, Process inventory, notification queue, shutdown grace, AP/router and other host workflows. Two broad workflows failed only because they retained the old `init_signals()` signature/call and unconditional `run_shell(0,1)` expectation: PID 1 mdev #47343719461 and HTTPD security #47343719499. Their C policy test stages passed.
- Updated duplicated mdev and HTTPD assertions to validate the SIGCHLD output status, async-mode policy and synchronous exact-child WNOHANG fallback. No production behavior was weakened.
- Exact follow-up main SHA needs mdev, HTTPD and XY-C1 verification; L4 remains NOT VERIFIED.

## 2026-12-04 — PID 1 recovery console fallback when SIGCHLD setup fails

- Source parent `97da89caa4e07ddc7aa62769df334374cd10960c` is fully validated: Ralink #47341734182, Process inventory #47341734201, AP/router #47341734205, wireless #47341734328, EEPROM/MTD #47341734305, HTTPD #47341734347 and NVRAM #47341734234 all PASS. XY-C1 #47341734184 passed Build, TRX verification and artifact upload (artifact #15846602608, 12,925,692 bytes). This establishes L3 for 97da, not for the PID 1 changes in this slice.
- The degraded-console path previously detached the recovery shell even when SIGCHLD handler setup failed. In that case `catch_sig_reap` could not clear `console_shell_pid`, suppressing later shell respawn. The new slice exports SIGCHLD installation status, enables detach only when reaping is available, and otherwise synchronously polls the exact child with WNOHANG / paced retries and shutdown-aware EINTR handling. Policy test and both source contracts are updated.
- Parent `main` before this commit: documentation-only `53255c8d917fb290ea06e120acccdc5ca2b09b0d` on source `97da89c`. New slice host and XY-C1 Actions are pending on its resulting SHA. Physical-router L4 remains unverified.

## 2026-12-04 — PID 1 mdev chronology, DNSMasq rollback errno and Ralink cleanup errno

- PID 1 production fix `ac5d395ab2d910f7c9ae2f54c8612b4a0d63cca2` now merges mdev publication failure at its actual position (after optional device nodes, before early sysctls); a focused regression verifies chronological first-error precedence over later sysctl/console failures. Process lifecycle and mdev security checks passed on descendants; XY-C1 #47339711903 passed Build/TRX/artifact on earlier source `8269a7b`.
- DNSMasq hardening: `98232a0` preserves the primary error across six generated-file rollback abort paths; `22c43af` preserves operation errno across lock release; `f3182a8` preserves restore errno across logging; `8269a7b` prioritizes positive primary status over stale errno. After correcting stale checker/workflow contracts (`cef52fa`, `0572e2c`, `3a5e7fc`), DNSMasq regression #47339711857 passed on exact production source `8269a7b`.
- Ralink config helper hardening: `3f27599` preserves fchmod/fdopen errno across close/unlink cleanup; `97da89c` preserves caller errno across fclose/unlink during staged-config discard. Exact Ralink workflow #47341734182 passed on `97da89c`, including compile/run of config publication and MII mode tests plus the production checker.
- Exact source SHA `97da89caa4e07ddc7aa62769df334374cd10960c`: NVRAM #47341734234, Process inventory #47341734201, HTTPD #47341734347, wireless radio #47341734328, EEPROM MTD #47341734305 and AP/router #47341734205 all PASS. XY-C1 #47341734184 was IN_PROGRESS at last poll (Build running; TRX and artifact pending); therefore latest-source firmware L3 is not yet confirmed. Physical-router L4 remains unverified.
- Next: poll that exact XY-C1 run, then investigate the Ralink staged-config parent-directory fsync gap only with a design that keeps the paired config/SKU symlink publication consistent after a post-rename sync failure.
- Main before this documentation-only update: `97da89c`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-04 — Update WAN first-error call-site inventory

- Exact XY-C1 run #47334635081 on `65b1960f30f659c8bd960810f13cd4a13c4ff5d4` passed the updated static-IPoE checker and USB modem contract, then failed at the shared WAN caller inventory: `aggregate_matches` counted 56 `vlan_result` first-error merges, not 55.
- The extra site is the new static-WAN `wanN_err` publication after the core route phase. This is required: failures writing the route-error marker must also reach the aggregate startup result. Updated the exact caller count and its explanation; no runtime code changed.
- The exact WAN route workflow on `65b1960` was still running at last poll; run #47334296796 on `364ba` passed the same route integration, and the WAN DHCP callback on `65b1960` remains pending/independent. Exact firmware Build had not started because the stale call-site count stopped the XY job.

---

## 2026-12-04 — Finish static WAN route checker migration

- Exact XY-C1 validation run #47334296920 on `364ba463c42936ea5273833bc85816ce14ed99b9` passed the earlier static WAN / boot-status checks and the USB modem checker, then stopped at the second legacy expectation in `scripts/check_modem_wan_start_status.py` line 606. It still required `wan_up()` to precede UPnP reload, although the production code now calls the route-result-aware helper.
- Updated the second check to require the route-aware call, the core-route-only `wanN_err` publication and its ordering before UPnP reload. This completes the checker migration; runtime source is unchanged.
- Exact WAN route run #47334296796 on the production source was PASS. Exact WAN DHCP callback #47334296942 and AI handoff #47334297195 on 364ba were PASS. The XY-C1 run stopped before Build, TRX and artifact upload, so it does NOT establish L3 for the static-WAN source.

---

## 2026-12-04 — Update modem WAN checker for route-phase reporting

- XY-C1 workflow run #47333381251 on `45e1e82de813e9a533b58523d5b8709c259c126c` completed all preceding host checks, then failed in `scripts/check_modem_wan_start_status.py` because it still required the old `wan_up()` call. The job stopped before Build XY-C1, TRX verification or artifact upload; it is not a firmware L3 result.
- Update that caller contract to require `wan_up_internal_with_route_status(..., &wan_route_status)` and the later route-phase-only `wanN_err` publication. The exact WAN route workflow already passed on `eb45ad3cb0a32ec50b4e7522b2fd346b04fd2b26` (run #47334022027), and WAN DHCP callback passed on `d2014913410b90552851576723c7d4558ba8002d` (run #47333782781).
- This commit changes only the firmware-build source contract, not production code. Exact-head XY-C1 validation is required.

---

## 2026-12-04 — Correct WAN route checker prototype assertion

- WAN DHCP callback run #47333782781 on `d2014913410b90552851576723c7d4558ba8002d` passed after its stale `wan_up()` expectation was updated to the route-phase-aware helper.
- WAN route run #47333782801 passed route-status compilation and earlier WAN source checks, then exposed a typo in the new source-checker's Python string escape: it searched for a literal backslash-n instead of the C declaration. Replace it with an exact parameter-list check so the prototype is verified without relying on newline escaping.
- This is checker-only. No firmware source or runtime behavior changes. Exact-head rerun required.

---

## 2026-12-04 — Align WAN route-phase source contracts

- Exact WAN route run #47333381582 on `45e1e82de813e9a533b58523d5b8709c259c126c` passed the compiled route policy regression but failed the expanded static-WAN checker because it searched for the local `wan_route_status` declaration inside a function-body-only slice. Check the declaration in the source translation unit instead.
- Exact WAN DHCP callback run #47333381256 failed its stale source assertion for the former `wan_up()` wrapper. It now verifies the route-result-aware helper call, route-only error marker publication and unchanged UPnP gating order.
- The ZeroTier lifecycle check on 45e1 passed after the parameter-name-free forward declaration stopped shadowing the helper definition in legacy body extractors. These are source-contract corrections; no additional runtime behavior changes.
- Pre-correction main: `45e1e82de813e9a533b58523d5b8709c259c126c`. The XY-C1 build on 45e1 was still running at the last poll; it does not cover this checker-only descendant.

---

## 2026-12-04 — Keep static WAN route helper declaration source-checker neutral

- Exact WAN route workflow #47333049201 on `ae2d65f957974e722fc4f7988d63016e16235511` reached the existing WAN VLAN and ZeroTier source contracts and failed because their first-match C body extractors selected the newly added named-argument forward declaration instead of the later function definition. The new route policy test had not yet run in that job; this was a source-checker parsing mismatch, not a production/runtime test result.
- Keep the required static prototype but omit parameter names in the declaration. This preserves strict C type checking while allowing existing source contracts to resolve the actual function definition. No runtime behavior changes.
- The production change that motivated this task remains in `ae2d65f957974e722fc4f7988d63016e16235511`; this correction must be validated on its own exact SHA. XY-C1 build for ae2d was still running at the last poll.

---

## 2026-12-04 — Publish static WAN route-phase failures to wanN_err

- Found a real parity gap in `start_wan()`: static IPoE set `wanN_err=0` after address configuration, then called the broad WAN-up path. The global startup result retained route errors, but the per-unit error marker was never revised when gateway/default/static route setup failed. DHCP's bound callback already publishes its core route-phase result separately from ancillary WAN-up failures.
- Static IPoE now calls the shared WAN-up implementation with its route-phase out parameter and sets `wanN_err=1` only when that core route phase fails. DNS/notification/post-up/other ancillary failures remain visible in the overall startup result without incorrectly marking the configured route tuple failed.
- Added a pure route-status policy regression for route-phase versus ancillary failures and extended the existing static-WAN source checker. The existing WAN route workflow already compiles the route policy test and runs the checker.
- Pre-change exact main: `a733364575828ae451d452241b6643b5e9a7bbd6`. XY-C1 firmware validation of VPN production SHA `d76ce84532dd843c2a47d5af6119c320b2f0812e` completed Build, TRX verification and artifact upload successfully in run #47330656959. This static-WAN change is a separate descendant and requires its own exact-head CI. No physical-router L4 test is claimed.

---

## 2026-12-04 — Correct xl2tpd response-path macro contract

- Exact VPN server lifecycle run #47330916465 on SHA 64b1c4339560e394a73d1622f5dc94430138b9fc compiled and passed the new response-directory regression and FIFO runtime regression. It then failed in the source checker because the expected literal treated the template as one string, while the production header deliberately composes it from the directory macro plus the /rc-XXXXXX suffix.
- Update the checker to assert the two actual macro definitions, retaining the production path invariant. This is a checker-only correction; it does not weaken directory validation or alter firmware inputs. Rerun the exact VPN lifecycle workflow.

---
## 2026-12-04 — Align VPN FIFO checker with no-follow 0700 ACK parent policy

- Exact VPN lifecycle run #47330656975 on production-source SHA d76ce84532dd843c2a47d5af6119c320b2f0812e compiled and passed both the VPN control FIFO ASan/UBSan regression and the new xl2tpd live-LAC production-directory regression. It failed only in scripts/check_vpn_client_control_fifo.py because that checker still required the former stat()/group-other-write-bit source spelling after this commit strengthened the transport to lstat() and exact mode 0700.
- This atomic checker correction preserves the stronger runtime guard and updates the source contract to require lstat plus owner-private 0700. The exact-head VPN lifecycle rerun is required; the XY-C1 run for d76ce845 remains a separate firmware-build result and must be polled independently.
- No physical-router L4 result is claimed.

---
## 2026-12-04 — Place xl2tpd ACK files in a trusted private directory

- Found a production integration defect after the acknowledged live-VPNC-LAC source slice passed host workflow #47329021818: dev_init.sh intentionally creates /var/run as non-sticky 0777, while the ACK transport correctly rejects response files beneath an untrusted parent. The previous /var/run/xl2tpd-rc-* template therefore made every live LAC refresh fail closed on real firmware; the host regression used a 0700 mkdtemp directory and did not catch the mismatch.
- Move result files to /tmp/xl2tpd-control-results/rc-*. Validate /tmp with lstat, root ownership and sticky-bit requirements; create/verify the child as caller-owned 0700; require the FIFO transport parent to be a real 0700 directory (not a symlink). Add a regression for the exact production directory and source checks tying policy to dev_init.sh's 1777 /tmp and 0777 /var/run.
- This commit's exact-SHA VPN lifecycle and XY-C1 runs must be checked before treating the correction as verified. Firmware L3 and physical-router L4 remain unverified until their respective exact-source/build or hardware evidence exists.

---
## 2026-12-04 — Refresh storage source-checker assertion

- Exact hotplug #47326266883 on `187d45ef7a3ac179dfdf13c86b1c66846f2d2078` passed 55 checks, including the entire embedded storage caller graph. It then failed in `scripts/check_storage_safe_remove.py` because a final firewall-policy check still expected the old C unit-test comment text `Repeated already-running storage start must not rebuild firewall/UPnP`.
- The policy test comment was changed when adding the restart UNKNOWN regression to `Repeated starts and restarts reconcile only from confirmed process state`; the source behavior and policy checks themselves did not fail. THIS commit updates only the checker text needle plus the handoff.
- Exact-`187d45e` other Actions passed: AI handoff docs #47326266816, workflow size #47326266776, MiniUPnP NFQUEUE #47326266760, MiniUPnP select #47326266761, MiniUPnP UDP #47326266866 and 802.1x #47326266968.
- Exact production source `199aa853` remains L3 VERIFIED by XY-C1 #47323161376 (Build, TRX and artifact #15836662942). Physical-router L4 remains NOT VERIFIED.
- Next: exact-SHA hotplug rerun, then the queued xl2tpd live VPNC LAC acknowledgement defect investigation/repair.

## 2026-12-04 — Fix hotplug checker indentation

- Exact hotplug #47325887561 on `521a37876ea38fc1068227332554f7ac949c74fc` passed its first 55 checks and then failed to parse the embedded caller-graph Python: `IndentationError: unexpected indent` at line 1634. The previous two-condition fail-closed assertion replacement inserted one line at the wrong indentation level.
- THIS follow-up aligns both `is_run_after != PROCESS_PRESENCE_ABSENT` and `is_run_after != PROCESS_PRESENCE_RUNNING` assertions with the surrounding Transmission/Aria restart `else` body. No runtime source changed.
- Other exact-`521a378` workflows passed: handoff docs #47325887519, workflow-size #47325887551, MiniUPnP NFQUEUE #47325887960, MiniUPnP UDP #47325887605, 802.1x #47325887533 and MiniUPnP select #47325887522.
- Production source SHA `199aa853` remains exact-source L3 VERIFIED by XY-C1 #47323161376 (Build, TRX and artifact #15836662942 all passed). L4 remains unverified.
- After the checker is green, next P1 is acknowledged dynamic LAC synchronization for already-running xl2tpd during VPN client start.

## 2026-12-04 — Match hotplug UNKNOWN assertion to tri-state source

- `0d18607ee2400c088ba53568de84b80d42c45bc1` corrected the embedded restart call marker for MiniDLNA's actual `run_dms(force_rescan)` signature. Exact hotplug #47325425549 passed the first 55 steps, then the caller-graph assertion failed at Python line 1632 because it expected the literal `PROCESS_PRESENCE_UNKNOWN` in Transmission/Aria restart bodies.
- The runtime deliberately tests UNKNOWN by excluding both known enum states (`is_run_after != PROCESS_PRESENCE_ABSENT` and `is_run_after != PROCESS_PRESENCE_RUNNING`), then logs and returns the probe errno/EIO without global firewall refresh. THIS follow-up asserts that exact two-condition gate.
- On `0d18607`, handoff documentation #47325425647 and workflow-size guard #47325425567 passed. All hotplug tests preceding the final whole-caller-graph step passed, including BusyBox Optware regressions.
- Exact-source XY-C1 #47323161376 for production `199aa853` passed Build, TRX and artifact upload (artifact #15836662942, 12.9 MB); L3 is verified on `199aa853` only. L4 remains unverified.
- Next: exact-SHA Actions, then investigate the potential live xl2tpd VPNC LAC synchronization defect (the bundled daemon has a dynamic add command but the RC's already-running daemon path does not use it).

## 2026-12-04 — Correct storage hotplug DMS caller marker

- Exact hotplug #47324369195 on `9b6ebdbc94c28d805f1c6ccc9cd4fc83cb7e47bc` passed the first 55 steps, then failed the embedded caller-graph checker at Python line 1618. The failure was a stale marker `run_dms()`; production declares `run_dms(int force_rescan)` and restart calls `run_dms(force_rescan)`.
- THIS follow-up changes the workflow marker to `run_dms(force_rescan)` only. No firmware runtime source changed.
- On exact production SHA `199aa853fa2b68cf289b47759fdad4d32d320934`, XY-C1 #47323161376 completed Build XY-C1, TRX verification and artifact upload successfully. Artifact #15836662942 is available (12.9 MB); L3 is VERIFIED for that exact source SHA. Physical-router L4 remains unverified.
- On `9b6ebdbc`, handoff documentation #47324369270 and workflow-size guard #47324369406 passed; the other listed MiniUPnP and 802.1x workflows passed. This follow-up requires its own exact-SHA hotplug confirmation.
- Next engineering queue: verify the shared xl2tpd dynamic LAC update path for VPN client starts when xl2tpd is already running with a prior config that lacks or has stale VPNC credentials. Investigate before editing.

## 2026-12-04 — Complete storage-hotplug restart source-contract alignment

- Checker follow-up `340461014ebbcc2c9f2e9c60aff63fcf111ad595` repaired the final caller-graph assertions for the new fail-closed Transmission/Aria restart policy, but exact hotplug run #47323868410 found a second stale inline assertion earlier in the same embedded Python block: `restart_wrappers` still expected `run_torrent()` and `run_aria()`.
- THIS FOLLOW-UP updates those two exact expected launch calls to the private `run_*_with_start_state(&daemon_started)` helpers. No firmware runtime source changes.
- On `340461`, AI handoff docs #47323868424 and workflow-size guard #47323868450 passed. Hotplug #47323868410 failed only at embedded script line 677; its preceding 54 steps passed, including firmware BusyBox lifecycle checks and all focused storage regressions.
- Production SHA `199aa853` also has exact-head VSFTPD #47323161229 PASS and Process lifecycle #47323161214 PASS. XY-C1 #47323161376 had passed its 42 pre-build steps and was still running Build XY-C1 at last poll; TRX/artifact remained pending. L3 is not yet claimed for `199aa853`.
- NVRAM audit and XY-C1 Build/TRX/artifact are PASS only for the earlier production SHA `dbf6b8c`. No physical-router L4 is verified.

## 2026-12-04 — Align Transmission/Aria restart firewall gating and hotplug source contract

- Production commit `199aa853fa2b68cf289b47759fdad4d32d320934` moves both download-daemon restarts to their private confirmed-launch helpers and the shared evidence-gated firewall policy. A final UNKNOWN process sample skips the global firewall/UPnP rebuild and returns the scan errno (or EIO); known final states use the same policy as storage start. The old generic helper that rebuilt whenever either sample was UNKNOWN was removed.
- Added a C policy regression for confirmed launch followed by UNKNOWN outer inventory and updated `scripts/check_storage_safe_remove.py` to pin restart launch/probe/reconcile order.
- Exact-head Process lifecycle #47323161214 passed; storage enable #47323161228, Process inventory #47323161261, USB modem identity #47323161248, Samba #47323161292, NFSd #47323161309 and IPv6 #47323161338 passed on `199aa853`.
- USB storage hotplug #47323161250 failed at its final inline caller-graph assertion because `.github/workflows/storage-hotplug-stability.yml` still expected the removed `storage_service_process_presence_changed` helper and old public restart launcher calls. The preceding focused storage checks passed. THIS FOLLOW-UP updates only that inline workflow contract plus the live handoff; production source is unchanged.
- NVRAM transaction audit #47321066167 and XY-C1 #47321066303 passed on exact source `dbf6b8c`. The audit found zero raw userland bypasses in 5,108 source files and no kernel NVRAM API/writer references in 44,114 kernel source files. XY-C1 Build, TRX and artifact upload passed for `dbf6b8c` only; this does not validate `199aa853`. Physical-router L4 remains unverified.
- This follow-up's exact-head hotplug and documentation Actions must pass before the source-contract correction is considered closed. No local build is claimed.

## 2026-12-04 — Require checked IPv6 selectors for PPP launch and callbacks

- Production commit `1eedb5730470c0e5b425b3beb8d01a1381e37e7d` adds a pure PPP IPv6CP resolver plus regression tests. PPP startup now checks `is_wan_ipv6_type_sit_status()` for every IPv6-enabled build and reads `is_wan_ipv6_if_ppp_status()` only for native IPv6. A read/parse failure aborts before L2TP/PPP process stops, callback-generation changes or options-file publication. Disabled and tunnel modes preserve the historical no-IPv6CP behavior; a missing interface selector keeps the checked API's PPP default.
- The IPv6 workflow now watches `net_ppp.c`, the PPP option policy/test and compiles the new tests with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. Exact-head IPv6 workflow #47320763642 passed all three C regression binaries and the checked-read source integration script. PPP options cleanup #47320763812 also passed.
- Follow-up production commit `dbf6b8c253b196505f07910d21294416ec104a3e` fixes the later `ipv6up_main()` callback: an unreadable WAN interface selector now prevents IPv6 interface setup and releases the callback lock while preserving the read error. `ipv6down_main()` keeps the compatibility fallback for best-effort teardown of an existing session.
- Exact-head current `dbf6b8c` passes: IPv6 checked-read #47321066329, PPP options file #47321066135, process lifecycle #47321066272, process inventory #47321066160, AP/router #47321066226, WAN route #47321066145, VPN lifecycle #47321066165, WAN DHCP callback #47321066152 and HTTPD security #47321066283.
- NVRAM transaction audit #47321066167 and XY-C1 firmware validation #47321066303 were still in progress at the handoff checkpoint. XY-C1/L3 and physical router/L4 remain unverified until their exact current-head jobs complete. No local firmware build is claimed.

## 2026-12-04 — Update optional-app checker for status-returning AliDDNS start

- Parent: 4ffcc5d61bcf1882eea0e8a557deef49543455a7; checker and live handoff records are committed together as THIS COMMIT.
- Process umbrella #47317933460 on 4ffcc5d ran its GNU89/ASan/UBSan and shell regression steps successfully, then failed in scripts/check_optional_app_start_status.py: the older assertion still expected if (aliddns_mode == 1) from the former void launcher. The production API now correctly returns 0 early when disabled (if (aliddns_mode != 1)) and launches only when enabled.
- Replaced the stale check with semantic source-order assertions: checked NVRAM error gate → disabled no-op return → launcher call. This is a checker-only correction; no production behavior changed in this commit.
- Exact-head on 4ffcc5d: Process inventory #47317933221 PASS; AI handoff #47317933157 PASS; AliDDNS signed API transport #47317933292 PASS; AP/router #47317934242 PASS; FRP lifecycle #47317933064 PASS; Inadyn lifecycle #47317932749 PASS. Process umbrella #47317933460 failed only at the stale assertion described above. XY-C1 #47317932757 was at Build XY-C1 (TRX and artifact pending).
- XY-C1 #47315911482 for production source d46dc11 has now passed Build, TRX verification and artifact upload; L3 VERIFIED for that exact Ralink source SHA. Earlier L3 remains verified on 8b0c869 and a19fbc1. None of those imply L3 for 4ffcc5d.
- No local compiler/toolchain or router L4 is claimed. Recheck Process umbrella and XY-C1 on the new exact SHA.

---

## 2026-12-04 — Preserve AliDDNS startup errors through firmware rollback

- Parent: `46f71912c8b66e945b48b9461debbe0479977a9c`; `services.c`, `rc.h`, `rc.c`, process-lifecycle source regression, dev log and handoff are one atomic commit: `THIS COMMIT`.
- `start_aliddns()` was an outlier among checked optional-daemon launchers: it returned `void`, silently discarded a failed `aliddns_enable` NVRAM read, and only logged (but discarded) the `aliddns.sh start` result. Its firmware-update rollback caller then saw only the later process scan and often collapsed the original configuration/launcher failure to generic `EIO`.
- Changed the API to return `int`: checked-NVRAM errors and launcher errors propagate; a disabled service remains a successful no-op. Firmware rollback now carries that result into the existing `firmware_update_service_restore_postcondition_status()` policy. A positively RUNNING daemon still satisfies the postcondition; otherwise the first startup error is returned and its errno preserved, with process-inventory error used when start itself succeeded.
- Extended `scripts/check_process_lifecycle_integration.py` to require the int prototype, both error returns, and caller-side status/postcondition ordering. Existing GNU89 postcondition regression already covers launcher failure, unknown inventory and confirmed-running success. The Process and XY-C1 workflows already watch the modified RC source/header and checker paths.
- Local compiler/build: NOT RUN in this API-only workspace. Verify exact-SHA Process lifecycle, AI handoff and XY-C1 Build/TRX/artifact before claiming firmware L3. Physical hardware L4 remains NOT VERIFIED.

---

## 2026-12-04 — Align country setter source assertion with actual strcasecmp call

- Parent: `c0aeaf76149409f3f3ff80b70f6df5a488dbffd2`; checker, dev log and live handoff are updated in one atomic commit: `THIS COMMIT`.
- Exact-head EEPROM run #47316210531 on `48d5da7`: GNU89 unit policy tests PASS; source-checker failed on a brittle token. The production call is `strcasecmp(ralink_cc_table[i].cc, cc)`; the assertion incorrectly expected the input as the first argument. It now validates the real argument order and that the NULL check occurs before it.
- Earlier country-output assertion now uses the non-erased-country printf, not the legitimate erased `Undefined` output. Production `ralink.c` is unchanged by this checker repair.
- Concurrent docs update `c0aeaf7` for MTD restore/archive CI coverage is preserved as this commit's parent. MTD tests are not evidence of a production extraction vulnerability.
- No local test/toolchain execution. New exact-head EEPROM run must confirm both GNU89 helper tests and caller integration checker. Firmware L3 and hardware L4 remain NOT VERIFIED.

---

## 2026-12-04 — Wire MTD restore and archive path-safety regressions into CI

- Integration commit: `a5735fd0c4c2eaf7e2f8e35871b03c844603eb80`; current handoff parent: `48d5da706b27bb970d3cd8602c51c70074a725dc`.
- The existing `mtd_storage_restore_transaction.sh` test was not part of the MTD save/retry workflow. It is now included in push and pull-request path filters, the `sh -n` gate, and workflow execution.
- The existing BusyBox `safe_extract_path.c` regression is now compiled as GNU89 with warnings-as-errors and ASan/UBSan, and run in the same workflow. The workflow path filters now watch the safety helper, extraction call site and unit test.
- The MTD source checker now enforces the restore/symlink test contract, archive member/symlink/hardlink path checks, traversal regression cases, and CI integration.
- Follow-up checker hardening removed brittle assertions for a specific test diagnostic string and validates symlink coverage instead.
- Exact-head Actions at handoff:
- AI handoff documentation contract #47316210558 in_progress/pending; validate-handoff-records=in_progress
- Earlier USB storage regression and XY-C1 firmware Build/TRX/artifact checks passed on `81d206c5ee0fddadadd13100464cc6fa7e328d2c`. Hardware L4 is NOT VERIFIED.

---

## 2026-12-04 — Correct country-code caller assertion after exact-SHA regression

- Parent: `85448a499bc6c026f9e0423b6c88d4680cc77939`; corrected source checker, dev log and handoff are one atomic commit: `THIS COMMIT`.
- EEPROM workflow #47315911379 on `d46dc11`: GNU89 policy compile/run PASS; source integration check FAIL. The failing assertion compared the country validator with the first `printf`, which is the legitimate erased-factory "Undefined" output before the validator branch. The production function is correctly ordered; the checker now uses the last/non-erased country output for its ordering check.
- Concurrent main commit `85448a499bc6c026f9e0423b6c88d4680cc77939` changed only `scripts/check_mtd_storage_save.py` to make the restore symlink contract portable; preserved as parent.
- On `d46dc11`, confirmed PASS: Ralink config #47315911317, AP/router #47315911463, AI docs #47315911339, 802.1x #47315911431, MiniUPnP select #47315911408, UDP #47315911325, wireless radio #47315911315 and NFQUEUE #47315911477. Other HTTPD/Process/NVRAM/XY-C1 jobs were in progress at last poll.
- XY-C1 #47315911482 on `d46dc11` had Build in progress and TRX/artifact pending. L3 is NOT VERIFIED until all three exact-SHA steps pass. No local toolchain run; physical L4 NOT VERIFIED.

---

## 2026-12-04 — Apply factory value validation to Ralink CLI accessors

- Parent: `a5735fd0c4c2eaf7e2f8e35871b03c844603eb80`; Ralink callers, integration checker, dev log and handoff are one atomic commit: `THIS COMMIT`.
- Existing factory policy helpers reject zero/multicast MACs, malformed country codes and non-eight-digit WPS PIN data, and their GNU89 tests cover these values. The public Ralink CLI accessors did not consistently reuse them: invalid MACs could be written or displayed, malformed country/PIN bytes could be printed, and NULL country input reached `strcasecmp()`.
- Wired/wireless MAC getters now validate factory data before output; setters validate nonzero unicast values and reject NULL before MTD writes. The country setter rejects NULL, country getter rejects malformed non-erased bytes, and WPS PIN getter suppresses malformed non-erased data.
- Extended `scripts/check_eeprom_mtd_read_policy.py` to bind the existing, separately unit-tested validators to each production caller and ensure validation precedes EEPROM writes/output.
- Local compiler/test execution: NOT RUN in this API-only workspace. Verify EEPROM and Ralink Actions on `THIS COMMIT`; same-SHA XY-C1 Build/TRX/artifact are required for L3. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-04 — Propagate factory WPS PIN write and validation failures

- Parent: `8b0c869946932028b22f3d5583b0c249e8749d06`; production function, policy regression, EEPROM caller checker, development log and handoff are one atomic commit: `THIS COMMIT`.
- `setPIN()` ignored `flash_mtd_write()` and returned success after a failed factory write; it also dereferenced a NULL input through `pincheck()` and silently returned success for invalid PIN data. The public API is declared in `rc.h`, and its peer MAC setters already report invalid input and flash-write failures.
- The setter now rejects NULL/invalid checksum input with `EINVAL`, requires an exact-zero factory write before publishing success output, and returns `-1` on write failure. Successful 8-digit PIN behavior is unchanged.
- Added `eeprom_mtd_write_complete()` plus GNU89 regression cases for 0, positive and negative statuses; expanded `scripts/check_eeprom_mtd_read_policy.py` to check validation-before-write and failure-before-success-publication ordering. The existing EEPROM workflow already filters `ralink.c`, helper, test and checker on push/PR.
- Local compiler/test execution: NOT RUN in this API-only workspace. Check EEPROM MTD and Ralink configuration workflows on `THIS COMMIT`; do not claim firmware L3 until same-SHA Build XY-C1, TRX and artifact upload all pass. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-04 — Reject incomplete factory EEPROM reads in Ralink getters

- Parent: `b1a1f11051b0e65aaeedc2df7df18971f5ff6822`; production source, caller-contract checker, EEPROM workflow trigger and live handoff are one atomic commit: `THIS COMMIT`.
- `flash_mtd_read()` defines a complete read as return status 0; positive values include short reads and seek failures. `get_wired_mac()`, `get_wireless_mac()` and `get_wireless_cc()` only rejected negative results, so partial factory bytes could be displayed as valid MAC/country data. `getBootVer()` and `getPIN()` discarded the read result and always returned success.
- All five getters now require `eeprom_mtd_read_complete(flash_mtd_read(...))`; incomplete reads return `-1` and suppress data output. Valid values and successful paths are unchanged.
- Extended `scripts/check_eeprom_mtd_read_policy.py` to bind the exact-zero policy to every live Ralink caller. Added `ralink.c` to both push and pull_request filters in `.github/workflows/eeprom-mtd-read-policy.yml`. The existing GNU89 policy regression already checks zero success and positive/negative failure statuses.
- Local compiler/test execution: NOT RUN in this GitHub-API-only workspace. Check the EEPROM, Ralink config, workflow-size, AI handoff and XY-C1 workflows on `THIS COMMIT`. Do not claim L3 unless Build XY-C1, TRX verification and artifact upload all pass on the same production SHA; hardware L4 remains NOT VERIFIED.

---

## 2026-12-04 — Propagate optional console NVRAM setup failure into boot health

- Production fix `5c45c2649ca5e5079eb0dda4aa31a35e59fe058c` changes `nvram_restore_defaults()` to return optional console loglevel setup status through an output parameter. `init_router()` folds it into first-error status before RWFS/module startup, so a console setup failure degrades boot health without blocking router initialization. Added a policy regression and PID 1 source contract.
- Follow-up checker-only commits: `64cabfbe` (PID1 and IPv6 contracts), `af46f29a` (console checker), `93749606` (embedded HTTPD workflow), `ab2b4c04` (USB modem checker, parallel contribution), and `6078630e` (RWFS and boot-module aggregation contracts).
- Exact Actions: IPv6 #47311652561 PASS and PID1/mdev #47311652496 PASS on `64cabfbe`; console #47311811001 PASS on `af46f29a`; HTTPD #47311969244 PASS on `93749606`; USB modem #47312186963 PASS on `ab2b4c04`; Process lifecycle fail-closed #47312291628 PASS on current main `6078630e`.
- XY-C1 #47312291450 on `6078630e` completed SUCCESS but Build/TRX/artifact steps were SKIPPED because the descendant changes were checker/workflow-only. Older XY-C1 #47310972619 passed all three firmware steps on `81d206c`, before the production fix; current-source L3 is NOT VERIFIED. Hardware L4 is NOT VERIFIED and no local build is claimed.
- The frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-04 — Roll back the complete generated DNSMasq configuration set

- Parent: `16508874299f8878393f82fdae04f6176e7c412b`; production fix: `1bd4cd2fa0369b0355ba009560b36865415a362d`, followed by checker correction `221952d2da466123fb6226f6f42e24474e358b6b` and lifecycle workflow contract update `3955321003c9861115a5e8683e83d52e7abaeaf1`.
- The prior failed-start/restart snapshot restored DHCP hosts, `/etc/ethers`, and `/tmp/hosts.static`, but not the two files prepared as the daemon's active generation: `/etc/dnsmasq.conf` and `/tmp/dnsmasq.servers`. A failed prepare/launch could leave newer DNSMasq input files paired with restored prior host/ARP state.
- Expanded the snapshot set to five outputs and raised the generic snapshot capacity from three to five. The generated-output snapshot now covers the DHCP host file, `/etc/ethers`, `/tmp/hosts.static`, `/etc/dnsmasq.conf`, and `DNS_SERVERS_FILE`; rollback and commit pass all five path/backup entries.
- Added a GNU89 five-output snapshot restore regression. Added standalone and embedded workflow source-contract checks for all five destinations, snapshot slots, and test registration.
- Intermediate DNSMasq CI exposed stale checker contracts: first a rollback log phrase mismatch, then old helper names in the workflow's embedded Python. Both were corrected; the final exact-head DNSMasq run #47309264438 on `3955321` passed, as did workflow-size #47309264470 and AI-docs #47309264755. No local compiler run is claimed.
- WAN route #47308916854 and WAN DHCP callback #47308916740 passed on the production-input ancestor `221952d`. XY-C1 #47308916949 / job #144958934775 remains pending at Build; TRX and artifact upload were not yet complete. Hardware L4 is NOT VERIFIED.

---

## 2026-12-04 — Attempt all independent WAN cleanup groups before reset abort

- Parent: `3c57f36ff959d31992dfcc998709b967c990e7d2`; `net_wan.c`, shared WAN NVRAM policy, GNU89 regression, source checker, handoff and log updated atomically.
- `reset_wan_vars_status()` previously returned immediately when the primary WAN/VPN runtime-state clear failed, skipping independent MAN/virtual-IPTV route snapshot and retry-marker cleanup. A stale MAN retry marker could therefore survive an aborted reset.
- `reset_man_vars_status()` also used a first-error setter for its empty route-snapshot group, so a failed snapshot write prevented the later zero-valued `wanx_*`/`manv_*` retry markers from even being attempted.
- Added `rc_wan_nvram_set_all_params()`: validates the complete key list, attempts every write, and returns the first error. MAN snapshot and marker groups both run; the outer reset now attempts WAN and MAN clear groups before first-error gating, and still blocks protocol staging when either fails.
- Added an injected-writer regression for all writes, two simultaneous failures and first-error preservation, plus invalid-list validation. Updated source contract to require cleanup order and all six retry markers. No local compiler is available; exact-head WAN Actions and XY-C1 required.
- Parent exact-source validation on `3c57f36`: WAN route #47306568247, WAN DHCP callback #47306568017 and XY-C1 #47306568235 all SUCCESS; Build/TRX/artifact all passed on that exact SHA. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-04 — Correct stale stop-service aggregation comment

- Parent: `706c0298ba09e2b6f509df758374e37b922d8bbf`; `services.c` comment plus handoff/log checkpoint, no runtime behavior change.
- Reviewed every `stop_*` prototype in `rc.h` and definition in `services.c`: none is void-returning. Every stop hook invoked by `stop_services()` contributes a status through `record_service_stop_status()`; all independent attempts continue while the first nonzero result is retained.
- Replaced the stale claim that optional stop hooks still expose void APIs with an accurate statement of the existing status aggregation. No test change is relevant to this comment-only correction; exact-head Actions will still be checked.
- VSFTPD trigger dependency fix on `706c029` validated: VSFTPD #47303611508, AI docs #47303611385, workflow-size #47303611422, 802.1x #47303611552 and MiniUPnP select/UDP/NFQUEUE #47303611499/#47303611380/#47303611386 all SUCCESS on the same SHA.
- SS tunnel production SHA `13975d6` retained L3 evidence from XY-C1 #47300670166 (Build/TRX/artifact PASS). Hardware L4 not verified.

---

## 2026-12-04 — Track shared storage stop policy in VSFTPD workflow filters

- Parent: `d233a4b923d210d70e0c78605f012cb48debf2b5`; workflow/CI coverage plus current handoff/log update; no runtime source change.
- `ftp_daemon_policy.h` includes `storage_service_stop_policy.h`, and the VSFTPD regression compiles/tests that FTP policy, but `.github/workflows/vsftpd-stability.yml` omitted the shared storage stop header and its test from both push and pull_request paths.
- Added `trunk/user/rc/src/storage_service_stop_policy.h` and `trunk/user/rc/src/tests/storage_service_stop_policy.c` to each path list. Verified exactly two entries per new path (push + PR).
- SS tunnel production source `13975d6`: Process #47301341729 and Shadowsocks #47301164557 passed on descendants; XY-C1 #47300670166 passed Build, TRX verification and artifact upload on that same production source SHA (L3 verified; hardware L4 not verified).
- This workflow-only commit requires its own exact-head VSFTPD Actions; no local compile is claimed.

---

## 2026-12-04 — Fix Process checker slice boundary for missing-helper SS tunnel

- Parent: `d347fb634f08c6a35dac6573a7073268da425a27`; Process workflow/handoff/log only; runtime source unchanged.
- Exact Process run #47300895295 on `c79f586` successfully compiled/executed `ss_tunnel_stop_policy.c` under GNU89/ASan/UBSan (PASS) and the firmware snapshot/rollback test (PASS), then Python source validation raised `ValueError: substring not found`.
- The inline contract used an over-escaped `"static int\\nstart_ss_tunnel_with_mode"` terminator. Replace it with the actual exported function boundary `"int start_ss_tunnel(void)"`, which safely bounds the stop function plus private mode helper without depending on newline escape representation.
- The earlier Shadowsocks lifecycle failure #47300670111 was a stale source-check assertion and is addressed by `d347fb6`; its exact-head rerun was pending. On `c79f586`, AI docs #47300895384 and workflow-size #47300895222 passed.
- XY-C1 #47300670166 remained in progress on production SHA `13975d6`; no L3 or local compile is claimed.

---

## 2026-12-04 — Align Shadowsocks lifecycle checker with fail-closed legacy tunnel stop

- Parent: `c79f586797fd20108a39c1055ed3d3d675fe8945`; checker/workflow/docs only; production service code unchanged.
- Exact Shadowsocks lifecycle run #47300670111 on `13975d6` failed because `scripts/check_shadowsocks_lifecycle.py` still required the obsolete `legacy tunnel is inactive` log phrase. The new stop code distinguishes “missing helper + confirmed absent” from “missing helper + running/unknown daemon.”
- Updated the source contract to require tri-state `optional_daemon_presence("ss-tunnel", &scan_error)`, `ss_tunnel_missing_helper_stop_status(...)`, both safe/error log paths, and the existing installed-helper `eval(..., "stop")` path.
- Added the new policy header and test to both push and pull_request path filters in `.github/workflows/shadowsocks-lifecycle.yml` (two entries each).
- On `13975d6`, Process lifecycle inventory #47300670129 and workflow-size #47300670454 passed; Shadowsocks lifecycle #47300670111 failed at the stale checker; AI docs #47300670380 failed due Process path-list mismatch, corrected in `c79f586`. On `c79f586`, AI docs #47300895384 and workflow-size #47300895222 passed; Process #47300895295 was pending. XY-C1 #47300670166 remained in progress on production SHA `13975d6`. This checker fix needs exact-head reruns; no local compile or L3 is claimed.

---

## 2026-12-04 — Complete SS tunnel Process workflow pull-request path filter

- Parent: `13975d63a60185abfafbd734127406137d61bae1`; workflow/docs follow-up only; runtime C unchanged.
- A review of the first SS tunnel commit found the new header/test were added to push path filtering but omitted from pull_request path filtering. That could skip the regression on PRs that touch only those files.
- Added `ss_tunnel_stop_policy.h` and `tests/ss_tunnel_stop_policy.c` to the second filter list. Verified exactly two YAML list entries for each path (push and pull_request).
- Exact-head Actions for `13975d6` were still running at last check; this follow-up requires fresh Process, workflow-size and AI docs validation. No local test or L3 claim.

---

## 2026-12-04 — Fail closed when the legacy ss-tunnel helper is missing

- Parent: `0e51f949df6df35924076efb8c82df79aeca140c`; production `services.c`, tri-state policy, regression and Process workflow contracts updated atomically.
- The current Shadowsocks image does not package `ss-tunnel.sh`, but `stop_services()` still calls `stop_ss_tunnel()` and firmware-update snapshots the legacy `ss-tunnel` process. The old missing-helper branch returned success on ENOENT without inspecting procfs, so an already-running daemon left by an upgrade could survive while teardown falsely reported success.
- Missing-helper stop now succeeds only on confirmed ABSENT. RUNNING returns EBUSY to abort the stop/flash transaction; UNKNOWN propagates its scan error (or EIO); invalid states fail closed. Existing installed-helper script stop behavior and optional start behavior are unchanged.
- Added GNU89/ASan/UBSan policy cases and exact Process workflow source-contract/path-filter coverage. This commit awaits its own exact-head Actions; no local compile is claimed.
- Parent EAPOL checker Process #47299876056 and AI docs #47299876036 passed on exact SHA `0e51f949`; parent XY-C1 #47298419003 passed Build/TRX/artifact on production-input SHA `72b2e74`. That historical L3 evidence does not validate this new production-source change; fresh XY-C1 verification is required. Physical L4 remains NOT VERIFIED.

---

## 2026-12-04 — Require distinct preflight and post-launch EAPOL rollback scans

- Parent: `ae505b4a9663d8f4cfd76b6b3f1ade0ec9500948`; Process workflow/handoff/log only, no product C source change.
- Product code probes both EAPOL daemons before launch, then deliberately scans both again after `start_auth_eapol_if_configured()` and verifies the combined pair. The former source contract incorrectly compared launch to the first supplicant scan, which is the required safety preflight.
- The function-body extraction helper was also repaired across the preceding checker-only descendants: `35af9c8` first anchored to definitions but escaped the newline incorrectly; the regex attempt at `814a90a` was canceled by the next main push; `ae505b4` now identifies a static function by its declaration line.
- This checker now independently requires pre-launch supplicant/CLI scans, launch, both post-launch scans, combined pair-state derivation, and the restore postcondition in that order. No assertion or runtime behavior was weakened.
- Parent `ae505b4` workflow-size guard #47299708132 passed; AI docs #47299708050 and Process lifecycle #47299708043 were pending at last check. XY-C1 #47298419003 remains pending on source SHA `72b2e74` (Build in progress; TRX/artifact pending). No local compile, L3 or L4 claim.

---

## 2026-12-04 — Bound EINTR retries for shared PID identity file opens

- Parent: 36ebfa198a84a1ac6574f079f9c906ee64e451d4; scoped shared process-identity I/O fix.
- `process_pidfile_read()` and `process_pidfile_record_read_start_time()` already used the shared bounded-I/O helpers for reads, but each still called raw `open()`. A transient EINTR at open therefore failed PID-file identity validation immediately even though the subsequent read path retries bounded interruptions; callers fail closed, but can spuriously report UNKNOWN or refuse a stop/start operation under signal load.
- Both opens now use `process_io_open_with_retry()`, retaining the original `O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK` protections for service PID files and the original `O_RDONLY` flags for procfs stat.
- Extended the existing PID-file GNU89 regression with an injectable open callback: exactly eight EINTRs recover, a ninth is bounded and returns EINTR, EIO is not retried, and a NULL callback returns EINVAL. The corresponding workflow compiles/runs under ASan/UBSan and source-checks both production call sites.
- Exact-head Process lifecycle regression, Process inventory and XY-C1 results are pending. No local compile/test or firmware L3/L4 is claimed.

## 2026-12-04 — Align final HTTPD embedded WAN recovery contract

- Parent: 24376d811312f38462a04110adf0b7cb4efb0b29; workflow/source-contract-only commit.
- The WAN recovery helper in c853424 writes `wanN_err=1` before physical recovery, aggregates publication and restore results, returns that aggregate when restore succeeds, and merges a final physical-ifdown result when restore fails.
- The WAN firewall checker and WAN DHCP inline checker had already been updated on 3e91fdf. HTTPD Security retained a third embedded pre-change copy in `Verify PPP credential-file confidentiality`, expecting `return rc_first_service_start_status(restore_status, down_status)` and omitting per-unit error publication.
- Updated the HTTPD contract to require error-state publication before restore, publication/restore first-error aggregation, successful-restore status return and result/ifdown aggregation. No production source changed.
- WAN route #47291388252 for 24376d was in progress at the last poll; HTTPD exact-head rerun is required after this workflow change. L3 remains verified only on 542f566; no local test or hardware claim.
## 2026-12-04 — Correct WAN error-publication ordering assertion

- Parent: 3e91fdffa356a14ef992653d582ea164bef82594; source code unchanged.
- Exact-head run #47291162620 passed the earlier route/firewall and host tests, then the WAN initial-MTU checker failed on its MiniUPnP interface-migration assertion. Each production abort branch contains two intentional first-error merges: one for the original `check_upnp_wanif_changed()` error, then the `wanN_err=1` publication result. The checker used `branch.index()` for both identical markers and incorrectly matched the first one twice.
- Updated the checker to require exactly two matches and explicitly locate the second after the publication call. The enforced order remains cause → error-state write → publication-status merge → continue.
- USB modem #47291162867 and WAN DHCP callback #47291162660 passed on checker commit `3e91fdf`. The WAN route rerun for this repair and XY-C1 #47291162647 are pending. No local compile, L3 or L4 claim.

## 2026-12-04 — Align WAN startup checker contracts with per-unit error publication

- Parent: c85342437f5b3e97303a4c2f169bbad902fb3c52; checker-only validation follow-up, no production-source changes.
- Exact-head c853 runs exposed three stale source-contract assumptions after the WAN error-state expansion: the modem checker still expected 47 first-error aggregation sites (the actual count is 55), and the WAN firewall plus DHCP callback checks still expected the pre-change two-status helper return.
- Updated the modem count/comment to cover the five preflight and three interface-migration abort gates. Updated both firewall/DHCP contracts to require per-unit error publication before recovery, publication/restore aggregation, successful-restore return status, and first-error aggregation with optional ifdown.
- The failures occurred in source-contract assertions after preceding C/runtime regression steps passed. No assertion was removed; each was updated to the current production ordering.
- Exact-head reruns, including the WAN route test now able to reach the initial-MTU regression, are pending on this commit. No local shell/test, firmware L3 or hardware L4 is claimed.

## 2026-12-04 — Publish per-unit WAN error state on every fatal startup abort

- Parent: 1caa7f28399371f8270bd9959167a327f5341e0a.
- Review of the 810-line `start_wan()` body found the earlier IFUP state fix was not the only early-exit gap. Fatal failures reading the configured protocol, interface name, interface token, USB modem identity or MTU aggregated into `wan_start_status` and continued without clearing a potentially stale `wanN_err=0`.
- Three `check_upnp_wanif_changed()` failures (USB RAS, PPP and IPoE interface migration) also aborted startup without publishing the per-unit error marker.
- The shared `restore_wan_after_firewall_failure()` helper covered a larger family of PPP/USB RAS/IPoE aborts but only attempted physical-interface/firewall restoration; it never updated the WAN unit error state. It now publishes `wanN_err=1` before recovery and returns first-error aggregation across publication, restore and optional ifdown statuses.
- Updated all five fatal preflight read branches, all three UPnP migration gates, and the shared recovery helper. Original failure remains the caller's first error because each caller records it before the error-state/recovery calls.
- Added `test_wan_early_abort_recovery_publishes_error_and_preserves_cause()` to the existing service-start host regression, and expanded `scripts/check_wan_initial_mtu_status.py` to enforce every branch/helper ordering and registration.
- Exact-head WAN route workflow/host test pending. No local compile/build or physical-router test is claimed. Existing L3 PASS is confined to SHA 542f566.
## 2026-12-04 — Refresh duplicate HTTPD route-access VPN contracts

- Parent: fe31917a4cfd172490f5c10c9c0f9240d528c677; HTTPD workflow/source-contract-only follow-up.
- On fe31917, HTTPD Security #47289732156 passed the earlier `Check VPN server lease pruning fails closed` step. The C lease-policy binary printed PASS and the inline source check printed `VPN lease producer/consumer serialization, fail-closed validation and firewall staging contracts: OK`.
- The same run then failed later at `Verify HTTPD auth and route-access wiring`, Python line 1047. That second embedded source check still expected the old 2-argument `vpns_firewall_permission`, expected `vpn_server_lease_read_inventory(reader, ...)` in the producer (now streamed), and pinned old ip-up/ip-down call signatures.
- Updated this second duplicate contract to require `iptables -C`-based idempotent add/delete and change ownership tracking; streamed record reads and same-interface identity matching; exact replay return 1; and callback rollback gated by `firewall_added`. Updated the new helper and call signatures without weakening the old fail-closed checks.
- Exact fe319 HTTPD lease-pruning step PASS; route-access remainder FAIL only because of the identified stale strings; this new SHA requires a fresh exact-head rerun. Prior exact d92 VPN lifecycle, Process inventory, NVRAM transaction, PPP options and other listed host jobs passed.
- XY-C1 L3 is confirmed on exact SHA 542f566 only (#47287828695 Build/TRX/artifact PASS). d92 XY-C1 #47289325740 remained in progress at last poll; physical-router L4 unverified.
- No local compile/test is claimed.
## 2026-12-04 — Align HTTPD VPN lease integration checker with replay-aware producer

- Parent: d92f17d8d4f4e2de4f3cca4b491994473298b34c; checker-only repair, no runtime-source change.
- HTTPD Security #47289325805 reached 'Check VPN server lease pruning fails closed'. Its GNU89 `vpn_server_lease_policy` binary printed PASS; the following inline Python contract then raised `ValueError: substring not found` because it still searched for `vpns_firewall_permission(argv[1], 1)` / `(argv[1], 0)` and expected `vpn_server_lease_read_inventory` directly in `vpn_server.c`.
- The d92f17d production append path deliberately changed to streaming `vpn_server_lease_read_line` plus `vpn_server_lease_record_match_status`; the full-inventory reader remains in `firewall_ex.c` for the firewall consumer. Updated the inline workflow contract to check the new signature, replay-aware append and firewall snapshot ordering rather than the old producer implementation.
- On exact d92f17d: VPN lifecycle #47289325733, Process inventory #47289325822, PPP options #47289325918, OpenVPN credential staging #47289325675, Firewall Startup #47289325716, AI docs #47289325796, AP/router #47289325844, 802.1x #47289325847, MiniUPnP NFQUEUE #47289325780, UDP #47289325830 and select #47289325903 passed. HTTPD rerun is required after this checker repair.
- XY-C1 #47289325740 on d92f17d remained in progress at last poll; no L3 claim for that SHA. L3 Build/TRX/artifact PASS is confirmed only on prior exact source SHA 542f566 (#47287828695). Physical L4 unverified.
- No local compile or tests are claimed.
## 2026-12-04 — Make VPN PPP up callbacks idempotent

- Parent: 542f566bfa18caea5979c00bc6897c0f83a73b8d. The PPP up path held the lease lock but still issued unconditional iptables -A and appended a row for every callback replay.
- A repeated callback could duplicate the interface ACCEPT rule and lease inventory row; teardown issues only one idempotent -D per interface. On append failure, the previous rollback path could also delete a firewall rule that was already owned by an active session.
- Firewall add now checks the exact rule with iptables -C before appending. Lease publication compares the complete identity (PPP interface, local IP, remote IP and peer name), treats an exact prior row as a replay without adding another row, and returns EEXIST for the same interface carrying a different session identity.
- The callback records whether this attempt actually added the firewall rule. Lease append failure removes the rule only when this callback created it, preserving pre-existing active-session state.
- Added a host policy regression for exact replay/conflicting identity and strengthened scripts/check_vpn_server_lifecycle.py to pin rule-check/add ordering, replay detection and ownership-gated rollback. Exact-head VPN lifecycle and XY-C1 runs are required after commit.
- Current main parent 542f566: Process lifecycle, WAN route, WAN DHCP callback, USB modem identity, Firewall Startup, AI docs, 802.1x and MiniUPnP NFQUEUE/UDP/select passed. XY-C1 #47287828695 passed the corrected production-input detector and was still building at last poll; TRX/artifact pending.
- No local compile or physical-router test is claimed.
## 2026-12-04 — Update WAN caller-graph aggregation count after physical-IFUP fix

- Parent: ce6fe12c13e57e8eec6ebcb71dfea9be4676a01d; checker/handoff-only follow-up, no additional runtime source change.
- Exact-head WAN route job #47287325854 passed all 121 steps. The RC service-start host regression compiled and ran with GNU89/ASan/UBSan in Process job #47287325880 and printed PASS, including the new physical-IFUP per-unit error-state regression.
- Process umbrella #47287325880, Firewall Startup #47287325876 and USB modem identity #47287325839 failed at the same scripts/check_modem_wan_start_status.py:646 assertion: the source checker expected 46 first-error aggregation sites, while the new required set_wan_unit_error_status(unit, 1) path correctly raised the count to 47.
- The checker remains an exact-count tripwire; its explanatory comment and expected count now reflect the 47 production sites. No assertion was removed or weakened. The corrected workflows must rerun on the new exact main SHA.
- AI handoff docs #47287325937 and Process inventory #47287325882 passed on ce6fe12; WAN DHCP callback #47287325923, HTTPD #47287326053, NVRAM #47287325931 and several other exact-head jobs passed. USB hotplug #47287326026 was still in progress at the last poll.
- XY-C1 #47287325959 on ce6fe12 had production Build/TRX/artifact steps skipped by its input detector at the last poll; inspect the completed run and detector behavior. No L3 or physical L4 claim.
- No local checkout or local compile/test was available; all evidence is from exact Actions job steps.
## 2026-12-04 — Publish WAN unit error state on physical interface startup failure

- Parent: `91b6c815c31f145f3843ffb8ceda46babefb5af6`; this slice changes the WAN caller, its focused host regression and the existing WAN source-contract checker.
- `start_wan()` already retained a physical `ifconfig(... IFUP ...)` failure in `wan_start_status` and attempted to take the interface down. However, the early `continue` skipped every later protocol-specific `set_wan_unit_error_status(unit, 1)` call, so a previously clear `wanN_err` could remain stale while boot recorded WAN startup failure.
- The failure branch now publishes `wanN_err=1` before cleanup, folds the NVRAM publication and cleanup results into the existing first-error accumulator, and still keeps the original IFUP failure as the primary status.
- Added a host regression for successful and failed error-state publication with first-error preservation. The WAN source checker pins IFUP failure → per-unit error publication → cleanup → unit skip ordering. The existing `wan-route-status.yml` already includes all three changed paths in its push and pull-request filters.
- Exact-head WAN route and XY-C1 results for this new production source SHA must be checked after the commit. No local build is claimed. Prior production SHA `91d6488` had Build/TRX/artifact PASS (#47284757536), but that evidence does not validate this new `net_wan.c` change. Physical L4 remains unverified.
- USB storage checker correction on parent SHA `91b6c81` passed exact-head USB hotplug #47285891817 and AI docs #47285891822; these results are unchanged by this separate WAN slice.

## 2026-12-04 — Align optional-daemon support checker with Transmission/Aria private launch helpers

- Parent: bad83ad7199479395763b15e72f8144181a6eea4; checker/handoff only, no production runtime source changes.
- Exact-head USB hotplug #47285277528 on e436e82 passed all storage C policy regressions (including ASan/UBSan), the complete storage caller graph, and the main safe-eject/mount-link/persistence assertions. The final checker then failed at line 2582 because its optional-daemon support loop still called body(storage, "int run_<suffix>(") for every daemon, which no longer finds Transmission/Aria's implementations in their public thin wrappers.
- The optional-daemon source contract now selects private launch helpers for Transmission and Aria, while retaining public implementation bodies for minidlna and iTunes. Separate public-wrapper delegation assertions remain in force; process-order, support-error propagation and stop-state checks still run against the actual implementation bodies.
- Exact-head AI handoff documentation contract #47285625309 on bad83ad PASSed after part-056 archival rotation. Root log contains 21 dated records; part-056 preserves the oldest 100 complete records.
- XY-C1 #47284757536 targets production/policy SHA 91d6488 and was still in_progress at the last poll; verify Build, TRX and artifact upload before an L3 claim. Earlier L3 PASS on 6fb does not transfer. Physical L4 unverified.
- This checker correction is pending exact-head USB hotplug validation. No local test/build claimed.

## 2026-12-04 — Rotate root development log and preserve 100 complete records

- Parent: `e436e825b9997fefa2221fcb4440e00972789ebd`; routine log compaction only. The pre-rotation root contained exactly 120 dated records; the oldest 100 complete records were moved verbatim, oldest first, to `docs/dev-log/2026/12/part-056.md`. The newest 20 remain at root, with this new rotation checkpoint prepended.
- Archive shard contains 100 complete headings, is 104987 UTF-8 bytes, and is indexed by its Git blob SHA `a1748620c9f08cb723838606d844be3e6b83b157`. No historical record body was rewritten or discarded.
- The AI handoff documentation contract run #47285277414 on `e436e825b9997fefa2221fcb4440e00972789ebd` failed solely because the root log had reached 120 entries. This rotation brings it below the 120-entry hard gate and preserves the full history.
- USB storage hotplug #47285277528 and XY-C1 firmware #47285277453 on `e436e825b9997fefa2221fcb4440e00972789ebd` were running at this checkpoint; inspect exact-head results after this documentation-only commit.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Fix per-daemon firewall-call ordering in storage checker

- Parent: `91d64888c72b953b7eb452ead777db87cddd7756`; checker/handoff only, no production source changes.
- Exact parent USB hotplug run #47284757514 passed all focused storage C policy compile/run cases (including the confirmed launch-exits-before-outer-snapshot regression), the embedded caller-graph check, and the preceding storage/mtd shell regressions. It then failed in `scripts/check_storage_safe_remove.py:1077` on the aria branch of a semantic source assertion.
- Cause: the loop checked each daemon's before/launch/after order against `storage_service_start_firewall_refresh_needed(` using `storage_start.index()`. On its second iteration, the first match was Transmission's refresh call, which necessarily precedes Aria's before-state probe. This was a checker false-positive, not a runtime failure.
- Fix: normalize the caller body and construct the exact helper invocation per daemon, then check before → helper launch → after → that same daemon's refresh call. The source checker continues to require both daemon paths and shared policy semantics.
- Process lifecycle #47284757515, NVRAM #47284757461, workflow-size #47284757479, AI handoff #47284757508, 802.1x #47284757581, and MiniUPnP UDP/select/NFQUEUE plus AP/router checked-mode runs passed on parent SHA `91d6488`.
- XY-C1 #47284757536 on SHA `91d6488`: Build was in progress at checkpoint; TRX and artifact upload pending. No current L3 claim until all succeed for same source SHA. Physical L4 not verified.
- Exact-head checker validation is pending on this new commit; no local compile/test is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Reconcile confirmed daemon launch if it exits before outer snapshot

- Parent: `8852eb613bb6f6859dada09fbc33882c357cb01e`; production policy, regression, semantic checker, workflow ordering contract and handoff.
- Race: `run_torrent_with_start_state()` / `run_aria_with_start_state()` may verify a successful launch and set `daemon_started=1`, then the daemon can exit before the caller's separate final inventory probe. The outer observations become ABSENT→ABSENT. The prior `storage_service_start_firewall_refresh_needed()` ignored the confirmed launch flag whenever final presence was ABSENT, potentially leaving stale global firewall/UPnP mappings after this invocation briefly published the daemon.
- Fix: in the final-ABSENT branch, request reconciliation when `daemon_started != 0` as well as when the initial inventory was RUNNING or UNKNOWN. This is evidence-gated; a mere ABSENT→ABSENT call without confirmed launch still does not refresh. UNKNOWN final and repeated RUNNING without launch evidence remain fail-closed.
- Regression: add `PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 1, 1` for a confirmed launch that exits before the outer snapshot. Extend the semantic checker to require the flag in both policy and regression.
- Parent USB hotplug #47284261341 failed only at embedded Python line 718: the source-order assertion used `rindex("process_state =")`, which also matched the later equality test in the private helper. The workflow now checks the meaningful launch → start-result evaluation → rollback ordering instead.
- Exact-head C/ASan/UBSan and workflow results are pending on THIS COMMIT; no local test/build is claimed.
- XY-C1 #47282886366 successfully built, verified TRX and uploaded artifact for production SHA `6fb6f3d`; this does not transfer to new source changes. Physical L4 remains unverified.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Complete storage hotplug helper-aware source contracts

- Parent: `e19aaf639d8612582f2cc67fb21cfc125659f158`; workflow/checker documentation only, no production runtime changes.
- The source refactor at `6fb6f3d` leaves public `run_torrent()`/`run_aria()` as thin wrappers; launch enable checks, tri-state inventory, launch rollback and staged media-link publication live inside private `run_torrent_with_start_state()`/`run_aria_with_start_state()`.
- The initial caller-graph workflow check was partially aligned in `af3b7ae`; exact run #47283518089 then moved further through the workflow but failed at embedded Python line 697 because later loops still required launch postconditions and media-link publication in the public wrappers.
- This change updates the remaining daemon-start and media-link source-contract loops to inspect the private helper bodies, removes obsolete "non-ABSENT always rebuilds" assertions, and separately checks both public wrappers delegate to the private helpers.
- The final `check_storage_safe_remove.py` checker was aligned in `e19aaf6`; its exact-head USB run #47284108394 was queued at last poll.
- Process lifecycle #47283518118 on `af3b7ae` completed PASS. XY-C1 #47282886366 remains source-SHA scoped to `6fb6f3d`; host tests passed but the target build was still in progress, TRX/artifact pending. No L3/L4 or local test/build claim.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align storage eject contracts with private Transmission/Aria helpers

- Parent: `9541d7e1602a997da550ad4ea1134e8899f041db`; checker/handoff only; no production runtime files changed.
- The source refactor in `6fb6f3d` preserves public `run_torrent()` and `run_aria()` as wrappers. Checked enable-read, tri-state process gating, launch rollback and media-link publication live in the private `run_torrent_with_start_state()` and `run_aria_with_start_state()` helpers.
- Storage hotplug #47282886357 and process lifecycle #47282886386 exposed downstream contracts that still parsed public wrappers as full implementations. The workflow caller-graph and process integration checker were aligned in `af3b7ae`; the final `check_storage_safe_remove.py` script still checked rollback and staged media-link publication against the wrappers.
- The final checker now validates private helper bodies for launch rollback and atomic media-link publication, while separately requiring both public wrappers to delegate with NULL launch-state output.
- `af3b7ae` hotplug #47283518089 and process lifecycle #47283518118 were pending at the last poll; this commit retriggers the exact storage workflow with the corrected final checker.
- XY-C1 #47282886366 remained on source SHA `6fb6f3d`: host checks passed, target build pending, TRX and artifact upload pending. No L3/L4 or local test/build result is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bound MiniUPnP staged-config unlink EINTR retries

- Parent: `af3b7ae99b1c0c8c2b5db9b8107d3dd89274599e`; production cleanup fix, deterministic host regressions and workflow source contract.
- `miniupnpd_config_file_remove_with_unlink()` performed one unlink attempt. A transient EINTR therefore left the staged config behind and returned an error despite the shared config-sync module already defining an eight-retry EINTR budget.
- Apply the shared `CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES` policy: retry only EINTR, clear the retained path on success/ENOENT, and preserve the path plus final errno when the bounded budget is exhausted.
- The test hook now injects unlink EINTR. New cases require two transient interruptions to recover on the third call, and a persistent storm to stop after nine total calls while preserving the still-existing stage for a later caller retry. Existing EACCES retention remains covered. The MiniUPnP config workflow now asserts the retry gate in the production helper.
- Parent `af3b7ae99b1c0c8c2b5db9b8107d3dd89274599e` workflow status at task start: storage hotplug #47283518089 and process lifecycle #47283518118 were in progress; the other queued workflows were not yet all settled. This task is independent of those source-contract checks and will be validated by the exact-head MiniUPnP config workflow.
- No local checkout/shell execution is available; no local test is claimed. The next exact-SHA CI run must prove both the new host cases and the helper source contract.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align remaining storage/process workflow contracts with Transmission/Aria helper split

- Parent: `24e8c5588756fb4d89b00709440c0463ac224348`; checker-only follow-up, no production C changes.
- Exact parent `6fb6f3d` surfaced two more downstream contracts which still treated `run_torrent()` and `run_aria()` as full implementations:
  - USB storage hotplug #47282886357 failed at its embedded caller-graph assertion for `service_status = run_torrent();` / `run_aria();`. `start_stor_apps()` now correctly invokes the start-state helpers and verifies before/after inventories.
  - Process lifecycle #47282886386 failed at `check_process_lifecycle_integration.py:234`: its checked enable-snapshot contract extracted the now-thin public wrapper, so the expected NVRAM gate and launch ordering were absent from the parsed body.
- Updated the hotplug workflow to assert internal-helper calls, per-daemon before/after samples and the shared firewall policy. Updated process-lifecycle contracts to inspect helper bodies for enable snapshot, fail-closed presence, support, launch and media-link ordering, while separately pinning public wrapper delegation and media-publication behavior.
- Immediate parent `24e8c55` storage-enable workflow #47283133946 PASS (6/6 steps), validating the previous workflow fix. Parent `6fb6f3d` NVRAM #47282886310 PASS (24/24); process #47282886386 and storage hotplug #47282886357 failed only on the stale source contracts above. XY-C1 #47282886366 was still building when last checked (Build in progress, TRX and artifact pending); no L3 claim.
- No local checkout/shell execution is available; no local test is claimed. Exact-head hotplug and process-lifecycle Actions for THIS COMMIT must validate these checker migrations.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Update storage-enable workflow for internal Transmission/Aria helpers

- Parent: `6fb6f3dd4379a85b4a82a5cfbe3936a38fed53a0`; workflow source-contract only, no production source change.
- Exact-head workflow `Storage application checked enable snapshot regression` #47282886628 failed in step 4 at its embedded Python assertion for `int run_torrent(void)`. The production refactor intentionally preserves that public function as a thin wrapper; the checked NVRAM enable snapshot and the existing process/support/media-link ordering now reside in `run_torrent_with_start_state(int *started)`. Aria has the same wrapper/helper split.
- Updated the workflow to inspect the internal start helpers for enable-read, fail-closed, support and media-link ordering, while separately verifying public `run_torrent()` and `run_aria()` still delegate to those helpers. Existing policy assertions remain intact.
- Parent exact-SHA Actions already PASS: VSFTPD #47282886415; firewall startup #47282886516; MiniUPnP UDP #47282886337 and NFQUEUE #47282886370; select #47282886636; 802.1x #47282886341; AP/router mode #47282886413; Samba config #47282886400; MiniDLNA config #47282886311; Firefly config #47282886521; USB modem identity #47282886385; libdisk share-list #47282886342; IPv6 checked read #47282886425; NFS lifecycle #47282886620; AI handoff #47282886356.
- Parent USB storage hotplug #47282886357, process lifecycle #47282886386, NVRAM #47282886310 and XY-C1 #47282886366 were still in progress at last poll. The storage-enable workflow above is the only completed failure found at that poll. Exact-head outcomes must be rechecked independently.
- No local checkout/shell execution is available; no local test is claimed. This workflow correction and handoff update are committed together as THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Gate Transmission/Aria firewall refresh on startup state

- Parent: `986f3c5689784bdc4a25bfb96b6adfe93bb07359`; production source, shared policy, regression matrix and source-contract checker updated atomically.
- `start_stor_apps()` previously requested a global firewall/UPnP rebuild whenever `is_torrent_run()` or `is_aria_run()` was anything other than confirmed ABSENT. Re-entering storage startup while either daemon was already RUNNING therefore rebuilt firewall/UPnP unnecessarily; UNKNOWN also triggered a broad rebuild even though the corresponding start helper refuses to launch when inventory is uncertain.
- Added private `run_torrent_with_start_state(int *started)` and `run_aria_with_start_state(int *started)` helpers, preserving the public `run_torrent()` and `run_aria()` APIs as wrappers. The helpers report a launch only when the command succeeded and a final process inventory confirms RUNNING.
- Added shared `storage_service_start_firewall_refresh_needed()`: confirmed final ABSENT reconciles only when the initial inventory was RUNNING/UNKNOWN (possible stale mapping); final RUNNING reconciles only for a known ABSENT→RUNNING transition or a confirmed launch; final UNKNOWN/invalid state never authorizes a rebuild. RUNNING→RUNNING with no launch evidence is explicitly a no-op.
- Added C regression cases for stale-rule cleanup after possible exit, launch from ABSENT, confirmed launch, launch after a race, repeated RUNNING, UNKNOWN/invalid final state, and an already-absent disabled daemon. Updated the source checker to pin helper fail-closed behavior, preserved public wrappers, before/after sample ordering and the repeated-start regression.
- Parent `28f1957` exact-head VSFTPD #47281698236 PASS; process inventory #47281698355 PASS; NVRAM #47281698316 PASS; UDP #47281698330 PASS; NFQUEUE #47281698287 PASS; select #47281698196 PASS; 802.1x #47281698356 PASS; workflow-size guard #47281698267 PASS; AP/router status #47281698217 PASS; AI handoff #47281698230 PASS. XY-C1 #47281698342 was still in Build XY-C1 at the last poll; TRX verification and artifact upload were pending, so no L3 claim is made.
- Parent handoff-only commit `986f3c5` AI handoff documentation contract #47281832874 PASS. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remained unchanged.
- No local checkout/shell execution is available. Exact-head Actions for THIS COMMIT will validate the production source and regression; no local test is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bound FTP staged-config unlink interruptions

- Parent: `166d5e16f4582608c92ff445da4cddc7442ba642`; production cleanup fix plus deterministic host regressions.
- The FTP staged-file removal helper attempted `unlink()` only once. Unlike the shared config-file sync helpers, it did not retry EINTR. A signal interruption could therefore strand a private config stage on the first failure, and the writer's single cleanup retry offered no bounded guarantee under a repeated signal storm.
- Update `ftp_config_file_remove_with()` to retry EINTR up to `CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES` (eight retries after the first call), preserve the staged pathname and original errno when the budget is exhausted, and clear the name on success/ENOENT.
- The host regression injects two transient EINTRs followed by success, then a persistent EINTR storm. It requires exactly three calls in the transient case, exactly nine in the bounded case, preservation of the still-existing staged file on exhaustion, and successful caller retry after the storm stops. The VSFTPD source contract now pins the bounded retry invariant.
- Exact parent #47281379459 VSFTPD stability passed all 12 steps, including the newly added rename-failure cleanup case. Parent #47281379493 NVRAM and #47281379589 XY-C1 were still in progress at the last poll; parent XY firmware Build/TRX/artifact must be individually checked before any L3 claim.
- No local checkout/shell execution is available; no local test is claimed. Exact-head VSFTPD Actions for THIS COMMIT will validate the new test and source contract.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Cover FTP config rename failure cleanup

- Parent: `775ae0b316f9d65e344533351547557f120b002c`; adds a host regression for the pre-publication rename error path.
- The configuration publication suite already covers buffered-write failure, file-fsync EINTR exhaustion, stage-unlink retry, missing parent, symlinked parent, and parent-directory fsync failure after rename. It did not directly execute the `rename(staged_path, target_path)` failure branch.
- Added a deterministic conflict: create the staged file first, then create a directory at its destination and publish. Require `rename()` to report `EISDIR`, the stream and staged name to be cleared, the stage entry to be removed, and the conflicting destination directory to remain intact.
- Exact parent SHA `775ae0b316f9d65e344533351547557f120b002c`: VSFTPD stability #47280900721 PASS (all 12 steps); workflow-size #47280900702 PASS; AP/router status #47280900700 PASS; MiniUPnP UDP #47280900742 PASS; NFQUEUE #47280900712 PASS; select bounds #47280900687 PASS; 802.1x #47280900794 PASS; AI handoff #47280900657 PASS; process inventory #47280900845 PASS. XY-C1 #47280900768 passed host/source gates but Build XY-C1, TRX and artifact upload were SKIPPED, so no L3. NVRAM #47280900694 was still in progress at 21/23 steps when checked.
- No local checkout/shell execution is available; no local test is claimed. This regression will be validated by the exact-head VSFTPD workflow on THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align FTP UNKNOWN policy check and use a real newline in config regression

- Parent: `d80c5a963935bf667c75ef2ac5c318d7935152fa`; fixes the exact-head VSFTPD source-check failure and tightens the newly added test fixture.
- VSFTPD run #47280472214: compile and execute step 3 PASS, including the FTP config publication regression. Source-contract step 4 FAILED at Python line 1139 because the checker required the comment fragment `UNKNOWN is never enough`, while `ftp_daemon_policy.h` accurately documents `An UNKNOWN inventory is never enough:`. The production policy and tri-state predicates are intact; this was a stale wording assertion. Update the checker to match the actual policy comment.
- Also correct the two new C fixture literals from a backslash-backslash-n sequence to the single C newline escape `\n`. This ensures the test writes and then compares a real newline-terminated config line, rather than a literal backslash followed by n.
- Exact parent-SHA outcomes: storage hotplug #47280179189 PASS; process lifecycle inventory #47280472194 PASS; NVRAM transaction boundary #47280472206 PASS; AI handoff docs #47280472268 PASS; 802.1x #47280472195 PASS; MiniUPnP UDP #47280472193 PASS. VSFTPD #47280472214 is the single failure described above.
- This atomic workflow/test/log/handoff correction is THIS COMMIT. Exact-head Actions remain pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Cover FTP config parent-directory fsync failure after rename

- Parent: `1e946367d3bb6b3d8d0e74088a48dda294438596`; adds a host regression case without changing production behavior.
- `ftp_config_file_publish()` syncs the staged file, closes it, atomically renames it over the destination, then syncs the containing directory. If that final directory fsync fails, the new file is already visible and the temporary pathname has been consumed, but the function must still report failure because durability is unknown. The production comment states this contract; the existing test covered file-fsync failures before rename but not this post-rename boundary.
- Added deterministic second-fsync fault injection to `ftp_config_file.c`. The regression requires EIO to propagate, exactly two fsync calls, a cleared stage path, no remaining temp entry, and the complete new destination contents despite the reported durability failure.
- Exact-head Actions for parent `1e946367d3bb6b3d8d0e74088a48dda294438596` were still pending/being polled; do not treat pending results as PASS. This test is picked up by the VSFTPD stability workflow path filter. No local execution is claimed.
- This atomic test/log/handoff commit is THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Repair duplicated FTP source assertion introduced during normalization

- Parent: `8ca3f39c2ffc3804489ce432ddc3d64791d85e45`; checker-only correction.
- Exact-head USB storage run #47279875176 on the parent completed the full preceding storage matrix, then Python rejected `scripts/check_storage_safe_remove.py:999` with `SyntaxError: '(' was never closed`.
- Cause: the previous edit inserted a new normalized-source assignment and a second `require(` without replacing the old opening `require(` block. This commit replaces the entire assertion block as one unit: one normalized source variable and one balanced `require` with the ABSENT and UNKNOWN checks.
- Exact parent-SHA Actions: AI handoff #47279875138 PASS; MiniUPnP NFQUEUE #47279875115 PASS; MiniUPnP UDP #47279875109 PASS; MiniUPnP select #47279875105 PASS; 802.1x #47279875132 PASS. XY-C1 #47279875623 completed host validation but Build XY-C1, TRX and artifact upload were SKIPPED; not L3. Storage failed only because of the checker SyntaxError, not a reported storage production test failure.
- The corrected balanced block plus handoff/log update are THIS COMMIT. Exact-head Actions are pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Normalize FTP policy test calls before source assertions

- Parent: `5189155c6d13f29d425b4cd5d9ada86f2ca2f6d3`; checker-only follow-up, with no production C behavior change.
- Inspection of the just-created checker commit `5189155` found its Python raw regex had double-escaped metacharacters (`\\s` and `\\(`), so it would search for literal backslashes instead of C whitespace. Do not treat that checker patch as validated.
- Replace the unnecessary regexes with a normalized test-source view (`" ".join(ftp_test.split())`) and assert the formatted function-call prefix there. This accepts normal line wrapping while retaining separate ABSENT and UNKNOWN coverage requirements.
- Parent `5189155` exact-head Actions were still being scheduled when this correction was prepared; no result is claimed for them here. The preceding `0bccc01` storage run failed on line 999 because the original literal substring omitted the newline after the opening parenthesis. The policy/unit tests had already passed before that source-contract assertion.
- This atomic checker/log/handoff correction is THIS COMMIT. Exact-head validation remains pending; no local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Make FTP policy regression source checks whitespace-tolerant

- Parent: `0bccc01ac29112a4594595faa2b23a335de24aa6`; checker-only correction, no production source change.
- Exact-head USB storage hotplug #47279460247 passed the earlier duplicate FTP-helper and caller checks, plus the full preceding storage test matrix, then failed at `scripts/check_storage_safe_remove.py:999`.
- The remaining assertion searched for `ftp_start_firewall_reconcile_needed(PROCESS_PRESENCE_ABSENT` as a literal substring. The C regression deliberately formats the call with a newline immediately after the opening parenthesis, so the test cases exist and compile but the source checker failed to recognize them. Replaced the two literal call-site tests with whitespace-aware regular expressions for ABSENT and UNKNOWN.
- Exact parent-SHA Actions: AI handoff #47279460246 PASS; MiniUPnP UDP #47279460295, NFQUEUE #47279460426, select #47279460270, and 802.1x #47279460297 PASS. Storage #47279460247 FAILED only at this false-negative source assertion after earlier matrix stages passed.
- XY-C1 #47279460263 completed successfully, but Build XY-C1, TRX verification and artifact upload were SKIPPED because no firmware production inputs changed. This is not L3 evidence.
- The regex correction and this handoff/log update are THIS COMMIT. Exact-head Actions are pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Remove duplicate stale FTP startup assertions from the storage contract

- Parent: `24939096750ee8d584a76b9512122b5056bfad81`; source-contract-only correction, with no production C behavior change.
- Exact-head USB storage run #47278845221 on the parent passed the earlier FTP helper assertion added in the previous commit, then failed at duplicate legacy assertion `scripts/check_storage_safe_remove.py:938`. That second block still parsed `run_ftp()` as the inline implementation and expected the pre-refactor two-argument firewall policy.
- The same duplicated contract also expected `start_stor_apps()` to call `run_ftp()` directly. Update every remaining duplicate assertion to inspect `run_ftp_with_start_state(int *started)`, verify UNKNOWN rejection precedes `/sbin/vsftpd`, check wrapper delegation, and validate the three-argument start/firewall decision including the confirmed-launch flag.
- Exact parent-SHA CI: AI handoff #47278845261 PASS; MiniUPnP UDP #47278845231, NFQUEUE #47278845313, select #47278845310, and 802.1x #47278845382 PASS. XY-C1 #47278845247 completed host validation, but production-input detection skipped Build XY-C1, TRX verification and artifact upload because this parent changed only checker/docs; it is not L3 evidence. Storage #47278845221 FAILED only at the stale duplicated assertion.
- The corrected checker and handoff/log update are THIS COMMIT. Exact-head storage Actions remain pending; no local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bind storage FTP startup contract to the internal tri-state helper

- Parent: `64f042ab93796f17a859c9386fe85c9741d78a8a`; this is a checker-only correction, with no production C behavior change.
- Exact-head USB storage hotplug run #47277903374 failed at `scripts/check_storage_safe_remove.py:869`. The policy/unit tests and preceding storage caller-graph checks passed; the final checker still extracted the public `run_ftp()` wrapper and expected the old inline tri-state implementation.
- Production startup now lives in `run_ftp_with_start_state()`: it returns for a confirmed RUNNING daemon, refuses every state other than confirmed ABSENT before launching, and reports whether this call started the daemon. The public wrapper delegates to that helper.
- Fix: bind the source contract to the internal helper, assert the UNKNOWN gate occurs before `eval("/sbin/vsftpd")`, and assert the public wrapper delegates. The existing GNU89 policy regression covers the transition and UNKNOWN cases.
- Exact parent-SHA Actions: MiniUPnP UDP #47277903510, workflow-size guard #47277903449, 802.1x #47277903560, MiniUPnP NFQUEUE #47277903455, AI handoff #47277903509, and MiniUPnP select #47277903407 PASS; USB storage #47277903374 FAILED only at the stale checker assertion above.
- The corrected checker and canonical checkpoint updates are committed together as THIS COMMIT. Exact-head Actions for this commit are pending; no local shell/test execution is claimed. XY-C1 L3 and router L4 are not claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Update storage-hotplug FTP startup contract

- Parent: `04c5e32ce939b00b3c27e1d6fa7e2532f2ded1e2`.
- Exact-head storage hotplug run #47277408360 failed at source-contract Python line 637. Its C tests and preceding hotplug tests passed; the failing assertion still expected `start_stor_apps()` to call the public `run_ftp()` wrapper directly.
- The FTP startup fix intentionally calls `run_ftp_with_start_state()` inside the storage-start path so the firewall policy knows whether a daemon was actually launched. The public wrapper remains available to unrelated callers.
- Fix: update the storage-hotplug source contract to check the internal start-state helper, before/after procfs samples, and launch-state argument passed into the tri-state firewall gate. No production behavior changes in this checker-only commit.
- Re-run storage hotplug and vsftpd workflows on the new exact SHA.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Complete FTP source-contract migration

- Parent: `4ffc3634e8b88053349f3e44a0f23837488e4058`.
- Exact-head vsftpd workflow #47277714579 still failed at the same inline Python assertion line 1068. The prior correction removed the obsolete startup-presence assertion but exposed an adjacent pre-existing stop-policy assertion that also referenced a removed `after` parameter. The production stop policy takes `final_presence`.
- Fix: assert the current final-ABSENT contract directly and inspect the storage-stop wrapper's final-presence delegation. This is a source-contract-only correction; C test compilation and execution had already passed on the prior attempt.
- Re-run the vsftpd workflow on this exact SHA.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Repair FTP startup source-contract assertions

- Parent: `d0e938e5aaad8291461ae84af23a8e4f49b7628a`; follow-up to the FTP firewall reconciliation change.
- Exact-head vsftpd workflow #47277408525: the C regression executable compiled and passed, but the source-contract step failed at Python assertion line 1068. The checker still expected the removed `storage_service_process_presence_changed(before, after)` implementation and compared multi-line policy-test calls as raw single-line strings.
- Fix: bind assertions to the new `ftp_start_firewall_reconcile_needed()` helper semantics and normalize test source whitespace before matching three-argument cases. No production C behavior changed in this checker-only follow-up.
- Re-run the vsftpd workflow on this exact commit SHA before treating the FTP task as validated.
- Beijing date: 2026-12-04 (UTC+8).

