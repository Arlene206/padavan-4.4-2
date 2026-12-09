# SESSION HANDOFF — Padavan 4.4

Updated: 2026-12-09 (America/New_York)

## Current repository state

- Repository: https://github.com/Arlene206/padavan-4.4-2
- Development branch: `main`; parent before this PoPToP range-parser slice: `e98e15a16236f37219a669532d9c8ee4745d0fa8`.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never modify, move, delete, merge or use for development.
- Closed legacy PR #1 (AliDDNS CA bootstrap/HMAC) was audited file by file; current main already contains its meaningful source, tests and workflow, with subsequent hardening. No port or merge is required.
- Startup recovery (protocol, handoff, live main, roadmap, log index, recent log entries, branch inventory and legacy PR inventory) was performed once this session. Do not repeat broad audits without material repository changes.

## Active task

The current built-source P1 slice hardens PoPToP's configured IPv4 address-pool range parser in `trunk/user/poptop/pptpd-1.4.0/pptpd.c`. The legacy `isIpRange()` do/while read beyond an empty string, and `processIPStr()` ignored `sscanf()` conversion counts before using range-component buffers; malformed dotted candidates could reach uninitialized stack contents. The new shared parser validates all four octets and the varying bounds before expansion, preserves one-octet ranges in all four positions, rejects empty list elements, and uses bounded `snprintf()`. GNU89 Werror ASan/UBSan policy regression passed locally; exact-head PoPToP Actions and XY-C1 validation are pending.

The preceding BusyBox `start-stop-daemon --name` 15-byte process-name-boundary slice passed its dedicated workflow on `b275c09b4b5a3df3ab20751c482e0dd9e41df109` (#48384630495). The broader BusyBox procps stat-parser source checker was aligned on `e98e15a16236f37219a669532d9c8ee4745d0fa8`; both the broader procps workflow #48384991225 and AI handoff contract #48384991371 passed on that exact SHA.

The wpa_supplicant `os_exec(wait_completion=1)` EINTR correction is complete and green on `c11f907a505b50c7d8eb87f86aa093ceb09410c7`: the shared helper retries EINTR, validates exact child PID, preserves terminal errors and propagates `-1`; async mode is unchanged. Its dedicated workflow and AI handoff validator passed on that exact SHA.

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

- Exact-head on source SHA `e98e15a16236f37219a669532d9c8ee4745d0fa8`: BusyBox procps stat parser stability regression #48384991225 PASS; AI handoff documentation contract #48384991371 PASS; MiniUPnP options #48384991260, SSDP M-SEARCH #48384991209, NFQUEUE framing #48384991220, UDP receive #48384991251, network/lease input #48384991182 and select descriptor #48384991435 PASS; 802.1x #48384991471 PASS; HTTPD Authentication/Security #48384991111 PASS.
- The dedicated BusyBox `start-stop-daemon --name` 15-byte boundary regression passed on immediate parent `b275c09b4b5a3df3ab20751c482e0dd9e41df109` as run #48384630495. The broader procps workflow initially failed on that parent because its checker still required the removed early return; checker was corrected and passed on `e98e15a` (#48384991225).
- PoPToP IPv4 range parser regression and production source-contract checks on the new commit are triggered by this change and pending at commit creation. The exact-source XY-C1 firmware validation is also pending for the new SHA.
- Process lifecycle inventory run #48381448000 passed on earlier base `72a342c4acfd314d0a8bd923ba54da55fd99df93`; artifact #16324092234 is a lexical inventory only, not a defect report. Manual semantic review is required. Its `lpd_lisa.c` candidate was checked against the package Makefiles: `LPD_OBJS=lpd.o`, so `lpd_lisa.c` is not linked by the shipped LPRng `lpd` target and remains out of scope.
- The bootchartd slice had real failed predecessor runs due to its source checker; those checker defects were corrected and bootchartd is green on `ed197b3`. Do not count predecessor failures as passes.
- Evidence is source review, local/host GNU89 Werror ASan/UBSan tests and exact-head Actions only. No current MIPS/uClibc full firmware/TRX artifact PASS, router boot or physical authentication (L4) is established.

## Exact first action for the next GPT

1. Check the exact-head PoPToP IPv4 range parser GNU89 Werror ASan/UBSan regression and `scripts/check_pptpd_pidfile_lifecycle.py` on this commit; triage the first failed job from its log. Check XY-C1 build/TRX/artifact separately before any L3 claim.
2. Continue with a distinct, built, caller-backed P1 process/service defect from the existing lifecycle inventory. Do not revisit the orphan `lpd_lisa.c` candidate and do not alter BusyBox init's intentional signal-driven wait semantics.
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
