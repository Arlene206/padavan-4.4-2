# Active session update — bound shared stdio EINTR retries

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; parent for this source slice: `e3d809c48323d70463f153896217eaeaf85d1968`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and is read-only.
- Startup protocol and previous project handoff were recovered once; do not repeat the audit.
- Completed source work includes bounded EINTR on USB printer exec pipes, storage/Samba/Optware, XUPnP and persisted time, watchdog/firewall procfs, LAN auth/RWFS Optware and OpenVPN PID-file readers.
- The previous handoff size and case-sensitive phrase failures were corrected. Required exact rules remain: `one atomic main commit` and `Before context exhaustion`.

## Active task

Shared `shutils.c` file/stdio I/O:
- `fd2str()` now calls the shared bounded `process_io_read()` helper instead of an unbounded read/EINTR loop.
- `safe_fread()` and `safe_fwrite()` now use a bounded consecutive-EINTR budget, reset only after positive transfer progress, and clear errno before each stream operation.
- A dedicated GNU89/Werror ASan/UBSan regression and source-contract workflow verify retry-budget progress reset and all three production call sites.

## Verification boundary

- The shared bounded retry helper already passed Storage/Samba/EAPOL/Watchdog/Firewall workflows. OpenVPN server lifecycle #46216461748 and OpenVPN client-secret #46216461712 passed on source c6fb3cc.
- AI handoff correction run #46216328275 passed before the later OpenVPN handoff rewrite; c6fb3cc's AI run #46216461646 failed because the phrase `Before context exhaustion` was omitted, and the follow-up documentation fix e3d809c is being validated.
- Previous source bd3b88a's NVRAM audit passed; XY-C1 #46215951921 was still building at last poll. Do not claim firmware L3 until same-SHA Build, TRX and artifact upload all pass. No physical router L4 claim.

## Exact first action for the next GPT

1. Check this commit's exact-SHA shared stdio workflow and AI handoff workflow; repair any causal failure.
2. Continue scanning shared userland and subsystem code for blocking I/O loops that can spin indefinitely, while keeping the backup frozen.
3. For any firmware source claim, require XY-C1 Build, TRX verification and artifact upload PASS on one exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Every logical task must produce one atomic main commit. Before context exhaustion, finish a safe slice, publish all changed blobs in one complete Git tree and commit, then update main non-forced against its exact expected parent SHA and record exact tests, Actions and verification boundary.
