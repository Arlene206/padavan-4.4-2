# Active session update — LPRng signal-safe reaping and bounded legacy PID reads

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; all development is on `main`. The previous LPRng SIGCHLD source/test milestone is `a17d8c1abc4dd9242f07ff3d082062e3ba6f8c76`; main subsequently received a docs-only handoff commit `85d78fe4ce0501f1996c8c6a05fde79bcf0df8a1`. This follow-up is committed atomically on top of that docs tip; always fetch the live ref before proceeding.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and read-only. Do not touch it.
- Startup protocol, active handoff, roadmap, development log, XY-C1 discussion context, branch inventory, legacy PR #1 and Actions state have been recovered once. Do not repeat the startup audit.
- UQMI/libubox reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525` is L3 VERIFIED: USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 Build/TRX/artifact #46218657178 PASS; AI docs #46218797319 PASS on docs-only descendant.
- PPPD passprompt source `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` is L3 VERIFIED: Process regression #46219613882, inventory #46219613947, NVRAM #46219613901 and XY-C1 #46219613874 Build/TRX/artifact PASS.
- PPPD synchronous wait source `02c8215e8c169bb205af29c94bf0af1239ee4937` passed XY-C1 #46220138827; its initial Process regression #46220138816 exposed a checker selector bug, corrected in descendant `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`.
- Ralink 802.1X bounded startup-reap source `6aacfe983a20d076fa8b8b7bac1efa067d57dd66`: Process regression #46220546273, inventory #46220546278, NVRAM #46220546272 and AI docs #46220546264 PASS; its exact-source XY-C1 #46220546274 is now completed PASS (Build/TRX/artifact), but does not validate later LPRng source.

## Completed LPRng engineering slices

Active firmware target: `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`). The older alternate `lpd_lisa.c` remains untouched.

1. SIGCHLD safety: `sig_child()` now only preserves errno and sets a `volatile sig_atomic_t` notification. Main context atomically consumes the flag with SIGCHLD briefly blocked, then drains children using an eight-EINTR bounded WNOHANG policy. A one-second select timeout bounds notification latency and retry pacing. Printer status writes, the legacy ten-second grace and printer callback run in process context.
2. Legacy PID fallback bounded I/O: `read_lpd_pidfile_legacy()` follows a strict identity reader only for legacy EINVAL-format records. Both the fixed-buffer accumulation read and one-byte overflow probe now use shared `process_io_read()`, limiting each syscall to eight consecutive EINTR retries. Short reads, EOF, overflow detection, strict parsing and existing O_NOFOLLOW/root-owned/single-link/mode checks are preserved.

The second slice adds injected-read regression coverage: exactly eight EINTRs then success; retry exhaustion on the ninth EINTR; and immediate EIO propagation. The LPRng workflow compiles/runs the PID parser + bounded-read test under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan, and asserts both production reads use the shared helper. Push and pull-request path filters remain aligned.

## Verification boundary

For source SHA `a17d8c1abc4dd9242f07ff3d082062e3ba6f8c76`, exact push Actions observed:
- LPRng SIGCHLD regression #46221327235 PASS.
- Process lifecycle inventory #46221327236 PASS.
- Process lifecycle regression #46221327248 PASS.
- AI handoff docs #46221327244 PASS; docs-only descendant AI run #46221409592 PASS.
- NVRAM transaction boundary #46221327287 was IN_PROGRESS at last observation.
- XY-C1 firmware validation #46221327252 was IN_PROGRESS at last observation.
The parent Ralink XY-C1 run #46220546274 later completed PASS, but is not a substitute for the LPRng SHA.

The legacy PID-read follow-up is committed with its executable regression and exact workflow integration. Its exact-head LPRng/Process/inventory/NVRAM/AI/XY-C1 Actions must be checked before declaring this new slice validated. No current-source L3 firmware claim and no physical-router L4 claim.

## Exact first action for the next GPT

1. Fetch live `main`, identify this source/test commit SHA, and inspect push-triggered Actions whose `head_sha` exactly equals it. Check LPRng regression, Process lifecycle regression/inventory, NVRAM boundary, AI docs and XY-C1. Inspect and repair the first causal failure atomically; do not borrow green results from a parent or docs-only SHA.
2. Revisit NVRAM #46221327287 and XY-C1 #46221327252 only to record their final outcomes on their exact `a17d8c1` SHA. Do not treat those ancestor runs as validation of the follow-up commit.
3. Continue the cross-userland signal-safety and bounded read/wait review, selecting a distinct production defect rather than re-auditing the completed PPPD/UQMI/LPRng fixes.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, exact-head Actions, verification boundaries, blockers and the next first action. If all checkpoint facts remain accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must land as one atomic `main` commit: create all blobs, one tree and one commit, then update `main` non-forced with the exact expected parent SHA. Before context exhaustion, finish a safe slice, run its tests, check exact-SHA Actions and leave an accurate first task here. Do not modify the frozen backup or ask the user what to do next.
