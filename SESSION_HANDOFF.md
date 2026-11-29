# Active session update — LPRng signal-handler safety and bounded PID-file I/O

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch is `main` only. The previous committed legacy PID-read source milestone is `e14e01c17468c72533629d9d3f7ad6b633ce5310`; this SIGINT/SIGQUIT/SIGUSR2 follow-up is committed atomically on top of it. Fetch the live main head before further development.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and read-only. Do not touch it.
- Startup protocol, handoff, roadmap, development log, XY-C1 discussion context, branch inventory, backup note, legacy PR #1 and Actions were recovered once in this session. Do not repeat that audit.
- UQMI/libubox reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525` is L3 VERIFIED: USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 Build/TRX/artifact #46218657178 PASS; AI docs #46218797319 PASS.
- PPPD passprompt source `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` is L3 VERIFIED: Process regression #46219613882, inventory #46219613947, NVRAM #46219613901 and XY-C1 #46219613874 Build/TRX/artifact PASS.
- PPPD synchronous wait source `02c8215e8c169bb205af29c94bf0af1239ee4937` passed XY-C1 #46220138827; its Process checker defect was corrected in descendant `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`.
- Ralink 802.1X bounded startup-reap source `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`: Process regression #46220546273, inventory #46220546278, NVRAM #46220546272, AI docs #46220546264 and XY-C1 Build/TRX/artifact #46220546274 all PASS.

## Completed LPRng engineering slices

Active firmware target is `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`). The older alternate `lpd_lisa.c` remains untouched.

1. SIGCHLD handler: only saves/restores errno and sets a `volatile sig_atomic_t` notification. Main context consumes the flag with SIGCHLD briefly blocked, then performs an eight-EINTR bounded WNOHANG drain. A one-second select timeout bounds notification latency/retry pacing. Status-file writes, the historical ten-second grace and printer callback are in process context.
2. Legacy PID-only fallback: both the fixed-buffer read and the overflow-probe read use shared `process_io_read()`, enforcing at most eight consecutive EINTR retries per syscall. Short reads, EOF, overflow detection, strict PID parser and O_NOFOLLOW/root-owned/single-link/mode protections are retained. Regression cases cover success after eight EINTRs, ninth-interruption exhaustion and EIO; the LPRng workflow compiles/runs the GNU89/Werror ASan/UBSan test and asserts both production call sites use the helper.
3. Remaining handlers: SIGINT/SIGQUIT cleanup now calls async-signal-safe `_exit(0)` rather than libc `exit()`; SIGUSR2 child removal saves/restores errno around its async-signal-safe `kill()`. The source checker extracts both handler bodies and enforces these properties.

## Verification boundary

- LPRng SIGCHLD source `a17d8c1abc4dd9242f07ff3d082062e3ba6f8c76`: LPRng #46221327235 PASS, Process inventory #46221327236 PASS, Process regression #46221327248 PASS, AI docs #46221327244 PASS. NVRAM #46221327287 and XY-C1 #46221327252 were in progress at last observation.
- Legacy PID-read source/test commit `e14e01c17468c72533629d9d3f7ad6b633ce5310`: LPRng #46221955149, Process #46221955107, inventory #46221955105, NVRAM #46221955102, AI docs #46221955119 and XY-C1 #46221955109 were all IN_PROGRESS at last observation. Do not reuse ancestor results as validation for a later source SHA.
- The current SIGINT/SIGQUIT/SIGUSR2 source/checker follow-up is committed with updated exact-head LPRng path workflow; fetch current main SHA and inspect its Actions. No current-source L3 firmware result and no physical-router L4 result is claimed.

## Exact first action for the next GPT

1. Fetch live `main`; inspect the exact-head LPRng regression, Process regression/inventory, NVRAM transaction audit, AI handoff and XY-C1 Build/TRX/artifact jobs for the current source SHA. Fix the first real failure in one atomic commit. Do not wait on unrelated PENDING checks.
2. If the LPRng source-contract step fails, inspect the failed step/log rather than guessing; validate source and checker together. The last source checker now also enforces async-signal-safe SIGINT/SIGQUIT termination and errno preservation in SIGUSR2.
3. Continue cross-userland process/signal/read robustness review, choosing a distinct confirmed source defect; do not re-audit completed PPPD/UQMI/LPRng changes.

## Mandatory handoff checkpoint

Every session MUST inspect live main, exact-head Actions, verification boundaries, blockers and first next action. If these facts remain accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task lands as one atomic main commit: create all blobs, one complete tree and one commit, then move main non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, run tests, check exact-SHA Actions and leave an accurate first task here. Never modify the frozen backup or ask the user what to do next.
