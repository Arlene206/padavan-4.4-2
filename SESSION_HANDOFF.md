## Current repository state

- Parent main SHA: `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45`. MTD absolute SEEK_SET EINTR retry, JFFS2 append routing and relative SEEK_CUR errno normalization are committed in ancestors. Exact parent MTD workflow #47662680145 completed SUCCESS, including MTD seek, dump and JFFS2 output regression steps.
- THIS COMMIT hardens `func_restore()`: remove both uploaded restore archive and extracted private staging directory before releasing the save-lock marker. Either injected cleanup failure returns nonzero and preserves marker plus rollback snapshot.
- XY-C1 run #47662680326 targets firmware SHA `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45`; at last poll it was in Build XY-C1, with TRX verification and artifact upload pending. This source change needs a new exact-head firmware run before any L3 claim.
- CheckPC LPRng workflow #47660874787 PASS; IGMPproxy exact run #47661584039 PASS. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Resolve THIS COMMIT to exact main SHA and inspect exact-head MTD storage save/retry Actions, especially both restore-cleanup fault cases and source contract.
2. Inspect XY-C1 Build/TRX/artifact for THIS exact firmware source SHA; all three must PASS on one SHA before L3.
3. Continue distinct caller-backed storage/lifecycle fixes. Do not change frozen backup.

## Verification boundary

- Parent MTD seek fixes: local GNU89 ASan/UBSan regression PASS; exact MTD workflow #47662680145 SUCCESS on `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45`.
- New restore archive/extraction cleanup source changes and integration regressions: Actions pending for THIS COMMIT.
- XY-C1 #47662680326 for parent `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45` was in Build with TRX verification and artifact upload pending at last poll; it does not validate this commit. No L3 claim.
- Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to full SHA, inspect its exact-head MTD storage workflow, then diagnose either cleanup fault case or source-contract failures from that run. Inspect XY-C1 only against its corresponding exact source SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
