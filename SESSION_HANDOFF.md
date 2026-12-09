# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; latest source checkpoint is `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50` (the handoff-only checkpoint commit is a child of that source SHA; fetch the live ref at next startup).
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The latest source commit is `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`, parent `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`.

The active code slice hardens rp-l2tp's libevent signal self-pipe. `sig_handler()` records its pending signal in a `volatile sig_atomic_t` flag and writes a one-byte pipe wakeup. The prior helper marked `PipeFull=1` after every write attempt, including `EINTR`; an interrupted write can leave the pipe empty while suppressing later wakeups. The helper now marks the pipe full only when the byte was written or the nonblocking/full-pipe condition is `EAGAIN`; `EINTR` and other failures leave the flag clear for a later signal to retry. It also preserves the interrupted code's `errno`. The new test covers successful write, `EAGAIN`, `EINTR`, an already-full pipe and errno preservation.

Host validation on this exact source: GNU89, `-Wall -Wextra -Werror`, ASan and UBSan compile/runtime PASS (`rp-l2tp signal-pipe errno and EINTR retry policy: PASS`). Exact-head Actions run #48392774210 (rp-l2tp signal-flags regression) was still in progress at handoff preparation; do not report it PASS until fetched on this SHA.

The immediately preceding source slice `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4` fixed the same self-pipe handler's errno clobber and changed its flag to `sig_atomic_t`. On exact d772 SHA: rp-l2tp signal-flags #48391796203 PASS (8/8), rp-l2tp child-reaper EINTR #48391796558 PASS (7/7), NVRAM transaction audit #48391796222 PASS (25/25), process lifecycle regression #48391796239 PASS (147/147), process inventory #48391796221 PASS (5/5), HTTPD security #48391796208 PASS (59/59), handoff contract #48391796284 PASS (7/7), workflow-size guard #48391796414 PASS (5/5). XY-C1 #48391796477 was at the target Build XY-C1 step (49/54 steps completed) and had not yet completed TRX verification/artifact upload.

Other new source slices in this session:
- `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 `cmd_exec()` now retries interrupted exact-child `waitpid()`, validates the returned PID and preserves terminal errors; the injected policy test and exact-head workflow #48389717101 passed.
- `dfa56d1405ed54af034cc49e386349a6de2285b1`: rp-l2tp event flags use `volatile sig_atomic_t` across signal-handler/main-loop context.
- `b3d395130dfaf8cd2f93aec60a1a762634268207`: rp-l2tp SIGCHLD child reaper retries `waitpid()` on `EINTR`; exact-head workflow #48391129648 passed (7/7).
- Parallel source commit `43382f5672735df76156324b3ba1ac583269ce53` defers PPPD SIGUSR1 debug/log-mask mutation to normal main-loop context; it should retain its own exact-source validation boundary.

Exact-head checks triggered by `2c16ab1` when last polled:
- #48392774210 rp-l2tp signal flags: in progress (3/7; policy compile passed, runtime/source contract pending).
- #48392774097 XY-C1 firmware: in progress (2/54; build not started).
- #48392774131 HTTPD security: in progress (30/58; no failures).
- #48392774259 process inventory: in progress (3/4; uploading artifact).
- #48392774337 NVRAM transaction audit: in progress (22/24; raw ioctl/kernel caller audit active).
Do not transfer earlier SHA results to `2c16ab1`. Pending checks do not block independent source work.

## Completed source changes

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

- Exact SHA `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`: host rp-l2tp signal-pipe test PASS (GNU89 Werror ASan/UBSan). Actions #48392774210, #48392774097, #48392774131, #48392774259 and #48392774337 were pending/in progress at last poll; recheck current states by exact SHA.
- Exact SHA `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`: rp-l2tp signal flags #48391796203 PASS, child reaper #48391796558 PASS, process lifecycle fail-closed #48391796239 PASS, NVRAM audit #48391796222 PASS, HTTPD security #48391796208 PASS, inventory #48391796221 PASS, handoff #48391796284 PASS, workflow size #48391796414 PASS. XY-C1 #48391796477 was still building; no L3 claim.
- Exact SHA `b3d395130dfaf8cd2f93aec60a1a762634268207`: rp-l2tp child reaper #48391129648 PASS; signal flags #48391129612 PASS; workflow guard #48391129588 PASS; HTTPD #48391129653 PASS; handoff #48391129797 PASS; source inventory #48391129720 PASS. XY-C1 #48391130203 was pending at the last poll; no L3 claim.
- Exact SHA `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 exact-child wait EINTR #48389717101 PASS; workflow guard #48389718055, HTTPD #48389718608, handoff #48389718025 and inventory #48389718182 passed. XY-C1 and some broad audits were pending at the last poll.
- Exact SHA `dfa56d1405ed54af034cc49e386349a6de2285b1`: rp-l2tp signal flags, HTTPD, workflow size guard and process inventory eventually have later exact-SHA coverage on descendant d772; use the exact d772 runs above rather than assuming predecessor runs.
- The PPPD SIGUSR1 deferral commit `43382f5672735df76156324b3ba1ac583269ce53` requires its own exact-source workflow result before claiming validation.
- Process inventory artifact #16327213270 on d772 is a lexical tracked-tree scan (10,716 tracked blobs; 7,849 candidate files; 7,461 text files scanned), not an AST or interprocedural call graph. Earlier LPRng inspection established `lpd_lisa.c` is not linked by shipped LPRng `lpd`; do not revisit.
- No physical router L4 validation is established. L3 requires exact-source XY-C1 cross-build, TRX verification and artifact upload; L4 requires device validation.

## Exact first action for the next GPT

1. Fetch live `main`; confirm it is a descendant of source checkpoint `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50` and do not touch the frozen backup branch.
2. Recheck exact-commit Actions for `2c16ab1`: #48392774210 (rp-l2tp signal flags), #48392774097 (XY-C1), #48392774131 (HTTPD), #48392774259 (process inventory) and #48392774337 (NVRAM). Triage any real FAIL; wait for no pending job when independent work remains.
3. If the XY-C1 run completes, record whether Build XY-C1, TRX verification and artifact upload all passed on the exact source SHA. Do not claim L3 unless all three pass.
4. Continue with a new built-code, caller-backed defect from the process/lifecycle inventory. Avoid re-auditing the completed rp-l2tp, iproute2, xl2tpd and NVRAM slices.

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
