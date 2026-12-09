# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; this 802.1x compile fix is based on exact main parent `d3d23380cd9fc238a7da47043c1237e39492ba8b`.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The current PPPD signal-safety fix addresses SIGUSR1. `toggle_debug()` previously changed global `debug` and called `setlogmask()` inside the signal handler; the latter is not async-signal-safe and can deadlock when SIGUSR1 interrupts libc logging. The handler now only flips `got_sigusr1` (`volatile sig_atomic_t`) and wakes `handle_events()`. SIGUSR1 is in the managed mask; the main loop drains the flag while signals are blocked and applies the debug/log-mask change outside signal context. Multiple handled toggles retain parity. The production source checker now enforces this contract. Exact-head PPPD sanitizer workflow and XY-C1 validation are pending.

The preceding PPPD shared signal flags are `volatile sig_atomic_t` on `175f2b89546a41a6e0f34a3c1efdd2a38726a245`; its bounded PID-file I/O ASan/UBSan workflow #48389547476 and AI handoff #48389547633 passed on that exact SHA.

The concurrent `rp-l2tp` libevent signal-flag conversion on `dfa56d1405ed54af034cc49e386349a6de2285b1` also uses `volatile sig_atomic_t` and now has a focused GNU89 Werror sanitizer/source-contract workflow; exact-head run #48390516225 was pending at last poll.

The `xl2tpd` child-reaper EINTR fix is green on `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`: workflow #48388463487 passed, including the GNU89 Werror ASan/UBSan wait-policy executable and production source contract.

The 802.1x session-timeout callback declaration fix is present: `Ap_free_sta()` cancels `Ap_handle_session_timer`, so `sta_info.c` has a file-local static prototype before first use and a static definition. The exact source-order check passed on `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d` (#48388463548, step 48); the full XY-C1 build on that parent was not confirmed. Later ec52 XY-C1 #48389718450 and current dfa XY-C1 #48390516069 were in progress at their last polls; require final target build/TRX/artifact results before claiming L3.

The concurrent iproute2 exact-child waitpid EINTR policy is green on `ec52b5d7f65a3750ae3ead3381381d45a1100592`: workflow #48389717101 passed.

BusyBox process-name/reverse-execve fixes and procps checker passed on their exact SHAs `d3d2338`, `b275c09` and `e98e15a`; PoPToP IPv4 range parser policy/source #48385963854 and AI docs #48385963841 passed on `a1e0c1f`; wpa_supplicant child wait EINTR #48383293282 and AI docs #48383293091 passed on `c11f907`. Do not transfer predecessor evidence to the current source SHA.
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

- Exact SHA `175f2b89546a41a6e0f34a3c1efdd2a38726a245`: PPPD bounded PID-file I/O ASan/UBSan and production source checker #48389547476 PASS; AI handoff #48389547633 PASS; process lifecycle inventory #48389547638 PASS; VPN server lifecycle #48389547772 PASS. XY-C1 #48389547420 was still in progress when last queried.
- Exact SHA `ec52b5d7f65a3750ae3ead3381381d45a1100592`: iproute2 waitpid EINTR #48389717101 PASS; AI handoff #48389718025 PASS; workflow size guard #48389718055 PASS; process inventory #48389718182 PASS; HTTPD #48389718608 PASS. XY-C1 #48389718450, lifecycle fail-closed #48389718134 and NVRAM #48389717846 were in progress at last poll.
- Exact SHA `dfa56d1405ed54af034cc49e386349a6de2285b1`: at commit preparation, AI handoff #48390516209, XY-C1 #48390516069, workflow size guard #48390516040, HTTPD #48390516207, process inventory #48390516163, rp-l2tp signal flags #48390516225, NVRAM #48390516231 and lifecycle fail-closed #48390516457 were in progress. Recheck only against that exact SHA.
- The current PPPD SIGUSR1 mainline-deferral change and expanded source checker are pending on the new commit. Require exact-head PPPD GNU89 Werror ASan/UBSan and source-contract PASS, then separately require XY-C1 cross-build, TRX verification and artifact upload for L3.
- On `b0aafb5c4765c807e2fe9c1ab8ba2ce607b1655d`, xl2tpd PID lifecycle/wait EINTR #48388463487 PASS; NVRAM #48388463280 PASS; HTTPD #48388463538 PASS; process inventory #48388463519 PASS; workflow size guard #48388463784 PASS. XY-C1 callback-order step 48 passed; final build was not confirmed.
- PoPToP range parser #48385963854 and AI docs #48385963841 passed on `a1e0c1f`; wpa_supplicant wait-EINTR #48383293282 and AI docs #48383293091 passed on `c11f907`; bootchartd readiness #48381744072 passed on `ed197b3`. Prior exact-SHA results are not evidence for current-source L3.
- Process inventory artifact #16324092234 from run #48381448000 is lexical only, not an AST/call graph. `lpd_lisa.c` is not linked by shipped LPRng `lpd` (`LPD_OBJS=lpd.o`); do not revisit.
- No physical router L4 validation is established. L3 requires exact-source cross-build, TRX verification and artifact upload; L4 requires device validation.
## Exact first action for the next GPT

1. Check the exact-head PPPD bounded PID-file I/O workflow and expanded SIGUSR1 source contract; require GNU89 Werror ASan/UBSan and all source checker assertions to PASS.
2. Check exact-head XY-C1 cross-build after the PPPD signal-state/SIGUSR1 fixes and 802.1x callback prototype. Require full cross-build, TRX verification and artifact upload before claiming L3.
3. Recheck rp-l2tp signal flag regression #48390516225 and other dfa checks against exact SHA `dfa56d1405ed54af034cc49e386349a6de2285b1`, then continue a distinct built, caller-backed P1 issue without repeating completed slices.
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
