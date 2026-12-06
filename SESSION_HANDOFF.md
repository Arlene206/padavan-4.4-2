## Current slice — Preserve unrelated symlinks during home-link restoration

- Parent: 53d3c0a71c350cfe4a173835160ce608ccb44de5; includes bounded unlink retry for home-link cleanup and corrected storage/process rollback source assertions.
- The lstat gate still accepted every symlink at /home/admin. A dangling or file-target symlink to an unrelated path could be removed during USB eject cleanup.
- The new guard reads the symlink target and permits replacement only for the exact /home/root target or a confirmed-missing path. Other symlinks and non-symlink entries are refused; readlink errors and oversized targets fail closed.
- Regression covers exact target, unrelated targets, readlink EACCES/ENOENT/ENAMETOOLONG, missing paths and lstat errors. Source checker/workflow require lstat -> readlink -> exact target -> policy -> EINTR-safe unlink -> symlink order.
- Exact-head Storage sanitizer/source contract and XY-C1 Build/TRX/artifact are pending. Physical router L4 NOT VERIFIED.

## Previous slice — Align storage safety checker with EINTR-safe rollback

- Parent `5aef70821db4177b10182770b5fac35eb61e4686` contains the managed `/home/admin` cleanup change and its injected path-unlink regression. Before that, parent `8f2e66c8a5246717670a34f54c45c59e1e1fadeb` routed incomplete-`/proc/mounts` rollback through `config_file_unlink_staged_at()` / `config_file_unlink_staged()`.
- Exact 8f storage #47678548459 FAILED only at `scripts/check_storage_safe_remove.py`'s stale assertion, which still required raw `unlink(link_path)`; all preceding compile/regression steps and the large source-graph contract passed. This is a checker expectation mismatch caused by the safe helper migration, not a C test failure.
- This commit changes that checker to require both EINTR-safe helper calls, reject raw `unlinkat()`/`unlink()`, and retain first-error propagation.
- Exact 5a actions at last poll: storage-hotplug #47678807270 in progress before config-file sync regression; workflow syntax #47678807265 in progress; XY-C1 #47678807252 queued; NVRAM #47678807313 in progress. No completion/L3 claim for 5a.
- Parent f06 evidence: NFS #47678087103 PASS, Storage #47678086902 PASS, storage enable #47678087078 PASS, Samba #47678086849 PASS, NVRAM #47678087003 PASS; XY-C1 #47678086764 still in Build with TRX/artifact pending.

## Current repository state

- Main parent for this slice: 53d3c0a71c350cfe4a173835160ce608ccb44de5. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807, unchanged/read-only.
- Parent 8f2e66c8a5246717670a34f54c45c59e1e1fadeb Storage #47678548459 failed on a stale raw-unlink assertion after C compile/regression and caller graph passed.
- Parent 5aef70821db4177b10182770b5fac35eb61e4686 added EINTR-safe /home/admin removal; Storage #47678807270 failed on stale checker contract. 5bce corrected media rollback checker; Storage #47679004177 then found a second raw-unlink assertion. e606 corrected that second assertion.
- Exact 5bce XY-C1 #47679004090 PASS as host-only; firmware Build/TRX were skipped, so no L3. Parent e606 and 53d3 checker corrections now have their own Actions in progress or pending; poll exact SHA.
- Parent f06e5348fdd4673c5b488f3afb4a1f17861e9a44 NFS #47678087103, Storage #47678086902, storage-enable #47678087078, Samba #47678086849 and NVRAM #47678087003 PASS; XY #47678086764 completed successfully.
- New unrelated-symlink guard is pending exact Storage and XY-C1 checks. Physical router L4 remains NOT VERIFIED.

## Active task

1. Verify exact-head Storage regression/source contract for unrelated symlink targets and readlink error/oversize handling.
2. Poll this slice's Storage, Process/NVRAM and XY-C1 runs by exact SHA. L3 requires Build, TRX verification and artifact upload on the same production SHA.
3. Track 53d3/e606/5bce/5aef/8f workflows independently; do not transfer evidence across commits. Continue separate caller-backed work when the gates progress. Frozen backup remains untouched.

## Verification boundary

- `7f689b47e9e8fe8726726706e4e87fe906d781a3`: XY-C1 #47673931116 Build/TRX/artifact PASS; L3 only for that SHA.
- `1ee420a80e01dfab9fe6e04c12499b25c4fca767`: MAC #47675817187 PASS.
- `1e7ad965e9663b1cbb66fc77a44ecfca897d8dd3`: HTTPD auth/security #47676347673 PASS.
- `cf1ecf10cc25b0cff80f4f6fbfa926744b2af152`: Samba #47676668561, Storage #47676668648, Storage syntax #47676668628, Process #47676668787, HTTPD #47676668644, AI #47676668546 and NVRAM #47676668622 PASS; XY was not complete at that poll.
- `2d18855146fca807551208f8a36207bf24702c4e`: Samba #47677725454 and the listed host checks PASS; NVRAM/XY were running at the recorded time.
- `f06e5348fdd4673c5b488f3afb4a1f17861e9a44`: NFS #47678087103, Storage #47678086902, Storage enable #47678087078, Samba #47678086849 and NVRAM #47678087003 PASS; XY #47678086764 still in Build, TRX/artifact pending.
- `8f2e66c8a5246717670a34f54c45c59e1e1fadeb`: Storage #47678548459 FAIL only at stale raw-unlink source assertion; C compile/regression and earlier caller graph checks passed.
- `5aef70821db4177b10182770b5fac35eb61e4686`: Storage #47678807270 in progress; XY #47678807252 queued; NVRAM #47678807313 in progress. Home-link path unlink fault-injection test and updated safety checker still need exact-host PASS.
- This checker correction's exact-host and XY validation are pending. Physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect exact-head Storage tests/source contract. Require restore_home_dir() to accept only an existing symlink whose readlink target is exactly /home/root or a missing /home/admin path; unrelated symlinks and readlink failures must be rejected before EINTR-safe unlink. Poll this SHA's Storage, Process/NVRAM and XY-C1 Build/TRX/artifact; claim L3 only when Build, TRX and artifact all pass on one exact SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split a multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
