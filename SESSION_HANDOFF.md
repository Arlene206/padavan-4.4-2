## Current repository state

- Parent main SHA: `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Source fix `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` adds fresh checked readback before manual radio/guest runtime reconciliation after ambiguous NVRAM setter failures; original setter errno remains primary.
- Exact-head Wireless run #47663977003 FAILED on `d1d1abb`: the C policy test binary printed `Wireless radio and interface lifecycle policies: PASS`, but the final Python source-contract script stopped at `IndentationError: unexpected indent` on `wan_start` (line 358). THIS COMMIT corrects indentation and restores related source assertions; corrected Wireless validation is pending.
- Exact-head AI docs #47663977276 FAILED because `REFACTOR_ROADMAP.md` was 131,624 bytes, 552 bytes over its 131,072-byte hard limit. THIS COMMIT removes a redundant recap and compresses completed historical notes; the roadmap is now below 129,900 UTF-8 bytes.
- Process inventory #47663976974 PASS on `d1d1abb`. XY-C1 #47663976954 is building on `d1d1abb`; TRX verification and artifact upload were pending at last poll. NVRAM transaction audit #47663976962 was still running.
- Parent MTD workflow #47663201248 PASS on `ae1e573395472925ce58d8070106d9ba42367c2e`; completed MTD work is not being re-audited.

## Active task

1. Resolve THIS COMMIT to exact main SHA. Require corrected Wireless policy/runtime tests and both manual radio/guest source-contract sections to PASS; inspect AI docs and Process exact-head results.
2. Check the matching XY-C1 Build, TRX verification and artifact upload on THIS exact production SHA. No L3 claim unless all three pass on one SHA.
3. While CI is pending, continue another independent caller-backed fix; do not re-audit MTD or modify the frozen backup.

## Verification boundary

- Wireless runtime code and policy regression: C test binary printed PASS, but overall #47663977003 FAILED because the Python source-contract script had an indentation error. The corrected source contract has not yet run.
- AI docs #47663977276 failed only the roadmap hard-size guard (131,624 > 131,072 bytes); this commit keeps the roadmap below 129,900 UTF-8 bytes. Exact-head AI docs rerun pending.
- Process inventory #47663976974 SUCCESS on `d1d1abb`.
- XY-C1 #47663976954 on `d1d1abb`: Build in progress; TRX verification and artifact upload pending at last poll. This does not validate a descendant.
- MTD save/load/backup regression #47663201248 SUCCESS on ancestor `ae1e573395472925ce58d8070106d9ba42367c2e`.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup; resolve THIS COMMIT to its exact SHA. Inspect the corrected Wireless run, AI handoff-documentation run and Process inventory. Then inspect the same-SHA XY-C1 Build/TRX/artifact stages; diagnose any new assertion or firmware failure and continue an independent fix while workflows are pending.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
