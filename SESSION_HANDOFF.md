# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; this 802.1x compile fix is based on exact main parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The current source fix hardens `xl2tpd` child reaping: `sigchld_handler()` only records a flag, `process_signal()` clears it and calls `child_handler()` in main-loop context, but the old `waitpid(-1, ..., WNOHANG)` path treated EINTR as an empty queue. An unrelated caught signal could therefore leave an exited `pppd` unreaped after SIGCHLD had been consumed. Commit `e33891cda74a56fea898aacbbc270bb094c4b66a` adds EINTR retry, retains zero/ECHILD semantics, logs unexpected errors and adds deterministic GNU89 Werror ASan/UBSan tests. Local sanitizer test passed; exact-head xl2tpd workflow #48387938298 was in progress at last poll.

The 802.1x session-timeout callback source fix is on `49ff9c868ede697a1766cd83570ae0c22c6c30ed`: a static forward declaration now precedes the first call from `Ap_free_sta()`, and the definition is static. Its first XY-C1 validation #48387478153 failed only in the newly added source-contract step because that check double-escaped its Python regex; the firmware build was skipped. This commit makes the checker use exact literals, and the exact-head XY-C1 cross-build/TRX validation is pending.

BusyBox `start-stop-daemon --name` reverse-`execve()` snapshot handling is green on `d3d23380cd9fc238a7da47043c1237e39492ba8b`: dedicated process-name regression #48386993487, broader procps regression #48386993299 and AI handoff contract #48386993185 passed.

PoPToP IPv4 range parser source fix and checker are green on `a1e0c1fada9bac1de51953f878b8276ca4629546`: dedicated policy/source workflow #48385963854 and AI handoff docs #48385963841 passed. Its older XY-C1 run #48385592310 exposed the unrelated 802.1x callback compile error; NVRAM transaction audit #48385592235 passed.

The wpa_supplicant `os_exec(wait_completion=1)` EINTR correction passed its dedicated workflow and AI handoff validator on `c11f907a505b50c7d8eb87f86aa093ceb09410c7`.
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

### Current task — wpa_supplicant os_exec wait correctness

- Both `os_unix.c` and `os_internal.c` previously called `waitpid(pid, &pid_status, 0)` once and ignored its result when `wait_completion` was true. POSIX permits `EINTR`; in that case this API incorrectly returned success before the requested child completed/reaped.
- This slice adds a shared exact-child wait policy: retry `EINTR`, require the returned PID to match, preserve terminal errors, reject zero/unexpected results and propagate wait failure as `-1`. The asynchronous path is untouched; child exit status is not exposed because the documented API promises only completion waiting and `0/-1` operation status.
- The existing wpa_supplicant daemon PID-file GNU89 Werror ASan/UBSan executable also tests injected repeated EINTR, terminal errors, wrong/zero PID results, invalid arguments and a real fork/waitpid child. Its production checker covers both OS backends. Dedicated wpa workflow #48383293282 and AI handoff workflow #48383293091 passed on exact SHA `c11f907a505b50c7d8eb87f86aa093ceb09410c7`.

## Verification boundary

- Exact parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`: AI handoff #48386993185 PASS; BusyBox process-name boundary #48386993487 PASS; BusyBox procps stat parser #48386993299 PASS; 802.1x event-loop/descriptor/RADIUS #48386993145 PASS; MiniUPnP select descriptor #48386993394, network/lease #48386993426, SSDP M-SEARCH #48386993271, UDP framing #48386993432, NFQUEUE framing #48386993245 and options #48386993526 PASS; HTTPD #48386993260 PASS; process lifecycle inventory #48386993257 PASS.
- Parent `49ff9c868ede697a1766cd83570ae0c22c6c30ed`: AI handoff #48387478021 PASS; workflow file-size guard #48387478249 PASS. XY-C1 #48387478153 failed at the new callback declaration checker because its regex was double-escaped; Build XY-C1 and TRX steps were skipped. NVRAM #48387478114, 802.1x host regression #48387478142, process inventory #48387478075 and lifecycle fail-closed #48387478149 were in progress at last poll.
- The source checker is repaired to use exact literal declaration/definition strings on this commit. New exact-head XY-C1 #48387938274 and xl2tpd PID lifecycle #48387938298 were in progress at last poll. Require source-contract pass, complete firmware cross-build, TRX verification and artifact upload for L3; no current L3 result is claimed.
- xl2tpd EINTR retry regression compiled and ran locally with GNU89 `-Wall -Wextra -Werror -fsanitize=address,undefined`; output `xl2tpd child wait EINTR policy: PASS`. This is L2 host evidence only, not the exact-head GitHub workflow result.
- PoPToP range parser policy/source workflow #48385963854 and AI docs #48385963841 passed on `a1e0c1fada9bac1de51953f878b8276ca4629546`; NVRAM audit #48385592235 passed on `945c01e`. Do not transfer these results to newer commits.
- Process inventory artifact #16324092234 from #48381448000 is lexical only, not an AST/call graph. `lpd_lisa.c` is not linked by the shipped LPRng `lpd` target (`LPD_OBJS=lpd.o`); do not revisit.
- No current MIPS/uClibc firmware/TRX artifact PASS or physical router L4 is established. L3 requires exact-source build, TRX verification and artifact upload; L4 requires device validation.
## Exact first action for the next GPT

1. Check exact-head `xl2tpd PID-file lifecycle stability` for the new waitpid EINTR policy executable and source checker; triage any first failed step.
2. Check exact-head XY-C1 validation after the 802.1x source-contract correction. Require the callback order check, full cross-build, TRX verification and artifact upload; fix the first new compiler failure if any.
3. Continue the next source-backed process/service P1 defect only after the active checks are verified. Do not repeat completed BusyBox, PoPToP or wpa_supplicant work.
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
