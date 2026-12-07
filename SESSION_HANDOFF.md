# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current source tip before this small compatibility correction: `419fc8c6d13b4f13859f85c8558c10e74564f57a`; parent `f2c880f6869aa89963dce230b3abab7ce001a7fc`. This correction only restores the Samba child-wait include spelling/order in `services_stor.c` and records exact CI status.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local firmware checkout/compiler or physical router is available. The new standalone C signal regression was compiled and executed locally with `cc -std=gnu89 -Wall -Wextra -Werror`: **PASS**. No firmware build or router L4 result is claimed locally.
- Legacy PR #1 remains closed/unmerged; do not port superseded CA/HMAC work.
- Exact push Actions on parent `f2c880f...`: USB storage #47764042902 PASS; AI handoff #47764042923 PASS; storage workflow syntax #47764042982 PASS; workflow-size guard #47764042944 PASS. MiniUPnP select #47764042987, 802.1x #47764043002, MiniUPnP NFQUEUE #47764042931, MiniUPnP UDP #47764043022 and HTTPD security #47764043005 also PASS.
- Exact push Actions on `419fc8c...` at last poll: AI handoff #47765956706 PASS; storage workflow syntax #47765956428 PASS; workflow-size guard #47765956488 PASS. USB storage #47765956545 was in progress at the BusyBox/ash Optware lifecycle step; XY-C1 #47765956775 was in progress at Build XY-C1. NVRAM transaction #47765956638 and process inventory #47765956387 were also running.
- Samba share configuration #47765956443 failed its source-check step 8 because the new child-signal include edit accidentally removed the closing quote from `samba_child_wait_policy.h` and broke the adjacent `rc_io_retry_policy.h` / child-wait include contract. This is a source-edit typo, not a Samba runtime regression; the include spelling and ordering are corrected in this follow-up.
- Exact host checks on earlier SHAs remain SHA-specific. Do not transfer their PASS states to the current source tip.

## Active task

### Ensure asynchronous Optware workers do not inherit PID 1's blocked event-loop mask

- PID 1 blocks SIGCHLD, SIGALRM, SIGUSR1 and shutdown signals while processing deferred work, then forks USB Optware startup. The child inherits this mask; caught dispositions reset on exec, but the blocked mask persists into the shell and descendants. Shutdown SIGTERM can remain pending instead of terminating the worker.
- The MTD/RWFS worker already had a private disposition reset plus mask clear, but ignored `sigaction()` errors; the USB worker had no reset. Both paths now use shared `rc_child_signal_reset_status()`: restore SIG_DFL for catchable signals (skip libc-reserved EINVAL numbers), clear the inherited mask, preserve errno on success, and fail closed before entering the shell hook.
- The child reports a startup failure through the existing result pipe if reset fails. The old unchecked RWFS helper is removed.
- Added a GNU89 fork regression that blocks the full signal set, installs a custom SIGTERM handler, invokes the reset, and asserts the child terminates via default SIGTERM. The standalone regression passed locally with `-Wall -Wextra -Werror`.
- The 419fc8c exact USB storage host and XY-C1 Build/TRX/artifact Actions must be rechecked after the include correction. No current L3 or physical-router L4 claim yet.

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

- Parent `f2c880f...`: exact USB storage #47764042902, AI handoff #47764042923, storage workflow syntax #47764042982 and workflow-size guard #47764042944 PASS.
- Source SHA `419fc8c...`: local standalone GNU89 fork regression PASS; exact AI handoff #47765956706, storage workflow syntax #47765956428 and workflow-size guard #47765956488 PASS. Samba child-wait source check #47765956443 FAILED due to the malformed include introduced by this source edit and is corrected in this follow-up. At last poll exact USB storage #47765956545 was at BusyBox/ash lifecycle tests and XY-C1 #47765956775 was at Build XY-C1; neither had completed.
- Recheck the exact push Actions triggered by this include correction. Require storage source contracts, AI handoff and XY-C1 Build, TRX verification and artifact upload to pass on one exact SHA for L3.
- Physical-router L4 remains **NOT VERIFIED**. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch live `main` once and inspect exact Actions for the include correction. Confirm Samba child-wait source checker now passes, USB storage full regression passes, and XY-C1 Build, TRX verification and artifact upload all pass on that exact production SHA.
2. The standalone signal-reset test passed locally, but do not infer firmware success from it. Inspect any XY compile/build failure logs against the new helper header and both production callers.
3. Continue the confirmed removable-media trust-boundary repair: automount applies mode 0777 to the mounted volume root; C publishes a persistent pathname symlink after an `lstat`; Aria performs root-side path operations; Transmission's shell guard rejects the C-generated symlink. Design pinned-target handling and safe privilege boundaries; do not simply remove the guard.
4. While Actions are pending, continue independent caller-backed work. Do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier work without new evidence.
5. Use complete Git trees and non-forced expected-SHA updates only. Keep the frozen backup unchanged; physical L4 remains unverified.

