## Current repository state

- Latest production MTD writer fix `8657523ea7ebda58471da154c5bf1e532b15f584`: absolute SEEK_SET retries EINTR with bounded attempts, keeps exact-offset checks, and routes the JFFS2 append absolute seek through the shared policy. Exact-head MTD storage workflow #47662505831 completed SUCCESS; MTD seek, dump and JFFS2 output regression steps passed, along with the workflow's remaining tests and source contract.
- THIS FOLLOW-UP hardens `mtd_seek_relative()`: keep SEEK_CUR single-shot, clear inherited errno, preserve a genuine syscall errno, and map errno-less failure to EIO. Exact-head host tests and integrated Actions are pending for this commit.
- CheckPC recursive lock-directory production/follow-up fixes remain ancestors; LPRng workflow #47660874787 PASS. IGMPproxy patch 103 plus hunk guard exact run #47661584039 PASS on SHA `7c991a901b091f7e287e666254e2ee2a9ae6aab1`.
- XY-C1 run #47662505877 is attached to `8657523ea7ebda58471da154c5bf1e532b15f584`; it was in checkout before Build at last poll. A new exact-head XY-C1 run is needed for THIS follow-up before any L3 claim.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to exact main SHA and inspect MTD storage save/retry Actions. Require errno-less SEEK_CUR regression, absolute-seek regression, JFFS2 output tests and source contract to PASS.
2. Inspect XY-C1 Build/TRX/artifact on THIS exact production source SHA before any L3 claim.
3. Continue independent caller-backed fixes while Actions are pending; preserve frozen backup.

## Verification boundary

- Absolute MTD SEEK_SET EINTR recovery and JFFS2 append routing: local GNU89 `-Wall -Wextra -Werror` ASan/UBSan regression PASS; exact-head integrated MTD run #47662505831 SUCCESS on `8657523ea7ebda58471da154c5bf1e532b15f584`.
- New errno-less relative SEEK_CUR behavior: no retry by design; local host regression and exact-head Actions pending for THIS COMMIT.
- XY-C1 #47662505877 on parent SHA `8657523ea7ebda58471da154c5bf1e532b15f584` was in checkout before Build at last poll. This does not validate a descendant; no L3 claim.
- Hardware L4 remains NOT VERIFIED. LPRng CheckPC host tests are not a firmware L3 claim because `checkpc` is excluded from active LPRng package `TARGET` / `ALL_OBJS`.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to full SHA, then inspect exact-head MTD workflow results for the new errno-less relative-seek case. Diagnose sanitizer/source contract failures from the exact job. Inspect XY-C1 only on its corresponding exact source SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
