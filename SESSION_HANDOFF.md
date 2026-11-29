# Active session update — deferred LPRng SIGCHLD child cleanup

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`; current source parent for this slice: `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, unchanged.
- Startup protocol and root handoff were recovered once. Do not repeat the startup audit.
- UQMI/libubox reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525` is L3 VERIFIED: USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 Build/TRX/artifact #46218657178 PASS; AI docs #46218797319 PASS on docs-only descendant.
- PPPD passprompt source `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` is L3 VERIFIED: Process regression #46219613882, inventory #46219613947, NVRAM #46219613901 and XY-C1 #46219613874 Build/TRX/artifact PASS.
- PPPD synchronous wait source `02c8215e8c169bb205af29c94bf0af1239ee4937` XY-C1 #46220138827 PASS; its initial Process regression #46220138816 exposed a checker selector bug, corrected in descendant 6aacfe.
- Ralink 802.1X bounded startup-reap source is parent `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`: Process regression #46220546273, Process inventory #46220546278, NVRAM #46220546272 and AI docs #46220546264 PASS. XY-C1 #46220546274 was still running Build at last observation.

## Active task

LPRng SIGCHLD signal safety:
- Active build target is `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`); `lpd_lisa.c` is an older alternate and intentionally untouched.
- Existing `sig_child()` performed waitpid, stdio, `sleep(10)` and `check_prn_status()` inside SIGCHLD. This violates async-signal-safety and could deadlock on libc stdio locks.
- The current uncommitted slice changes the handler to only save/restore errno and set a `volatile sig_atomic_t` flag. Main context atomically consumes the flag with SIGCHLD briefly blocked, then invokes an eight-EINTR bounded WNOHANG reaper. A one-second select timeout prevents losing a notification that arrives just before select and paces retry after EINTR exhaustion.
- Printer status-file updates, the historical ten-second slow-printer grace and printer-status callback are retained in normal process context.

## Verification boundary

- The standalone policy C regression passed locally under GNU89/`-Wall -Wextra -Werror` with ASan/UBSan.
- The source integration contract and new exact-head LPRng regression workflow are in this slice; exact-SHA Actions are pending until commit.
- Existing XY-C1 path filters already include active `lpd.c`, so this source change also triggers firmware validation. Parent 6aac XY-C1 #46220546274 was still in Build at last check; do not claim current-source L3.
- No physical-router L4 verification is claimed.

## Exact first action for the next GPT

1. Check exact-head LPRng SIGCHLD regression, Process lifecycle, inventory, NVRAM, AI docs and XY-C1 runs; inspect the first failing step and fix it atomically.
2. Recheck parent 6aac XY-C1 #46220546274; report only the result attached to that SHA.
3. Continue userland signal-safety and bounded wait/read review, choosing new production defects rather than re-auditing completed PPPD/UQMI work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, exact-head Actions, verification boundaries, blockers and the first action for the next GPT. If each checkpoint fact and first action is already accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must be committed as one atomic main commit after source and regression changes are complete. Create all blobs, one tree and one commit, then update main non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, run its tests, check exact-SHA Actions and leave an accurate first task here. Do not modify the frozen backup or ask the user what to do next.
