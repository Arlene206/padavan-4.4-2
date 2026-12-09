# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; this 802.1x compile fix is based on exact main parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The current P1 process-lifecycle fix is in built `xl2tpd`: `sigchld_handler()` only sets a flag, `process_signal()` consumes it and calls `child_handler()` in main-loop context, but `child_handler()` previously treated every `waitpid(-1, ..., WNOHANG)` result below 1 as an empty queue. An unrelated caught signal could interrupt the nonblocking wait after the SIGCHLD flag had been cleared, leaving an exited `pppd` as a zombie with no guaranteed subsequent SIGCHLD. This change adds an EINTR-retrying wait policy, preserves the zero/ECHILD meanings, logs unexpected errors and adds deterministic GNU89 ASan/UBSan coverage. Local test PASS; exact-head actions pending.

The 802.1x session-timeout callback declaration fix is committed on parent `49ff9c868ede697a1766cd83570ae0c22c6c30ed`: `Ap_free_sta()` now has a file-local static prototype for `Ap_handle_session_timer` before its first use, and the callback definition is static. An XY-C1 workflow source contract was added. Exact-head XY-C1 run #48387478153 was still in progress at the last poll; the earlier confirmed compiler failure on `945c01e` was `sta_info.c:164:30: Ap_handle_session_timer undeclared`. Require the new exact-head build and TRX steps before claiming L3.

BusyBox `start-stop-daemon --name` reverse-`execve()` snapshot handling is green on exact parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`: dedicated process-name regression #48386993487, broader procps regression #48386993299 and AI handoff contract #48386993185 passed.

PoPToP IPv4 range parser source fix and checker are green on `a1e0c1fada9bac1de51953f878b8276ca4629546`: dedicated policy/source workflow #48385963854 and AI handoff docs #48385963841 passed. Its older XY-C1 run #48385592310 failed later at the unrelated 802.1x callback declaration; NVRAM transaction audit #48385592235 passed.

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
- Exact parent `49ff9c868ede697a1766cd83570ae0c22c6c30ed`: GitHub Actions workflow file-size guard #48387478249 PASS and AI handoff contract #48387478021 PASS. XY-C1 #48387478153, NVRAM #48387478114, 802.1x host regression #48387478142, process inventory #48387478075 and lifecycle fail-closed #48387478149 were in progress at last poll. The current xl2tpd commit may supersede/cancel these branch runs; rely only on exact-head current SHA results.
- The older exact-source XY-C1 build #48385592310 on `945c01e3be75d29a39d6928f213881d5893345e3` failed at `sta_info.c:164:30` because `Ap_handle_session_timer` was used before its later definition without a prototype; TRX verification and artifact upload were skipped. The 802.1x callback prototype fix is included in `49ff9c8`; its exact-head XY-C1 build must pass on the current SHA before claiming L3.
- PoPToP range parser policy/source workflow #48385963854 and AI docs #48385963841 passed on `a1e0c1fada9bac1de51953f878b8276ca4629546`; NVRAM audit #48385592235 passed on `945c01e`. Do not transfer those results to newer commits.
- xl2tpd's new deterministic waitpid EINTR policy executable and its production source contract are pending on the current commit. Local GNU89 Werror ASan/UBSan test passed in the container; GitHub-hosted test remains the authoritative exact-head check.
- Process inventory artifact #16324092234 from run #48381448000 is lexical only, not an AST/call graph. The `lpd_lisa.c` candidate is not linked by the shipped LPRng `lpd` target (`LPD_OBJS=lpd.o`); do not revisit.
- No current MIPS/uClibc full firmware/TRX artifact PASS or physical router L4 is established. L3 requires exact-source build, TRX verification and artifact upload; L4 requires device validation.
## Exact first action for the next GPT

1. Check exact-head `xl2tpd PID-file startup stability` for the EINTR-safe `child_handler()` regression: require the GNU89 Werror ASan/UBSan executable and production source contract to PASS.
2. Check exact-head XY-C1 firmware validation for `Ap_handle_session_timer` callback declaration order. Require the full MIPS cross-build, TRX verification and artifact upload; triage the first compiler failure if any.
3. Recheck the older `49ff9c8` NVRAM/802.1x/process inventory runs only by their recorded source SHA if useful. Then continue the next built, caller-backed P1 issue without repeating completed broad inventories.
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
