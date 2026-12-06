## Current repository state

- Main-only continuous development. Current main parent for this checkpoint: `f55e73922639bfce7ad9c268ef621e0c5a7d9366`; concurrent sessions may advance it, so re-read live main and exact-SHA Actions before every write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production storage publisher from `aa297c4c98af777cf3daece9863ba339917f7915` pins its validated `/mnt` parent with a no-follow directory descriptor; creates and inspects staged links and publishes/cleans them using descriptor-relative operations.
- `bccb4101c41c68ed6cc588dfb3c874ee41d835bf` made the inode-substitution regression deterministic and updated the process lifecycle checker to target `create_mp_link_impl`. It passed process inventory #47649324470 and AI handoff #47649324509; the storage umbrella later failed in `scripts/check_storage_safe_remove.py` because a third source contract still selected the old public function.
- `f55e73922639bfce7ad9c268ef621e0c5a7d9366` adds bounded EINTR-safe `config_file_sync_fd(directory_fd)` after `renameat`, propagating parent-directory durability failure before launching a daemon. Both storage and process source contracts check publish-before-sync ordering.
- Physical-router L4 remains NOT VERIFIED. Last confirmed XY-C1 L3 source is `50a42fe36957c60317ef6f0649f3819c1b385f08`; newer production-source changes require Build, TRX verification and artifact upload PASS on the same exact SHA.

## Active task

1. Finish updating the storage safe-remove source checker to inspect the internal mount-inventory implementation while separately asserting that the public `create_mp_link` compatibility wrapper delegates to it. Preserve parsing, target validation, errno, cleanup and boolean-result checks.
2. Rerun exact-head storage-hotplug, process-lifecycle and process inventory. On parent `f55e7392`, storage-hotplug #47649516790 and process umbrella #47649516620 were queued; inventory #47649516692 was in progress.
3. Poll XY-C1 #47649516572 on production source `f55e73922639bfce7ad9c268ef621e0c5a7d9366`; require same-SHA Build, TRX verification and artifact upload before claiming L3.
4. Continue another source-backed reliability slice while Actions are pending; never write to the frozen backup.

## Verification boundary

- Exact `aa297c4c98af777cf3daece9863ba339917f7915`: storage-hotplug #47648987010 failed the staged-inode substitution assertion because the test unlinked the original and allowed immediate inode reuse; process umbrella #47648986882 failed at a stale source selector for the public `create_mp_link` signature. Both were test/checker failures, not compiler diagnostics.
- Exact `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`: process inventory #47649324470 PASS; AI handoff #47649324509 PASS; storage-hotplug #47649324474 failed at step 58 in `scripts/check_storage_safe_remove.py`, which still extracted the old public function body. The fixed media-link GNU89/ASan/UBSan test and other earlier checks passed before that checker failure. Process umbrella #47649324496 was cancelled after a newer push.
- Exact `f55e73922639bfce7ad9c268ef621e0c5a7d9366`: storage-hotplug #47649516790 QUEUED; process umbrella #47649516620 QUEUED; process inventory #47649516692 IN_PROGRESS; XY-C1 #47649516572 IN_PROGRESS. No exact-head completion was available at the last poll.
- This follow-up changes only the storage checker, handoff and development log; production source remains at `f55e7392`. Exact-head Actions after the follow-up are required for the checker fix.
- Historical XY-C1 #47645108979 completed Build, TRX verification and artifact upload on exact production source `50a42fe36957c60317ef6f0649f3819c1b385f08`. Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Confirm `check_storage_safe_remove.py` parses `create_mp_link_impl` for mount discovery while separately validating the public wrapper, then verify media-link inode tests, parent-fsync ordering and process-lifecycle checks. Poll XY-C1 on the exact product-source SHA; only claim L3 after Build, TRX verification and artifact upload all PASS on that same SHA. Keep the backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
