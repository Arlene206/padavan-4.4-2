## Current repository state

- Main-only continuous development. The current production-source follow-up is parented to `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`; concurrent sessions can advance main, so fetch its live SHA and exact-head Actions before any write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Storage media-link publication was changed in `aa297c4c98af777cf3daece9863ba339917f7915`: validate the exact pair, open every parent component with no-follow semantics, pin the `/mnt` directory descriptor, create the stage with `symlinkat`, validate the staged inode, publish with `renameat`, and clean only the expected inode with `unlinkat`.
- Follow-up `bccb4101c41c68ed6cc588dfb3c874ee41d835bf` fixed two test/checker-only failures on `aa297c4`: keep the original staged symlink inode alive while creating its replacement (preventing inode-number recycling in the regression test), and update the process checker to parse `create_mp_link_impl` instead of the old public wrapper.
- This child adds parent-directory `fsync` after successful symlink rename via `config_file_sync_fd(directory_fd)`, which bounds EINTR retries and propagates durability failures. The storage and process source-contract checks enforce publish-before-fsync ordering.
- Physical-router L4 remains NOT VERIFIED. The last fully verified XY-C1 production source is `50a42fe36957c60317ef6f0649f3819c1b385f08`; newer product-source changes require their own same-SHA Build, TRX verification and artifact upload before L3 can be claimed.

## Active task

1. Verify the storage media-link filesystem regression after the deterministic staged-inode test correction. On parent `bccb4101`, storage-hotplug #47649324474 and process fail-closed #47649324496 were IN_PROGRESS; process inventory #47649324470 and AI handoff #47649324509 PASS.
2. Verify the new parent-directory fsync source contract on this commit's exact-head storage-hotplug and process-lifecycle runs. Any failure must be diagnosed from its failed step/job logs, not inferred.
3. Poll XY-C1 #47648986973 on production source `aa297c4c98af777cf3daece9863ba339917f7915`; its Build was in progress at last poll. It does not include this new fsync change. Require same-SHA Build, TRX verification and artifact upload for any newer L3 claim.
4. Continue another independent source-backed reliability slice while checks are pending. Never write to the frozen backup.

## Verification boundary

- Exact parent `aa297c4c98af777cf3daece9863ba339917f7915`: storage-hotplug #47648987010 FAILED at step 47 because the test unlinked the original symlink, allowing immediate inode reuse; process fail-closed #47648986882 FAILED at step 122 because the checker still selected `int create_mp_link(` rather than the refactored inventory implementation. Both were test/checker failures, not compiler diagnostics. The follow-up retains the old inode and updates the parser selector.
- Exact parent `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`: process inventory #47649324470 PASS; AI handoff #47649324509 PASS. Storage-hotplug #47649324474 was IN_PROGRESS at its BusyBox/Optware stage; process fail-closed #47649324496 was IN_PROGRESS at optional-daemon rollback step 78. The corrected inode-regression step and new mount-inventory source contract had not yet run at that poll.
- Current commit changes production `services_stor.c` to sync the opened parent directory after successful `renameat`; its own exact-head Actions are pending. The GNU89/ASan/UBSan media-link regression runs in storage-hotplug; source contracts run in both storage-hotplug and process-lifecycle workflows. No local compilation is claimed.
- XY-C1 #47648986973 was IN_PROGRESS on `aa297c4c98af777cf3daece9863ba339917f7915`, with Build running and TRX/artifact pending at last poll; this does not validate the fsync follow-up.
- Historical L3: XY-C1 #47645108979 completed Build, TRX verification and artifact upload successfully on the exact product source `50a42fe36957c60317ef6f0649f3819c1b385f08`. This is not physical-router L4.

## Exact first action for the next GPT

Fetch live main and its exact-head push Actions. Confirm the storage-hotplug media-link regression passes (including inode substitution), process-lifecycle source contract passes, and the new parent-dir fsync assertion succeeds. Poll XY-C1 on the exact production-source SHA and claim L3 only when Build, TRX verification and artifact upload all succeed on the same SHA. Then continue an independent source-backed reliability task. Keep the backup branch read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
