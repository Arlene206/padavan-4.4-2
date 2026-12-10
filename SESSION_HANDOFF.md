# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York; Actions timestamps are UTC on 2026-12-10)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Live `main` before this handoff repair: `7eeea1d32980e4a8fb2cafc76ba211ffa13d1898`. The functional source tip remains `00f9e7ec4663a9e369e2fc3b693905eb4e242f2f`; the intervening `7eeea1d` checkpoint changes the WAN policy comment and handoff/log records only. Frozen archival branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Startup recovery was performed once. Do not repeat broad audits or re-check completed tasks without new evidence.
- Preserve atomic writes: complete Git tree, one commit, non-forced `main` update with `expected_sha`; never force-push.

## Active task — Fail-closed WAN PHY recovery after VLAN topology errors

- `b6beac0c4ae929f5475abc3313b55fee4e6d0259` fixed the missing WAN PHY restore after `full_restart_wan()` successfully completes `switch_config_vlan(0)` and optional GMAC2 software-bridge setup. Restore occurs before `start_wan()`; restore error blocks WAN startup.
- `6c31ba556aeceb6fb3a5cecb3366b5430958663b` defers the runtime VLAN restart path's WAN-PHY restore until after its WAN-PVID sample. Changed/unreadable PVID delegates to the full restart, which owns the final restore.
- `436db40015a6f3dcdf84a9ef0b6743a9af7a2bb0` repaired the WAN route and process-lifecycle source contracts to reflect PVID-check → full-restart → local-restore ordering.
- `57487c9e789a4d976882696c940dbb64336dd4ce` makes `full_restart_wan()` retry WAN PHY power-off on failed VLAN apply before returning the original apply error. `5179dbbc6e7b1f384353fc6e536df04670849150` adds the same re-quiesce on failed WAN PHY restore because the MTK driver iterates all selected WAN ports, continues past per-port errors and can partially enable the set before returning an error.
- `rc_bridge_vlan_topology_requiesce_wan()` is covered by `test_runtime_vlan_failure_retries_wan_quiesce()` (GNU89 policy binary) for success no-op, failed-apply power-off retry, retry error and null callback. WAN route and process-lifecycle contracts assert both integration branches and that WAN startup remains blocked.
- Monitor recovery review complete: successful `stop_wan()` pauses `detect_internet`; `start_wan()` resumes only after preflight checks. Keep the monitor paused when full restart aborts before that gate; unconditional resume could trigger a retry without reapplying failed/partial VLAN, bridge or WAN NVRAM state. No monitor-resume code change is warranted.
- Exact 5179 runs: WAN route #48456938417 PASS; process lifecycle #48456938420 PASS; AI handoff #48456938838 PASS; workflow-size #48456938945 PASS; NVRAM boundary #48456938670 PASS; HTTPD #48456938598 PASS; firewall #48456938660 PASS; wireless #48456938658 PASS; WAN teardown #48456938685 PASS. XY-C1 #48456938668 was still in progress at last poll.
- Exact functional source tip 00f9 runs: AI handoff #48457389256 PASS; process inventory #48457389262 PASS; NVRAM boundary #48457389258 PASS; workflow-size #48457389390 PASS. XY-C1 #48457389260 was still building at the last poll; no TRX/artifact/L3 conclusion yet.
- Concurrent commit `00f9e7ec4663a9e369e2fc3b693905eb4e242f2f` also fixes BusyBox start-stop-daemon PID-match errno sequencing: it evaluates `pid_matches_options()` before passing the resulting `errno` to the classifier, avoiding unspecified sibling-argument evaluation order. Its exact AI docs and process-inventory checks passed.
- The immediately preceding `7eeea1d` handoff checkpoint accidentally damaged section boundaries while replacing text; this repair reconstructs the full document from its last intact version at 00f9 and preserves the historical milestones and mandatory checkpoint.
- Physical-router L4 remains NOT VERIFIED.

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

- WAN topology/PVID and PHY fail-closed recovery source chain: `b6beac0c4ae929f5475abc3313b55fee4e6d0259` (restore after full VLAN/bridge setup), `6c31ba556aeceb6fb3a5cecb3366b5430958663b` (PVID validation before restore), `436db40015a6f3dcdf84a9ef0b6743a9af7a2bb0` (checker alignment), `57487c9e789a4d976882696c940dbb64336dd4ce` (re-quiesce after VLAN apply failure), `5179dbbc6e7b1f384353fc6e536df04670849150` (re-quiesce after partial restore error).
- Exact 5179 checks: WAN route #48456938417 PASS; process lifecycle #48456938420 PASS; AI handoff #48456938838 PASS; workflow-size #48456938945 PASS; NVRAM audit #48456938670 PASS; HTTPD #48456938598 PASS; firewall #48456938660 PASS; wireless #48456938658 PASS; WAN teardown #48456938685 PASS. XY-C1 #48456938668 was in progress.
- Exact 00f9 checks: AI handoff #48457389256 PASS; process inventory #48457389262 PASS; NVRAM audit #48457389258 PASS; workflow-size #48457389390 PASS. XY-C1 #48457389260 was in progress at Build XY-C1. Do not claim L3 until TRX verification and artifact upload complete on an exact source-head run.
- WAN helper GNU89 test `test_runtime_vlan_failure_retries_wan_quiesce()` and its source-contract assertions passed in exact process-lifecycle run #48456938420 and WAN route run #48456938417.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and poll exact functional-source XY-C1 run #48457389260. Inspect Build XY-C1, Verify TRX output and artifact upload; record L3 only if all three pass on that exact SHA. The older source-head build #48456938668 was also pending at the last poll.
2. Do not repeat startup recovery, DBDC APCLI rollback work, PVID-order work, or the monitor-pause review. The monitor remaining paused after a failed full restart is an intentional fail-closed boundary.
3. Continue a bounded cross-backend audit of WAN PHY power control, particularly the RTL8367 ioctl implementation behind `/dev/rtl8367`, to verify whether multi-port power operations can partially succeed before returning an error. MTK partial-success semantics are already handled by the re-quiesce retry; do not assume RTL behavior without reading its kernel handler.
4. If a concrete additional defect is found, add a focused GNU89 regression and update exact source contracts. Otherwise move to the next independent network lifecycle issue.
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
