# Active session update — bound PPPD SIGCHLD child reaping

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; source baseline for this slice: `30d502502fabcdaf1c6a3f639436d1818aa32206`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only.
- Startup protocol and prior handoff were recovered once; do not repeat the audit.
- Bounded-I/O work already landed across USB printer exec pipes, RC storage/Samba/Optware, XUPnP, watchdog/firewall procfs, LAN auth/RWFS Optware, OpenVPN PID-file readers and shared shutils stdio.
- Samba passdb child wait was fixed in `30d502502fabcdaf1c6a3f639436d1818aa32206`: exact-SHA Samba regression #46217580750 PASS and AI handoff #46217580689 PASS. Process lifecycle regression #46217580664, Process inventory #46217580794, NVRAM #46217580795 and USB storage #46217580703 PASS on the same SHA. Process inventory artifact reports 10,111 tracked tree entries, 6,863 text blobs scanned and 171 lexical wait/reap occurrences (94 files); this is a lexical inventory, not a call graph.
- Exact-SHA XY-C1 run #46217580687 was still executing the firmware Build step at last poll; TRX and artifact upload remain unverified until that run completes.

## Active task

PPPD child reaper:
- In `trunk/user/pppd/ppp-2.4.7/pppd/main.c`, `reap_kids()` previously called raw `waitpid(-1, ..., WNOHANG)`. If that call was interrupted after the `got_sigchld` flag had been cleared, the reaper returned without another trigger; the exited child could remain a zombie and `n_children` stale.
- The new `pppd_wait_retry_policy.h` caps consecutive EINTR retries at eight while preserving normal child, no-child and non-EINTR results.
- On exhaustion the reaper schedules a one-second timeout; the callback re-arms `got_sigchld` so the main event loop retries without a hot loop or dependence on another child exit.
- GNU89/Werror ASan/UBSan policy regression covers retry-budget success, retry exhaustion, non-EINTR error, no-ready-child and missing-callback cases. The process-lifecycle workflow now runs the C regression and source integration contract.

## Verification boundary

- Local bounded PPPD wait-policy regression: PASS with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. Full pppd firmware build and exact-source workflow are pending.
- On source baseline `30d5025`: Samba #46217580750, AI handoff #46217580689, Process lifecycle #46217580664, Process inventory #46217580794, NVRAM #46217580795 and USB storage #46217580703 PASS. XY-C1 #46217580687 still in Build at last poll; do not claim TRX/artifact or L3 until completed on one exact SHA.
- No physical-router L4 claim.

## Exact first action for the next GPT

1. Check exact-source Process lifecycle, AI handoff and XY-C1 Build/TRX/artifact results for this PPPD reaper commit; diagnose and fix any causal failure.
2. Continue the process-lifecycle inventory review, prioritizing production daemons and distinguishing live source from tests, documentation and vendored code; then continue shared userland stability/security work.
3. Keep the backup frozen and do not repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Every logical task must produce one atomic main commit. Before context exhaustion, finish a safe slice, publish all changed blobs in one complete Git tree and commit, then update main non-forced against its exact expected parent SHA and record exact tests, Actions and verification boundary.
