# Active session update — LPRng signal, listener and stream-I/O hardening

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; develop on `main` only. The prior `waitsock()/RECV()` readiness fix is source SHA `b1ecdc87a1999061d6bee3f1892c6cfcd32b6802`; this listener FD_SETSIZE follow-up is committed atomically on top of it. Fetch live main before further changes.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, read-only.
- Startup protocol, handoff, roadmap, dev log, XY-C1 discussion context, backup note, branch inventory and legacy PR #1 have already been recovered once. Do not repeat recovery.
- Previously verified L3 work: UQMI/libubox reaper `e83e2155d9a07a090d229b3c2b136ef29da6a525` with USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172, XY-C1 Build/TRX/artifact #46218657178 and AI docs #46218797319 PASS; PPPD passprompt `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` with Process #46219613882, inventory #46219613947, NVRAM #46219613901 and XY-C1 #46219613874 PASS; Ralink 802.1X bounded reaping `6aacfe983a20d076fa8b8b7bac1efa067d57dd66` with Process #46220546273, inventory #46220546278, NVRAM #46220546272, AI #46220546264 and XY-C1 #46220546274 PASS.

## Active task

The active task is CI integration repair for the LPRng hardening already on main. Exact-head workflows identified three concrete issues: (1) the Process umbrella PID-file test needs the shared-source include path for `process_io_retry_policy.h`; (2) the LPRng static checker was still anchoring listener validation to a source comment removed when the guarded listener block was implemented; and (3) the handoff omitted the literal accuracy-checkpoint and Active task contract required by the repository's AI documentation checker. This slice fixes only those integration/contract regressions; it does not change firmware runtime code.

Once these are corrected, continue the next distinct stability issue outside the completed LPRng slices, while checking the new SHA's own LPRng, Process, inventory, NVRAM, AI-doc and XY-C1 Actions. No parent-SHA green result substitutes for current verification.

## LPRng source work completed in this stream

Active target is `trunk/user/LPRng/src/src/common/lpd.c` (`LPD_OBJS=lpd.o`); alternate `lpd_lisa.c` is intentionally untouched.

1. SIGCHLD handler only records a `sig_atomic_t` notification and preserves errno; child draining, printer status writes, historical grace sleep and callbacks run in main context with bounded WNOHANG reaping.
2. Legacy PID-only fallback reads use shared `process_io_read()` for the primary buffer and overflow probe, with at most eight EINTR retries; strict PID parsing and no-follow/ownership/link-count/mode validation remain.
3. SIGINT/SIGQUIT cleanup uses async-signal-safe `_exit(0)`; SIGUSR2 saves/restores errno around async-signal-safe `kill()`.
4. Raw `copy_stream()` uses bounded shared reads/writes, maps zero-progress writes to EIO, propagates failures, advances partial-write offsets before readiness polling and drains final printer busy state before reporting ONLINE.
5. `waitsock()` validates socket fd range and timeout values before `FD_SET`, rebuilds fd_set/timeval during its eight-interruption select retry loop; `RECV()` fails closed for timeout or readiness errors and uses bounded `process_io_read()`.
6. LPR listener sockets and the optional raw-print listener are checked against `FD_SETSIZE` before the event loop can `FD_SET` them. When raw printing is enabled its listener is included in `nfds`.

The LPRng regression workflow contains callback-injected read/write EINTR success/exhaustion/EIO tests and a Python source contract for PID fallback, raw stream, signal handlers, `waitsock()`, `RECV()` and listener FD bounds. The C policy suite is compiled with GNU89/Werror/ASan/UBSan.

## Verification boundary

- Source `14ace89f8a688dae8b957f1ce3360c5390eecbe9`: LPRng #46222083638, Process #46222083660, inventory #46222083639, NVRAM #46222083637, AI #46222083631 and XY-C1 #46222083661 were queued/pending at last observation.
- Source `6416ae26c9e58f043c9dde4084a9c43b3d3d1f40`: the exact head SHA Actions query returned no runs at last observation; that absence is not a PASS.
- Source `b1ecdc87a1999061d6bee3f1892c6cfcd32b6802`: its exact-head Actions query also returned no rows at last observation. This FD-listener follow-up now requires fresh exact-head LPRng/Process/inventory/NVRAM/AI/XY-C1 checks. No L3 or physical L4 claim is made.

## Exact first action for the next GPT

1. Fetch current main SHA and query Actions by exact `head_sha`; inspect LPRng source-contract/C policy, Process regression/inventory, NVRAM, AI docs and XY-C1 Build/TRX/artifact. Investigate failed logs; work on independent tasks while jobs remain pending.
2. Continue whole-userland descriptor/signal-safety review with actual production callsites (including other `FD_SET` / `select` users), then check other raw socket and printer I/O paths. Do not repeat completed LPRng code.
3. No physical-router tests have been run in this session.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST perform an end-of-session accuracy checkpoint: inspect live main, exact-head Actions, verification boundaries, blockers and the first action for the next GPT. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Every logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main non-forced with the exact expected parent SHA. Before context exhaustion, finish a tested safe slice and leave an accurate first action for the next GPT. Never modify the frozen backup or ask the user to choose the next task.
