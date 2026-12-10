# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-10 UTC (2026-12-09 America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Live `main` parent for the current RTL8367C ioctl status-loss fix: `788babc08a205854c5e299e0d944f85ea45de074`. All product changes stay on `main`; frozen archival branch `backup/pre-plugin-overhaul-2026-11-14` is `72f4f157a084f8184b9597ca5bf334b8080e5807` and must remain untouched.
- Startup recovery was performed once in this session. Do not repeat broad audits or completed source reviews.
- Commit protocol: one full Git tree and one commit per logical slice, followed by a non-forced `main` ref update with `expected_sha`; never force-push.

## Active task — Preserve RTL8367C SMI/rate errors through switch ioctl

- Confirmed defect on the parent source: `sw_ioctl()` discarded the return status from `rtk_hal_set_ingress_rate()`, `rtk_hal_set_egress_rate()`, `rtk_hal_read_reg()` and `rtk_hal_write_reg()`. A failed SDK operation therefore looked successful to userspace. The raw SMI wrappers were `void` and only logged the error.
- The source fix makes both raw register handlers return the exact `smi_read()`/`smi_write()` status, validates null request pointers, and publishes a read value only after SMI success. Rate setters now reject null requests, and all four `sw_ioctl()` cases assign the handler result to `ret`.
- `scripts/check_rtl8367c_vlan_apply.py` now asserts each handler's checked call and return contract, exported prototypes, and the four dispatcher assignments. Existing RTL8367C workflow `.github/workflows/rtl8367c-vlan-apply-status.yml` already watches these source/header/checker paths and runs the GNU89/Werror ASan/UBSan policy suite plus production-source contract.
- The source/test/docs are committed atomically on `main`. Poll exact-head Actions for the resulting commit; this checkpoint must not claim a kernel object build, firmware/TRX artifact or physical-router verification unless exact-source runs prove them.
- The earlier WAN PHY re-quiesce task remains implemented: apply/partial-restore failures trigger a best-effort WAN power-off retry while preserving the primary error; WAN startup remains blocked on incomplete topology. The monitor intentionally stays paused if full restart aborts before the WAN-start preflight gate.
- Next independent network queue after exact-head validation: P1 review of `trunk/user/rc/src/net_wifi.c` restart/reload and rollback state consistency. Do not repeat the completed WAN-PHY/PVID/monitor review.

## Prior source milestones

This session completed four source-level hardening slices and their test/CI follow-ups:

1. **rp-l2tp signal dispatch race** — commit `25d614b0b8dfa7369e9e58683a5699fc305830a4`. `DoPipe()` now blocks each corresponding signal across flag read/clear, so a same-signal event cannot be erased between the operations; restore failures requeue and wake the pipe; signal-index bounds are strict. Exact focused regression #48412595308 PASS.
2. **BusyBox inetd managed-mask failures** — commit `586099a39fbee26e3bfb8c42f45ffda57baadf39`; the mask builder/restore helper now checks every signal-set and `sigprocmask` operation and fails closed. The first focused attempt exposed a missing `<string.h>` include in the test; follow-up `863c466dbf975de3e337d2c4a9a74d782f2c4a3d` fixed it. Exact focused workflow #48413406743 PASS.
3. **PPPD signal-mask and debug-toggle safety** — source commit `7832215036867a94e346f3ced702c2c10d4bd81e`; follow-up `4c8fd5e5332977526ef3452496108cd80666ba3e` consumes/applies the SIGUSR1 debug-toggle while managed signals remain blocked; `6b295f1cff603a5b57d6dfdf2c5b3146a6b705e2` and `9280cd09e4d0d2bcfc21fbe09c320700decf3367` repair the legacy PID-file source checker. An earlier checker run failed due an undeclared regex helper; the final checker no longer relies on it. Exact PPPD regression #48414971778 PASS on `9280cd0...`, including the signal-mask compile/run and production source check.
4. **UDPXY select/pselect signal masks** — commit `67c5d9d83277ab41faf430a01388564605ef7872`. Both server-loop variants now validate `sigemptyset`/`sigaddset`, check mask transitions, save whether an original mask was captured, and use a cleanup path that restores only a valid saved mask. The select variant no longer ignores unblock/reblock errors. Added injected GNU89/Werror ASan/UBSan tests and a production source checker. Exact workflow #48416084378 PASS; select descriptor regression #48416084340 PASS.

The development work above is host-side source/test validation. Do not claim a target firmware/TRX artifact or physical-router validation unless a later exact-SHA workflow and device run prove it.

## Superseded immediate next task

- The earlier UDPXY signal-set review is complete: its exact focused workflow #48416084378 and select-descriptor regression #48416084340 passed on the UDPXY source checkpoint.
- Do not repeat the completed rp-l2tp, inetd, PPPD or UDPXY server-loop signal-mask work.

## Completed source changes

### BusyBox start-stop-daemon `-x` executable identity

- `pid_is_exec()` double-reads `/proc/PID/exe` for both initial matches and nonmatches. A changed sample returns UNKNOWN/EAGAIN; stable positives match, while stable nonmatches continue to cmdline fallback. This closes the execve window in which a process could change from an initially nonmatching executable into the requested daemon without changing PID/start_time.
- Source SHA `5ba487ba23891aaac008693bee838cc0cc57b9ad`; exact dedicated workflow #48404835453 passed on the follow-up workflow SHA `ba2f0ca9c254ccd32c159ccca7c555dfb49c7e0d`. Process lifecycle checker and scanner integration passed on `d3ea089383bbce92257b09ac184072d6a2f19723` (#48405245829).
- The earlier exact parent process-lifecycle run #48404398752 failed only in the stale source checker after compiled C policy tests passed; checker correction is in `d3ea089383bbce92257b09ac184072d6a2f19723`, whose process-lifecycle run passed.

### iproute2 daemon child reaping

- The shared `iproute2_reap_children()` policy is now used by `ifstat`, `nstat` and `rtacct`. It retries interrupted nonblocking waitpid calls, reconciles child accounting on ECHILD, preserves the count for other errors and never blocks the event loop.
- Exact SHA `112799654fd89ede2ea1e01160de3768bb2ab357`: dedicated workflow #48394903683 PASS (7/7), including compile, runtime tests and integration checker.

### BusyBox archive transformer and timeout waits

- `archival/libarchive/open_transformer.c` uses an exact-child wait policy that retries EINTR, drains ready children and does not inspect stale status after a nonblocking zero result. Exact SHA `0454d6117abd665bc83566f122c81009d1ed4a80`, workflow #48393888102 PASS (7/7).
- `miscutils/timeout.c` waits for its exact monitor child, retries EINTR, validates the return PID and fails closed on wait errors. Exact SHA `fea0ce77dac7d1af0bb6be56328906da94239029`, workflow #48394447425 PASS (7/7).

### BusyBox inetd managed signal deferral

- `SIGCHLD` handler now only records a `sig_atomic_t` event. Reaping, service table/fd-set updates and logging occur in the main event loop. Child waits retry EINTR, drain ready children, stop on zero/ECHILD and report unexpected errors.
- Follow-up also defers SIGHUP reload, SIGALRM network retry and SIGTERM/SIGINT cleanup; all managed pending flags are taken under a mask that blocks the five signals.
- Source commits: `bbbe4fc5dadde5252250873a90d1fb4dd8124345` and `see current main history`. Exact-head focused workflow results: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success; no exact-head push run returned at checkpoint.

### PoPToP child wait/reap EINTR handling

- `pptpmanager.c` reaper retries interrupted nonblocking waits and continues draining; unexpected errors are logged. `pptpctrl.c` waits for the exact PPP child and reports unexpected errors.
- Added injected wait policy tests and extended the existing GNU89 Werror ASan/UBSan runner, source checker and focused workflow.
- Source `79172f21959d722d41a609500cb67c1fbbc258e0`; checker corrections `6be45a5489b3ae72017fef7184eae85ded9ef908` and `2c09c30d50d61ec72a63aba128a548da94e17964`. Exact runs: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success; XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.

### BusyBox inetd deferred signal handling

- SIGCHLD handler only records a `sig_atomic_t` flag; normal event-loop code reaps children, updates the wait-service fd state and logs. The wait loop retries EINTR and drains ready children.
- Follow-up defers SIGHUP reload, SIGALRM network setup retry and SIGTERM/SIGINT cleanup. All handled signals are blocked during pending-flag take/clear.
- Commits: `bbbe4fc5dadde5252250873a90d1fb4dd8124345`, `see current main`; the first checker-slice issue was corrected in `c1abf76ba7768509791858aad7bbfbfe0198eaf0`. Exact runs: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success; no exact-SHA push run returned; HTTPD Authentication and Security Regression #48399147359: success; BusyBox inetd deferred SIGCHLD regression #48399147403: failure.

### PoPToP manager/control child waits

- Manager child reaper retries interrupted nonblocking waitpid; control child waits for exact PPP child PID and reports unexpected errors. Added injected tests and exact-source checker/workflow.
- Source `79172f21959d722d41a609500cb67c1fbbc258e0`; exact run: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success. Checker corrections `6be45a5489b3ae72017fef7184eae85ded9ef908`, `2c09c30d50d61ec72a63aba128a548da94e17964`; run: XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.

### 802.1x / RADIUS

- RADIUS station/BSS correlation, MPPE-key partial-allocation cleanup, bounded receive-key installation, WPA 32-byte pair validation, station session-timeout cancellation before freeing station state, and deauthentication-buffer cleanup on ioctl failure are on main.
- `ieee802_1x_get_keys()` copies the full accepted 1..64-byte receive key into the 64-byte driver buffer. Short dynamic-WEP keys (including 5- and 13-byte keys) remain accepted; WPA send/receive halves require non-null pointers and exactly 32 bytes each.
- `decrypt_ms_key()` / `Radius_msg_get_ms_keys()` validate the request authenticator, shared-secret pointer/length, RFC 2548 salt/ciphertext framing, plaintext key length/padding and Microsoft VSA array entries.

### BusyBox bootchartd

- Logger startup retries `waitpid()` only on `EINTR`, validates the exact logger PID and its deliberate `SIGSTOP` after signal-handler installation before sending `SIGCONT`.
- `dump_procs()` handles `opendir("/proc")` failure safely: expected `ENOENT`/`ENOTDIR` yields an empty sample instead of `readdir(NULL)`; unexpected errors are reported.
- `bootchartd start PROG` retries its command-child wait on `EINTR`, validates the returned PID, attempts logger stop and returns failure when wait or logger-stop fails. It intentionally does not change child exit-status propagation.
- `finalize()` checks tar status and preserves raw samples when archive creation fails; cleanup runs only after archive success. The logger child returns the finalizer status. The separate start-command parent does not wait for archive completion.
- The bootchartd GNU89 Werror ASan/UBSan policy binary and production source-contract checker passed on exact main head `ed197b3f09e170ceff1db8388e3cc9a804a17ada`.

### wpa_supplicant os_exec wait correctness

- Both `os_unix.c` and `os_internal.c` previously called `waitpid(pid, &pid_status, 0)` once and ignored its result when `wait_completion` was true. POSIX permits `EINTR`; in that case this API incorrectly returned success before the requested child completed/reaped.
- This slice adds a shared exact-child wait policy: retry `EINTR`, require the returned PID to match, preserve terminal errors, reject zero/unexpected results and propagate wait failure as `-1`. The asynchronous path is untouched; child exit status is not exposed because the documented API promises only completion waiting and `0/-1` operation status.
- The existing wpa_supplicant daemon PID-file GNU89 Werror ASan/UBSan executable also tests injected repeated EINTR, terminal errors, wrong/zero PID results, invalid arguments and a real fork/waitpid child. Its production checker covers both OS backends. Dedicated wpa workflow #48383293282 and AI handoff workflow #48383293091 passed on exact SHA `c11f907a505b50c7d8eb87f86aa093ceb09410c7`.

## Verification boundary

- The current source slice fixes ignored RTL8367C raw-register and ingress/egress-rate SDK statuses. The dedicated RTL8367C workflow is triggered by the touched files; exact-head host regression/source-contract and XY-C1 firmware verification must be checked after the commit.
- At the preceding parent `f26411a5efacde8b5366a9392a13ff1fa14ff081`, HTTPD PASS (#48465940876); PID 1 mdev hotplug security FAIL (#48465940935); AliyunDrive WebDAV lifecycle FAIL (#48465940922); process inventory/lifecycle FAIL (#48465940923); USB hotplug was in progress (#48465940962). The succeeding `788babc08a205854c5e299e0d944f85ea45de074` Actions report mdev hotplug and process inventory failures again, while RTL8367C #48466160260, HTTPD #48466160066 and process-lifecycle inventory #48466160044 succeeded. Diagnose exact failed job steps before attributing them to production code.
- The immediately prior `96734ef7f53f9641a223cc9f64e4cf7cf6ef0612` exact push checks WAN route #48465740753 and HTTPD #48465740986 both completed SUCCESS.
- Exact WAN PHY functional source `00f9e7ec4663a9e369e2fc3b693905eb4e242f2f` had host/contract checks PASS; the historical XY-C1 run #48457389260 must only be called L3 if Build, TRX verification and artifact upload are all successful on that exact SHA.
- Physical-router L4 remains NOT VERIFIED. Do not infer live hardware correctness from source contracts or host CI.

## Exact first action for the next GPT

1. Fetch live `main` once and poll the exact commit's `rtl8367c-vlan-apply-status` and XY-C1 runs; inspect steps/logs and classify L1 host regression separately from L3 firmware Build/TRX/artifact completion.
2. Diagnose the mdev hotplug and other still-failing exact-head workflow runs using their precise failed-step logs; fix only proven source/checker regressions and continue independent tasks.
3. Continue the roadmap P1 audit in `trunk/user/rc/src/net_wifi.c`: restart/reload and rollback paths, preserving radio state, guest isolation and APCLI-WISP WAN reconciliation. Avoid repeating the already-completed DBDC rollback and guest-isolation cases unless a new caller-backed defect is found.
4. Keep backup `72f4f157a084f8184b9597ca5bf334b8080e5807` frozen. Physical-router L4 is NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, compare live main, active source/test baseline, exact-head Actions, validation boundary, blockers and the first next task with this file. If accurate, leave it untouched and create no no-op commit. Never claim tests, target builds, artifacts or hardware checks that were not actually performed.

# Cross-session execution mandate

- Continue the same engineering task across GPT conversations using GitHub as durable project state; recover once, then execute instead of repeating completed audits.
- Keep one logical slice in one atomic main commit: create all blobs, one complete tree and one commit, then update main non-forced with the expected parent SHA.
- Before context exhaustion, finish the safe current slice or leave an exact checkpoint with the next source-level action, main SHA, tests, exact-head Actions and remaining validation boundary.
- Do not ask the user what to do next; continue the current engineering objective and move to the next independent task when a relevant check is pending.

## Working constraints

- Only `main` is authorized for development, commits and Actions validation. No development branches or PR-based validation.
- For a multi-file logical slice, create every blob, one complete tree, one commit and one non-forced main update with `expected_sha` set to the parent. Re-fetch main before each write; if it moved, inspect and rebuild against the new head. Never force-push.
- A relevant failed exact-head push check must be triaged. A pending check does not block independent work; record its exact run/SHA and continue.
- Preserve GNU89/toolchain, ABI, protocol, security and configuration compatibility. Host ASan/UBSan does not establish target or hardware behavior.
- Update `dev_log.md`, `SESSION_HANDOFF.md` and `REFACTOR_ROADMAP.md` only for material facts that belong in each record. Preserve historical archives.

## 2026-12-09 autonomous maintenance handoff

### Verified repository state at handoff snapshot
- main parent before this handoff-note commit: `ff998b8bbceab7a118d1bc19176b69c919fe542f`
- Latest commit message: `fix(rtl8367c): report LUT enumeration failures`
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` was not modified during this session. Initial startup restoration checked main and the backup once; no second startup audit was performed.
- All source batches in this session used complete Git trees, one commit per logical task, and non-force `main` updates with `expected_sha`. No force push was used.

### Source fixes completed in this session
- `d4f04719ce73659d1d0bb604cc9b08d6ebfb86cc` — RTL8367C multi-PHY enable rollback: a failed per-PHY MDIO write triggers a whole-switch power-off retry; the original error is preserved and SGMII/RGMII callers now propagate failures.
- `32435b2a938c59f45c57d2e58514a11a098291ff` — switch initialization propagates core init, VLAN and all PVID programming failures; initialization is marked ready only after all hardware setup succeeds.
- `058d6315f5fd1bd02d09d89c16b058c8669ba6b7` — VLAN clear/PVID/member publication status is propagated from hardware callbacks through the switch ioctl.
- `2e0d680e13e9cd48a590027c9a7ef864cf067818` — GNU89 test initializer and source-contract checker fixes for the VLAN and PHY power regressions.
- `18c8e42fd21999ee9ddd4af8e5226fb0437f1887` — VLAN-mode reads/writes, VLAN tag updates and VLAN reset now fail fast and propagate SDK errors.
- `05623f521e1cbdf2d2f6bd74d70ab2601b494a51` — corrected VLAN tag and ioctl source-contract matching.
- `ba9ab9fe1f1352d8c50e8e511994d6cda0e76115` — VLAN dump stops before reading an uninitialized config after a failed hardware read.
- `7ccbb448da47a8c9052bf879f587bce2877af986` — PHY status read errors are returned instead of printing uninitialized link/speed/duplex values.
- `cf049db963b997604e722e07a57c7ffcc0ceb228` — corrected the VLAN/PHY ioctl regex guards in the regression checker.
- `17e713ae2f1b796ae9d843ceb2daac59a46d1192` — L2 table clear/add/delete and port-mirror ioctl operations return their SDK status.
- `d49347e87168a4c204d4032d170afe4956c6a936` — PHY register read/write and PHY test-mode ioctls propagate MDIO/API errors.
- `91f93ce1a598537d2b80b9a65da6b55cb29465c0` — QoS priority-map and queue-weight writes validate queue indexes and stop before using uninitialized getter output.
- `7b372ab2b4f584eff38ccf945eade0b2cb0fc102` — remaining RTL8367C QoS handlers return/check SDK statuses; ioctl dispatch now preserves these errors.
- `4524fbd47efdaee5aae0044406cd1f149ee51988` — IGMP snooping configuration and trunk setup use ordered fail-fast operations; added GNU89 regression tests for step ordering and exact first-error preservation.
- `801884d280fdc5452d79cfb85830b529f77a11ba` — per-port and summary MIB dumps stop on failed reads and do not clear counters after a partial dump.
- `d076ff799b15eed2b50b754c81781e8902f3415e` — corrected MIB C-string escapes and regex guards.
- `ff998b8bbceab7a118d1bc19176b69c919fe542f` — LUT enumeration treats only `RT_ERR_L2_ENTRY_NOTFOUND` as normal end-of-table and reports other read errors.
- A rate-limit/SMI register status-propagation patch was attempted after the LUT fix, but it is not present in the checked parent tree; do not assume it landed. Reassess before retrying.

### CI snapshot (exact commit SHA queries)
- `4524fbd47efdaee5aae0044406cd1f149ee51988`: XY-C1 Firmware Validation: in_progress (#48462122667); RTL8367C VLAN apply status regression: completed/success (#48462122961); RTL8367C PHY power failure recovery: completed/success (#48462122835); GitHub Actions Workflow File Size Guard: completed/success (#48462122960); AI handoff documentation contract: completed/success (#48462122858); RAETH TRGMII calibration timeout regression: completed/success (#48462122856); HTTPD Authentication and Security Regression: completed/success (#48462122983); NVRAM transaction boundary audit: completed/cancelled (#48462122731); Switch CLI ioctl failure-status regression: completed/success (#48462122789)
- `801884d280fdc5452d79cfb85830b529f77a11ba`: HTTPD Authentication and Security Regression: completed/cancelled (#48462292585); Switch CLI ioctl failure-status regression: completed/success (#48462292963); RAETH TRGMII calibration timeout regression: completed/success (#48462292384); NVRAM transaction boundary audit: completed/cancelled (#48462292369); RTL8367C VLAN apply status regression: completed/failure (#48462292301); RTL8367C PHY power failure recovery: completed/success (#48462292310); XY-C1 Firmware Validation: completed/failure (#48462292129)
- `d076ff799b15eed2b50b754c81781e8902f3415e`: HTTPD Authentication and Security Regression: completed/success (#48462382230); RTL8367C VLAN apply status regression: completed/failure (#48462382268); RTL8367C PHY power failure recovery: completed/success (#48462382316); NVRAM transaction boundary audit: completed/cancelled (#48462382186)
- `ff998b8bbceab7a118d1bc19176b69c919fe542f`: RTL8367C VLAN apply status regression: completed/failure (#48462507603); RAETH TRGMII calibration timeout regression: completed/success (#48462507019); XY-C1 Firmware Validation: in_progress (#48462507509); RTL8367C PHY power failure recovery: completed/success (#48462507061); HTTPD Authentication and Security Regression: completed/success (#48462507104); Switch CLI ioctl failure-status regression: completed/success (#48462507163); NVRAM transaction boundary audit: completed/success (#48462507183)
- The regression workflows compile C policy tests as GNU89 with `-Wall -Wextra -Werror` and ASan/UBSan, then run source-contract checks. Do not interpret those as a complete firmware/kernel build.
- During development, some exact-SHA runs failed on test fixture initializers or over-escaped Python regexes. Those checker/fixture defects were subsequently corrected in later commits above; retain the historical failures in mind when reviewing individual run records.
- The earlier experiment `db74a59e2f005973d2c017acf46374157ffa200a` changed monitor-resume behavior contrary to the handoff's fail-closed rule. It was immediately reverted by `8d945c8e792894db6e5926bca3e6cb6052196c69`; no such behavior change remains.

### Exact first task for the next session
1. Fetch current `main` and exact-SHA Actions for the parent commit above and the handoff-note commit immediately after it. Resolve any FAIL before expanding the driver audit; PENDING runs do not block independent review.
2. Continue auditing `rtk_hal.c` and `sw_ioctl()` for SDK calls whose status is ignored or whose output is read before a successful getter. Check the current tree first: another session may have landed the rate/SMI patch or other concurrent work.
3. Keep the frozen backup unchanged. Do not revisit the already completed WAN monitor, DBDC APCLI rollback, PVID-order, or switch-initialization audits unless a new regression demonstrates a defect.

### Validation limits
- No physical-router validation was performed in this session.
- No full target firmware/kernel cross-build was established by these source-regression workflows.
- The userland `/dev/rtl8367` control backend was not conclusively found/mapped during the bounded search; avoid claiming these kernel-side ioctl fixes cover an unverified alternate backend.

### Recent main history snapshot
- ff998b8bbceab7a118d1bc19176b69c919fe542f fix(rtl8367c): report LUT enumeration failures
- d076ff799b15eed2b50b754c81781e8902f3415e test(rtl8367c): correct MIB guard escapes
- 801884d280fdc5452d79cfb85830b529f77a11ba fix(rtl8367c): propagate MIB counter read failures
- 4524fbd47efdaee5aae0044406cd1f149ee51988 fix(rtl8367c): propagate IGMP and trunk failures
- 7b372ab2b4f584eff38ccf945eade0b2cb0fc102 fix(rtl8367c): propagate QoS ioctl failures
- 91f93ce1a598537d2b80b9a65da6b55cb29465c0 fix(rtl8367c): guard QoS queue updates
- d49347e87168a4c204d4032d170afe4956c6a936 fix(rtl8367c): propagate PHY register ioctl failures
- 17e713ae2f1b796ae9d843ceb2daac59a46d1192 fix(rtl8367c): propagate L2 and mirror ioctl failures
- cf049db963b997604e722e07a57c7ffcc0ceb228 test(rtl8367c): correct VLAN ioctl regex guards
- 7ccbb448da47a8c9052bf879f587bce2877af986 fix(rtl8367c): propagate PHY status read failures
- ba9ab9fe1f1352d8c50e8e511994d6cda0e76115 fix(rtl8367c): propagate VLAN dump read failures
- 05623f521e1cbdf2d2f6bd74d70ab2601b494a51 test(rtl8367c): align VLAN tag status contract
- 18c8e42fd21999ee9ddd4af8e5226fb0437f1887 fix(rtl8367c): propagate VLAN control ioctl failures
- 2e0d680e13e9cd48a590027c9a7ef864cf067818 test(rtl8367c): fix regression guards for GNU89
- 058d6315f5fd1bd02d09d89c16b058c8669ba6b7 fix(rtl8367c): propagate VLAN apply failures
