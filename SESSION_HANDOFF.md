## Current repository state

- Development remains main-only. CheckPC production fix is committed at `e664626c862ae104938527298cab682e15158792`; this follow-up adds deny-stat, caller-buffer restoration and EEXIST-to-file regression cases.
- Parent main SHA: `e664626c862ae104938527298cab682e15158792`. Exact parent CheckPC workflow #47660294481 completed PASS, including original Checkread and Checkwrite checks, CheckPC source contract, GNU89 sanitizer compile and CheckPC regression runtime. Exact parent XY-C1 #47660294475 remained IN_PROGRESS in Build XY-C1 at last poll; TRX verification and artifact upload were still pending.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to its exact live main SHA and inspect the exact-head LPRng Checkread/Checkwrite/CheckPC Actions run. The expanded permission-denied, caller-buffer preservation and raced-regular-file regressions must PASS.
2. Inspect the XY-C1 run for THIS COMMIT. The workflow path filter includes `trunk/user/LPRng/**`; however the current LPRng Makefile excludes `checkpc` from `TARGET` and active `ALL_OBJS`, so do not infer that the CheckPC translation unit was cross-compiled.
3. Continue the highest-priority caller-backed reliability task from the roadmap. Preserve the frozen backup.

## Verification boundary

- The production CheckPC recursive-directory fix passed local GNU89 `-Wall -Wextra -Werror` plus ASan/UBSan host regression and exact parent LPRng Actions #47660294481.
- The expanded host regression also passed locally with ASan/UBSan. The exact-head LPRng workflow for THIS COMMIT is pending at publication.
- Parent XY-C1 #47660294475 was still building when last checked; TRX and artifact were pending. Recheck exact-head XY-C1 before claiming firmware L3.
- The `checkpc` executable is excluded from the current package `TARGET` / active `ALL_OBJS`; host tests/source contracts cover the utility policy/wrapper, but are not an L3 firmware-build claim. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup, resolve THIS COMMIT to its full SHA, then inspect its exact-head LPRng Actions job and XY-C1 run. Diagnose any test or source-contract failure from that exact run before selecting another source fix. Keep CheckPC host verification distinct from firmware L3 and physical-router L4.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
