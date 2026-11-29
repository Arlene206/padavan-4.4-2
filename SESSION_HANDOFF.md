# Active session update — bound Samba passdb child reaping

## Current repository state

- Repository `Arlene206/padavan-4.4-2`, branch `main`; source parent for this slice: `492b0d6eab7556d26e2b21de7bbe4948bcc0094a`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is read-only.
- Startup protocol and prior handoff were recovered once; do not repeat the audit.
- Completed bounded-I/O slices include USB printer exec pipes, RC storage/Samba/Optware, XUPnP and persisted time, watchdog/firewall procfs, LAN auth/RWFS Optware, OpenVPN PID-file readers, and shared shutils stdio.
- Main source parent `492b0d6`: Shared stdio bounded-I/O #46217035264 PASS; AI handoff #46217035325 PASS; DNS forwarder #46217035360 PASS; GPIO #46217035298 PASS. Other same-SHA checks and XY-C1 remain pending.

## Active task

Samba passdb child wait:
- `samba_run_smbpasswd()` previously retried `waitpid()` on EINTR without a consecutive-interruption bound.
- The new shared child-wait policy retries within `RC_IO_MAX_EINTR_RETRIES`; after exhaustion it temporarily blocks signals, confirms the exact child is still live before signalling its PID, sends SIGKILL, reaps that child, and restores the original signal mask before allowing transaction rollback.
- If signal masking cannot be established, it does not risk signalling a potentially reused PID and still waits for the child to be collected before returning an error.
- A GNU89/Werror ASan/UBSan regression covers ordinary EINTR retries, budget exhaustion/kill/reap, and non-EINTR child-ownership errors. A source contract pins the production adapters and rollback fence.

## Verification boundary

- Local standalone child-wait policy regression: PASS with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. The exact repository test and Samba workflow must still pass on the new source SHA.
- Source parent `492b0d6`: shared stdio #46217035264 and AI handoff #46217035325 PASS; DNS forwarder #46217035360 and GPIO #46217035298 PASS. XY-C1 #46217035296, Process lifecycle #46217035411, legacy wrapper #46217035301, NVRAM #46217035303, HTTPD #46217035289, Process inventory #46217035413 and WAN DHCP #46217035307 were running at the last poll.
- No L3 claim until one exact source SHA completes XY-C1 Build, TRX verification and artifact upload. No physical-router L4 claim.

## Exact first action for the next GPT

1. Check the new source SHA's Samba child-wait workflow, AI handoff, NVRAM/Process checks and XY-C1 Build/TRX/artifact; repair any causal failure.
2. Continue scanning shared userland and subsystem code for concrete unbounded blocking-I/O or lifecycle defects; preserve exact child/process identity and rollback ordering.
3. Keep the backup frozen and do not repeat completed work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare this checkpoint against source baseline, exact-head Actions, validation boundary, blockers and exact first action. If accurate, do not make a documentation-only commit.

## Cross-session execution mandate

Every logical task must produce one atomic main commit. Before context exhaustion, finish a safe slice, publish all changed blobs in one complete Git tree and commit, then update main non-forced against its exact expected parent SHA and record exact tests, Actions and verification boundary.
