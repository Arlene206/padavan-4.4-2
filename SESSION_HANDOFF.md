# Active session update — bound PPPD prompt and synchronous child waits

## Current repository state

- Repository: Arlene206/padavan-4.4-2; development branch main; parent SHA for this source slice: a39c39e6c649b5b8fadd372205fa6031f4494be8.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only and unchanged.
- Startup protocol and root handoff were recovered once. Do not repeat the startup audit.
- UQMI/libubox child reaper source e83e2155d9a07a090d229b3c2b136ef29da6a525 is L3 VERIFIED: exact-source USB WDM/NDIS #46218657303, Process inventory #46218657159, NVRAM #46218657172 and XY-C1 #46218657178 (Build/TRX/artifact) PASS; AI docs #46218797319 passed on docs-only descendant bdcb90c526bbd287cb79931c3f2380987a13b373.

## Active task

PPPD synchronous child waits:
- Earlier source commit e816f8b7ebf495dcb9e8fd7349d5c9df5c7974c5 capped PAP passprompt pipe-read and exact-child wait EINTR retries at eight, fail-closed, with GNU89/Werror/UBSan local coverage and Process regression PASS.
- New defect: main.c::device_script() and blocking run_program(..., wait=1) still had raw unbounded exact-child waitpid() EINTR loops.
- This slice reuses the existing eight-retry helper at both sites while preserving fatal-on-error behavior, exact child tracking, forget_child() and conn_running accounting. The source checker forbids raw waitpid calls outside the single syscall adapter.

## Verification boundary

- Parent e816 exact Actions: Process lifecycle regression #46219613882 PASS; Process source inventory #46219613947 PASS; NVRAM audit #46219613901 PASS. XY-C1 #46219613874 was still running Build at last check; TRX/artifact not yet confirmed.
- AI docs #46219795231 on docs descendant a39 failed because the handoff omitted the exact conditional-commit sentence required by the validator. The sentence and mandatory cross-session phrases are restored here; check the new exact-head AI run.
- The passprompt policy test passed locally under GNU89/-Wall -Wextra -Werror and UBSan. Local ASan execution was blocked by this container's runtime ordering, but the exact e816 Process Actions passed. This slice's exact-source test/checker is pending Actions.
- No current-source full MIPS/uClibc build or physical-router L4 verification is claimed until exact XY-C1 Build, TRX and artifact upload all pass.

## Exact first action for the next GPT

1. Check exact-head Process lifecycle regression, AI handoff documentation contract, NVRAM audit and XY-C1 Actions; fix causal failures on main without waiting on unrelated pending jobs.
2. If XY-C1 on the exact source SHA completes Build/TRX/artifact, record L3; otherwise keep firmware verification pending.
3. Continue the targeted waitpid/pipe-I/O review across remaining PPP/network daemons, selecting only new production defects.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST compare live main, exact-head Actions, the verification boundary, blockers and the exact first action for the next GPT. If the checkpoint facts and first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

For every logical slice, create all blobs, one tree and one commit, then perform one non-forced compare-and-swap against the exact main parent SHA. The work must be one atomic main commit. Before context exhaustion, complete a safe slice, run its tests, check exact-SHA Actions and leave the next concrete task here. Do not modify the frozen backup or ask the user what to do next.
