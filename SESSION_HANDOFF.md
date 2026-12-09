# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; latest source checkpoint is `2b9e093de424cde2b591ad62951743ce6039c550` (this handoff commit is its child; fetch live main at next startup).
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

Latest source checkpoint before this handoff: `2b9e093de424cde2b591ad62951743ce6039c550`.

BusyBox inetd signal work:
- `SIGCHLD` handler only records a `volatile sig_atomic_t` event; child reaping, service table/fd-set changes and logging run in the normal event loop. Nonblocking waitpid retries EINTR, drains all ready children and stops on zero/ECHILD.
- SIGHUP configuration reload, SIGALRM network retry and SIGTERM/SIGINT cleanup were moved out of signal context as well. The main loop blocks the five managed signals while taking/clearing pending flags, then performs reload/retry/shutdown/reaping in normal context.
- Source commits: `bbbe4fc5dadde5252250873a90d1fb4dd8124345` and the managed-signal follow-up recorded in the immediately preceding history. The first focused workflow result was GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success; XY-C1 Firmware Validation #48397974805: success.
- Checker-only follow-up `2b9e093de424cde2b591ad62951743ce6039c550` makes the SIGCHLD contract extraction stop at the next function declaration (no escape-sensitive newline delimiter). Exact checker workflow: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.
- Latest main commit: `2b9e093de424cde2b591ad62951743ce6039c550` — `test(busybox): delimit inetd SIGCHLD handler explicitly`. Exact-head push checks at checkpoint: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.

PoPToP child waits:
- Manager reaper retries EINTR on nonblocking waitpid; control process waits for the exact PPP child and validates the result.
- Source `79172f21959d722d41a609500cb67c1fbbc258e0`; subsequent checker refinements include `6be45a5489b3ae72017fef7184eae85ded9ef908` and the self-contained checker correction recorded in recent history. Verify exact workflow status on each SHA before reuse.

Other completed source work retained: BusyBox timeout `fea0ce77dac7d1af0bb6be56328906da94239029`; BusyBox archive transformer `0454d6117abd665bc83566f122c81009d1ed4a80`; iproute2 daemon reaper `112799654fd89ede2ea1e01160de3768bb2ab357`; iproute2 cmd_exec `ec52b5d7f65a3750ae3ead3381381d45a1100592`; rp-l2tp signal/reaper commits `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`, `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`, `b3d395130dfaf8cd2f93aec60a1a762634268207`, `dfa56d1405ed54af034cc49e386349a6de2285b1`; PPPD SIGUSR1 deferral `43382f5672735df76156324b3ba1ac583269ce53`. Earlier xl2tpd and 802.1x/RADIUS checker fixes remain on main.

Do not transfer Actions results between SHAs. Any pending check is not PASS. L3 requires exact-SHA XY-C1 firmware cross-build, TRX verification and artifact upload; no physical-router L4 validation is established.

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

- Latest source checkpoint `2b9e093de424cde2b591ad62951743ce6039c550`: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.
- Inetd SIGCHLD base `bbbe4fc5dadde5252250873a90d1fb4dd8124345`: GitHub Actions Workflow File Size Guard #48397975009: success; HTTPD Authentication and Security Regression #48397974649: success; AI handoff documentation contract #48397974995: success; BusyBox inetd deferred SIGCHLD regression #48397975151: success; Process lifecycle inventory - bbbe4fc5dadde5252250873a90d1fb4dd8124345 #48397974975: success; USB storage hotplug stability regression #48397974847: cancelled; NVRAM transaction boundary audit #48397974932: cancelled; Process inventory and lifecycle fail-closed regression #48397974857: success; XY-C1 Firmware Validation #48397974805: success.
- Inetd checker delimiter follow-up `2b9e093de424cde2b591ad62951743ce6039c550`: BusyBox inetd deferred SIGCHLD regression #48399563566: failure; HTTPD Authentication and Security Regression #48399563551: success.
- PoPToP source `79172f21959d722d41a609500cb67c1fbbc258e0`, checker fixes `6be45a5489b3ae72017fef7184eae85ded9ef908` plus self-contained correction: recheck each exact-SHA Actions run before relying on it.
- BusyBox timeout `fea0ce77dac7d1af0bb6be56328906da94239029`: focused workflow #48394447425 PASS (7/7).
- BusyBox archive transformer `0454d6117abd665bc83566f122c81009d1ed4a80`: focused workflow #48393888102 PASS (7/7), lifecycle #48393887756 PASS (147/147), inventory #48393887835 PASS, HTTPD #48393887609 PASS (59/59), workflow guard #48393887824 PASS (5/5), handoff #48393887755 PASS (7/7), USB #48393887624 PASS (63/63). NVRAM #48393887829 was cancelled during final raw ioctl/kernel caller audit; XY-C1 #48393887660 did not reach TRX verification/artifact upload.
- iproute2 daemon child reaper `112799654fd89ede2ea1e01160de3768bb2ab357`: #48394903683 PASS (7/7). iproute2 cmd_exec `ec52b5d7f65a3750ae3ead3381381d45a1100592`: #48389717101 PASS.
- Previous rp-l2tp checks are recorded in prior handoff history; never assume a predecessor SHA's result is inherited.
- NVRAM audit cancellations are not PASS. Inventory #16327213270 was a lexical scan, not AST/interprocedural analysis.
- No L3/L4 claim without successful exact-SHA firmware artifact/TRX and device validation.

## Exact first action for the next GPT

1. Fetch live `main`; confirm it descends from `2b9e093de424cde2b591ad62951743ce6039c550`. Do not modify the frozen backup branch.
2. Recheck the inetd managed-signal and checker correction Actions above, plus PoPToP's exact source/checker runs; fix genuine failures only.
3. Continue with another built-code, caller-backed service/event-loop issue. Do not re-audit inetd managed signals, PoPToP waits, BusyBox transformer/timeout waits, iproute2 waits or rp-l2tp waits already fixed.
4. Keep source/tests/workflow in one atomic tree commit and CAS-update main; refresh this handoff before ending.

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
