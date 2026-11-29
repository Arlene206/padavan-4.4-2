# Active session update — LPRng signal handlers, bounded I/O and raw printing

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development is restricted to `main`. The previous signal-handler follow-up is `14ace89f8a688dae8b957f1ce3360c5390eecbe9`; the raw-print stream fix is committed atomically on top of it. Fetch live main before making another change.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- Startup protocol, handoff, roadmap, dev log, discussion context, branch inventory and legacy PR #1 were recovered once. Do not repeat recovery/audit.
- Verified L3 work remains: UQMI/libubox reaper `e83e2155d9a07a090d229b3c2b136ef29da6a525` (USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172, XY-C1 Build/TRX/artifact #46218657178, AI docs #46218797319 PASS); PPPD passprompt `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` (Process #46219613882, inventory #46219613947, NVRAM #46219613901, XY-C1 #46219613874 full Build/TRX/artifact PASS).
- PPPD synchronous waits source `02c8215e8c169bb205af29c94bf0af1239ee4937` passed XY-C1 #46220138827; Ralink 802.1X bounded startup-reap `6aacfe983a20d076fa8b8b7bac1efa067d57dd66` passed Process #46220546273, inventory #46220546278, NVRAM #46220546272, AI docs #46220546264 and XY-C1 #46220546274.

## LPRng engineering completed in this work stream

Active target is `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`); legacy alternate `lpd_lisa.c` stays untouched.

1. SIGCHLD handler only saves/restores errno and sets `volatile sig_atomic_t`; main context consumes the notification with SIGCHLD blocked and drains children with an eight-EINTR bounded WNOHANG policy. The one-second select timeout bounds notification latency and retry pacing; printer status I/O, ten-second grace and callbacks run in process context.
2. Legacy PID-only fallback reads use shared `process_io_read()` for both the fixed-buffer read and overflow probe. Each syscall has at most eight consecutive EINTR retries; strict parse, EOF, overflow and O_NOFOLLOW/root-owned/single-link/mode checks remain.
3. SIGINT/SIGQUIT cleanup uses async-signal-safe `_exit(0)`; SIGUSR2 child removal preserves errno around its async-signal-safe `kill()`. LPRng checker extracts all handler bodies and pins these constraints.
4. Raw printing `copy_stream()` uses bounded shared read/write helpers. Read/write errors propagate as -1; zero-byte writes become EIO rather than infinite no-progress loops. Partial output advances the offset on successful write before readiness polling, and the final busy output buffer is drained before ONLINE status. Regression covers injected read/write EINTR success at eight interruptions, exhaustion at the ninth, and EIO; the existing LPRng workflow compiles the policy suite with GNU89/Werror/ASan/UBSan.

## Verification boundary

For previous source SHA `14ace89f8a688dae8b957f1ce3360c5390eecbe9`, the last exact-head query showed:
- LPRng SIGCHLD regression #46222083638 — QUEUED.
- Process lifecycle regression #46222083660 — QUEUED.
- Process inventory #46222083639 — QUEUED.
- NVRAM transaction audit #46222083637 — PENDING.
- AI docs #46222083631 — QUEUED.
- XY-C1 firmware #46222083661 — QUEUED.
This new raw-stream source slice has its own SHA and requires its own LPRng/Process/inventory/NVRAM/AI/XY-C1 checks. Never reuse a parent's result for the current source. No L3 firmware or physical-router L4 claim yet.

## Exact first action for the next GPT

1. Fetch live main and query Actions with `head_sha=<current main>`. Check LPRng SIGCHLD regression, Process lifecycle, inventory, NVRAM, AI docs, and XY-C1 Build/TRX/artifact. Diagnose the first failure from job steps/logs; fix atomically. Do not wait on PENDING checks.
2. Continue LPRng robustness review outside the completed slices, starting with `waitsock()` descriptor bounds/EINTR handling and raw-print acknowledgment writes; only modify after confirming the exact production path and contract.
3. Continue cross-userland process/signal and bounded I/O review without repeating PPPD/UQMI or the completed LPRng slices.

## Mandatory handoff checkpoint

At every session end, inspect live main, exact-head Actions, verification boundary, blockers and the next first action. If facts remain accurate, do not create no-op documentation commits.

# Cross-session execution mandate

Every logical task must be committed atomically on main: all blobs, one complete tree and one commit, then non-forced ref update using the expected parent SHA. Complete and test a safe slice before handoff; never touch the frozen backup and never ask the user what to do next.
