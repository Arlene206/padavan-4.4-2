# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main contains production fix `44ad7529e05572aea11bb1cbca96eeaf20582a49`, shared RWFS test correction `8d464a8878076f9614c12e266d5647e53e9de46c`, and this workflow source-contract correction. Resolve the exact tip from live `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local firmware checkout/compiler or physical router is available. No local compile, firmware build or router L4 result is claimed.
- Legacy PR #1 is closed/unmerged; do not port its superseded CA/HMAC work.
- Parent production SHA `cab29d67...` exact XY-C1 #47760686414 **PASS**, including Build, TRX verification and artifact upload.
- Exact checks on `44ad7529...`: AI handoff #47763137537 PASS, storage workflow syntax #47763137084 PASS, workflow-size guard #47763136976 PASS. USB storage #47763136846 failed step 32 and XY-C1 #47763137397 failed step 19 because the shared RWFS mount regression expected negative decode=RUNNING; corrected in `8d464a88...`.
- Exact checks on `8d464a88...`: AI handoff #47763475749 PASS; storage Optware ash lifecycle step 18 PASS and shared decoder test step 32 PASS; XY host checks step 19 and readiness integration step 23 PASS. XY run #47763475735 succeeded as host-only validation; firmware Build/TRX/artifact were **SKIPPED** because that follow-up changed only tests/docs. Storage run #47763475949 failed at step 58 because the USB and two duplicated RWFS reader source contracts still required literal EAGAIN handling inside reader bodies. The implementation intentionally centralizes classification in `storage_optware_start_read_error_result()`; this commit updates all three contracts to check that helper.
- Other 8d exact-head checks passed: AP/router consumer #47763475746, MiniUPnP UDP #47763475701, 802.1x #47763475803, NVRAM #47763475763, HTTPD #47763475864, MiniUPnP NFQUEUE #47763475829, process lifecycle #47763475714 and MiniUPnP select #47763475675.
- The prior WLAN detach source `5d9b227c...` is complete; do not repeat it.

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

- `44ad7529...`: production implementation present; exact USB/XY jobs initially stopped on a stale shared RWFS decoder assertion.
- `8d464a88...`: shared RWFS decoder test step 32 PASS; XY host checks pass, but firmware Build/TRX/artifact were skipped because this commit changed only tests/docs. USB storage run #47763475949 failed at step 58 because source contracts required EAGAIN/RUNNING literals directly in the USB and RWFS result-reader bodies instead of the shared classifier.
- This commit updates all three stale reader contracts. Re-run exact-head storage hotplug; the full caller graph must pass. A subsequent legitimate firmware-source change touching an XY-C1 build input is required for full Build/TRX/artifact L3 on the updated production code.
- Physical-router L4 remains **NOT VERIFIED**. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch live `main` once, then inspect exact push Actions for the latest source-contract correction. Require USB storage hotplug's shared Optware policy test, USB/RWFS reader contracts, full caller graph and AI handoff to pass.
2. XY-C1 host-only validation on `8d464a88...` passed but Build/TRX/artifact were skipped because it changed only tests/docs. The next legitimate firmware-source change should touch a path in `.github/workflows/xy-c1-firmware-validation.yml` so Build, TRX verification and artifact upload run against the current production source tree.
3. Continue the confirmed removable-media trust-boundary repair: `automount.sh` applies mode 0777 to the mounted volume root; C publishes a persistent pathname symlink after an `lstat`; Aria performs root-side path operations; Transmission's shell guard rejects the C-generated symlink. Design pinned-target handling and safe privilege boundaries; do not simply remove the guard.
4. While Actions are pending, continue independent caller-backed work. Do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier reviews without new evidence.
5. Use complete Git trees and non-forced expected-SHA updates only. Keep the frozen backup unchanged; physical L4 remains unverified.

