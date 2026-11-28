## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the generator executable-mode repair: `ba732e53204f690d799e971e32419ce70a8a3579`; fetch live refs before every subsequent write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only, never modify it.
- PR #1 remains closed and unmerged; CA trust-store/AliDDNS work is represented on main.
- QMI generated-response arena hardening is at `7d67423`; generator duplicate-local correction at `c6d166e`; odd-digit WMS BCD byte-count correction at `066d7fd`; WMS source-contract delimiter fix at `ba732e5`.
- Current generator blob `abc68371bc3e7569d9629d4a131d1c7f557531e9` must remain mode `100755`: the XY-C1 Makefile invokes `data/gen-code.pl` directly, not through `perl`.

## Active task

- Exact XY-C1 builds for `7d67423` and `c6d166e` both reached uqmi compilation and failed when the shell directly invoked `data/gen-code.pl` with exit 126 / `Permission denied`.
- Root cause: the Git tree used mode `100644` for the edited executable generator, losing the original executable bit. This commit restores the same generator blob to Git mode `100755`; there is no source-content change in the script.
- The QMI arena and WMS BCD source work is otherwise covered by successful exact-head USB regression checks. The latest WMS-only follow-up `ba732e5` has USB and AI Actions PASS.

## Exact-head Actions checkpoint

- `7d67423199644d5dee4bdbb82e8202ac48d8329a`:
  - USB modem regression #46164684456: completed / success, including the arena ASan/UBSan test and response-parser source checker.
  - AI handoff #46164684472: completed / success.
  - Process inventory #46164684431: completed / success.
  - NVRAM transaction audit #46164684448: completed / success.
  - XY-C1 #46164684483: completed / failure; job log ends at `/bin/sh: 1: data/gen-code.pl: Permission denied`.
- `c6d166ea6e0d4ba1a1062fe77ae077c65938d196`:
  - USB #46164829541, AI #46164829510, Process #46164829610: completed / success.
  - XY-C1 #46164829528: completed / failure, same executable-mode error.
- `ba732e53204f690d799e971e32419ce70a8a3579`:
  - USB #46165254614: completed / success.
  - AI handoff #46165254612: completed / success.
  - No XY-C1 run was returned for this workflow/docs-only follow-up.
- This executable-mode repair needs exact-head XY-C1 Build, TRX validation and artifact upload; no L3 result is claimed yet.

## Verification boundary

- L1: both failed XY job logs show successful uqmi C compilation through `qmi-message.c`, then direct invocation of `data/gen-code.pl` fails with exit 126. Current tree metadata confirmed mode `100644`; corrected tree sets `100755`.
- L2: exact-head USB WMS and QMI regression suites passed on `ba732e5`. This mode-only fix is checked by the forthcoming firmware build; no local firmware build was run.
- L3: no exact-head XY-C1 build/TRX/artifact PASS yet.
- L4: physical router/modem behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head XY-C1 run for this mode-restoration commit. Confirm Build XY-C1, TRX validation and artifact upload pass; inspect logs if they fail. Also confirm USB/AI checks for the new SHA.
2. Once XY-C1 passes, move on to the next open P1 issue outside the completed uqmi parser/WMS address slices. Do not repeat the QMI frame/arena, WMS index or odd-digit BCD work.
3. Preserve executable modes when constructing future Git trees: do not blindly use `100644` for every path; inspect each path's current mode and preserve `100755` for executable scripts.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live refs, exact-head Actions, validation limits and the first next action. If all remain accurate, leave the handoff untouched and do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for the exact SHA, and leave the next GPT an accurate first action.

- one atomic main commit per logical task; create every blob, one complete Git tree, one commit, then update main with `force:false` and the expected parent SHA.
- PASS continues to the next issue; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never claim tests, firmware artifacts or physical router/modem checks that were not actually run.
