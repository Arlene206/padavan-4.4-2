## Current repository state

- Main-only continuous development. CheckPC production fix `e664626c862ae104938527298cab682e15158792` and expanded host regression follow-up `b7b28de504d3cefa55b11c87e6b50dc05b4c0bc2` are ancestors; exact LPRng Checkread/Checkwrite/CheckPC Actions #47660874787 completed SUCCESS on the latter.
- IGMPproxy patch 103's initial exact-head run #47661043860 failed on malformed hunk counts. Commit `01837ece6b1b0cdcb257b372f5f9675f717c675a` made the first correction, but follow-up review found the second function's declaration hunk still had an incorrect old/new count and two new-side offsets omitted the first declaration insertion. THIS COMMIT corrects the remaining hunk accounting and adds a checker-side hunk parser.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent exact IGMPproxy run #47661436093 on `01837ece6b1b0cdcb257b372f5f9675f717c675a` was IN_PROGRESS at last poll. It cannot validate THIS COMMIT.
- Parent XY-C1 #47661436101 also targets firmware source SHA `01837ece6b1b0cdcb257b372f5f9675f717c675a`; recheck its Build/TRX/artifact independently.

## Active task

1. Resolve THIS COMMIT to live main and inspect its exact-head IGMPproxy workflow. Require patches 100–103 to apply, patched production sources to compile, GNU89 ASan/UBSan policy regression to pass, and all six ioctl failure/output-order source contracts to pass.
2. Recheck XY-C1 #47661436101 only for its own firmware source SHA `01837ece6b1b0cdcb257b372f5f9675f717c675a`. Do not claim L3 without Build, TRX verification and artifact upload all passing on one exact production SHA.
3. Continue a distinct caller-backed reliability slice while Actions are pending. Preserve the frozen backup.

## Verification boundary

- CheckPC #47660294481 and expanded CheckPC #47660874787 both PASS; the latter includes denied stat, mutable path restoration and EEXIST-race-to-file cases.
- IGMPproxy run #47661043860 FAILED before compile/tests due malformed patch hunk accounting. The intermediate correction's #47661436093 is not a result for THIS COMMIT and was still IN_PROGRESS at last poll.
- XY-C1 #47661436101 for source SHA `01837ece6b1b0cdcb257b372f5f9675f717c675a` was IN_PROGRESS at last poll; no L3 claim for THIS COMMIT.
- LPRng `checkpc` remains excluded from the current package `TARGET` / active `ALL_OBJS`; its host regression/source contract is not an L3 firmware-build claim. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup, resolve THIS COMMIT to its full SHA, then inspect its exact-head IGMPproxy workflow. Diagnose any patch-application, production compile, sanitizer or source-contract failure from the exact job logs. Recheck XY-C1 #47661436101 for its own SHA only; do not transfer results to this commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
