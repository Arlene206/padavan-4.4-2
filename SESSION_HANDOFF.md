# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live main at handoff start: `bc5dabb79630bd1f62d379d248a722a38ef2307d` (Transmission managed-media link validation and fd 8 pin). Exact Actions: AI docs #47769790826 PASS, Transmission lifecycle #47769790828 PASS, workflow syntax #47769790934 PASS, workflow size #47769790838 PASS; USB storage #47769790922 FAILED only in `storage_app_start_status.sh` because its fixture still used a direct temp directory instead of the now-required managed `/media/<volume>/transmission` symlink (log says `storage root is not the managed media link`). XY-C1 #47769790906 and process lifecycle #47769791009 were pending. The fixture is being corrected to use the production symlink shape; do not attribute the test-fixture failure to firmware behavior.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local firmware checkout/compiler or physical router is available. The standalone GNU89 child-signal regression passed locally with `-Wall -Wextra -Werror`; removable-media C regression is validated by the exact-head CI job, which exposed the directory-cleanup assertion now fixed in this commit. No firmware build or router L4 result is claimed locally.
- On `419fc8c...`, AI handoff #47765956706, storage workflow syntax #47765956428 and workflow-size guard #47765956488 passed. USB storage #47765956545 was at Optware lifecycle testing and XY-C1 #47765956775 was at Build. Samba #47765956443 failed a static include check due to a malformed header spelling/order, corrected in `d03222e...`.
- Exact push Actions on `d03222e...` have started: USB storage #47766269329, Samba #47766269120 and XY-C1 #47766269303 are among current in-progress/queued workflows; AI handoff #47766269198 is queued. Check exact final states before attributing PASS.
- Other earlier host results remain tied to their own SHAs; no result should be transferred to a later commit.

## Historical completed source slice

### Clear PID 1's inherited signal mask/dispositions in every deferred USB storage worker child

- PID 1 blocks SIGCHLD, SIGALRM, SIGUSR1 and shutdown signals while processing deferred work. Forked children inherit this mask; caught dispositions reset on exec, but the mask persists into shells and daemons. Shutdown SIGTERM can remain pending, preventing prompt worker/daemon termination.
- The shared `rc_child_signal_reset_status()` resets catchable dispositions to SIG_DFL, clears the mask, preserves errno on success and returns an errno-style failure otherwise. USB Optware and MTD/RWFS Optware now call it before starting shell hooks; MTD's unchecked private reset helper has been removed.
- Caller review found the same uncorrected fork/exec path in `services_usb.c::start_usb_printer_daemon()`, which launches u2ec/lpd/p910nd children from deferred USB-printer startup. This commit applies the same helper before `execv()`; a reset failure is reported through the existing close-on-exec status pipe and the daemon is not launched.
- Added a standalone GNU89 fork regression that simulates PID 1's blocked mask plus a caught SIGTERM handler and verifies default SIGTERM termination. Local compile/run passed with `-Wall -Wextra -Werror`. Exact USB storage, Samba, AI docs and XY-C1 Build/TRX/artifact Actions for the final source slice remain to be checked.

## Active task

### Removable-media target trust boundary

- The P2 hypothesis is confirmed: `automount.sh` makes removable-volume roots writable (mode 0777), and the media-link publisher had checked the target leaf by pathname before publishing a persistent symlink. Aria and Transmission then perform root-side config/permission operations under those links.
- This source slice now opens `/media`, the exact mountpoint and the fixed service-directory leaf using `openat(O_NOFOLLOW)` descriptors. It preserves the existing `force_first_valid` semantics (only forced calls create missing leaves), rejects a target on another device, and verifies that the visible target name still matches the pinned inode after compatibility-link publication.
- A new C regression proves a non-forced lookup does not create a missing leaf, and proves that after an opened leaf is renamed and replaced with a symlink, descriptor-relative work still reaches only the original directory.
- Residual caller boundary: the published link still contains an absolute pathname and can be redirected after the C publisher exits. Aria/Transmission still need to validate and pin their resolved targets for the entire startup and route privileged config/ownership/permission operations through pinned descriptors. Do not simply accept arbitrary symlinks or remove the existing guard.

## Historical completed source slices

- Storage home-link restoration: `restore_home_dir()` changed from following `stat()` semantics to one `lstat()` classification, preserving real directories/exact managed symlinks while rejecting unrelated symlinks/files and avoiding unlink-after-absence races. Production commit `9a81d396c6064012fb1089a4febb540eda8580e4`; exact USB storage #47754224840 passed. Its earlier XY-C1 #47754224875 passed Build/TRX/artifact on that exact SHA only.
- Process lifecycle notification errno: `service_lifecycle_notify()` preserves the original errno across snapshot release. Production commit `e46099e19e6e7b6cda5fab332450f2c5998343cd`; Process inventory/lifecycle, AI handoff, NVRAM audit and XY-C1 #47755906086 passed on that exact SHA. Do not transfer these results to later source commits.
- These historical details and earlier work remain in `dev_log.md` / Git history; do not repeat completed implementation.

## Verification boundary

- Standalone `rc_child_signal_reset_policy.c` compiled and ran locally with GNU89, `-Wall -Wextra -Werror`: PASS (forked child terminated by SIGTERM after clearing blocked mask and custom handler).
- On source SHA `419fc8c...`, AI handoff #47765956706, storage workflow syntax #47765956428 and workflow-size guard #47765956488 PASS. Samba check #47765956443 failed due to the malformed include line and is corrected in `d03222e...`; USB storage #47765956545 and XY-C1 #47765956775 were pending at last poll.
- Exact Actions on `d03222e...` (including USB storage #47766269329, Samba #47766269120, AI docs #47766269198 and XY-C1 #47766269303) must be rechecked. Do not claim L3 until Build, TRX verification and artifact upload all PASS on one exact production SHA.
- Physical-router L4 remains **NOT VERIFIED**. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue independent work. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Re-run USB storage on the corrected managed-media test fixture; confirm the Transmission storage-path regression and startup-status regression both pass on the same exact SHA. Poll XY-C1 #47769790906 and process inventory #47769791009 without transferring old results.
2. The Transmission caller accepts only the C-published `/media/<single-volume>/transmission` link and pins the target on fd 8. Child paths and recursive ownership traversal remain a separate security task.
3. Apply the same root pinning to Aria, then pin config/download/incomplete/watch directories individually and audit recursive `chown`/`chmod` so privileged traversal cannot follow attacker-controlled descendants.
4. Audit Aria RPC secret/config file operations for no-follow file opens and safe atomic replacement. Preserve Transmission's current file staging/cleanup contract.
5. Do not claim L3 until Build, TRX verification and artifact upload all pass on one exact production SHA; physical-router L4 remains unverified.
4. Continue independent caller-backed work while Actions are pending; do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier reviews without new evidence.
5. Do not claim L3 until Build, TRX verification and artifact upload all pass on one exact production SHA; physical-router L4 remains unverified.
6. Use complete Git trees and non-forced expected-SHA updates only. Frozen backup unchanged.

