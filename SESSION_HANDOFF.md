# Active session update — bound PPPD and Ralink 802.1X child waits

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`. The Ralink 802.1X atomic slice is based on parent `02c8215e8c169bb205af29c94bf0af1239ee4937`; fetch live `main` before any further change.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Startup protocol and root handoff were recovered once. Do not repeat the startup audit.
- UQMI/libubox child reaper source `e83e2155d9a07a090d229b3c2b136ef29da6a525` is L3 VERIFIED: exact-source USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 #46218657178 (Build/TRX/artifact) PASS; AI docs #46218797319 passed on docs-only descendant `bdcb90c526bbd287cb79931c3f2380987a13b373`.
- PPPD passprompt source `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5` also reached L3: Process regression #46219613882, inventory #46219613947, NVRAM #46219613901 and XY-C1 #46219613874 (Build/TRX/artifact) PASS. Hardware L4 is not claimed.

## Active task

Bounded process waits across PPPD and wireless authentication:
- PPPD passprompt pipe I/O and exact-child wait were bounded in `e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5`.
- PPPD synchronous `device_script()` and `run_program(..., wait=1)` exact-child waits were switched to the shared eight-EINTR policy in `02c8215e8c169bb205af29c94bf0af1239ee4937`.
- New production defect: both Ralink 802.1X startup failure branches synchronously reaped the exact authenticator child with unbounded EINTR loops. This slice adds an eight-interruption policy to `auth_startup_handshake.h`, keeps exact-child semantics and original readiness errors, logs reap failures rather than spinning, and extends the existing C regression suite.
- The Process workflow's inline source contract is strengthened to enforce bounded waits and preserve the syscall adapter.

## Verification boundary

- Parent 02c821 exact Actions: Process inventory #46220138832, VPN lifecycle #46220138868, NVRAM #46220138830 and AI docs #46220138814 PASS. Process regression #46220138816 FAILed because `check_pppd_reap_wait.py` selected the new forward declaration instead of the adapter definition; the checker now anchors on the full definition. XY-C1 #46220138827 was still running Build at last check; TRX/artifact pending.
- Parent e816 exact Process regression #46219613882 and XY-C1 #46219613874 (Build/TRX/artifact) PASS; its PPPD policy test is ASan/UBSan-covered in CI. The local ASan runtime ordering prevented local execution, but the GitHub Actions run succeeded.
- Local standalone mirror of the new 802.1X wait policy passed GNU89/`-Wall -Wextra -Werror` and UBSan. The exact combined 802.1X startup-handshake C test and workflow source contract must pass on this slice's exact SHA.
- No full current-source MIPS firmware validation or physical-router L4 claim until exact XY-C1 Build/TRX/artifact all pass.

## Exact first action for the next GPT

1. Check exact-head Process lifecycle regression, Process inventory, AI documentation contract, NVRAM audit, VPN lifecycle and XY-C1 for the Ralink 802.1X commit; inspect any first failing step and fix it atomically.
2. Recheck parent 02c821 XY-C1 #46220138827; update L3 claims only if that exact Build/TRX/artifact completes.
3. Continue remaining cross-userland waitpid/read call-site review, selecting new source defects rather than repeating completed PPPD/UQMI work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, exact-head Actions, validation boundaries, blockers and the first action for the next GPT. If every checkpoint fact remains accurate, do not rewrite files or create a no-op commit.

# Cross-session execution mandate

Every logical task must be committed as one atomic main commit after source and regression changes are complete. Use Git data APIs to create all blobs, one tree and one commit, then a non-forced compare-and-swap using the exact parent SHA. Before context exhaustion, finish a safe slice, run tests, check exact-SHA Actions and leave an accurate next task. Do not modify the frozen backup or ask the user what to do next.
