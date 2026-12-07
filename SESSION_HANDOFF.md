# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main` head and latest source SHA: `cab29d67a40b4da6798d97be7491cc92e0831bae` (`Validate Samba ACL protocol before removable-volume lookup`; parent `914f7d7375b3a07c13da5e7132bb2609f4cc97b2`).
- Latest production-source change under validation: `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` — `Bound individual files during MTD boot archive extraction`. The `95b0...` follow-up only corrected the host-side source checker and updated the development log; it did not alter firmware production inputs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; re-checked unchanged and must remain read-only.
- No local firmware checkout/compiler or physical router is available. No local C/shell compile or router L4 result is claimed.
- Legacy PR #1 is closed/unmerged. Do not port its superseded CA/HMAC work.

## Active task

### Samba ACL reads pinned to the selected removable volume

- Production commit `c872e40cf9d90cdaee90327fd3add5a9633d939e` changed `get_permission()` from pathname-based ACL reading to `disk_share_open_mount_directory(mount_path)` plus `read_regular_file_nofollow_at(mount_directory_fd, var_leaf)`. This keeps the ACL read on the volume whose directory descriptor was opened even if the mountpoint pathname is replaced concurrently.
- Regression `test_permission_read_stays_on_pinned_mount_directory_fd()` in `trunk/user/libdisk/src/tests/disk_share_list_policy.c` renames the opened mount directory and places a symlink at its old pathname; a path-based read reaches the redirect ACL while descriptor-relative `openat(O_NOFOLLOW)` reads the original volume's ACL.
- Follow-up `fc9891a9e9d45e9928ce7c8eaae1ba9427a8ec7c` corrected C string escapes in that regression. Follow-up `914f7d7375b3a07c13da5e7132bb2609f4cc97b2` aligned the static checker with the new counts: path-based readers 3, descriptor-relative readers 8.
- Incoming production commit `cab29d67a40b4da6798d97be7491cc92e0831bae` adds a shared exact protocol allowlist (`cifs`, `ftp`, `dms`) and validates the selector before opening the mount directory or reading ACL state. Invalid selectors now consistently return `EINVAL`, independent of whether the metadata file exists; `set_permission()` shares the same allowlist.
- Exact-head libdisk share workflow #47760686229 on `cab29d6...`: **PASS** (GNU89 sanitizer regression, disk I/O reader regression, public API/source cleanup contract). Exact-head AI handoff workflow #47760686218: **PASS**.
- Other exact-head `cab29d6...` checks PASS: 802.1x #47760686224, MiniUPnP NFQUEUE #47760686258, MiniUPnP select bounds #47760686295, MiniUPnP UDP framing #47760686236, Process inventory #47760686257, NVRAM transaction audit #47760686327 and HTTPD security #47760686301.
- Exact-head XY-C1 Firmware Validation #47760686414 is still **PENDING**: job #146434169869 passed firmware-input detection (step 43); Build XY-C1 (step 44) is in progress; TRX verification (45) and artifact upload (46) are pending. Do not claim firmware L3 until all three succeed on this exact SHA.
- No local firmware checkout/compiler or physical router is available. No local compile or router L4 result is claimed.

### Next independent investigation

- A candidate P2 trust-boundary question remains in `services_stor.c::create_mp_link_impl()`: `storage_media_link_target_status()` checks the final removable-volume directory with `lstat()`, then a compatibility symlink is published under `/mnt`. The target inode is not pinned after that check. Determine whether a non-root writer can rename/replace that target through the mounted volume's parent and whether the root daemons subsequently follow the replaced path. This is an unconfirmed hypothesis, not a reported defect; trace mount options/parent permissions and construct a reproducer before editing.
- USB printer hotplug retry was traced through `mdev_hotplug_usb_printer()`, PID 1 deferred markers and `on_deferred_hotplug_dev()`; no defect was confirmed. `file_lock()` uses blocking `F_SETLKW`, so do not assume lock contention drops events.
- Do not repeat the completed broad WAN teardown, ZeroTier lifecycle, PID 1 startup aggregation or MTD archive reviews. Continue only on a distinct caller-backed failure.

## Historical completed source slices

- Storage home-link restoration: `restore_home_dir()` changed from following `stat()` semantics to one `lstat()` classification, preserving real directories/exact managed symlinks while rejecting unrelated symlinks/files and avoiding unlink-after-absence races. Production commit `9a81d396c6064012fb1089a4febb540eda8580e4`; exact USB storage #47754224840 passed. Its earlier XY-C1 #47754224875 passed Build/TRX/artifact on that exact SHA only.
- Process lifecycle notification errno: `service_lifecycle_notify()` preserves the original errno across snapshot release. Production commit `e46099e19e6e7b6cda5fab332450f2c5998343cd`; Process inventory/lifecycle, AI handoff, NVRAM audit and XY-C1 #47755906086 passed on that exact SHA. Do not transfer these results to later source commits.
- These historical details and earlier work remain in `dev_log.md` / Git history; do not repeat completed implementation.

## Verification boundary

- Samba ACL read pinning and protocol allowlist L2: **PASS** on exact `cab29d67a40b4da6798d97be7491cc92e0831bae` via libdisk workflow #47760686229; AI handoff contract #47760686218 also PASS.
- Firmware L3 for the current Samba source SHA `cab29d67a40b4da6798d97be7491cc92e0831bae`: **PENDING** on exact XY-C1 run #47760686414. Detector step 43 passed; Build step 44 is in progress; TRX step 45 and artifact upload step 46 are pending.
- Earlier, separate production source SHA `99e0576f3c0ab29d5ab9d00a08d4072d807d57df` has exact XY-C1 Build/TRX/artifact PASS in run #47757528877, artifact #16033591692 (12,960,364 bytes); this validates the MTD extraction bound only.
- Earlier, separate production source SHA `5d9b227c4de9ce0e1a4db43c2b3862b4ec4c396c` has exact XY-C1 Build/TRX/artifact PASS in run #47759050495, artifact #16034560006 (12,960,658 bytes); this validates the optional WLAN bridge detach change only.
- Exact checker-only USB storage run #47758041721 on `95b0e01...` passed all 59 steps. It is host validation, not firmware L3 for later production changes.
- Physical-router L4 remains **NOT VERIFIED**. No local build/test is claimed.
- Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged and read-only.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Re-poll exact XY-C1 Firmware Validation run #47760686414 for source SHA `cab29d67a40b4da6798d97be7491cc92e0831bae`. Require Build XY-C1, TRX verification and artifact upload to all pass on this exact SHA before recording firmware L3.
2. If the run fails, inspect job #146434169869 logs; separate production compile/link failure from runner or artifact infrastructure failure.
3. While it is pending, investigate the removable-media symlink target hypothesis above. Verify actual mountpoint parent ownership/mode and whether supported filesystems permit an unprivileged or share-account writer to replace the target directory; do not change code without a demonstrated race and caller-level regression.
4. Use full Git trees and non-forced expected-SHA updates only. Keep `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only.
