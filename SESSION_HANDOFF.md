# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; latest source checkpoint is `70922c30731832c7f36e14c762fb4b9e9aae4489` (this handoff checkpoint will be its child; fetch the live ref at next startup).
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

Latest source checkpoint before this handoff: `70922c30731832c7f36e14c762fb4b9e9aae4489`.

The latest BusyBox inetd work removes all substantial work from asynchronous signal handlers. First, `SIGCHLD` now only records a `volatile sig_atomic_t` event; the main event loop snapshots it with managed signals blocked, then reaps children in normal process context, updates wait-service state and logs results. The reaper retries `waitpid(-1, ..., WNOHANG)` on EINTR, drains ready children, stops on zero/ECHILD and propagates unexpected errors. The focused policy test and production source contract were added. Source commit: `bbbe4fc5dadde5252250873a90d1fb4dd8124345`; exact-head workflow: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success.

A follow-up moves SIGHUP configuration reload, SIGALRM network retry and SIGTERM/SIGINT cleanup out of their handlers too. All five managed signals are blocked together while their pending flags are atomically taken; the event loop then processes shutdown, reload, retry and reap in ordinary context. The handlers now only store `sig_atomic_t` state. Tests cover independent event flags; the source checker rejects unsafe calls in each handler. Source commit: `not found in recent commit page`; exact-head workflow: no exact-head push run returned at checkpoint.

PoPToP child lifecycle changes:
- `pptpmanager.c::sigchld_responder()` now retries nonblocking child reaping on EINTR and logs unexpected errors.
- `pptpctrl.c` now waits for the exact PPP child, retries EINTR, validates its PID and reports unexpected terminal errors.
- Shared `pptpd_wait_policy.h`, injected regression cases, GNU89 Werror/ASan/UBSan runner and source/workflow contract added.
- Source commit: `79172f21959d722d41a609500cb67c1fbbc258e0`; checker follow-up: `6be45a5489b3ae72017fef7184eae85ded9ef908`; later self-contained checker correction: `2c09c30d50d61ec72a63aba128a548da94e17964`.
- Exact source workflow: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success; exact self-contained checker workflow: XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.

Other source work retained from this session:
- `fea0ce77dac7d1af0bb6be56328906da94239029`: BusyBox timeout exact monitor wait EINTR repair.
- `0454d6117abd665bc83566f122c81009d1ed4a80`: BusyBox archive transformer child wait/reap repair.
- `112799654fd89ede2ea1e01160de3768bb2ab357`: iproute2 ifstat/nstat/rtacct daemon child-count reconciliation on interrupted wait.
- `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 cmd_exec exact-child EINTR wait repair.
- `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50` and `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`: rp-l2tp signal-pipe, flag and child-reaper hardening.
- `43382f5672735df76156324b3ba1ac583269ce53`: PPPD SIGUSR1 debug/log-mask changes deferred to normal main-loop context; keep its separate exact-SHA validation boundary.
- Earlier xl2tpd and 802.1x/RADIUS checker fixes remain on main.

Latest main exact-head checks at checkpoint: NVRAM transaction boundary audit #48398703631: in_progress; XY-C1 Firmware Validation #48398703714: in_progress; USB storage hotplug stability regression #48398704276: in_progress; GitHub Actions Workflow File Size Guard #48398703716: success; BusyBox ntpd bounded signal wakeup regression #48398703813: success; NTP daemon datagram truncation regression #48398703826: success; AI handoff documentation contract #48398704023: success; watchdog signal lifecycle stability regression #48398703573: success; Process lifecycle inventory - 70922c30731832c7f36e14c762fb4b9e9aae4489 #48398703780: success; HTTPD Authentication and Security Regression #48398704003: success. Any workflow not yet completed is pending, not PASS. L3 still requires a real exact-SHA XY-C1 firmware cross-build, TRX verification and uploaded artifact; host-only regression results do not establish L3. No physical-router L4 validation is claimed.

## Completed source changes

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

- Current source checkpoint `70922c30731832c7f36e14c762fb4b9e9aae4489`: exact-head checks returned: NVRAM transaction boundary audit #48398703631: in_progress; XY-C1 Firmware Validation #48398703714: in_progress; USB storage hotplug stability regression #48398704276: in_progress; GitHub Actions Workflow File Size Guard #48398703716: success; BusyBox ntpd bounded signal wakeup regression #48398703813: success; NTP daemon datagram truncation regression #48398703826: success; AI handoff documentation contract #48398704023: success; watchdog signal lifecycle stability regression #48398703573: success; Process lifecycle inventory - 70922c30731832c7f36e14c762fb4b9e9aae4489 #48398703780: success; HTTPD Authentication and Security Regression #48398704003: success. Re-fetch current run jobs before relying on any pending status.
- BusyBox inetd SIGCHLD-only source commit `bbbe4fc5dadde5252250873a90d1fb4dd8124345`: XY-C1 Firmware Validation #48397974805: in_progress; GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success.
- BusyBox inetd managed-signal follow-up `not found in recent commit page`: no exact-head push run returned at checkpoint.
- PoPToP source commit `79172f21959d722d41a609500cb67c1fbbc258e0`: AI handoff documentation contract #48396173025: success; HTTPD Authentication and Security Regression #48396173115: success; PoPToP control signal descriptor regression #48396173219: success; Process lifecycle inventory - 79172f21959d722d41a609500cb67c1fbbc258e0 #48396173060: success; PoPToP PID-file startup stability #48396173050: success; GitHub Actions Workflow File Size Guard #48396173061: success; NVRAM transaction boundary audit #48396173027: success; XY-C1 Firmware Validation #48396173037: success.
- PoPToP checker correction `6be45a5489b3ae72017fef7184eae85ded9ef908` and self-contained follow-up `2c09c30d50d61ec72a63aba128a548da94e17964`: XY-C1 Firmware Validation #48397121473: success; PoPToP control signal descriptor regression #48397121722: success; HTTPD Authentication and Security Regression #48397121818: success.
- BusyBox timeout exact-child wait `fea0ce77dac7d1af0bb6be56328906da94239029`: focused workflow #48394447425 PASS (7/7).
- BusyBox transformer wait `0454d6117abd665bc83566f122c81009d1ed4a80`: focused workflow #48393888102 PASS (7/7); process lifecycle #48393887756 PASS (147/147); inventory #48393887835 PASS (5/5); HTTPD #48393887609 PASS (59/59); workflow guard #48393887824 PASS (5/5); handoff contract #48393887755 PASS (7/7); USB #48393887624 PASS (63/63). NVRAM #48393887829 cancelled during final raw userland ioctl/kernel caller audit; XY-C1 #48393887660 did not reach TRX verification or artifact upload.
- iproute2 daemon reaper `112799654fd89ede2ea1e01160de3768bb2ab357`: focused workflow #48394903683 PASS (7/7).
- iproute2 cmd_exec exact-child wait `ec52b5d7f65a3750ae3ead3381381d45a1100592`: focused workflow #48389717101 PASS.
- rp-l2tp signal/child fixes include `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`, `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`, `b3d395130dfaf8cd2f93aec60a1a762634268207`, `dfa56d1405ed54af034cc49e386349a6de2285b1`; exact runs and host tests are recorded in prior handoff history.
- `NVRAM` audits on prior heads were cancelled specifically at final raw ioctl/kernel caller review; cancellation is not PASS. No final claim of NVRAM-wide correctness.
- Process inventory artifact #16327213270 on d772 is a lexical tracked-tree scan (10,716 tracked blobs; 7,849 candidate files; 7,461 text files scanned), not an AST or interprocedural call graph. Do not treat it as complete semantic coverage.
- No physical router L4 validation is established. L3 requires exact-SHA firmware cross-build, TRX verification and artifact upload.

## Exact first action for the next GPT

1. Fetch live `main`; confirm it descends from `70922c30731832c7f36e14c762fb4b9e9aae4489`. Do not touch the frozen `backup/pre-plugin-overhaul-2026-11-14` branch.
2. Recheck exact-SHA Actions for the current inetd managed-signal commit and PoPToP checker follow-up; triage any actual FAIL. Continue independent source work while checks are pending.
3. Continue from another built, caller-backed defect in long-running network daemons or signal/event-loop handling. The BusyBox inetd managed-signal handlers, PoPToP child reaping, BusyBox timeout/transformer waits, iproute2 waits and rp-l2tp waits have already been addressed; avoid repeating those audits.
4. Keep each fix, regression test and focused workflow in one atomic commit. Recheck exact SHA status and update this handoff before ending.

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
