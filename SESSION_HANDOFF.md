# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York; Actions timestamps are UTC on 2026-12-10)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Source baseline immediately before this documentation checkpoint: `6c31ba556aeceb6fb3a5cecb3366b5430958663b`. Frozen archival branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Startup recovery was performed once. Do not repeat broad audits or re-check completed tasks without new evidence.
- Preserve atomic writes: complete Git tree, one commit, non-forced `main` update with `expected_sha`; never force-push.

## Active task — Restore WAN PHY after full WAN VLAN/PVID reconciliation

- Source commit b6beac0c4ae929f5475abc3313b55fee4e6d0259 corrects a full WAN restart defect: switch_config_vlan(0) quiesced the external WAN PHY, but full_restart_wan() previously never restored it before start_wan(). The PHY is now restored only after VLAN and optional GMAC2 software-bridge setup fully succeeds; restore failure blocks WAN startup.
- Follow-up 6c31ba556aeceb6fb3a5cecb3366b5430958663b defers the non-GMAC2 restart_switch_config_vlan() restore until after the WAN-PVID sample. If PVID changed or cannot be sampled, the function delegates to full_restart_wan() and returns without restoring locally; that full restart owns the restore after complete WAN reconciliation. If PVID is unchanged, the local path restores immediately after validation.
- Existing bridge_init_policy.c test test_runtime_vlan_restore_reenables_wan_only_after_success covers the shared restore helper. WAN route workflow asserts ordering in both full_restart_wan() and restart_switch_config_vlan().
- Exact b6be Actions PASS: WAN route #48454421924, WAN interface teardown #48454422014, WAN IPv4 connectivity #48454421830, WAN gateway ARP #48454421782, wireless #48454421868, AP/router #48454422067, HTTPD #48454422106, firewall #48454422011, detect_internet/detect_link lifecycle #48454421792/#48454421848, process lifecycle inventory #48454421942/#48454422148. XY-C1 #48454421842 and NVRAM #48454421747 were in progress at last poll.
- Exact 6c31 Actions PASS: workflow-size #48454858362, wireless #48454858325, firewall #48454858214. WAN route #48454858313, XY-C1 #48454858352 and NVRAM #48454858373 were pending/in progress at last poll; Switch CLI #48454858232 had passed its PVID verification step but did not yet have a confirmed run-level conclusion.
- AI handoff documentation #48454422700 (b6be) and #48454858273 (6c31) both failed solely because this file lacked the exact required heading "## Active task". This update repairs the heading; rerun exact-SHA documentation CI before treating it as green.
- Source baseline immediately before this documentation checkpoint: 6c31ba556aeceb6fb3a5cecb3366b5430958663b. Prior DBDC APCLI-WISP failure fixes are complete on fb18531121ebc514e3f41a56e81078bbe334136d / d0216cd2af66f5f0e2da017613b7b8d2ba04a5d2, with checker fix 658be664500909e696107be705975870aa0ff6d8 and exact Wireless regression #48453730124 PASS.
- Physical-router L4 remains NOT VERIFIED. No L3 artifact is claimed for the current WAN source changes.

## Next first task — Verify full-restart monitor recovery semantics

- Trace stop_wan() success, full_restart_wan() failure exits, detect_internet's pause/resume contract, and every full-restart caller. Current behavior: stop_wan() pauses detect_internet; start_wan() resumes it; early full-restart failures between those calls leave the monitor paused.
- Decide whether each failure class should intentionally remain fail-closed or should resume monitoring/recovery. Separate pre-reset failures from partial WAN NVRAM staging and switch/VLAN/bridge failures. Never resume a monitor in a way that can trigger unsafe WAN setup against incomplete protocol or topology state.
- Add policy/source tests only after the intended behavior is established. Keep exact-SHA Actions and target firmware validation separate from physical-router L4.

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

- Product source SHA `20926c9aafc79437132d727b2085e8251aee8f11`: exact Actions LPRng lock/errno #48434791057 PASS, process inventory #48434791175 PASS, HTTPD #48434791099 PASS, NVRAM #48434791025 PASS, and corrected LPRng SIGCHLD #48434967629 PASS. The initial SIGCHLD run #48434791034 failed only in its Python source checker after the C regressions passed; checker-only correction `06becb8` was verified by the passing exact rerun.
- Exact-source XY-C1 #48434791046 for `20926c9`: Build XY-C1 PASS, Verify TRX output PASS, upload-artifact PASS. Artifact id `16350215915`, name `XY-C1-firmware-20926c9aafc79437132d727b2085e8251aee8f11`, SHA-256 `6eb53a90cf630ade155b488bf616fa689e9d1b71ab20bddf3625ed57215e37a6`. L3 VERIFIED for this product-source SHA.
- Physical-router L4 and printer hardware behavior remain NOT VERIFIED.
- Separate historical RADIUS evidence below remains tied to its own source/checker SHAs; do not conflate it with the current LPRng product-source result.

- WAN PHY/PVID restoration: production source commits `b6beac0c4ae929f5475abc3313b55fee4e6d0259` and `6c31ba556aeceb6fb3a5cecb3366b5430958663b`. Exact WAN route #48454421924 PASS; WAN interface teardown #48454422014 PASS; on 6c31, workflow-size #48454858362 PASS, wireless #48454858325 PASS, firewall #48454858214 PASS. XY-C1 #48454858352 was still in progress and no L3 result is claimed.
## Exact first action for the next GPT

1. Fetch live main once; do not repeat startup recovery or the completed DBDC APCLI rollback work.
2. Poll exact 6c31ba556aeceb6fb3a5cecb3366b5430958663b Actions: WAN route #48454858313, XY-C1 #48454858352, NVRAM audit #48454858373 and Switch CLI PVID regression #48454858232. The latter had passed its PVID-focused step but had no confirmed run-level conclusion at the last poll.
3. Verify the AI handoff documentation contract after this checkpoint; prior failures #48454422700 and #48454858273 were caused by the missing exact "## Active task" heading now restored here.
4. Continue the monitor pause/recovery review for full_restart_wan() failures. Keep unknown/partial configuration and incomplete switch topology fail-closed until safe recovery semantics are proven.
5. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; physical-router L4 remains NOT VERIFIED.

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
