# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main includes the shared child signal reset helper/test and the Optware caller integrations; latest preceding source SHA: `d03222e1b06872dac27a150be2895420bd75aa07`. This follow-up extends the same PID 1 inheritance fix to USB printer daemon exec children.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- No local firmware checkout/compiler or physical router is available. The standalone GNU89 signal regression passed locally with `-Wall -Wextra -Werror`; no firmware build or router L4 result is claimed locally.
- On `419fc8c...`, AI handoff #47765956706, storage workflow syntax #47765956428 and workflow-size guard #47765956488 passed. USB storage #47765956545 was at Optware lifecycle testing and XY-C1 #47765956775 was at Build. Samba #47765956443 failed a static include check due to a malformed header spelling/order, corrected in `d03222e...`.
- Exact push Actions on `d03222e...` have started: USB storage #47766269329, Samba #47766269120 and XY-C1 #47766269303 are among current in-progress/queued workflows; AI handoff #47766269198 is queued. Check exact final states before attributing PASS.
- Other earlier host results remain tied to their own SHAs; no result should be transferred to a later commit.

## Active task

### Clear PID 1's inherited signal mask/dispositions in every deferred USB storage worker child

- PID 1 blocks SIGCHLD, SIGALRM, SIGUSR1 and shutdown signals while processing deferred work. Forked children inherit this mask; caught dispositions reset on exec, but the mask persists into shells and daemons. Shutdown SIGTERM can remain pending, preventing prompt worker/daemon termination.
- The shared `rc_child_signal_reset_status()` resets catchable dispositions to SIG_DFL, clears the mask, preserves errno on success and returns an errno-style failure otherwise. USB Optware and MTD/RWFS Optware now call it before starting shell hooks; MTD's unchecked private reset helper has been removed.
- Caller review found the same uncorrected fork/exec path in `services_usb.c::start_usb_printer_daemon()`, which launches u2ec/lpd/p910nd children from deferred USB-printer startup. This commit applies the same helper before `execv()`; a reset failure is reported through the existing close-on-exec status pipe and the daemon is not launched.
- Added a standalone GNU89 fork regression that simulates PID 1's blocked mask plus a caught SIGTERM handler and verifies default SIGTERM termination. Local compile/run passed with `-Wall -Wextra -Werror`. Exact USB storage, Samba, AI docs and XY-C1 Build/TRX/artifact Actions for the final source slice remain to be checked.

## Confirmed follow-up: removable-media target trust boundary

- The prior P2 hypothesis is confirmed as a mutable-path boundary. `automount.sh` runs `chmod 777 "$dev_mount"` after mounting, so an unprivileged process can rename or replace children of the removable-volume root. In `create_mp_link_impl()`, the target leaf is checked with pathname `lstat()` and a persistent symlink under `/mnt` is then published; the target inode/path is not pinned after the check.
- The compatibility links are consumed by storage daemons. Aria's startup script follows `/mnt/aria` and performs privileged path operations including `chown -R nobody "$DIR_CFG"` and `chmod -R 777 "$DIR_DL1"`; a replacement race can redirect those root-side operations. Treat media entries as hostile.
- There is also an integration contradiction: C publishes `/mnt/transmission` as a symlink, while `transmission_require_storage_root()` rejects any symlink at `DIR_LINK`. Do not simply allow the symlink or weaken the guard; a correct repair must reconcile the compatibility link with a pinned-target/privileged-operation design and a caller-level race regression. This follow-up remains unmodified in this commit.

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

1. Fetch live `main` once and inspect exact push Actions for the USB-printer signal-reset integration. Require storage workflow source contracts (USB printer, USB Optware and RWFS), fork regression, Samba, AI docs, and XY-C1 Build/TRX/artifact to pass on the exact commit.
2. If a checker fails, inspect its precise assertion rather than assuming a runtime failure. If XY Build fails, inspect the cross-compile logs for the shared signal policy header and all three child callers.
3. Continue the confirmed removable-media trust-boundary repair: automount applies mode 0777 to the mounted volume root; C publishes a persistent pathname symlink after an `lstat`; Aria performs root-side path operations; Transmission's shell guard rejects the C-generated symlink. Design pinned-target handling and safe privilege boundaries; do not simply remove the guard.
4. While Actions are pending, continue a distinct caller-backed task. Do not repeat completed MTD, WLAN detach, Samba ACL, WAN teardown or ZeroTier reviews without new evidence.
5. Use complete Git trees and non-forced expected-SHA updates only. Frozen backup unchanged; physical L4 remains unverified.

