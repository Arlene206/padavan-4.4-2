# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- This atomic source slice is being committed on `main` with parent `15a6f712ed323f3df3944c7ae897c02d3e285602` (the parent is a documentation-only descendant of production SHA `cab29d67a40b4da6798d97be7491cc92e0831bae`). Resolve the live source SHA from the current `main` ref.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never update it.
- No local firmware checkout/compiler or physical router is available. No local C/shell compile, firmware build or physical-router L4 result is claimed unless explicitly recorded from Actions.
- Legacy PR #1 is closed/unmerged. Its old CA/HMAC work is superseded; do not port it.
- Parent production SHA `cab29d67a40b4da6798d97be7491cc92e0831bae` now has exact XY-C1 run #47760686414 **PASS**: Build, TRX verification and artifact upload all completed successfully. This L3 result applies to `cab29d67...` only, not to the new Optware source slice.
- The parent `cab29d67...` host regressions also passed: libdisk share-list #47760686229, NVRAM #47760686327, process inventory #47760686257, HTTPD security #47760686301, 802.1x #47760686224, MiniUPnP NFQUEUE #47760686258, select bounds #47760686295, UDP framing #47760686236 and AI handoff #47760686218. The doc-only parent `15a6f712...` AI handoff run #47761838109 also passed.
- The previous optional-WLAN bridge cleanup source `5d9b227c4de9ce0e1a4db43c2b3862b4ec4c396c` had exact wireless/radio checks and XY-C1 Build/TRX/artifact PASS; do not repeat that task.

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

- Parent production SHA `cab29d67...`: exact XY-C1 run #47760686414 **PASS** (Build, TRX verification, artifact upload); libdisk share-list #47760686229 and the exact-head host checks listed above PASS. The documentation-only `15a6f712...` AI handoff run #47761838109 PASS.
- Current Optware source slice: exact-head `storage-hotplug-stability.yml` must compile/run the GNU89 policy regression and pass both USB-storage and RWFS result-reader/caller contracts. Exact-head AI handoff contract must pass. XY-C1 L3 requires Build, TRX verification and artifact upload all PASS on this same production SHA.
- Earlier MTD L3 was verified only on `99e0576...` by #47757528877. Earlier WLAN detach L3 was verified only on `5d9b227...` by #47759050495. Do not transfer results between SHAs.
- Physical-router L4 remains **NOT VERIFIED**. No local build/test is available in this execution.
- Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Fetch the live `main` ref once to resolve this source slice's exact SHA (parent `15a6f712ed323f3df3944c7ae897c02d3e285602`). Inspect exact push Actions for USB storage hotplug, AI handoff docs and XY-C1. Require the GNU89 policy test and both USB/RWFS reader/caller contracts to pass; require Build XY-C1, TRX verification and artifact upload all to pass on the same SHA for L3.
2. For failed exact-head jobs, inspect the failing step and job log. Separate source regressions from runner/build infrastructure failures; do not infer PASS from a successful sibling workflow.
3. Continue the confirmed removable-media trust-boundary repair. The post-mount root is mode 0777; `create_mp_link_impl()` checks a target pathname then publishes a persistent symlink; Aria performs root-side path mutations through it; Transmission's shell guard rejects the C-generated link. Do not merely allow the symlink or weaken permissions. Design and test pinned target handling and the privileged file operations.
4. While any Actions run is PENDING, continue a distinct caller-backed P1/P2 task rather than waiting. Do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier reviews without new evidence.
5. Use complete Git trees and non-forced expected-SHA updates only. Keep `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only; physical L4 remains unverified.

