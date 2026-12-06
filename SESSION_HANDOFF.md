## Current repository state

- Main-only continuous development. The IGMPproxy interface-detail ioctl fail-closed patch is present in patch 103; this commit corrects malformed unified-diff hunk counts discovered by exact-head Actions. Resolve the full resulting SHA from live main before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Parent IGMPproxy workflow #47661043860 failed at patch application: the first declaration hunk applied with fuzz, then patch(1) rejected the second hunk as malformed at patch line 24 due incorrect old/new line counts. THIS COMMIT corrects all six interface-ioctl hunk counts; exact-head patch, compile, sanitizer and source-contract results are pending.
- CheckPC #47660294481 PASS and NVRAM transaction-boundary #47660294451 PASS on parent `e664626c862ae104938527298cab682e15158792`. CheckPC regression follow-up `b7b28de504d3cefa55b11c87e6b50dc05b4c0bc2` added permission-denied, path-restoration and EEXIST-to-file race tests.
- XY-C1 #47661043906 was attached to source SHA `7e394e91c7208d7a3756a2cb057277ec223fc861`; poll its Build, TRX verification and artifact-upload steps. No L3 claim until all pass.
- Physical multicast/WAN/router and USB-printer L4 remain NOT VERIFIED.

## Active task

1. Poll exact-head IGMPproxy select/fd-stability workflow for THIS COMMIT; require patch 103 application, production compile, GNU89 ASan/UBSan policy tests and all six ioctl error/output-order source contracts to pass.
2. Poll XY-C1 #47661043906 only for source SHA `7e394e91c7208d7a3756a2cb057277ec223fc861`; require Build, TRX output verification and artifact upload before claiming L3.
3. Continue independent source-backed work while Actions are pending. Preserve the frozen backup.

## Verification boundary

- Parent IGMPproxy #47661043860 FAILED before compilation/tests because patch 103 had malformed hunk lengths. THIS COMMIT fixes patch format; no PASS claim yet.
- Parent CheckPC #47660294481 and NVRAM #47660294451 PASS. CheckPC follow-up b7b28de is in main history.
- XY-C1 #47661043906 requires status recheck. No TRX/artifact PASS or L3 claim has been established here.
- Physical router/multicast and USB-printer hardware L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup and resolve THIS COMMIT to its full SHA. Poll the IGMPproxy select/fd-stability workflow for that exact SHA. Diagnose patch application, production compile, ASan/UBSan or source-contract failures from exact job logs before changing production code. Poll XY-C1 #47661043906 for source SHA 7e394e91c7208d7a3756a2cb057277ec223fc861 through Build, TRX verification and artifact upload; do not reuse a result from another firmware SHA.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI boundary. Do not stop at analysis or ask the user to choose the next task.
