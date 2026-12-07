# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main now includes production fix `44ad7529e05572aea11bb1cbca96eeaf20582a49` (parent `15a6f712ed323f3df3944c7ae897c02d3e285602`) plus this follow-up test-contract correction (parent `44ad7529...`). Resolve the exact current source SHA from the live `main` ref.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local firmware checkout/compiler or physical router is available. No local C/shell compile, firmware build or physical-router L4 result is claimed unless explicitly recorded from Actions.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.
- Parent production SHA `cab29d67a40b4da6798d97be7491cc92e0831bae` exact XY-C1 #47760686414 **PASS** (Build, TRX verification, artifact upload). This does not validate the later Optware source change.
- Exact Actions for `44ad7529...`: AI handoff #47763137537 **PASS**; storage workflow syntax #47763137084 **PASS**; workflow file-size guard #47763136976 **PASS**. USB storage host regression #47763136846 **FAIL** at step 32 and XY-C1 #47763137397 **FAIL** at step 19, both because `storage_rwfs_mount_policy.c::test_worker_result_decoder()` still expected negative decode to return RUNNING. This was a stale test expectation after the intentional UNKNOWN classification, not an independent production regression. The follow-up corrects that test.
- Other exact-head 44ad checks observed PASS: WAN route #47763137600, Router-mode NVRAM #47763136980, Crond #47763136882, MAC conversion #47763137283, MiniUPnP UDP framing #47763136973, MiniUPnP NFQUEUE #47763137199, 802.1x #47763136885, Firefly #47763136912, NFS #47763136838, watchdog #47763137011, PID 1 mdev #47763137107, vsftpd #47763137328, EEPROM/MTD #47763136979 and process inventory #47763136937.
- The separate prior WLAN cleanup source `5d9b227c...` remains complete; do not repeat it.

## Active task

### Preserve both Optware worker identities when a result pipe read fails

- Caller-backed review found the same defect in USB-storage `storage_optware_start_result_read()` and MTD/RWFS `rwfs_optware_start_result_read()`: after bounded EINTR retries, every non-`EAGAIN` read error was changed to `bytes_read = 0`, decoded as a completed worker failure, and followed by closing the result descriptor (and clearing the RWFS child PID). A later deferred pass could therefore lose the live-worker guard and launch a duplicate Optware worker while the original child might still be running.
- The shared policy now differentiates `RUNNING` (`EAGAIN/EWOULDBLOCK`) from `UNKNOWN` (unexpected read errors). Both readers preserve the result descriptor on UNKNOWN; RWFS also preserves its child PID. Both callers defer and retry the same result channel before any replacement worker can start. A terminal one-byte result or EOF still follows the existing decode/close path.
- Added GNU89 policy regression coverage for EAGAIN, EWOULDBLOCK, EINTR, EIO, EBADF and negative decode. Extended the storage-hotplug workflow to assert both production readers retain ownership state and both deferred caller gates retry instead of launching a duplicate worker.
- Exact-head USB storage host regression, AI handoff documentation contract and XY-C1 Build/TRX/artifact Actions for this source slice are pending. No local compile or router L4 result is claimed.

## Confirmed follow-up: removable-media target trust boundary

- The prior P2 hypothesis is confirmed as a mutable-path boundary. `automount.sh` runs `chmod 777 "$dev_mount"` after mounting, so an unprivileged process can rename or replace children of the removable-volume root. In `create_mp_link_impl()`, the target leaf is checked with pathname `lstat()` and a persistent symlink under `/mnt` is then published; the target inode/path is not pinned after the check.
- The compatibility links are consumed by storage daemons. Aria's startup script follows `/mnt/aria` and performs privileged path operations including `chown -R nobody "$DIR_CFG"` and `chmod -R 777 "$DIR_DL1"`; a replacement race can redirect those root-side operations. Treat media entries as hostile.
- There is also an integration contradiction: C publishes `/mnt/transmission` as a symlink, while `transmission_require_storage_root()` rejects any symlink at `DIR_LINK`. Do not simply allow the symlink or weaken the guard; a correct repair must reconcile the compatibility link with a pinned-target/privileged-operation design and a caller-level race regression. This follow-up remains unmodified in this commit.

## Historical completed source slices

- Storage home-link restoration: `restore_home_dir()` changed from following `stat()` semantics to one `lstat()` classification, preserving real directories/exact managed symlinks while rejecting unrelated symlinks/files and avoiding unlink-after-absence races. Production commit `9a81d396c6064012fb1089a4febb540eda8580e4`; exact USB storage #47754224840 passed. Its earlier XY-C1 #47754224875 passed Build/TRX/artifact on that exact SHA only.
- Process lifecycle notification errno: `service_lifecycle_notify()` preserves the original errno across snapshot release. Production commit `e46099e19e6e7b6cda5fab332450f2c5998343cd`; Process inventory/lifecycle, AI handoff, NVRAM audit and XY-C1 #47755906086 passed on that exact SHA. Do not transfer these results to later source commits.
- These historical details and earlier work remain in `dev_log.md` / Git history; do not repeat completed implementation.

## Verification boundary

- Parent production SHA `cab29d67...`: XY-C1 #47760686414 **PASS**; listed exact-head host checks PASS.
- Production source SHA `44ad7529...`: implementation is in place, but exact USB storage #47763136846 and XY-C1 #47763137397 failed at their respective shared negative-result assertion in `storage_rwfs_mount_policy.c`. The follow-up commit changes that assertion to UNKNOWN; re-run exact-head Actions before claiming PASS.
- `44ad7529...` AI handoff #47763137537, storage workflow syntax #47763137084 and workflow size guard #47763136976 **PASS**.
- Exact follow-up SHA must pass the full storage host regression, AI handoff documentation, and XY-C1 Build/TRX/artifact stages. Do not transfer a previous SHA's results.
- Physical-router L4 remains **NOT VERIFIED**. No local build/test is available.
- Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch live `main` once, then inspect exact push Actions for the latest follow-up SHA. Ensure USB storage hotplug regression compiles/runs both Optware policy tests and all caller/source contracts; require AI handoff PASS; require XY-C1 Build, TRX verification and artifact upload PASS on that same SHA.
2. The earlier exact-head failure was specifically stale `storage_rwfs_mount_policy.c::test_worker_result_decoder()` expectation (negative read should now decode UNKNOWN, not RUNNING). Confirm that test passes on the follow-up SHA.
3. Continue the confirmed removable-media trust-boundary repair: post-mount `chmod 777 "$dev_mount"` makes media-root children replaceable; `create_mp_link_impl()` publishes a persistent path after a pathname check; Aria performs privileged path mutations; Transmission rejects the C-generated symlink. Design a pinned-target and non-root file-operation solution with deterministic caller-level race tests. Do not merely allow symlinks or weaken checks.
4. While Actions are PENDING, continue a distinct caller-backed task. Do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier reviews without new evidence.
5. Use complete Git trees and non-forced expected-SHA updates only. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains read-only; physical L4 remains unverified.

