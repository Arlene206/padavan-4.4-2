# Active session update — preserve UQMI child reaping after interrupted waitpid

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; source baseline for this slice: `05eb9992d2b3e79212266807521ead9a3d17114e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only.
- Startup protocol and earlier handoff were recovered once; do not repeat those audits.
- Main history includes bounded-I/O/process fixes for USB printer exec pipes, RC storage/Samba/Optware, XUPnP, watchdog/firewall procfs, LAN auth/RWFS Optware, OpenVPN PID-file reads, shared shutils stdio, Samba child waits, PPPD SIGCHLD reaping and PPPD PAP passprompt child-status handling.
- PPPD reaper: source fix `29cba0975592c4c7b1a96c109ea2415cc02c5135`; AI #46218083133, VPN lifecycle #46218083116 and inventory #46218083171 PASS. Process validation run #46218131285 on checker-only descendant `61a8c7d` PASS. XY-C1 #46218083135 remained at Build last checked; TRX/artifact not yet confirmed.
- PPPD passprompt fail-closed fix: current parent `05eb9992d2b3e79212266807521ead9a3d17114e`; AI handoff #46218406571 PASS. Process #46218406560 and inventory #46218406548 were in progress; NVRAM #46218406627 was in progress. Local GNU89/Werror/ASan/UBSan regression PASS; full MIPS plugin build not claimed.

## Active task

UQMI/libubox child reaper:
- `trunk/user/uqmi/libubox/uloop.c::uloop_handle_processes()` cleared `do_sigchld` before calling raw `waitpid(-1, ..., WNOHANG)`. If waitpid returned EINTR, the reaper returned with no retry/deferred event, potentially leaving a child zombie and its registered process callback uncalled indefinitely.
- The fix bounds consecutive EINTR retries at eight and schedules a one-second uloop timeout on exhaustion; the timeout callback re-arms `do_sigchld`, so recovery doesn't depend on a second child exit and doesn't busy-spin.
- Added callback-driven GNU89/Werror ASan/UBSan tests for budget, exhaustion, ECHILD, no-ready-child and missing callback, plus a source-contract checker and USB-modem workflow integration.

## Verification boundary

- Local UQMI/libubox wait-policy C regression: PASS with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- Exact-source USB modem lifecycle/workflow and full MIPS UQMI/libubox build are pending.
- On `05eb999`, AI handoff #46218406571 PASS; Process lifecycle #46218406560, Process inventory #46218406548 and NVRAM #46218406627 were in progress at last poll.
- No L3 unless same-source XY-C1 Build, TRX and artifact upload all PASS. No physical-router L4 claim.

## Exact first action for the next GPT

1. Check this UQMI reaper commit's exact USB modem workflow/source-contract and AI documentation runs; fix any causal failures.
2. Poll the passprompt exact Process/inventory/NVRAM runs and the PPPD-source XY-C1 build/TRX/artifact; continue an independent production wait/reap audit while jobs run.
3. Keep the backup frozen; don't repeat the startup audit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; documentation edits are conditional. Every session MUST compare this checkpoint against live source SHA, exact-head Actions, validation boundary, blockers and first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Every logical task must produce one atomic main commit. Before context exhaustion, finish a safe slice, publish all changed blobs in one complete Git tree and commit, then update main non-forced against its exact expected parent SHA and record exact tests, CI status and verification boundary.
