# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; latest source checkpoint is `112799654fd89ede2ea1e01160de3768bb2ab357` (the next handoff-only checkpoint commit is its child; fetch the live ref at next startup).
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

Latest source commit: `112799654fd89ede2ea1e01160de3768bb2ab357`; it follows `4ede21fb3655b498982e61a0cffe13822fb5ede2`.

The latest source slice hardens iproute2 daemon child reaping in `misc/ifstat.c`, `misc/nstat.c` and `misc/rtacct.c`. These server loops previously decremented their tracked child count only while a single `waitpid(-1, ..., WNOHANG)` call returned a positive PID. If an unrelated caught signal interrupted waitpid, the reap pass stopped and the child count remained stale until another event-loop turn. The shared `iproute2_reap_children()` policy now retries EINTR, decrements only for a reaped PID, stops on zero, reconciles stale count to zero on ECHILD, and leaves the count intact on other errors. The follow-up commit `112799654fd89ede2ea1e01160de3768bb2ab357` moves the helper includes after the normal headers and removes now-unused local status variables. Exact-head workflow #48394903683 passed 7/7.

Latest prior BusyBox source fixes:
- `fea0ce77dac7d1af0bb6be56328906da94239029`: timeout monitor exact-child wait with EINTR retry, PID validation and fail-closed error handling. Dedicated workflow #48394447425 passed 7/7; host GNU89 Werror ASan/UBSan test passed.
- `0454d6117abd665bc83566f122c81009d1ed4a80`: archive transformer child wait policy retries EINTR, stops on zero/ECHILD and avoids stale status inspection. Dedicated workflow #48393888102 passed 7/7.

On exact SHA `fea0ce7`: process inventory #48394447794 PASS (5/5); USB hotplug #48394447665 PASS (63/63); HTTPD #48394447483 PASS (59/59); timeout wait #48394447425 PASS (7/7). NVRAM audit #48394447505 was cancelled specifically at the final raw userland ioctl/kernel NVRAM caller audit (25 steps recorded, no failed step); it is not PASS.

On exact SHA `0454d61`: process lifecycle regression #48393887756 PASS (147/147); process inventory #48393887835 PASS (5/5); HTTPD #48393887609 PASS (59/59); workflow-size #48393887824 PASS (5/5); handoff contract #48393887755 PASS (7/7); USB hotplug #48393887624 PASS (63/63); BusyBox transformer wait #48393888102 PASS (7/7). NVRAM #48393887829 was cancelled during the final raw caller audit. XY-C1 #48393887660 remained at Build XY-C1 (48/55) at last poll; no TRX verification or upload was observed.

Exact-head checks triggered by `112799654fd89ede2ea1e01160de3768bb2ab357` at last poll:
- #48394903683 iproute2 waitpid / daemon reaper: PASS 7/7.
- #48394903833 XY-C1 firmware: in progress (2/54; setup/cache).
- #48394903791 process lifecycle inventory: in progress (2/4; sparse checkout).
- #48394904051 NVRAM transaction boundary audit: in progress (22/24; raw ioctl/kernel caller audit).
No failure was observed. Do not claim L3 until the exact-commit XY-C1 build, TRX verification and artifact upload all pass; no L4 device test is available.

Other session source slices:
- `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`: rp-l2tp signal-pipe wakeup no longer suppresses retries after EINTR; sets PipeFull only after a successful byte write or EAGAIN and preserves errno.
- `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`: rp-l2tp signal flag type/errno hardening and child reaper EINTR handling.
- `b3d395130dfaf8cd2f93aec60a1a762634268207`: rp-l2tp SIGCHLD reaper retry.
- `dfa56d1405ed54af034cc49e386349a6de2285b1`: rp-l2tp signal flags changed to volatile sig_atomic_t.
- `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 cmd_exec exact-child waitpid EINTR retry; exact workflow #48389717101 passed.
- `43382f5672735df76156324b3ba1ac583269ce53`: PPPD SIGUSR1 debug/log-mask mutations deferred to the normal main loop; preserve the exact-source verification boundary.
- Earlier xl2tpd and 802.1x checker fixes remain on main.

## Completed source changes

### iproute2 daemon child reaping

- The shared `iproute2_reap_children()` policy is now used by `ifstat`, `nstat` and `rtacct`. It retries interrupted nonblocking waitpid calls, reconciles child accounting on ECHILD, preserves the count for other errors and never blocks the event loop.
- Exact SHA `112799654fd89ede2ea1e01160de3768bb2ab357`: dedicated workflow #48394903683 PASS (7/7), including compile, runtime tests and integration checker.

### BusyBox archive transformer and timeout waits

- `archival/libarchive/open_transformer.c` uses an exact-child wait policy that retries EINTR, drains ready children and does not inspect stale status after a nonblocking zero result. Exact SHA `0454d6117abd665bc83566f122c81009d1ed4a80`, workflow #48393888102 PASS (7/7).
- `miscutils/timeout.c` waits for its exact monitor child, retries EINTR, validates the return PID and fails closed on wait errors. Exact SHA `fea0ce77dac7d1af0bb6be56328906da94239029`, workflow #48394447425 PASS (7/7).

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

- Exact SHA `112799654fd89ede2ea1e01160de3768bb2ab357`: iproute2 exact-child plus daemon child-reaper workflow #48394903683 PASS (7/7). XY-C1 #48394903833 in progress (2/54); process inventory #48394903791 in progress (2/4); NVRAM #48394904051 in progress (22/24, raw ioctl/kernel caller audit). No failures observed.
- Exact SHA `4ede21fb3655b498982e61a0cffe13822fb5ede2`: iproute2 daemon child-reaper regression #48394747034 PASS (7/7); handoff #48394747162 PASS; workflow-size #48394747153 PASS; process inventory #48394747164 PASS; HTTPD #48394747180 PASS. XY-C1 #48394747130 was in progress (27/55). NVRAM #48394747169 was cancelled before the raw caller audit; not PASS.
- Exact SHA `fea0ce77dac7d1af0bb6be56328906da94239029`: BusyBox timeout wait #48394447425 PASS (7/7); process inventory #48394447794 PASS (5/5); USB hotplug #48394447665 PASS (63/63); HTTPD #48394447483 PASS (59/59). NVRAM #48394447505 cancelled at the raw userland ioctl/kernel caller audit.
- Exact SHA `0454d6117abd665bc83566f122c81009d1ed4a80`: BusyBox transformer wait #48393888102 PASS (7/7); lifecycle regression #48393887756 PASS (147/147); inventory #48393887835 PASS (5/5); HTTPD #48393887609 PASS (59/59); workflow guard #48393887824 PASS (5/5); handoff contract #48393887755 PASS (7/7); USB #48393887624 PASS (63/63). NVRAM #48393887829 cancelled at the final raw caller audit. XY-C1 #48393887660 remained at Build XY-C1 (48/55).
- Exact SHA `2c16ab1a9e08c1e56b0ab8e4ea47098730b9fc50`: rp-l2tp signal-pipe test passed host GNU89 Werror ASan/UBSan; exact signal regression #48392774210, HTTPD #48392774131, process inventory #48392774259 and NVRAM #48392774337 later completed successfully. XY-C1 #48392774097 was still building at last poll.
- Exact SHA `d7728b1fc84edac2727a4e4c8addd3e6c7fe10e4`: rp-l2tp signal flags #48391796203 PASS; child reaper #48391796558 PASS; process lifecycle #48391796239 PASS (147/147); NVRAM #48391796222 PASS; HTTPD #48391796208 PASS; inventory #48391796221 PASS; handoff #48391796284 PASS; workflow size #48391796414 PASS. XY-C1 #48391796477 was still building; no L3 claim.
- Exact SHA `b3d395130dfaf8cd2f93aec60a1a762634268207`: rp-l2tp child reaper #48391129648 PASS (7/7); signal flags #48391129612 PASS; workflow guard #48391129588 PASS; HTTPD #48391129653 PASS; handoff #48391129797 PASS; inventory #48391129720 PASS.
- Exact SHA `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 exact-child wait EINTR #48389717101 PASS; workflow guard #48389718055, HTTPD #48389718608, handoff #48389718025 and inventory #48389718182 passed.
- Exact SHA `dfa56d1405ed54af034cc49e386349a6de2285b1`: rp-l2tp signal flags, HTTPD, workflow size guard and process inventory have later exact-source coverage on descendant d772; use those exact descendant runs.
- Parallel PPPD SIGUSR1 deferral commit `43382f5672735df76156324b3ba1ac583269ce53` requires its own exact-source workflow result before claiming validation.
- Process inventory artifact #16327213270 on d772 is a lexical tracked-tree scan (10,716 tracked blobs; 7,849 candidate files; 7,461 text files scanned), not an AST or interprocedural call graph. Earlier LPRng inspection established `lpd_lisa.c` is not linked by shipped LPRng `lpd`; do not revisit.
- No physical router L4 validation is established. L3 requires exact-source XY-C1 cross-build, TRX verification and artifact upload; L4 requires device validation.

## Exact first action for the next GPT

1. Fetch live `main`; confirm it descends from `112799654fd89ede2ea1e01160de3768bb2ab357`. Never touch the frozen backup branch.
2. Recheck exact-head Actions #48394903833 (XY-C1), #48394903791 (process inventory) and #48394904051 (NVRAM); record final step results accurately.
3. Continue one new built-code, caller-backed defect from the process inventory. Avoid re-auditing the just-fixed BusyBox wait paths, iproute2 command/server child waits, rp-l2tp and xl2tpd slices.
4. Keep each logical source task and tests/workflow atomic. Update this handoff after source changes and exact-head CI checks are committed.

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
