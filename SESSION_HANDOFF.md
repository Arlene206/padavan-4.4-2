# Active session update — LPRng signal handlers, bounded raw I/O and socket readiness

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development is restricted to `main`. The previous raw-print stream source milestone is `6416ae26c9e58f043c9dde4084a9c43b3d3d1f40`; this socket-readiness follow-up is committed atomically on top of it. Fetch live main before making another change.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- Startup protocol, active handoff, roadmap, dev log, XY-C1 context, backup note, branches and legacy PR #1 were recovered once. Do not repeat startup audits.
- Prior L3 verified sources: UQMI/libubox reaper `e83e2155d9a07a090d229b3c2b136ef29da6a525` (USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172, XY-C1 Build/TRX/artifact #46218657178, AI docs #46218797319 PASS); PPPD passprompt `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` (Process #46219613882, inventory #46219613947, NVRAM #46219613901, XY-C1 #46219613874 full Build/TRX/artifact PASS).
- PPPD synchronous waits source `02c8215e8c169bb205af29c94bf0af1239ee4937` passed XY-C1 #46220138827; Ralink 802.1X bounded startup-reap `6aacfe983a20d076fa8b8b7bac1efa067d57dd66` passed Process #46220546273, inventory #46220546278, NVRAM #46220546272, AI docs #46220546264 and XY-C1 #46220546274.

## LPRng engineering completed in this work stream

Active target: `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`); alternate `lpd_lisa.c` untouched.

1. SIGCHLD handler only saves/restores errno and sets a `volatile sig_atomic_t` notification. Main context atomically consumes it and runs an eight-EINTR bounded WNOHANG child drain. Printer status writes, historical ten-second grace and callbacks execute in normal context.
2. Legacy PID-only fallback uses `process_io_read()` for both fixed-buffer accumulation and the overflow probe. Eight consecutive EINTR retries maximum per syscall; strict parser, overflow detection and O_NOFOLLOW/root-owned/single-link/mode checks remain.
3. SIGINT/SIGQUIT cleanup now calls async-signal-safe `_exit(0)`; SIGUSR2 child removal saves/restores errno around `kill()`.
4. Raw `copy_stream()` input/output uses bounded shared read/write helpers. Zero-byte writes are EIO; read, write and readiness failures return -1; partial write offsets are advanced before polling to avoid retransmitting already accepted bytes; the final printer buffer is drained before ONLINE status.
5. `waitsock()` validates fd < FD_SETSIZE before FD_SET, rejects invalid timeouts, rebuilds fd_set/timeval on retry and uses an eight-EINTR select retry budget. `RECV()` fails on all readiness outcomes <=0 and uses bounded process_io_read after readiness rather than invoking recv after select failure.

The existing LPRng workflow now runs fault-injected read/write retry tests under GNU89/Werror/ASan/UBSan and static integration checks for PID reader, raw print stream and all signal handlers. The source-contract follow-up also pins wait descriptor validation and RECV fail-closed ordering.

## Verification boundary

- Previous source SHA `14ace89f8a688dae8b957f1ce3360c5390eecbe9`: exact-head runs #46222083638 (LPRng), #46222083660 (Process), #46222083639 (inventory), #46222083637 (NVRAM), #46222083631 (AI docs), and #46222083661 (XY-C1) were queued/pending at the last observation.
- Previous raw-print SHA `6416ae26c9e58f043c9dde4084a9c43b3d3d1f40`: the head-SHA Actions query returned no run rows at the last observation; do not infer PASS or FAIL from the empty response.
- This socket readiness source/checker slice is committed on main and requires its own exact-head LPRng/Process/inventory/NVRAM/AI/XY-C1 validation. No L3 firmware or physical-router L4 claim.

## Exact first action for the next GPT

1. Fetch live main; query Actions by its full `head_sha`. Check LPRng SIGCHLD regression, Process lifecycle regression/inventory, NVRAM audit, AI docs and XY-C1. Diagnose actual failed steps/logs; fix atomically; proceed with independent work while checks are pending.
2. Continue LPRng review outside completed code: inspect other FD_SET/select users and descriptor lifecycle with exact callsite evidence; examine error paths around printer/socket lifecycle. Do not repeat this wait/RECV hardening.
3. Continue broader userland bounded-wait/read and process-identity review without re-auditing verified PPPD/UQMI work.

## Mandatory handoff checkpoint

At every session end, inspect live main, exact-head Actions, verification boundaries and blockers. Avoid rewriting already accurate handoff content.

# Cross-session execution mandate

Every logical task is committed atomically to main: all blobs, one complete tree and one commit, followed by non-forced ref update with the exact expected parent SHA. Finish safe slices, test, check exact-head Actions, and leave a precise first task for the next GPT. Never modify the frozen backup or ask the user what to do next.
