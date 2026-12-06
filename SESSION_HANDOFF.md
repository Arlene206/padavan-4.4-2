## Current repository state

- Live main parent: `575c0160ad36ae97b27b0ef7b7fb886d9fd8ad06`; this change is an atomic MTD writer reliability slice. CheckPC recursive lock-directory fixes and expanded regression are ancestors; exact LPRng Checkread/Checkwrite/CheckPC run #47660874787 PASS.
- IGMPproxy patch 103 hunk correction and parser guard are at `7c991a901b091f7e287e666254e2ee2a9ae6aab1`; exact-head run #47661584039 completed SUCCESS including patch application, production compile, GNU89 ASan/UBSan regression and source contract.
- XY-C1 run #47661584179 targets firmware SHA `7c991a901b091f7e287e666254e2ee2a9ae6aab1`; latest observation: Build XY-C1 in progress, TRX verification and artifact upload pending. This MTD source change requires a fresh exact-head firmware run for L3.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to its exact main SHA and inspect its MTD storage save/retry Actions run. Require the bounded absolute-seek tests, JFFS2 output regression and source contract to PASS.
2. Inspect XY-C1 for THIS COMMIT's exact firmware SHA. Build, TRX verification and artifact upload must all pass on that same SHA before claiming L3.
3. Continue distinct caller-backed source fixes while CI is pending. Preserve the frozen backup.

## Verification boundary

- IGMPproxy exact-head #47661584039 on `7c991a901b091f7e287e666254e2ee2a9ae6aab1` PASS. Historical malformed-hunk attempts #47661043860 and #47661436093 were superseded by that exact successful run.
- Local MTD absolute-seek regression passed GNU89 `-Wall -Wextra -Werror` + ASan/UBSan: transient EINTR recovers, persistent EINTR is bounded, hard errors are not retried, exact offset/overflow validation remains, and relative SEEK_CUR remains single-shot. Integrated MTD Actions for THIS COMMIT pending at publication.
- XY-C1 #47661584179 on the parent firmware SHA `7c991a901b091f7e287e666254e2ee2a9ae6aab1` was in Build at the last poll; that parent run does not validate this source change. No L3 claim.
- LPRng `checkpc` remains excluded from active package `TARGET` / `ALL_OBJS`; host testing is not an L3 claim. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to its full SHA, and inspect exact-head MTD storage save/retry Actions. Diagnose seek sanitizer, JFFS2 regression or source-contract failures from that exact run. Inspect XY-C1 only against its own source SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
