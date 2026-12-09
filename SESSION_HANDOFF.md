# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; this 802.1x compile fix is based on exact main parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The current source-level signal-state correction is in built `pppd` (`trunk/user/pppd/ppp-2.4.7/pppd/main.c`). The `hup()`, `term()`, `chld()` and `open_ccp()` handlers write event flags that `handle_events()` reads/clears; those flags and `waiting` were ordinary `int` despite being shared across signal-handler/mainline boundaries. They are now `volatile sig_atomic_t`, preserving signal/event semantics while using the C-defined asynchronous signal flag type. `scripts/check_pppd_pidfile_io_retry.py` now asserts all five declarations; the existing PPPD host sanitizer workflow and XY-C1 build are pending on the new SHA.

The `xl2tpd` child-reaper EINTR fix is green on exact main parent `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`: workflow #48388463487 passed, including the GNU89 `-Werror` ASan/UBSan wait-policy executable and production source contract. It replaces the old behavior that silently treated EINTR as an empty child queue.

The 802.1x session-timeout callback declaration fix is present: `Ap_free_sta()` cancels `Ap_handle_session_timer`, so `sta_info.c` now has a file-local static prototype before first use and a static definition. The XY-C1 callback-order checker was corrected in `3dfd38bc2522379361fa778e0296a10195c9b443` and the subsequent workflow-format fix is in `904d351368d52af1a852559888d9f5171530d811`. On current parent `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`, AI handoff #48388463600, NVRAM audit #48388463280, HTTPD #48388463538, process inventory #48388463519 and workflow-size guard #48388463784 passed; XY-C1 #48388463548 had its callback source-contract step pass and was compiling XY-C1 firmware at last poll. The PPPD commit will trigger a fresh exact-head build; no L3 PASS is yet claimed.

BusyBox `start-stop-daemon --name` reverse-`execve()` snapshot handling is green on `d3d23380cd9fc238a7da47043c1237e39492ba8b`: dedicated process-name regression #48386993487, broader procps regression #48386993299 and AI handoff contract #48386993185 passed.

PoPToP IPv4 range parser source fix and checker are green on `a1e0c1fada9bac1de51953f878b8276ca4629546`: dedicated policy/source workflow #48385963854 and AI handoff docs #48385963841 passed. Its older XY-C1 run #48385592310 exposed the unrelated 802.1x callback compiler error, which the prototype fix above addresses.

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

- Exact parent `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`: xl2tpd PID lifecycle/wait EINTR #48388463487 PASS; AI handoff contract #48388463600 PASS; NVRAM transaction audit #48388463280 PASS; HTTPD #48388463538 PASS; process lifecycle inventory #48388463519 PASS; workflow size guard #48388463784 PASS.
- XY-C1 firmware validation #48388463548 on `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`: the 802.1x callback-order source checker step 48 completed/success; `Build XY-C1` step 49 was in progress at the last poll; TRX verification and artifact upload were pending. This new PPPD source commit triggers a fresh exact-head build. Do not claim L3 until all three target build/TRX/artifact steps pass.
- Current PPPD signal-flag source-contract extension and bounded PID-file I/O ASan/UBSan workflow are pending on this commit; both trigger from the `main.c`/checker path.
- xl2tpd child wait EINTR regression compiled and ran locally and passed the exact-parent GitHub workflow #48388463487. PoPToP range parser policy/source #48385963854 and AI docs #48385963841 passed on `a1e0c1f`; wpa_supplicant wait-EINTR #48383293282 and AI docs #48383293091 passed on `c11f907`; bootchartd readiness #48381744072 passed on `ed197b3`.
- BusyBox process-name race/boundary tests and broader procps source checks passed on their exact SHAs `d3d2338`, `b275c09` and `e98e15a`; see earlier entries in this handoff for run IDs. Do not transfer predecessor results to new source commits.
- Process inventory artifact #16324092234 from run #48381448000 is lexical only, not an AST/call graph. `lpd_lisa.c` is not linked by the shipped LPRng `lpd` target (`LPD_OBJS=lpd.o`); do not revisit.
- No current MIPS/uClibc firmware/TRX artifact PASS or physical router L4 is established. L3 requires exact-source build, TRX verification and artifact upload; L4 requires device validation.
## Exact first action for the next GPT

1. Check the exact-head PPPD bounded PID-file I/O workflow; require the existing ASan/UBSan executable and expanded signal-flag source contract to PASS.
2. Check exact-head XY-C1 firmware validation after the PPPD signal-state type change and 802.1x callback prototype. Require full cross-build, TRX verification and artifact upload before claiming L3.
3. Continue a distinct built, caller-backed P1 process/service audit finding; do not repeat completed BusyBox, PoPToP, xl2tpd or wpa_supplicant slices.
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
