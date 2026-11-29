## 2026-11-29 — LPRng bounded control-file write checkpoint

- Parent main SHA: `447e76bcf4b958ec2af360c50ba125163df88cc2`. Prior LPRng run #46258622296 on this exact parent passed after fixing the parser edge-test expectation and matching source-check token.
- Confirmed risk: active Broadcom `-DTEST_WRITE` `Receive_job()` stores control-file data through `Link_file_read()` to `temp_fd` with `writetimeout == 0`. Legacy zero-timeout `Write_fd_len()` loops while `write() >= 0`; a zero-byte result for a non-empty chunk leaves the remaining length unchanged and can spin indefinitely. New helper finishes short writes, retries up to eight consecutive `EINTR` results (reset after progress), and reports `EIO` for zero / over-reported results. Positive write-timeout and printer-data paths remain unchanged.
- Local GNU89/`-Wall -Wextra -Werror` ASan/UBSan bounded-write regression: PASS (short writes, EINTR recovery and storm bound, zero progress, preserved fatal errno, over-reported write and invalid inputs).
- Parent exact-head LPRng run #46258622296 PASS. Parent XY-C1 #46258520541, NVRAM #46258520508 and Process #46258520507 were still in progress/pending when last checked; those results are not transferable to this new source SHA.
- Prior LLMNR TCP regression #46257668195 PASS on `546b542...`; NVRAM #46257807419, Process #46257807422, AI docs #46257807427 and LPRng #46257807454 PASS on `d410868...`. No same-source XY-C1 Build/TRX/artifact completion is recorded.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. Legacy PR #1 remains closed/unmerged.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development on `main`.
- Startup recovery completed once; do not repeat bootstrap or completed module audits.
- Active engineering slice: make the LPRng control-file local-temp write loop bounded when no write timeout is configured.

## Active task

1. Inspect this commit's exact-head LPRng SIGCHLD/file-transfer regression first. Fix the first causal failure only.
2. Inspect XY-C1 Build/TRX/artifact for the exact production-source SHA. L3 requires all three steps to pass on the same SHA.
3. Record final outcomes for prior XY-C1 #46258520541 (`0bb1ca8...`) and previous build #46257807430 (`d410868...`) against their own SHAs.
4. Continue the next independent LPD/userland stability defect without redoing the LLMNR, parser, NVRAM, Process or AI audits already completed.

## Verification boundary

- New bounded local-spool writer harness: PASS locally under GNU89/`-Werror`/ASan/UBSan.
- New production-callsite/source contract and exact-head LPRng Actions: PENDING.
- Exact-source XY-C1 Build/TRX/artifact: PENDING; no L3 result claimed.
- L4: NOT VERIFIED; no physical printer/router result claimed.

## Exact first action for the next GPT

Fetch live `main`, inspect the exact `LPRng SIGCHLD reaper regression` run for this commit, then inspect the matching XY-C1 Build/TRX/artifact steps. Continue with a distinct LPD/userland stability defect without restarting the startup audit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare the active source SHA, exact-head CI transitions and first independent next action before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit.

Compare live main and the product-source SHA before ending. Update this file only when the active task, validation, blocker or first action materially changes. Do not make docs-only commits for routine CI transitions.

# Cross-session execution mandate

Continue the same authorized development work without asking what to do next or requesting repeated authorization. For each logical fix, inspect callers and error paths, add regression tests, run tests and publish one atomic main commit. For multi-file changes, create all blobs, one complete tree based on the fetched main tree, and one commit with the fetched main SHA as its sole parent; update main using non-forced compare-and-swap against that exact parent. Never force-push, create development branches/PRs or modify the frozen backup. Pending Actions do not block independent tasks. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave an accurate first next action. Never claim unrun tests, artifacts or hardware validation.
