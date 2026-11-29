# Active session update — fail closed on PPPD passprompt child failures

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; source baseline for this slice: `61a8c7d857d1a22d1ca186b566b45c4aaaac5c57`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only.
- Startup protocol and prior handoff were recovered once; do not repeat the audit.
- Bounded-I/O fixes already landed across USB printer exec pipes, RC storage/Samba/Optware, XUPnP, watchdog/firewall procfs, LAN auth/RWFS Optware, OpenVPN PID-file readers and shared shutils stdio.
- Samba passdb child wait: `30d502502fabcdaf1c6a3f639436d1818aa32206`; Samba #46217580750 and AI #46217580689 PASS, plus same-SHA Process #46217580664, inventory #46217580794, NVRAM #46217580795 and USB storage #46217580703 PASS.
- PPPD SIGCHLD reaper fix: `29cba0975592c4c7b1a96c109ea2415cc02c5135`; AI #46218083133, VPN lifecycle #46218083116 and process inventory #46218083171 PASS. Process #46218083254 was cancelled after checker correction moved main; replacement exact-main run #46218131285 for `61a8c7d` was still running. NVRAM #46218083174 and XY-C1 #46218083135 on `29cba097` were still active; XY was in Build. No TRX/artifact or L3 claim yet.

## Active task

PPPD external PAP password prompter:
- `plugins/passprompt.c` left `wstat` uninitialized when `waitpid(kid, ...)` failed with a non-EINTR error, then evaluated wait-status macros and returned success. Signalled or nonzero-exit child results were also warned about but accepted.
- The diagnostic used `WEXITSTATUS(status)`, which references pppd's unrelated global exit status rather than the prompter child.
- The fix retains the exact waitpid result, rejects any non-child result before reading `wstat`, and accepts a password only after normal exit with status zero.
- Added GNU89/Werror ASan/UBSan host policy tests for success, nonzero exit, signal termination and failed wait, plus a source contract and process-lifecycle workflow integration.

## Verification boundary

- Local passprompt policy regression: PASS with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- The exact source-integration/process workflow for this passprompt change is pending. No full MIPS plugin build is claimed.
- PPPD reaper policy regression passed locally with GNU89/Werror/ASan/UBSan. Exact Process run #46218131285 for its checker-only descendant was still in progress at last poll; XY-C1 #46218083135 on production SHA `29cba097` was in Build; TRX/artifact not confirmed. NVRAM #46218083174 was also in progress.
- No L3 until one exact SHA has XY-C1 Build, TRX and artifact upload PASS. No physical-router L4 claim.

## Exact first action for the next GPT

1. Check this passprompt commit's exact Process lifecycle and AI handoff Actions; fix any real source, test or checker failure.
2. Recheck XY-C1 Build/TRX/artifact and NVRAM for `29cba097`; if pending, proceed with other independent process-lifecycle inventory candidates, especially production VPN/tunnel daemons.
3. Keep the backup frozen and do not repeat completed audits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Every logical task must produce one atomic main commit. Before context exhaustion, finish a safe slice, publish all changed blobs in one complete Git tree and commit, then update main non-forced against its exact expected parent SHA and record exact tests, CI status and verification boundary.
