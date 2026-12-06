## Current repository state

- Main-only continuous development. This checker-only correction is parented to `4622e6b8afc5b8fe0701b05e481a67eefaa76935`; fetch live main and exact-SHA Actions before the next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production storage publisher in `f55e73922639bfce7ad9c268ef621e0c5a7d9366` pins the validated `/mnt` directory descriptor for staged symlink creation, inspection, atomic rename and identity-checked cleanup. After `renameat`, it calls bounded EINTR-safe `config_file_sync_fd(directory_fd)` so the directory entry is persisted before service launch.
- `aa297c4` introduced the dirfd-pinned publisher and three filesystem regressions. `bccb4101` made the staged-inode substitution test deterministic by retaining the replaced symlink inode. `f55e7392` added parent-directory fsync and source-order assertions.
- Exact `f55e7392` Process umbrella #47649516620 FAILED at source-check step 122 because `check_process_lifecycle_integration.py` searched for a two-backslash `\\n` sequence instead of a Python newline escape in the `create_mp_link_impl` signature. On exact `4622e6b8`, storage-hotplug #47649700115 FAILED at step 58 for the same escaping mistake in `check_storage_safe_remove.py` (both the implementation and public wrapper selector).
- XY-C1 #47649516572 is still validating production source `f55e7392` (Build was running at last poll; TRX and artifact pending). The later `4622e6b8` XY-C1 #47649700046 completed HOST-ONLY validation and correctly skipped firmware Build/TRX/artifact because that commit changed only scripts/docs, not firmware inputs. Therefore the fsync source's L3 remains PENDING. Physical-router L4 remains NOT VERIFIED.

## Active task

1. Verify the newline-escape correction in both Python source contracts: the process-lifecycle selector for `create_mp_link_impl`, and storage safe-remove selectors for both `create_mp_link_impl` and the public `create_mp_link` wrapper.
2. Rerun exact-head storage-hotplug and process-lifecycle workflows on this commit. The storage GNU89/ASan/UBSan race regression had passed on `bccb4101` before a later checker failure; the new directory-fsync ordering check must also pass.
3. Poll XY-C1 #47649516572 for production-source `f55e7392`; only claim firmware L3 if Build XY-C1, TRX verification and artifact upload all complete SUCCESS on that exact production input.
4. Continue a distinct caller-backed reliability task while independent checks run. Never modify the frozen backup.

## Verification boundary

- Exact `aa297c4c98af777cf3daece9863ba339917f7915`: storage-hotplug #47648987010 failed at staged-inode substitution because the test freed an inode before creating its replacement; process #47648986882 failed at a stale checker selector. Both are resolved in the descendant regression/checker updates.
- Exact `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`: process inventory #47649324470 PASS; AI handoff #47649324509 PASS; storage-hotplug #47649324474 passed the deterministic media-link test but failed at step 58 in `check_storage_safe_remove.py` because it still selected the old public function body. Process umbrella #47649324496 was cancelled by a newer push.
- Exact `f55e73922639bfce7ad9c268ef621e0c5a7d9366`: process inventory #47649516692 PASS; NVRAM #47649516566 PASS; HTTPD #47649516653 PASS; Samba #47649516652 PASS; NFS #47649516752 PASS; MiniDLNA #47649516610 PASS; Firefly #47649516896 PASS; Firewall #47649516639 PASS; AP/router #47649516799 PASS; 802.1x #47649516579 PASS; MiniUPnP select #47649516599, UDP #47649516716 and NFQUEUE #47649516724 PASS; AI handoff #47649516617 PASS. Process umbrella #47649516620 FAILED only at the malformed escaped implementation selector. Storage #47649516790 was cancelled when the next push superseded it.
- Exact `4622e6b8afc5b8fe0701b05e481a67eefaa76935`: storage-hotplug #47649700115 FAILED only at `check_storage_safe_remove.py` line 2482 because the source signature contained a literal backslash+n rather than a newline. The preceding hotplug/caller graph and media-link policy regression steps passed. AI #47649700048, HTTPD #47649700080, 802.1x #47649700034, MiniUPnP UDP #47649700044, NFQUEUE #47649700107 and select #47649700007 PASS. XY-C1 #47649700046 reported HOST-ONLY success; Build/TRX/artifact were skipped because no firmware production inputs changed.
- Exact `f55e7392` XY-C1 #47649516572 was IN_PROGRESS at the last poll: firmware-input detection passed, Build was running, TRX verification and artifact upload remained pending. No new L3 is claimed.
- Historical L3 remains confirmed only for source `50a42fe36957c60317ef6f0649f3819c1b385f08` (#47645108979 Build/TRX/artifact PASS). This does not validate the newer storage/fsync source. Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Confirm both Python source selectors now contain a single `\\n` escape in the source string (so Python receives an actual newline), the storage workflow reaches/passes its source-contract step, and Process lifecycle passes its shared-library/RC integration boundary. Poll XY-C1 #47649516572 for the same production source SHA `f55e7392`; only claim L3 after Build, TRX verification and artifact upload all PASS on that exact source. Then continue one distinct caller-backed reliability fix. Keep the backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
