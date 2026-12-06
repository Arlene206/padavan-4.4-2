## Current repository state

- Main-only continuous development. This checker correction is parented to `8c9736b2fd3ac265187986e3a0201615c3ab5538`; fetch live main and exact-head Actions before further writes.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production storage publisher in `f55e73922639bfce7ad9c268ef621e0c5a7d9366` pins the validated `/mnt` directory descriptor for staged symlink creation, inspection, atomic rename and identity-checked cleanup. After `renameat`, it calls bounded EINTR-safe `config_file_sync_fd(directory_fd)` before a daemon can start.
- Exact `f55e7392` process umbrella #47649516620 failed at step 122 because a Python checker searched for a literal backslash+n instead of the newline in the C signature; fixed on `8c9736b2`. Exact `4622e6b8` storage-hotplug #47649700115 had the same selector escaping error; fixed on `8c9736b2`.
- Exact `8c9736b2` storage-hotplug #47650026296 then reached its final source contract and failed because `check_storage_safe_remove.py` still required path-based `create_mp_link_status(...staged_path...)` and `rename(staged_path, link_path)`. Production now uses `create_mp_link_at()`, dirfd-relative `renameat()`, cleanup and parent fsync. This follow-up replaces the stale expectations with the complete pinned-directory contract and retains the policy-header checks.
- On `8c9736b2`, process umbrella #47650026209 was IN_PROGRESS at step 86 (AliDDNS keeper regression; no failure yet). XY-C1 #47650026248 completed HOST-ONLY success and correctly skipped Build/TRX/artifact because no firmware inputs changed. Production-source XY-C1 #47649516572 remains IN_PROGRESS on exact product source `f55e7392`; Build was running, TRX and artifact pending at last poll. L3 for the fsync change remains PENDING. Physical-router L4 NOT VERIFIED.

## Active task

1. Rerun storage-hotplug after updating its publisher contract to require a pinned parent descriptor, safe staged-link operations, atomic `renameat`, identity-checked cleanup and directory fsync.
2. Verify the corrected process lifecycle selector on exact commit `8c9736b2`; the full process workflow was still executing at the last poll.
3. Poll XY-C1 #47649516572 on the exact production source `f55e73922639bfce7ad9c268ef621e0c5a7d9366`. Do not claim L3 until Build, TRX verification and artifact upload all PASS on that exact production source.
4. Continue an independent caller-backed reliability fix while Actions are pending; never modify the frozen backup.

## Verification boundary

- Exact `aa297c4c98af777cf3daece9863ba339917f7915`: storage-hotplug #47648987010 originally failed only at nondeterministic inode-reuse testing; process #47648986882 failed at the old checker selector. The inode regression was corrected by retaining the original symlink inode in `bccb4101`.
- Exact `bccb4101c41c68ed6cc588dfb3c874ee41d835bf`: process inventory #47649324470 PASS; AI handoff #47649324509 PASS. Storage-hotplug #47649324474 passed the deterministic media-link race test but later failed at stale `check_storage_safe_remove.py` function selection.
- Exact `f55e73922639bfce7ad9c268ef621e0c5a7d9366`: process inventory #47649516692 PASS; NVRAM #47649516566 PASS; HTTPD #47649516653 PASS; Samba #47649516652 PASS; NFS #47649516752 PASS; MiniDLNA #47649516610 PASS; Firefly #47649516896 PASS; Firewall #47649516639 PASS; AP/router #47649516799 PASS; 802.1x #47649516579 PASS; MiniUPnP select #47649516599, UDP #47649516716 and NFQUEUE #47649516724 PASS; AI #47649516617 PASS. Process umbrella #47649516620 FAILED only on its over-escaped source selector. XY-C1 #47649516572 remained IN_PROGRESS with Build running.
- Exact `4622e6b8afc5b8fe0701b05e481a67eefaa76935`: storage-hotplug #47649700115 failed at its source selector; XY-C1 #47649700046 HOST-ONLY PASS, Build/TRX/artifact skipped. AI #47649700048, HTTPD #47649700080, 802.1x #47649700034, MiniUPnP UDP #47649700044, NFQUEUE #47649700107 and select #47649700007 PASS.
- Exact `8c9736b2fd3ac265187986e3a0201615c3ab5538`: storage-hotplug #47650026296 FAILED only at the obsolete path-based media-publisher assertion in `check_storage_safe_remove.py`; the preceding 57 job steps succeeded. Process umbrella #47650026209 was IN_PROGRESS at step 86 with no failed steps. XY-C1 #47650026248 HOST-ONLY PASS, Build/TRX/artifact skipped because this checker/docs-only commit changed no firmware inputs.
- Exact production-source XY-C1 #47649516572: firmware input detector and preceding preparation steps PASS; Build was IN_PROGRESS, TRX verification and artifact upload pending at last poll. No new L3 claimed. Historical L3 remains only for exact source `50a42fe36957c60317ef6f0649f3819c1b385f08` (#47645108979 Build/TRX/artifact PASS). Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions. Verify the new storage-safe-remove contract reaches/passes the source step; confirm the process lifecycle selector and all caller contracts pass; inspect any remaining failed step logs rather than weakening checks. Poll XY-C1 #47649516572 on production source `f55e7392` and only advance firmware L3 when Build, TRX verification and artifact upload all PASS on that exact source. Then continue one independent caller-backed reliability fix. Keep the backup read-only; physical-router L4 remains NOT VERIFIED.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when that changes the active task or first action; if all checkpoint facts and the first action are already accurate, make no file change and no commit.

# Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented to the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result, and CI boundary. Do not stop at analysis or request the user to choose the next task.
