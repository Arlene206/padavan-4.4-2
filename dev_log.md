## 2026-12-28 — Cover successful-no-op whole-disk ADD during partitioned rollback

- The automount path may return success for a whole-disk ADD without mounting the raw disk when a partition table is present. The production restore callback already re-reads the mount/swap inventory and turns this silent no-op into EIO; the disk restore policy must still attempt each independently active child partition and preserve that first error.
- Added a focused GNU89 policy regression which models that exact zero-status/no-active-target result for the whole disk, confirms both child partitions are attempted, and verifies the rollback remains failed with EIO rather than falsely claiming complete restoration. Added the source checker assertion. No firmware behavior changed.

## 2026-12-28 — Restore required atomic-main-commit phrase in handoff checkpoint

- Exact-head AI handoff docs run #52452615391 on `6928ad6e30ce9226bc993299105f130b2ae83b37` failed because the current handoff no longer contained the validator-required phrase `one atomic main commit`, even though it described blobs, a complete tree, and an expected-SHA update.
- Restored the exact protocol phrase and refreshed the handoff with the actual 6928 head, current exact-head workflow states, the two completed checker corrections, and a concrete raw whole-disk restore follow-up. No product source changed.

## 2026-12-28 — Align snapshot transfer source contract with phase-gated ownership

- The production eject path transfers the pre-eject inventory only when both phase flags confirm that storage apps stopped and an eject attempt began: `storage_safe_remove_snapshot_transfer_allowed(storage_apps_stopped, storage_eject_attempted)`. The previous source checker rejected an obsolete `snapshot_out && eject_status` condition even though the implementation correctly no longer gates ownership transfer on complete eject success.
- Replaced that stale negative assertion with checks for the actual multiline transfer guard and both phase arguments. No product source changed; exact-head storage CI is running on the preceding checker fix and will be re-triggered by this atomic correction.

## 2026-12-28 — Fix combined phase-flag declaration assertion in storage checker

- Storage hotplug workflow #52451899383 on `de90212dc7548738a4ebeef850900b724a8acd66` passed 65 regression steps, then failed the final storage source checker because it required the literal `storage_apps_stopped = 0;`.
- Production initializes both phase flags in one valid declaration: `int storage_apps_stopped = 0, storage_eject_attempted = 0;`. Updated the checker to validate that declaration using a whitespace-tolerant regular expression. This is a test-contract correction, not a production-code change; exact-head rerun pending.

## 2026-12-28 — Restore mandatory Active task section in current handoff

- The exact-head handoff validator failed on both `fcc37d61a001324a4a86e2077d98e439382830e6` (#52451733027) and `de90212dc7548738a4ebeef850900b724a8acd66` (#52451899385) because the current `SESSION_HANDOFF.md` checkpoint lacked its required `## Active task` section.
- Restored the required section and refreshed the checkpoint with the current commit chain, exact-head PASS/PENDING/FAIL states, and the first verification action. This is a CI contract repair; a fresh exact-head handoff PASS is still required.

## 2026-12-28 — Queue storage application startup after successful firmware rollback

- A successful partial-eject rollback can legitimately skip every mdev ADD when all pre-eject mounts/swaps survived. The restore helper therefore returned success without emitting on_hotplug_mass_storage; PID 1 never set usb_hotplug_ms, so on_deferred_hotplug_dev()/try_start_stor_apps() was not awakened and storage daemons that safe-remove had stopped remained offline.
- After the complete fresh inventory is restored, now queue the existing on_hotplug_mass_storage event through the same retry-capable notifier used by mdev ADD. PID 1 sets the normal deferred marker and schedules its alarm; try_start_stor_apps() then serializes startup under storage_operation_lock and handles Optware using the established path. Notification is gated on successful restoration; failed restoration preserves its original errno and does not start services against uncertain mounts.
- Added GNU89/Werror/ASan/UBSan policy tests for both successful restore notification with no ADD and suppression after restore failure, plus an exact source contract. Exact-head Actions pending.

## 2026-12-28 — Correct storage safe-remove source contract after partial-eject fix

- The exact-SHA USB storage workflow for `36056def7c492b9078d09584ef236ad66d891cff` passed the first 65 steps, including new snapshot-transfer and retained-target policy tests, then failed because an older source assertion still searched for the removed `if (snapshot_out && eject_status)` gate. Updated that original ordering assertion to require the verified stop/eject phase flags and the new unconditional-after-eject snapshot transfer. Product code was not implicated by this failure; rerun pending.

## 2026-12-28 — Retarget VPN server stop contract to shared service implementation

- Exact SHA 36056def7c492b9078d09584ef236ad66d891cff VPN server lifecycle Actions completed all 39 VPN policy/runtime checks, then failed the source contract because it still extracted service-stop behavior from the public stop_services() wrapper.
- The implementation is now in stop_services_internal(int stopall, int stop_usb_printer), which preserves VPN stop status, first errno and return status. Retargeted all three checker assertions to that implementation. No product-source change; rerun pending.

## 2026-12-28 — Preserve and safely restore partial firmware storage ejects

- Confirmed a rollback gap: firmware preparation retained the pre-eject disk snapshot only when every per-device unmount, fallback unmount and final mount-inventory check succeeded. Any partial/unknown eject freed that snapshot and left storage-backed services stopped even though earlier targets might already have been detached.
- Return the snapshot after storage applications have stopped and the eject attempt has begun, regardless of the eject postcondition. On firmware-preparation failure, replay the snapshot through the existing storage ADD path. The ADD callback now checks fresh mount/swap state first and skips targets that survived the partial eject; without this guard, automount would force-unmount an already-owned target before remounting it.
- Added GNU89 policy regressions for snapshot-transfer gating and for restoring only previously active targets that are currently absent, plus source contracts tying the rollback decision to production callers. Exact-main Actions are pending at this commit; no target MIPS L3 or router L4 claim.

## 2026-12-28 — Retarget process lifecycle IAPP stop contract to shared stop body

- Exact bdcd760774544b83fa75aad86bf0c12b25e31cad Process Lifecycle Actions passed the product tests through the final LAN/L2TP checks, then failed one stale workflow assertion: it extracted IAPP shutdown from the public stop_services(int stopall) wrapper. The printer transaction refactor moved all stop calls into stop_services_internal(int stopall, int stop_usb_printer), leaving the public function as a forwarding wrapper.
- Updated the final remaining process-workflow extractor to the shared implementation so the stop_ralink_iappd_script() check examines the actual code. No product source change.

## 2026-12-28 — Correct process-lifecycle firmware stop entrypoint contract

- Rerunning the cancelled 2759 process-lifecycle workflow exposed one final stale firmware source assertion: flash_firmware() now invokes stop_services_without_usb_printer(0), but the checker still required service_stop_status = stop_services(0). All earlier process-lifecycle checks in that run passed.
- Updated both the firmware stop call assertion and its sequence-order locator to the printer-excluded stop entrypoint. No product-source change.

## 2026-12-28 — Refresh firmware-abort restore regression names in storage checker

- Exact ccef5e605a2fe6f3453d9f9505244cea0b8ab57b USB storage workflow ran all product-policy regressions successfully, including the new whole-device-plus-partitions and first-error cases, then failed the source contract because it still required the superseded test name test_all_partitions_are_attempted_and_first_error_is_preserved.
- Updated the source contract to require both current tests: test_whole_device_and_partitions_are_restored_when_all_were_active and test_all_restore_targets_are_attempted_and_first_error_is_preserved. No production-source change.

## 2026-12-28 — Match firmware rollback contract to five actual post-eject abort paths

- Exact eabb02de536145f6dfe2ff6c67dbdea84939c81f storage Actions passed the new C inventory and mountpoint policy test, but scripts/check_storage_safe_remove.py still required six post-eject return paths.
- The current flash_firmware() body has five post-eject failure exits (IPTV stop, misc stop, storage persistence, settling wait, and flash command), and all five call firmware_update_restore_storage_devices(storage_snapshot) exactly once. Updated the stale expected count from six to five while retaining the one-to-one count assertion.

## 2026-12-28 — Fix firewall workflow boundary after service-stop refactor

- Exact eabb HTTP-independent Firewall Startup Actions failed because the boot-start checker ended its start_services_once() slice at the prefix "\nint\nstop_services". That prefix now matched stop_services_internal() first, so the "no stop calls during startup" assertion accidentally scanned the full service-stop implementation.
- Changed the boundary to the exact stop_services_internal() definition. This keeps the checker scoped to the startup implementation and excludes the separate stop implementation it was intended to ignore. No product-source change.

## 2026-12-28 — Update HTTPD workflow's Optware post-hook unmount contract

- Exact eabb02de536145f6dfe2ff6c67dbdea84939c81f HTTPD Actions failed on an obsolete source assertion requiring every rmdir(entry->mountpoint) to follow the C umount call. The new safe path intentionally removes the mountpoint directory immediately when the Optware hook has already detached /opt, and only calls umount when a fresh inventory confirms the original device still owns the path.
- Updated the embedded workflow checks to verify both valid branches: hook-detached paths skip the second umount, retained mounts are unmounted then rmdir'd, and unverified/foreign ownership remains fail-closed. No production source change.

## 2026-12-28 — Avoid duplicate Optware /opt unmount and verify mount ownership after hooks

- Confirmed an integration defect in both firmware safe-remove and physical hotplug eject: opt-umount.sh owns and performs the /opt unmount (including its retry), then the C callers unconditionally issue a second umount(entry->mountpoint). A successful /opt teardown therefore turns into a spurious EINVAL and makes the storage operation report failure.
- Added a fresh, complete /proc/mounts post-hook check. If the exact original device still owns the mountpoint, C performs the unmount; if the hook already detached it, C skips the duplicate syscall; if another device owns the same path or the inventory is incomplete, it fails closed without unmounting a foreign mount. Applied to both per-disk firmware removal and physical eject.
- Added policy regression for retained, detached, foreign, overlaid and invalid mount ownership states, plus source contracts covering complete inventory validation and both call sites. Exact-head GNU89/Werror/ASan/UBSan Actions pending.

## 2026-12-28 — Migrate process-lifecycle service stop extractors

- Exact e555 process-lifecycle Actions failed after the product regressions passed: check_process_lifecycle_integration.py still extracted four service stop groups from the public stop_services(int stopall) wrapper. The refactor moved the full checked sequence into stop_services_internal(int stopall, int stop_usb_printer), with the public wrapper only forwarding arguments.
- Retargeted all four Ralink IAPP, AliDDNS, SQM and service-stop-order source checks to the shared implementation. This is a test-contract-only change; exact-head rerun pending.

## 2026-12-28 — Include transactional printer stop in XY-C1 firmware contract

- The XY-C1 firmware notification checker had the remaining pre-flash stop list but did not include usb_stop_status = stop_usb_printer_spoolers_with_rollback(). The actual code captures its errno independently between MiniUPnPd and printer-excluded generic services; exact 4b00c4b XY-C1 failed the old count/list contract after the previous API migration.
- Added the transactional printer stop to the ordered stop-call expectations. No product-source change.

## 2026-12-28 — Include transactional USB printer stop in firmware errno contract

- The process-lifecycle source contract still expected six explicit firmware stop-result captures. The firmware path now has seven: VPN client/server, VPN lifecycle lock release, MiniUPnPd, transactional USB printer group, printer-excluded generic service group and PPPoE relay. The previous count caused check_optional_app_start_status.py to fail after its earlier stale service-body fixes.
- Updated the assertion and documented the actual stop inventory. No product-source change.

## 2026-12-28 — Verify successful firmware-abort ADDs against live storage state

- Found a concrete false-success path after the whole-disk/partition restore fix: mdev_sd_main()/mdev_mmc_main() deliberately return success without mounting a whole disk when it has child partitions. storage_hotplug_restore_one_device() previously treated any zero ADD status as a completed restore, so it could report success while the formerly mounted whole-device target remained inactive.
- Successful ADDs now require a fresh complete disk inventory to show that exact device as mounted or active swap. A whole disk absent from partition rows but present in the disk inventory is treated as inactive; malformed/unknown inventory fails closed. The normal child-partition restore loop still runs and preserves earlier errors.
- Added a policy regression for active, inactive, and invalid fresh-state results, plus a source contract proving the production callback invokes the fresh probe. GNU89/Werror/ASan/UBSan Actions are triggered by this commit; not yet verified.

## 2026-12-28 — Finish migration of storage and firmware stop contracts

- Exact storage regression for 2b3a284b failed after its C regression passed because a second, later section of check_storage_safe_remove.py still extracted the public stop_services() wrapper and expected p910nd/IPTV aggregation there. The implementation lives in stop_services_internal(); the firmware path intentionally uses stop_services_without_usb_printer(0).
- Updated the remaining storage checker assertions and the corresponding XY-C1 firmware notification checker (including Ralink IAPP ordering and firmware call expectations) to the shared internal function / printer-excluded entry point. Ordinary shutdown still uses the public wrapper.
- These are test-contract corrections only; exact-head Actions for the resulting commit remain pending.

## 2026-12-28 — Update optional-app shutdown checker for printer-excluded firmware stop

- The DNS Forwarder and Ralink IAPP source checks also extracted the public stop_services() wrapper instead of stop_services_internal(). The firmware abort assertion still expected stop_services(0), although the printer transaction now uses stop_services_without_usb_printer(0).
- Retargeted both checks to the actual shared stop body and updated the firmware caller assertion. Ordinary shutdown continues to use the public stop_services() API.
- Exact SHA 829844ba failed the process-lifecycle regression in check_optional_app_start_status.py on the stale DNS Forwarder source extraction; independent process tests before that checker passed. Exact-head rerun pending.

## 2026-12-28 — Retarget service-stop contracts to shared implementation

- The printer transaction refactor intentionally moved the service body into stop_services_internal(stopall, stop_usb_printer), leaving public stop_services() as a thin ABI wrapper. Two source contracts still extracted the wrapper and therefore missed first-errno aggregation and Shadowsocks stop order.
- Retargeted the storage safe-remove and firmware-update notification checkers to the shared internal implementation. No product source changed.
- Exact-source SHA 829844baef69806bf786dd87caf06c915cb2f96c: storage hotplug #52447092813 and XY-C1 #52447092822 failed on these stale source contracts; HTTPD and AI handoff/docs failed on separately repaired assertions/size and pass on a4c4ffb849ab13ac6d9f36c6df0f723a2b7477a0. Other failures/pending checks are being handled independently.

## 2026-12-28 — Align firmware preparation order contract and restore roadmap headroom

- Updated the HTTPD firmware-order source contract to match the actual sequence: transactional printer stop, generic non-printer services, storage eject, IPTV stop, misc stop, then persistence. The previous assertion expected an obsolete direct printer-stop call after eject and failed with ValueError.
- Condensed five older roadmap chronology notes into concise milestone summaries; detailed history remains in dev_log.md and its indexed archives. The roadmap is now below its 128 KiB hard limit.
- Refreshed the handoff with source SHA 829844baef69806bf786dd87caf06c915cb2f96c, exact-head pending/failure evidence, and the remaining partial-eject rollback review. Exact Actions for this documentation/checker commit are pending.

## 2026-12-28 — Restore active whole-disk mounts alongside active partitions after firmware abort

- The firmware-abort storage caller snapshots whole-device activity independently from child partitions, but the shared restore policy used that flag only when no active partition was selected. A disk with both a mounted/swapped whole-device node and active child partitions therefore restored only the partitions and silently left the whole-device target offline.
- Restore the whole-device ADD first when its pre-eject snapshot was active, then attempt every previously-active partition. Continue independent restoration attempts and preserve the first errno across all targets.
- Added GNU89/Werror/ASan/UBSan regression for combined whole-device/partition recovery and first-error aggregation. The storage hotplug workflow already compiles/runs this policy test; XY-C1 path filters now include the production policy header and test. Exact-head Actions pending; firmware L3/L4 not yet verified.

## 2026-12-28 — Update ZeroTier and AliyunDrive service-stop contracts

- The shared stop implementation refactor also left two more host contracts bound to the old public wrapper body. Repointed ZeroTier's stop aggregation assertion and AliyunDrive's shutdown aggregate extraction at `stop_services_internal(stopall, stop_usb_printer)`.
- Updated AliyunDrive's boot-service source-range boundary to terminate at the renamed internal function, preserving the same boot preflight range.
- These are source-contract-only changes; production service behavior is unchanged.

## 2026-12-28 — Update service-stop source contracts for firmware printer transaction

- Refactoring the service group into `stop_services_internal(stopall, stop_usb_printer)` left the public `stop_services()` ABI as a thin wrapper. Two independent regression contracts still extracted the wrapper as if it contained every stop hook, causing unrelated NetworkMap and Detect Internet CI failures.
- Updated those contracts to inspect the shared internal stop implementation. The Detect Internet firmware-order contract now explicitly covers UPnP → transactional printer stop → generic services without duplicate printer hooks → PPPoE, including the printer failure rollback/abort boundary.
- No production code changed in this checker-only follow-up.

## 2026-12-28 — Exclude duplicate printer hooks from generic firmware stop

- The dedicated printer transaction runs before generic service teardown so it can snapshot the original daemon group. Avoid invoking the individual printer stop hooks again, which would create a second stop pass and a race for a concurrent restart: added `stop_services_without_usb_printer(0)` for firmware preparation.
- The existing `stop_services(int)` API still stops printer daemons for every other caller. Both APIs share one internal stop implementation; firmware calls the no-printer variant only after the locked printer transaction succeeds.
- Extended the source contract to verify both wrapper modes, preserve ordinary shutdown behavior, and require transaction → remaining service stop → storage eject ordering.

## 2026-12-28 — Run printer stop transaction before generic service teardown

- Corrected an ordering defect in the firmware path: `stop_services(0)` already stops u2ec/lpd/p910nd before the later printer-specific block. That made the new locked snapshot observe an empty group, so it could not roll back printer members if generic teardown had partially stopped them.
- Move the printer transaction before `stop_services(0)`, while the original group is still live. The later generic printer stop hooks are now idempotent no-ops. If the transaction fails, it has already attempted its own rollback; firmware preparation restores the saved background-service snapshot and returns with the earliest stop errno.
- Updated the source-contract check to enforce printer transaction → generic service stop → storage eject ordering, and to forbid a second/post-eject printer transaction.

## 2026-12-28 — Fix printer rollback checker helper ownership

- The exact-head USB storage hotplug run for `3adcc1b3881a512a08a46a0474b8e4125a008d76` passed the new C policy regression, then failed one source assertion: presence recording lives in the dedicated `usb_printer_stop_rollback_record_daemon()` helper, not directly in the inventory loop. Updated the checker to inspect the helper that actually performs the scan and policy call. No product source changed.

## 2026-12-28 — Deduplicate printer workflow path filters

- Removed duplicate push and pull-request path entries for the printer rollback policy header/test. Both remain covered alongside the source-contract checker.

## 2026-12-28 — Correct C line-comment parsing in printer source checker

- The source-contract parser now recognizes a real newline when leaving a C `//` comment; keep only the single Python escape sequence. This prevents comments in `flash_firmware()` from being treated as extending through the rest of the source file.

## 2026-12-28 — Tighten printer rollback source validation

- Use a fixed-width single-character rewrite for `/dev/usb/lp0`–`lp9` rollback paths rather than formatting a fixed range through a general integer `snprintf`.
- Corrected escaped-character handling in the new source-contract parser and added the policy header/test to both push and pull-request path filters. The exact SHA workflow for `78c720b8e5e6d83e51f609ba916772feaf1e9251` was queued/pending when this follow-up was prepared.

## 2026-12-28 — Transactional USB printer firmware-stop rollback

- Fixed a pre-flash abort gap: the generic printer spooler stop intentionally attempts all daemons and aggregates errors, but did not restore members stopped before a later member failed. Firmware preparation now uses a dedicated stop transaction; it holds the printer lifecycle lock, captures executable-bound presence for u2ec/lpd and p9100d–p9109d, aborts before stopping on any UNKNOWN scan, and restarts only the previously-running members after a partial stop failure.
- The original stop errno remains primary if rollback startup also fails. Generic shutdown stop semantics are unchanged; only the firmware-update path opts into rollback.
- Added a standalone C policy regression and a source-contract checker in the USB storage hotplug workflow. The exact source SHA must pass both and the complete workflow before this task is closed.

## 2026-12-28 — Storage stop rollback retry and safe-eject errno isolation (CLOSED — EXACT-SHA PASS)

- `ca459d78abefe991a475db715668162641b3b5bf` clears stale errno before the eject-all storage-stop preflight and before the stop group's independent firewall refresh. The stop-errno source checker now verifies that each stage starts with a clean errno and captures the stage's own failure.
- `7ed7391418d919d8b4e7f2d24cd7a034f8698b07` fixes a real rollback gap: when PID 1's synchronous `start_stor_apps()` attempt also failed after a storage-stop preflight failure, the caller previously did not queue another PID 1 start. The policy helper now sets the deferred retry flag for a failed synchronous recovery, the caller queues only after releasing `storage.lock`, and tests cover successful recovery, failed recovery, and external-process deferral.
- Source-contract corrections on `194a5ae`, `e3fd4ce`, `223cef9`, `05c1f0a` and `8c065c1` repaired exact function extraction and whitespace-normalized statement-order assertions. They did not alter production C. Exact storage errno regression #52440126896 passed on `223cef92cc472a3e43b7c85a0d2481e44ea467f7`.
- Exact `8c065c16d6ae9375dbf7ffa0a2a87210b7c2ea71` Actions: 11 push workflows succeeded, including USB storage hotplug #52440527287 (66/66 steps; full storage caller graph, retry/lock order and eject/persistence gates). XY-C1 host validation #52440527244 succeeded, but Build/TRX/artifact steps were skipped, so no firmware L3 result is claimed. No physical L4 test was performed.
- Bounded review of targeted removal, eject-all and physical eject found no further reproducible production defect after the retry fix. Next task is firmware-update abort restoration in `rc.c`, beginning with the implementation of `restore_storage_devices_after_firmware_update_abort()`.

## 2026-12-28 — Keep rollback checker offsets in one coordinate system

- The first checker correction normalized the multiline C assignment but reused compacted-string offsets in a later assertion that compared raw-source offsets. Keep all rollback-order positions on the same whitespace-compacted function body and normalize the associated token checks. Product code and policy tests are unchanged.
- Verify the exact SHA's storage-hotplug job reaches the checked eject/firmware gate step.

## 2026-12-28 — Normalize multiline rollback source assertion

- Exact USB storage hotplug Actions for `7ed7391418d919d8b4e7f2d24cd7a034f8698b07` passed 63 preceding storage/eject checks but failed the new source assertion because the retry-policy assignment is intentionally wrapped across two C lines. The product C policy test itself passed. Normalized the extracted rollback function's whitespace before checking statement order; no production source changed.
- Re-run the exact storage hotplug workflow after this checker correction.

## 2026-12-28 — Correct escaped source signature literals in errno checker

- Exact Actions for `7ed7391418d919d8b4e7f2d24cd7a034f8698b07`: the storage errno policy C test passed, but its Python checker stopped before assertions because the two new `body()` signatures contained a literal backslash-plus-`n` rather than a newline escape. Corrected both checker literals; no production source changed in this follow-up.
- The safe-removal workflow is still running independently. Re-poll exact-head Actions for both workflows on the next SHA.

## 2026-12-28 — Retry failed synchronous storage rollback starts

- Found a transaction gap in `storage_rollback_stor_apps_after_stop_failure()`: external RC applets already requested a deferred PID 1 start, but PID 1's synchronous rollback path left the retry flag clear when `start_stor_apps()` itself failed. Safe-removal callers then released `storage.lock` without queueing another startup attempt.
- Mark failed synchronous rollback starts for the same checked PID 1 retry path. Preserve the original stop errno, and keep queueing after the storage lock is released.
- Added policy tests for successful synchronous recovery, failed synchronous recovery, and externally deferred startup; extended the safe-removal source checker to enforce the retry handoff.

## 2026-12-28 — Fix storage start errno checker normalization

- Checker follow-up `194a5aede3286882c692c5429c81425d84ab986b` narrowed the `start_stor_apps()` source signature after the prior exact run showed it matched `try_start_stor_apps()`.
- The subsequent exact run #52439012121 passed the C policy regression but failed at the header-signature assertion: the checker compacted whitespace from the policy header but the expected literal still contained spaces.
- `e3fd4ce62436408675c0783050fdd5f0baa52e30` changes the expected compact signature to `staticinlineintrc_first_service_start_errno(...)`. This is a checker-only correction; poll its exact-head workflow before closing the storage start/stop errno slice.

## 2026-12-28 — Isolate safe-removal stop and firewall errno stages

- The safe eject-all preflight entered `stop_stor_apps()` after disk inventory work without clearing errno, and the stop group's final firewall refresh also ran without clearing errno after daemon-stop probes. Both paths could attribute an earlier successful operation's stale errno to a later failure.
- Clear errno at those stage boundaries; retain the existing first-failure capture before diagnostics and rollback. Extended the storage source checker to assert reset/capture ordering for eject-all and firewall refresh.
- Safe-removal rollback remains fail-closed: incomplete swap/Optware/unmount work keeps storage applications stopped and the event retry path (for physical eject) intact. No change was made to intentional partial-eject gating.

## 2026-12-28 — Preserve first storage daemon startup errno

- Found `start_stor_apps()` retained the first nonzero service status but not its errno. It continues launching independent services, and later start/probe/log/firewall steps can overwrite `errno`; `safe_remove_stor_device()` and ejected-device rollback then captured an unrelated or zero errno for the failed restart.
- Clear errno before each individual service/firewall start, record the first failure immediately with `rc_first_service_start_errno()`, keep attempting independent starts, and restore the first normalized errno before returning a nonzero aggregate status. Positive status-returning services remain authoritative; errno-less negative launch failures become EIO.
- Added policy regression cases for first-error retention, later-error suppression, positive status and errno-less failures, plus source-contract checks covering every `start_stor_apps()` stage and final errno restoration. The storage start/stop errno workflow now identifies both sides of the contract.
- This is a targeted product error-propagation fix; Transmission/Aria process-state and firewall-refresh logic remains unchanged. Exact-head Actions validation is required.
## 2026-12-28 — Restore Firefly PR path-filter coverage

- Found the Firefly configuration/identity workflow's `push.paths` covered `firefly_process_identity_policy.h` and its regression, but `pull_request.paths` did not. A PR changing either file alone could therefore skip the Firefly executable-identity tests.
- Added both paths to the PR filter. Exact main SHA `f59c204f2f2ab84c6426b1f19a66f02476b90548` passed all four triggered Actions: Firefly #52437710356, HTTPD #52437710351, AI handoff #52437710238 and workflow-size guard #52437710261.
- This is a workflow-only coverage repair; no product C source changed.
## 2026-12-28 — Release filtered Inadyn snapshots when all same-name entries are decoys

- Found a cross-layer lifecycle defect in `inadyn_process_inventory_scan()`: executable validation correctly filtered every same-name but non-`/bin/inadyn` process and published `PROCESS_PRESENCE_ABSENT`, but retained the original allocated identity array with `count == 0`. The generic lifecycle contract requires an ABSENT snapshot to have both zero count and `items == NULL`; its preflight therefore converted this valid no-Inadyn case to UNKNOWN and refused `stop_ddns_locked()`.
- Added `inadyn_process_snapshot_filter_result()` to release the now-empty snapshot before returning ABSENT, while retaining and compacting non-empty live identities. Added GNU89/ASan/UBSan regressions for all-decoy release, retained identities, invalid retained counts, and the generic lifecycle snapshot invariant. Extended the Inadyn production source checker to require the new integration.
- The prior DNSMasq lifecycle and HTTPD test integration is closed on exact SHA `78355a1c8a7f1d770ceadb211d204b49e7752c95`: all 14/14 push Actions passed. Exact-head Inadyn fail-closed lifecycle workflow #52436858308 passed on `fe69f3ee7f46b727352a0c017ef0feb4eda326f4`; 27/30 workflows on that SHA completed successfully, with three still pending and no failures at the last poll.

## 2026-12-28 — Reconstruct lock regression after patch boundary error

- While reviewing the just-created `305cd6dd` checkpoint before CI polling, found the patch transformation had inserted the guarded wrappers without removing the old wrapper block and had sliced the following child-lock test line. The file therefore contained duplicate definitions and a truncated statement. The SHA is superseded and must not be treated as validated.
- Rebuild `dnsmasq_lifecycle_lock.c` from the intact committed `0fb956e` test, then replace the wrapper region and fault-injection case region using exact structural boundaries. Verify one wrapper definition each, one injected block and no leftover truncated statement before pushing.
- This reconstruction is a test-source repair only; no production source behavior changed.

## 2026-12-28 — Isolate DNSMasq lock fault-injection wrappers

- Exact DNSMasq run #52435058008 on `0fb956e` created one job and passed all lock-test builds and prior checks, but the extended LAN source checker failed at the normal restart branch: its slice began at `dnsmasq_lifecycle_lock_release(...)` and omitted the assignment prefix expected by the helper.
- Exact HTTPD run #52435057863 exposed cross-workflow test coupling: its existing compile of `dnsmasq_lifecycle_lock.c` has no linker `--wrap` flags, so unconditional `__wrap_fcntl` / `__wrap_close` references left `__real_fcntl` / `__real_close` unresolved. This failure is caused by the new test integration, not the HTTPD product code.
- Gate wrapper definitions and fault-injection assertions behind `DNSMASQ_LIFECYCLE_LOCK_TEST_WRAP_SYSCALLS`, define that macro only for the DNSMasq workflow's wrapper-enabled compile, and leave other workflows on the baseline test build. Include the full assignment line when checking the normal release path. Validate both workflows on the next exact SHA.

## 2026-12-28 — Repair DNSMasq lifecycle workflow block indentation

- Exact push run #52434918649 on `794a013cee73ef3e387a3a1ae2ee3487158c5b8e` failed before creating a job; the run exposed the workflow file path as its name and the jobs endpoint returned zero jobs.
- The committed diff showed the new compiler continuation lines had only two leading spaces, placing them outside the YAML `run: |` block. Correct their indentation so the wrapper flags and test source remain one shell command. No C regression or Python source checker executed in the failed attempt.
- Verify the repair on its own exact main SHA before treating the lock test/checker as green.

## 2026-12-28 — Exercise LAN restart DNSMasq lifecycle-lock release failures

- Completed the remaining `full_restart_lan()` lock-path audit: one acquisition and five mutually exclusive post-acquisition exits, each with exactly one release. All DNSMasq `*_locked()` calls remain before the release on their path; VPN and other lock-order-sensitive restoration occurs afterward. No production lock-order defect was found.
- Extended the DNSMasq lock regression with injected `F_UNLCK` and `close()` failures, verifying that the unlock errno outranks a later close error and that a close-only error is returned. Expanded the LAN source contract across every early-abort and normal release path.
- Exact-head DNSMasq lifecycle workflow #52435763391 on `78355a1c8a7f1d770ceadb211d204b49e7752c95` passed the GNU89/Werror linker-wrapped lock regression and the extended five-branch LAN source checker. No separate local compile was run; product behavior is unchanged.

## 2026-12-28 — Align verification-boundary heading with handoff contract

- AI handoff documentation run #52433385681 on `5839d0a062285fea2641a49121e087e973d63d4f` failed only because the handoff used the heading `## Exact-SHA CI and verification boundary`, while the repository validator requires the exact section prefix `## Verification boundary`.
- Rename that existing section to `## Verification boundary and exact-SHA CI`. The recorded verification content is retained; no product source or tests change. Re-run the docs workflow on this exact resulting SHA.

## 2026-12-28 — Complete exact handoff checkpoint wording required by CI

- AI handoff contract run #52432811194 on `3efc8c6ea0de04f4f00638472cd473508a266fe0` failed only because `SESSION_HANDOFF.md` lacked the validator's exact cross-session rule phrase `Before context exhaustion`. The prior wording described the handoff checkpoint but did not satisfy this literal contract.
- Add the explicit before-context-exhaustion requirement to the existing cross-session mandate. No source, test, roadmap, or archive content is changed. Re-run the AI handoff workflow on the resulting exact SHA; the active engineering baseline remains `201d2c3a38e497414e16d64c5f474ed021b50697`.

## 2026-12-28 — Repair required atomic-main-commit handoff wording

- AI handoff documentation workflow #52432461250 on docs checkpoint `9e12aa47aa1647f3eae1a2ec5dc7f4e81c74140d` failed only because the handoff said “one atomic commit per logical slice” but the validator requires the exact governance phrase “one atomic main commit”. This was a documentation contract failure, not a source or regression failure.
- Add the required wording without creating a SHA-only handoff update. The latest source/test checkpoint remains `201d2c3a38e497414e16d64c5f474ed021b50697`; the next handoff task remains the DNSMasq lifecycle-lock path audit in `full_restart_lan()`.

## 2026-12-28 — Checkpoint LAN errno fixes and exact-head verification state

- Main checkpoint: `201d2c3a38e497414e16d64c5f474ed021b50697`. Read-only backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- LAN fixes in `ab23b7c1...` and `6f26c5c1...` preserve the VPN preflight stop errno and normalize negative teardown status into the first-error accumulator. `201d2c3a...` aligns the failure diagnostic with that normalized errno and adds positive-status-over-stale-errno regression coverage.
- Exact LAN workflow #52431611437 succeeded on `201d2c3a...`. At the latest poll, 27 of 30 workflows on that SHA had completed successfully, none had failed, and Process fail-closed #52431611377, XY-C1 Firmware Validation #52431611260 and AI handoff documentation #52431611337 remained active. Recheck before claiming full matrix completion.
- No local firmware build or physical-router test was performed. First next task: complete the DNSMasq lifecycle lock release/restore path audit in `full_restart_lan()`.

## 2026-12-29 — Log normalized LAN teardown errno rather than stale errno

- `lan_restart_record_status()` preserves the first failure, but its diagnostic still printed raw `errno` when an operation returned a positive errno-style status. A stale errno from an earlier successful operation could therefore be logged as the cause even though the accumulator correctly selected the positive status.
- Log `recorded_status` as the normalized errno and test that a positive `EACCES` result overrides stale `EBUSY`. Update the source checker to enforce the diagnostic/accumulator consistency.

## 2026-12-29 — Complete LAN VPN errno checker variable rename

- Final static review of the LAN source checker found one remaining stale reference after rebinding the VPN source assertions: the errno-clear search used `restart.rfind()` instead of the extracted `restart_body`. This would still produce a checker `NameError`.
- Correct the last reference to `restart_body`. No product code or C regression test changed. The exact latest LAN workflow remains the validation gate.

## 2026-12-29 — Bind VPN rollback assertions to the extracted LAN restart body

- The LAN bridge/wireless workflow #52430831938 on parent `6f26c5c109902f4507b54f2e97ec147572eb31f0` exposed a checker-only `NameError`: the newly added VPN errno assertions referred to `restart`, while this checker names the extracted `full_restart_lan()` body `restart_body`. The LAN policy C regression itself compiled and passed under ASan/UBSan.
- Rebind the VPN stop/capture/abort source assertions to `restart_body`. The prior repair also replaces the nonexistent `extract_block()` helper with a bounded source slice. Production C and C regression tests are unchanged; require the exact next LAN workflow SHA to pass.

## 2026-12-29 — Remove undefined helper from LAN VPN errno checker

- Static review of the checker added with `6f26c5c109902f4507b54f2e97ec147572eb31f0` found a test-only defect: the VPN abort assertion called `extract_block()`, which is not defined in `check_lan_restart_dhcp_stop_recovery.py`. The checker would fail with `NameError` before validating the updated production path.
- Replace that call with a bounded source slice ending at the VPN abort's `return restart_status;`, and explicitly require that return marker. No production or regression-test source changed in this checker-only repair; the LAN workflow must pass on the exact repair SHA.

## 2026-12-29 — Preserve negative LAN restart operation errno in the first-error accumulator

- The follow-up teardown audit found a second errno-loss path: `restart_vpn_server()` and other lifecycle hooks can return `-1` with a concrete `errno`, but `lan_restart_record_status()` previously stored the raw `-1`. Later operations could overwrite errno, and `full_restart_lan()` finally converted the negative aggregate to generic `EIO`.
- Capture errno at recorder entry before logging, translate negative operation status through `lan_restart_stop_errno()`, and accumulate that errno-style value so the first concrete error survives subsequent cleanup/recovery operations. Keep the separately captured VPN preflight errno path introduced in the preceding commit.
- Added a GNU89 regression for negative-status errno capture, first-error precedence and EIO fallback, plus source-contract checks for the generic recorder and VPN preflight isolation. The LAN bridge/wireless settle workflow compiles and runs `lan_restart_policy.c` under ASan/UBSan.

## 2026-12-29 — Preserve VPN teardown errno during LAN restart preflight

- The LAN teardown audit confirmed a production error-propagation defect in `full_restart_lan()`: `stop_vpn_server()` can return `-1` while preserving the actual lifecycle/lock error in `errno`, but the abort path replaced that cause with generic `EIO` whenever no earlier positive status existed. It also inherited any errno left by preceding checked NVRAM reads.
- Clear errno immediately before the VPN stop, capture its status/errno via `lan_restart_stop_errno()`, and use the captured concrete errno for the abort return while preserving any earlier aggregate positive status. Extend `lan_restart_policy.c` with VPN-stop errno and first-error precedence regressions.
- This slice does not change VPN locking or teardown order. Validate the LAN policy test and the exact-head Process inventory/lifecycle Actions; no local firmware or hardware result is claimed.

## 2026-12-29 — Restore required handoff checkpoint sections

- The AI handoff documentation contract run #52429849850 on `6e48e3cfe329b0e8fff8abbf142552b6bb148773` failed only because the refreshed handoff omitted required exact headings for current repository state, active task, and exact first action, plus the mandatory end-of-session accuracy-checkpoint declaration.
- Restored those contract sections and explicit cross-session execution mandate while preserving the current process/CI evidence and the LAN teardown task. No product source changed. Re-run the documentation workflow on the resulting exact SHA.

## 2026-12-29 — Fix whitespace-compacted IPTV rollback log matchers

- Exact Process inventory/lifecycle run #52428302800 on `630d786761f1b75cd8c5992427e56763ba037d51` completed FAIL only in `scripts/check_process_lifecycle_integration.py` after the preceding process, PID-file, detached-start and IPTV checks passed. The traceback was a `ValueError: substring not found` at the confirmation-log matcher.
- Root cause: the checker first removes all whitespace from the entire C function, including whitespace inside string literals, then searched for log strings that still contained spaces. Both expected log literals are now written in their actual whitespace-compacted form; production code and runtime behavior are unchanged.
- Re-run the Process inventory/lifecycle workflow on the exact repair SHA before treating the integration contract as PASS. The backup branch remains untouched.

## 2026-12-29 — Make IPTV rollback declaration contract match split declarations

- Exact Process inventory/lifecycle run #52427786265 on `8836bd783347317022a95e45ae674296e1d9b685` passed the shared shell lifecycle race regression, process scanner fault/identity tests, PPPoE/detached-start rollback checks, IPTV proxy lifecycle and XUPnPD startup/stop tests, and the other preceding steps. It failed only in `scripts/check_process_lifecycle_integration.py` at the IPTV rollback declaration matcher.
- The checker whitespace-compacted the production function but incorrectly expected `stop_status` and `stop_errno` to be declared together on one line. Production correctly declares the variables independently; split the contract into two independent declaration assertions. No IPTV product code change is indicated by this failure.
- Main `8836bd783347317022a95e45ae674296e1d9b685` also contains the process-generation revalidation and execve-during-cmdline regression added by the preceding concurrent slice. The process workflow must pass on the repaired exact SHA; the initial run on `8836bd...` remains recorded as FAIL due to this checker-only mismatch.

## 2026-12-29 — Align Optware source contract with PID-generation revalidation

- Exact Process fail-closed run #52427284574 on `4bf0cc9b7be4d1ff5cf76fda55b69e015be6e7f3` ran the shared shell lifecycle regression successfully, as well as all earlier process, PPPoE and RC/PID 1 policy checks. It failed only at `scripts/check_optware_lifecycle_lock.py`: the old checker expected a positive argv[0] equality branch, while the safe implementation now uses the inverse branch to select argv[1] fallback, then compares the complete post-cmdline stat identity with the initial tuple.
- Updated the source contract to assert the actual inverse branch, explicit post-cmdline start-time/match-mode revalidation, and the deterministic PID-reuse/no-signal regression marker. This is a checker synchronization fix; process source and the passing shell regression remain unchanged. Exact-head Process workflow must rerun on the new commit.

## 2026-12-29 — Revalidate shell process generation after truncated-name cmdline lookup

- The shared shell process-lifecycle helper parsed `/proc/PID/stat` once, then read `/proc/PID/cmdline` to corroborate a truncated 15-byte `comm` prefix. A PID recycled between those reads could therefore combine the old process start time with the replacement's matching argv[1] and later authorize a PID-scoped signal against the replacement during its final identity check.
- Added a stat-identity reader and revalidated the same PID/start-time/comm match after the argv[0]/argv[1] lookup. The shared lifecycle regression injects a deterministic PID-generation replacement from the cmdline reader and asserts the snapshot and stop return UNKNOWN without sending any signal.
- Exact production/test commit and exact-head Process inventory/lifecycle Actions are recorded in the next handoff checkpoint; no local firmware or hardware result is claimed.

## 2026-12-29 — Make PPPoE rollback source contract whitespace-tolerant

- Process inventory/lifecycle push run #52425411677 on exact SHA `afdef3b3354fa27c8d67944d019a439a086cfa99` failed only in `scripts/check_process_lifecycle_integration.py`: the PPPoE rollback argument assertion expected a single-line spacing pattern, while the production call correctly wraps `&rollback_status` and `&stop_errno` across lines. All preceding regression steps passed; the failure is a formatting-sensitive source matcher, not a production/test failure.
- Normalize whitespace only for the argument-tuple assertion. Product source is unchanged; the process lifecycle workflow must pass on the resulting exact main SHA. The repair is based on live parent `cc31b1150cdf8df0a8062611e685c99c8acb64f4`, retaining the intervening procfs fallback and fixture corrections.

## 2026-12-29 — Correct MiniUPnP regression-suite lookup and exact-head checkpoint

- Exact main baseline: `528401226ce7946dd80eb54b3ba51e08a6c5fe09`.
- `528401226ce7946dd80eb54b3ba51e08a6c5fe09` corrected `scripts/check_process_lifecycle_integration.py`: MiniUPnP LAN MAC and transactional identity cases are checked in `trunk/user/rc/src/tests/miniupnpd_daemon_policy_test.c`, not the Samba NVRAM test file. This fixed a real prior checker failure; no product source changed in this commit.
- Exact-head Actions on `528401226ce7946dd80eb54b3ba51e08a6c5fe09`: LLTD #52421733016 PASS; HTTPD Authentication/Security #52421733100 PASS; Service ESRCH race #52421732966 PASS; Process inventory/lifecycle #52421733018 PASS.
- Wi-Fi restart caller errno fix is in ancestor `6ac52f13c0b423d1ed58dc817fd1f6c5d08da80e`; wireless marker/radio-state tests passed on recorded ancestor SHAs, not this exact head. MiniUPnP transactional identity source fix is in ancestor `24b31c64d0d5817a06e01b381c6a5bba8edb258c`.
- No XY-C1/DBDC firmware build is recorded for `528401226ce7946dd80eb54b3ba51e08a6c5fe09`; no L3 firmware or L4 hardware result is claimed.
- Next: inspect current-main IPTV proxy rollback callers (`iptv_proxy_rollback_failed_start`, `iptv_proxy_process_stop`, udpxy/xupnpd start) against the errno-aware grace helper; demonstrate any loss of stop errno or UNKNOWN state before changing production code.
- Backup remains read-only at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-29 — Wireless shutdown errno propagation and exact-head CI checkpoint

- Current exact main head: `9f8398f2cfe6d35433eeffc49f508684f351d9af`.
- Wireless radio shutdown now preserves the first concrete negative errno across interface-stop, bridge-detach, RT3352 iNIC isolation/monitor, guest rollback, and RGMII-disable operations while continuing independent teardown. Legacy boolean stop consumers remain behind the compatibility wrapper. The restart caller follow-up stores stop status before evaluating failure, so the source contracts must match that saved-status pattern.
- Exact-head push workflows observed at this checkpoint:
- Process inventory and lifecycle fail-closed regression #52420251172: in_progress/pending
- Wireless restart NVRAM marker failure regression #52420251085: completed/success
- AI handoff documentation contract #52420251210: in_progress/pending
- GitHub Actions Workflow File Size Guard #52420251286: in_progress/pending
- iNIC signal lifecycle stability regression #52420251080: in_progress/pending
- LLTD daemon lifecycle stability regression #52420251136: in_progress/pending
- Service lifecycle ESRCH race regression #52420251159: in_progress/pending
- HTTPD Authentication and Security Regression #52420251082: in_progress/pending
- Historical workflow failures #52418343561, #52418750105 and #52418750231 belong to earlier SHAs, not this checkpoint. Their underlying checker/log issues require exact-head revalidation before marking them resolved.
- Next: repair only reproducible exact-head checker failures, then run the source-policy and firmware workflows on the resulting SHA. Do not claim firmware L3 without build, TRX verification, and artifact upload on that same SHA.

## 2026-12-28 — Keep PID 1 recovery backoff failure reporting accurate

- `802b9e5dfec422afdf646cf799b37cada5545b4b` removes the misleading "switching to blocking wait" suffix from the recovery-shell backoff diagnostic and adds a regression for a positive errno-style backoff status when errno was not set.
- Exact-head PID 1 emergency shutdown wait #52415866586 PASS; AP/router #52415866552, DNSMasq lifecycle #52415866536, RC timezone #52415866576, PID 1 mdev #52415866558, DNS forwarder #52415866640, PID 1 notification queue #52415866593, Process lifecycle inventory #52415866565, HTTPD #52415866585, and NVRAM #52415866587 also PASS. XY-C1 #52415866621, DBDC #52415866663, storage #52415866584, and Process inventory/lifecycle #52415866563 remain pending on this exact SHA.

## 2026-12-28 — Restore existing OpenVPN TAP state after failed startup

- `45e6aef1ba2dc6cb4b5eec3eba19b36ff3cd30ea` snapshots the IPv4 address and UP/PROMISC flags of a pre-existing TAP interface before OpenVPN preparation mutates them. Rollback restores that state only after the OpenVPN process is confirmed absent and only when the startup attempt did not create the device; TUN and newly-created TAP ownership cleanup remain unchanged.
- Added GNU89 policy coverage for ABSENT/RUNNING/UNKNOWN, created-interface, and invalid-snapshot cases, plus source-order/integration assertions. The first exact-head VPN/PID-authority runs exposed a line-wrap-sensitive checker assertion (not a production or unit-test failure); `7c73e58db49e4fddc002b956af62ccd8880fc719` fixed the matcher. VPN lifecycle #52415384078, PID-file authority #52415384018, and HTTPD #52415384155 then PASS on the exact checker SHA. XY-C1 #52415210098 and DBDC #52415210124 on the production SHA were still pending; no firmware L3 or physical-router L4 claim is made.

## 2026-12-28 — Restore PID 1 DMS checker and handoff verification boundary

- Exact storage run `#52409731619` on `b8b834e7f467f42692832cb38a430459439d5c73` reached 64/66 checks then failed at inline caller-graph line 901 because a prior docs-only tree reconstruction restored an older `.github` subtree containing `assert "ret = restart_dms(0);" in rc`. The correct PID 1 DMS notification assertion from `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` is restored byte-for-byte. Product source was not implicated.
- Exact AI docs run `#52410106586` on `109d9bfc043e380c61b34dd05d596c68102469bd` failed because the handoff section was titled `## Exact-head verification` rather than the validator-required `## Verification boundary`; the section is now renamed with current evidence.
- Product source `a507e2415806e0e8ce651b4285b7622df127ca9b` is now L3 verified: XY-C1 `#52407976198` PASS with artifact `18097472398` (13,061,474 bytes); both DBDC boards in `#52407976212` PASS with artifacts `18098410427` and `18098146815`.
- This commit changes only the storage workflow regression contract and session handoff/dev log. A new exact-head storage and AI docs run is required; no physical-router L4 claim.

## 2026-12-28 — Restore explicit atomic-main-commit handoff rule

- Exact AI handoff docs run `#52409731681` on `b8b834e7f467f42692832cb38a430459439d5c73` failed because the handoff described complete-tree commits but omitted the validator-required phrase `one atomic main commit`.
- Clarified the cross-session mandate: every logical source/test slice is one atomic main commit built from one complete Git tree, advanced with a non-forced `expected_sha` compare-and-swap.
- On production source SHA `a507e2415806e0e8ce651b4285b7622df127ca9b`, XY-C1 `#52407976198` completed SUCCESS and both DBDC board jobs in `#52407976212` completed SUCCESS. Exact storage checker rerun `#52409731619` was IN_PROGRESS at the last poll.
- This is a documentation-contract correction only; it changes no product source or regression behavior and triggers a new exact-head AI docs run.

## 2026-12-28 — Restore mandatory handoff checkpoint declaration

- Exact AI handoff docs run `#52409385679` on `ccdbecadb63862f5ff91f546cc5721fb9704d0d5` failed because `SESSION_HANDOFF.md` described the end-of-session check but omitted the validator-required statement `The checkpoint is mandatory; a document edit is conditional.`.
- Restored that explicit declaration directly under the existing `## Mandatory handoff checkpoint` heading. No source or regression checker behavior changed.
- On the same parent SHA, HTTPD security `#52409385624` passed; storage hotplug `#52409385642` and XY-C1 checker-triggered validation `#52409385626` remained IN_PROGRESS. Product-source XY-C1 `#52407976198` and DBDC `#52407976212` on `a507e2415806e0e8ce651b4285b7622df127ca9b` were also IN_PROGRESS at last poll.
- This docs-only commit triggers a new exact-head AI handoff validation and rechecks the active storage workflow.

## 2026-12-28 — Align reusable storage checker with PID 1 retry helper

- The corrected storage hotplug run `#52408700079` on `fb87c658d6d1f9428874d7bc7ca35f2debc0f670` passed the DMS notification assertion and all preceding checks, then failed inside `scripts/check_storage_safe_remove.py:3565`.
- The final checker block still expected the obsolete direct `notify_rc_status("on_hotplug_mass_storage")` call and an old error string in `safe_remove_stor_device()`. Current source routes through `storage_queue_rollback_start_retry("safe removal", &saved_errno)`, which calls `rc_notify_schedule_deferred_hotplug_retry("on_hotplug_mass_storage")` and records `cannot queue storage application restart with PID 1`. The checker already validates the helper chain and errno preservation earlier in the same script.
- Updated the duplicate safe-remove block to assert the wrapper call, post-unlock ordering, no short-lived `alarm(5)`/NVRAM retry marker, and the helper's actual failure message.
- This is regression-checker-only; no product source or workflow source changed. Exact storage rerun is required.

## 2026-12-28 — Storage workflow stale DMS dispatch contract repair
- The exact-source USB storage hotplug run `#52407976565` on `a507e2415806e0e8ce651b4285b7622df127ca9b` completed 64/66 checks and failed the final broad caller-graph checker at stdin line 901. The checker still expected `ret = restart_dms(0);`, while current `rc.c` dispatches `RCN_RESTART_DMS` via `action_result = rc_notify_merge_action_result(action_result, restart_dms(0));`.
- Updated the workflow contract to check the actual DMS notification branch and merged action result. The preceding assertion continues to verify that restart notification calls merge their action result.
- This is a workflow-only change; storage production sources remain at `a507e2415806e0e8ce651b4285b7622df127ca9b`. The corrected storage workflow exact-head run is pending.

## 2026-12-28 — Refresh handoff for targeted-eject PID 1 ownership

- Live source checkpoint: `a507e2415806e0e8ce651b4285b7622df127ca9b`. External RC applets now defer successful targeted-eject storage-app restarts to PID 1; the event is queued after the storage operation lock is released, and queue failure turns an otherwise successful safe removal into failure while preserving the first errno.
- Exact-head workflow syntax `#52407976399` PASS. Storage hotplug `#52407976565`, XY-C1 `#52407976198`, wireless DBDC `#52407976212`, NVRAM boundary `#52407976233`, and process lifecycle `#52407976637` were IN_PROGRESS at the checkpoint; no exact-source PASS is inferred yet.
- AI handoff docs `#52407976077` passed on the source checkpoint. The new handoff-only commit will trigger another exact-head docs check.
- Prior L3 evidence remains scoped to source SHAs `82e3b7b`, `4f357395`, and `878a57ef`, each with Build XY-C1, TRX validation, and artifact upload PASS. Prior DBDC two-board runs passed on `4f357395` and `878a57ef`. No physical-router L4 validation.
- This is a documentation-only checkpoint; no source or workflow behavior changes.

## 2026-12-28 — Defer successful targeted-eject restarts to PID 1
- Follow-up source review found the same process-local LAN-readiness defect on the successful path: `ejata`/`ejmmc` call `safe_remove_stor_device()` from short-lived RC applets, and after unmounting one disk that function directly called `start_stor_apps()` for other remaining mounts. That could falsely fail Samba/bridge-bound daemon startup even when PID 1 owns valid LAN readiness.
- Generalized the process-context policy to `storage_start_apps_defer_to_pid1()`; external applets now mark a PID 1 restart request instead of invoking storage-daemon startup locally. PID 1 may still start services synchronously. The retry queue remains after the operation-lock release, and a queue failure now changes an otherwise-successful safe-remove result to failure while preserving its errno.
- Extended the policy unit test and both reusable and inline workflow source contracts to cover the successful targeted-eject branch, queue-after-unlock ordering, and queue-failure propagation.
- The preceding exact-head storage run `#52406829054` on `4ece7a9090cd77f2c34243ee1f68fed161e70c91` passed 62 checks and failed only because the inline physical-eject assertion did not normalize a wrapped argument; that assertion was fixed in concurrent commit `ddeb09fb9a1230fc57787b2ee13ff619db966544`. The new source change and its exact-head CI are pending.

## 2026-12-28 — Make physical-eject rollback assertion formatting-independent

- Exact-head USB storage hotplug run #52406829054 on `4ece7a9090cd77f2c34243ee1f68fed161e70c91` passed its first 62 checks and failed only at the inline caller-graph assertion for `umount_ejected()`: the source correctly calls `storage_queue_rollback_start_retry("physical hotplug eject", &saved_errno)` after releasing the lock, but wraps the second argument onto a continuation line.
- Normalize whitespace in the wrapper before checking the exact operation/retry-argument pair and lock-release ordering. The reusable `scripts/check_storage_safe_remove.py` already validates this wrapper contract; this aligns the duplicated workflow assertion with the same formatting-tolerant behavior.
- This is a CI regression-contract repair only; no production source changes. Exact-head rerun on the new commit is required. No physical-router test is claimed.

## 2026-12-28 — Storage rollback caller-graph signature matcher repair
- The exact SHA storage run `#52406162878` on `8ad5b91f6af9c22f0bb3afab28063789b9e970b7` completed with 64 of 65 steps passing; only the final caller-graph checker failed because its function parser searched for a one-line signature while the actual three-argument `umount_ejected_locked` definition wraps the final parameter onto a continuation line.
- Updated the reusable `scripts/check_storage_safe_remove.py` function lookups to locate `umount_ejected_locked(` independent of formatting, and aligned the public and targeted eject call assertions with the retry out-parameter.
- Updated all three storage-workflow inline function lookups to the same formatting-independent function-name anchor. The checker still parses the function body and separately validates the out-parameter flow and queue-after-unlock ordering.
- This commit changes regression contracts and this log only; production changes remain in `4f357395602805db7bd6507e34a4c16494846c57`. The corrected storage and HTTPD exact-head workflows will be checked separately; no hardware validation is claimed.

## 2026-12-28 — HTTPD storage safe-eject checker contract repair
- The exact-head HTTPD regression on `4c277df185008a00857912f380468ca5b9e5b6dd` reached the storage safe-eject source checker and failed with `ValueError: substring not found`: its duplicated inline extraction still requested the old two-argument `umount_ejected_locked` signature after the storage implementation added the deferred-retry output parameter.
- Updated both inline function-boundary searches and the separate inventory-policy extraction to the three-argument signature. The public physical-eject call assertion now checks `&retry_storage_start` and verifies the PID 1 retry is queued only after `storage_operation_lock` is released.
- This commit changes the HTTPD workflow contract and this log only; storage production code remains in `4f357395602805db7bd6507e34a4c16494846c57`. Storage hotplug exact-SHA run `#52406162878` on `8ad5b91f6af9c22f0bb3afab28063789b9e970b7` was still IN_PROGRESS at the last poll, with 21/65 steps passed and the BusyBox lifecycle regression active.
- Host execution of the corrected HTTPD inline checker is pending on this commit's exact SHA. No hardware or local full-firmware validation is claimed.

## 2026-12-28 — Wireless restart workflow contract repair
- Updated the radio-state and HTTPD regression contracts for the restart preflight's real status propagation: the original generator errno is returned before authentication/radio teardown, rather than being collapsed to `-1`.
- Commits: `878a57ef6cb0df5fed9565fe3a24e03bcdf86047` implemented source/test/checker behavior; `1cef05fb604d8fa1c8af6e25a53e2b2effdc8602` aligned the duplicated preflight call contracts; `728d979ef0d2e5ebca2905f1d469111e4da4bd47` aligned the preflight error-return ordering check.
- Exact-head HTTPD run #52406028878 on `728d979ef0d2e5ebca2905f1d469111e4da4bd47` exposed one additional stale assertion requiring a literal `return -1;` somewhere in both restart functions. The replacement now checks that no such collapsed return exists inside the preflight failure gate; exact-main rerun is pending.
- Product source changed in `878a57ef6cb0df5fed9565fe3a24e03bcdf86047`; this milestone updates CI contracts and the chronological log only.

## 2026-12-28 — Storage rollback PID 1 dispatch workflow contract repair
- Corrected the storage hotplug workflow's call-graph assertions for the new `umount_ejected_locked(..., retry_storage_start)` contract and added checks that physical eject, targeted safe removal, and eject-all queue rollback with PID 1 only after releasing the storage operation lock.
- Product source changed in the preceding implementation milestone (`4f357395602805db7bd6507e34a4c16494846c57`); this commit changes workflow regression coverage and the chronological log only.
- CI evidence: the exact-source storage run for `372daea961eba6642331623bf323cb7d73d39970` failed because the inline checker still requested the pre-change function signature. The corrected workflow is committed separately; its exact-head rerun is pending.
- Validation: all six stale signature/call anchors and the three new lock-release ordering assertions were checked before commit. Host workflow execution is delegated to the exact-main GitHub Actions run.

## 2026-12-28 — Restore handoff status sections after exact docs failure

- Exact AI handoff documentation run #52404403128 on 93042ae1d1954239bbfc2975a0c2d91c79d2d79a failed because SESSION_HANDOFF.md did not contain the required ## Current repository state heading. The checkpoint wording was present; the validator independently requires four stable section headings.
- This repair restores the required current-state, active-task, verification-boundary, and exact-first-action sections while retaining the mandatory checkpoint and cross-session execution mandate.
- The optional init_gpio_leds_buttons() candidate was resolved by tracing its static void definition and the void LED_CONTROL declaration; no boot-status propagation defect exists.
- The next implementation slice closes the remaining XY-C1 filter gap for gpioutils.h and scripts/check_gpio_scan_cache.py, adds the checker to FIRMWARE_VALIDATION_CHECKERS, and extends the detector unit test.
- XY-C1 #52403534149 on SHA 82e3b7bff96c0fa39f4b20dbcd4d41a38917c368 remained IN_PROGRESS at last poll; Build XY-C1 was active and TRX/artifact steps pending. Wireless DBDC #52402753653 on 5397aed3974d338fe3aeea0b0d311af45ab99cdf completed both board builds, TRX verification, and artifact upload successfully.
- No full local firmware build or physical-router test is claimed.

---

## 2026-12-28 — Repair handoff contract and close GPIO verification gap

- The refreshed `SESSION_HANDOFF.md` at `11efccd83b6d2fb4531e4eddf74db06993a9677f` failed exact AI handoff documentation run #52404137296. The failing assertion required the handoff itself to include the mandatory end-of-session checkpoint rule and cross-session execution mandate; this was a documentation-contract failure, not a source or runtime test failure.
- Corrected the handoff to include the mandatory accuracy checkpoint, conditional documentation gate, and explicit atomic-main-commit/cross-session continuation requirements. This follow-up is paired with the corresponding dev-log record.
- Wireless DBDC production cross-build #52402753653 completed SUCCESS on ancestor SHA `5397aed3974d338fe3aeea0b0d311af45ab99cdf`; both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC jobs completed firmware build, TRX verification and artifact upload. This validates that ancestor only.
- XY-C1 Firmware Validation #52403534149 remained IN_PROGRESS on SHA `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368`; all pre-build checks passed and `Build XY-C1` remained active, with TRX/artifact steps pending. No L3 claim.
- Exact-head AI handoff docs run #52404137296 failed only because the new handoff omitted the required mandatory checkpoint section and cross-session mandate. A new exact-head run is required after this correction.
- No product-source edits in this checkpoint; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-28 15:00 EST — PID 1 dispatch, DHCP retry durability, and GPIO discovery recovery

- `68b2032b1f7d0d67cb9e6de509a2d56956030583` routes Samba and MiniDLNA aliases through PID 1; `f8d39f45c026808db24622ab09ae19b8675669f8` does the same for the networkmap restart alias. This keeps `br0` readiness decisions in PID 1 rather than short-lived RC applets. Follow-up source-contract commits: `b262cf02e6f682debc7d8a9aa7c4dd2de100a01f`, `b725e1ad969db147616707153ae8fba9263da575`, `06bf873387b20599c87ad0ce3de5ee8f8814cdb8`.
- `e6bf87abb9b21b97a8b2c94bbd6dba307363bfa1` queues DHCP-bound networkmap refreshes to PID 1. Descendant commits `b60ee8d7ebf729cb8057cb9847124d320069aa32`, `59faeb46f2ddc18feab39ebe8c03e2784c869d43`, `9501b680ba8052e61d9c17574f7f266aa1fbb09c`, `f16a8ad20e921dc5f5d476abf1f925db82ea64a8`, `66439e8593a0317a97fddcb262e8dbc14713895b`, and `e26f8193ca235b1a415db79c6034050f0e6af1f1` add durable retry-marker handling and align exact source contracts.
- GPIO defect: the LED/button sysfs scanners previously cached an empty mask even when opening or completely reading their directories failed, preventing later retries. `5397aed3974d338fe3aeea0b0d311af45ab99cdf` changes them to publish only complete successful scans and adds a policy regression, static source checker, and dedicated workflow. That initial commit's test compile exposed a missing `<stddef.h>`; `2383ea198fc27683ad624d1a3dc08b544073b323` corrects it.
- Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy test: PASS. Exact GPIO regression #52402863262, process inventory #52402863305 and NVRAM transaction audit #52402863276 on SHA `2383ea1`: PASS.
- `82e3b7bff96c0fa39f4b20dbcd4d41a38917c368` extends XY-C1 firmware path filtering to the GPIO production source/header and adds a detector test. Exact process inventory #52403534225 and workflow-size guard #52403534260: PASS. XY-C1 #52403534149 was IN_PROGRESS at last poll (host checks passed, Build XY-C1 running; TRX and artifact upload pending). DBDC #52402753653 on source SHA `5397aed` also remained IN_PROGRESS. No L3 or physical-router L4 claim is made.
- Next focused task: resolve the actual declaration/definition and status contract of the unchecked `init_gpio_leds_buttons()` call in `init_router()`; only change it if a real result-propagation defect is proven.
 
---

## 2026-12-28 — Close AliDDNS CA trust-path startup gap and correct /etc tmpfs permissions

- `c46a07b845f8c1d86ece42ed4642e8a47395345c` gates AliDDNS autostart on trusted CA directory ancestry and bundle metadata, with regression coverage for symlinked directories, writable components/bundle and hard links.
- Linux 4.4 tmpfs defaults its mount-root mode to `01777`. That made the otherwise-correct `/etc/ssl` parent check reject the firmware's normal `/etc` path. `a43367388d2f150f22a75cfb8ba8b712d757a5a0` explicitly mounts `/etc` with `mode=0755`, updates the source checker and adds a sticky-mode parent regression.
- The first c46a AliDDNS run #52388370704 failed on the old static contract, not the new runtime test; `6527f3bf9e3a08464b29071631f4b1d4472b6e4b` aligned the checker and exact AliDDNS #52388827116 plus HTTPD #52388827131 passed. Other c46a host suites listed in the handoff passed.
- Exact a433 Actions had not appeared at checkpoint; c46a XY-C1 #52388370809 was still building. No current a433 firmware L3 or physical-router L4 is claimed. No local build/test is claimed.

## 2026-12-28 — Recheck SkipDBv2 readiness when a daemon is already visible

- Mainline fix: `b8d8b390f664199365e7f4171beba3d4642b0122` changes `start_skipdbv2()` so an existing process is not accepted as ready solely because the first procfs inventory finds it. Pre-existing RUNNING and newly launched daemons use the same bounded recheck; only a process confirmed ABSENT before this call is eligible for startup rollback. UNKNOWN inventory still aborts fail-closed.
- Added policy coverage for probe-required versus rollback-allowed preflight states and updated the exact source contract. SkipDBv2 Regression #52379026289 PASS and Process lifecycle inventory #52379026301 PASS on b8d8.
- Exact b8d8 XY-C1 #52379026068 was at Build XY-C1 with all preceding source/policy checks passed; TRX/artifact pending. Two-board DBDC #52379026608 was building both boards; USB hotplug #52379026869 was running its final storage eject/persistence check. Current-main firmware L3 remains pending; physical-router L4 is not verified.

## 2026-12-28 — Make CA trust-store rollback retries idempotent

- Production fix: `e7282cdc8679fca22cd49e8dc450f45732dda18f` records a pre-publication manifest of original certificate/hash leaves. Retries can distinguish an original leaf already restored from a new leaf whose staged replacement was consumed, preventing a retry from deleting the restored original.
- The first exact e728 AliDDNS run #52375538493 found a regression-fixture omission: the retry fixture had not recreated an original `a-old-hash` link already consumed by the first successful restore. Test-only commit `dc8900f2c91a747a2631a91327deee6dc3e7fc13` fixed the fixture and asserts the preserved original manifest/link. Exact dc890 AliDDNS #52375967329, HTTPD #52375967317 and Process lifecycle #52375967408 PASS.
- Exact production-source XY-C1 #52375538341 PASS on e728: Build, TRX verification and artifact upload. Artifact #18083602770 (13,059,060 bytes). L3 is verified for the CA production-source SHA e728 only; physical-router L4 remains not verified.

## 2026-12-28 — Make AliDDNS CA trust-store publication recoverable after partial rename failure

- Product commit `66762b9165ccade63feb59e17cc60cd1d974ddcf` adds a private journal and per-leaf backups while publishing the validated CA bundle, certificate files and hash links. If any later rename fails, the rollback restores old leaves and removes newly-added leaves. If rollback itself is incomplete, it preserves the stage and any remaining original backups instead of deleting the only recovery copy. Shell-comment correction: `82127bec70a7dfae34ae7e291171637533e734d0`.
- Regression commit `6aad3d8ef94595a559c206fbe5d4d26f0c78d8c1` injects both a late publication failure and a separate restore failure, then verifies retained recovery material, restoration of independent old links, and the recovery warning.
- Exact-head AliDDNS run #52373693856 on `6aad3d8`: PASS, including the expanded CA trust-store bootstrap regression and shell syntax. Process inventory #52373693788 and HTTPD security #52373693756 on the same SHA: PASS.
- XY-C1 firmware #52372769268 on production-source SHA `82127bec70a7dfae34ae7e291171637533e734d0` was still building at this checkpoint; TRX validation and artifact upload were pending. No current-source L3 or physical-router L4 is claimed.

## 2026-12-28 — Normalize guest bridge membership errors through the wireless RC status path

- Product commit `0c7890ba8988e837e1a64551b59131af805fb371` captures `errno` from guest bridge membership operations, normalizes it to a negative RC status, and preserves the normalized failure through logging/status aggregation.
- The first Wireless radio-state and Process fail-closed runs failed on stale source-contract assertions for the new helper, not on the new production regression. Checker commits `37eb372cd17495dbfd12dcfddf1308fb0cb4206b` and `1061aa4f4b8b5a33473e87495dcb0200ffed5253` aligned the static and inline workflow contracts; Wireless radio-state #52372057427 then passed on `1061aa4`.
- XY-C1 #52371543721 and two-board DBDC cross-build #52371543693 passed on source `0c7890b`. The initial stale-checker failures remain recorded; use the later exact-head PASS as the completed verification, not as evidence that the earlier failing runs passed.

---

## 2026-12-28 — detect_wan existing-process startup now requires PID-file readiness

- Product/workflow commit `fae77d6e22cd13ddfb9bedd9519faadd2fcea997` fixes the idempotent-start race where generic process inventory returned RUNNING and `PROCESS_PRESENCE_START_NOTIFY` caused success before the daemon published its validated `/var/run/detect_wan.pid` identity.
- Both newly launched and already-visible monitor paths now use the bounded PID-file readiness check. Non-`EAGAIN` UNKNOWN states fail closed; launcher failure remains a failure and cannot be hidden by a racing PID-file from another process.
- The WAN workflow now compiles/runs the shared detached-daemon postcondition regression with GNU89, `-Werror`, ASan and UBSan, and checks production wiring plus push/PR path filters. Host preflight: replacement anchors and workflow path manifests PASS.
- Exact-SHA status at checkpoint: WAN run #52367750946 IN_PROGRESS; workflow-size guard #52367750931 PASS; process runs #52367751636 and #52367750531 QUEUED; XY-C1 firmware #52367751783 IN_PROGRESS. No local build/test is claimed. Physical-router L4 remains unverified.

## 2026-12-28 — Watchdog missing-service debounce now breaks on UNKNOWN inventory

- Product commit `2154671329d0f44ac26fedf60fb8e60f71fb224a` adds a shared saturating streak helper and applies it to HTTPD and DNSMasq recovery. Only consecutive confirmed ABSENT scans count; RUNNING, UNKNOWN, and invalid states reset the streak. Regression coverage includes ABSENT → UNKNOWN → ABSENT, threshold saturation, and invalid enum values.
- The first watchdog CI attempt #52360718488 failed because the standalone test compile could not find the staged shared `process_inventory.h`; it was a test include-path problem. Workflow commit `572ab56c0403b4779416b0da36941c4a0d02639e` added `-I trunk/user/shared/src`; exact watchdog regression #52360912131 then PASS. Current Process inventory/lifecycle source-check rerun #52361641693 is IN_PROGRESS after updating its obsolete literal assertion.

## 2026-12-28 — OpenVPN TAP startup rollback now tracks bridge membership ownership

- Product commit `5d8d6626b45f1c4e27da074a7b025582ff9a6eac` separates bridge-membership ownership from TAP-device ownership. Rollback detaches only the bridge membership added by the failing attempt and leaves a pre-existing TAP device up; cleanup remains gated on confirmed daemon absence.
- Policy/runtime regression and source-contract checks cover owned versus unowned membership, newly-created interface, and RUNNING/UNKNOWN process states. Exact VPN server lifecycle #52359177409 PASS on checker descendant `e58a716bc972faeb1f1710ca78549559e5ecee34`.

## 2026-12-28 — LAN restart preserves the first preflight/rollback error

- Product commit `a7758743f9763ea43ede93abf597ca0f32fc69da` keeps the earliest restart failure when VPN stop or DNSMasq lock acquisition aborts the transaction; cleanup/rollback failures do not overwrite the primary status or errno.
- Static checker follow-ups aligned with the final source order and first-error fallback. DNSMasq run #52359951601 PASS on `42cb0255d7ddfad724917c3706c319c89c59a2bf`; HTTPD security #52359744691 PASS on `48ec32496baa7a4442c64c1bf979fa6787669805`. The broad Process checker exposed a stale expected literal; its semantic correction is in `cd93d012ab47b55501078dbeb1d4e265bbf70ecd` and a path-name correction in `0ff1a9ff88d8b4f75028aa87e106b8028c80c909`; exact rerun #52361641693 was still in progress at checkpoint.

## 2026-12-28 — LAN/DNSMasq workflow contracts aligned with first-error restart policy

- Mainline checker commit: `371ec647dbc31806818421206684bbb451e326e4` updated `scripts/check_lan_restart_dnsmasq_stop_gate.py` and `scripts/check_lan_restart_dhcp_stop_recovery.py` to match first-error status aggregation and avoid indentation-sensitive source extraction.
- Follow-up mainline commit `42cb0255d7ddfad724917c3706c319c89c59a2bf` aligned the DNSMasq lifecycle workflow's inline assertions with `return restart_status` and preservation of the first errno. The HTTPD checker follow-up also adjusted the generated-lease trust boundary source assertion.
- Prior failures were stale checker expectations against already-updated `net_lan.c` semantics; use the exact-head Actions above for final confirmation. No claim is made from ancestor SHA results.

## 2026-12-28 — Exact-source XY-C1 firmware validation completed

- Product-source SHA: `d4ea6e67c55c2e106d472c894add826df1614407`; XY-C1 Firmware Validation #52346498354 completed SUCCESS.
- Build XY-C1, TRX verification and artifact upload all passed. Artifact #18071887038 (`XY-C1-firmware-d4ea6e67c55c2e106d472c894add826df1614407`) is present, not expired, and 13,056,706 bytes. Firmware L3 is verified for `d4ea6e67` only.
- Exact d4ea host Actions PASS: DHCPv6 IA #52346498385, WAN DHCP callback #52346498286, Process inventory #52346498424, HTTPD #52346498343, USB hotplug #52346498382 and NVRAM audit #52346498342.
- Documentation SHA `bd49d1e526112a998360b93ecbb3100dc5d05956`: AI handoff #52348156152, six MiniUPnP checks (#52348156399, #52348156128, #52348156321, #52348156145, #52348156227, #52348156157) and 802.1x #52348156218 all PASS.
- Physical-router L4 remains NOT VERIFIED. Next work should target a new reproducible RC/PID 1 or network/router-state defect, not repeat closed reviews.
## 2026-12-28 — Filter nested DHCPv6 resource Status Codes by option type

- Parent: `888e40d9e3e47dfee21d3751103ac3338c28e67d`; result: `d4ea6e67c55c2e106d472c894add826df1614407`.
- Follow-up review caught an overbroad resource suboption scan: testing only `DHCP6_LISTVAL_NUM16` could mistake an unrelated numeric suboption for a Status Code. The source now requires both `D6_OPT_STATUS_CODE` and NUM16 before evaluating the nested status.
- Added the policy helper applicability matrix test and extended `scripts/check_dhcp6c_ia_publication.py` to enforce the option-type guard before lease updates. One complete 4-file tree/commit was published with a non-forced expected-SHA main update.
- Exact d4ea Actions: DHCPv6 IA publication #52346498385 PASS; WAN callback #52346498286 PASS; process lifecycle inventory #52346498424 PASS; HTTPD #52346498343 PASS; USB storage #52346498382 PASS; NVRAM audit #52346498342 PASS. XY-C1 firmware validation #52346498354 was still building when this handoff was written; TRX and artifact steps were pending. L3 for d4ea is not yet verified.

## 2026-12-28 — Honor Status Codes scoped to DHCPv6 IA resources

- Parent: `ea379f887f82721624210254bdcfd10c83829fb9`; result: `888e40d9e3e47dfee21d3751103ac3338c28e67d`.
- Added resource-level status evaluation for IAADDR/IAPREFIX in `update_prefix6()`: no nested status means implicit Success; an explicit non-Success skips that individual resource without applying or refreshing its lease. Other resources in the IA remain eligible for processing.
- Added policy/test/source-checker coverage. Exact-SHA DHCPv6 workflow #52345102245 PASS; the exact d4ea follow-up workflow #52346498385 also PASS after type-guard refinement.
- The accompanying XY-C1 firmware run for 888e40 was superseded by the d4ea run; only the exact d4ea run determines current L3 status.

## 2026-12-28 — Treat an empty Aria2 process inventory as absent before storage publication

- Parent main: `1f11bb6bac0cea04d90b2e6a32313852501a72a0`; result: `3ad19ffa76757d1673965fe13fa88b5ef338c2a6`.
- Found that `aria_process_state_once()` performed a complete procfs scan, but then required the configured storage config/download directories before checking whether any verified managed daemon existed. This contradicted its comment and existing shell regression: before `/mnt/aria` is published, an empty inventory should be ABSENT, not UNKNOWN, so startup can proceed to storage publication.
- Reordered validation: recheck executable inode/path stability, return ABSENT for an empty verified candidate set, and require stable config/download directory identities only when a live candidate exists. Extended `scripts/check_aria2_process_identity.py` to enforce the ordering. Existing `aria2_process_identity.sh` regression covers an absent daemon with an unpublished storage path.
- Exact 3ad Actions: Aria2 process identity #52341500991, path confinement build #52341500970, process lifecycle #52341500977, process inventory #52341501184, HTTPD #52341501007, USB storage #52341500772 and storage no-follow #52341501097 all PASS. XY-C1 firmware run #52341500965 remained in progress at handoff; Build/TRX/artifact are not yet verified.
- Repaired handoff title/sections after documentation-only parent #1f11bb6 failed because `## Current repository state` was missing. Verify this documentation repair commit's exact-head Actions.
 
## 2026-12-28 — Discard full-bucket DHCPv6 rate-limit idle credit

- Parent main: `933bc1d94435ac158d30c67ec5ba6b062944039c`; result: `fbb9b7957af431861578c1ed2d4295eba8518611`.
- Found that fractional idle refill time could accumulate while the token bucket was already full. Draining the burst then inherited that idle credit and could issue the next token earlier than one complete refill interval after the burst.
- Reset the refill baseline to the current monotonic time whenever a send consumes from a full bucket. Added a regression that waits almost one interval while full, drains the burst, and verifies the full refill delay; updated the source checker.
- Exact fbb SHA DHCPv6 workflow #52340678706: rate-limit GNU89/Werror/ASan/UBSan compile/run and source integration checker PASS; remaining job steps were in progress/pending. XY-C1 #52340678636 had not reached Build XY-C1; L3 pending.

## 2026-12-28 — Cancel deferred DHCPv6 retransmission after a valid Reply

- Parent main: `22a194c5f8656104cb25ef94804ea2339ca458cc`; result: `933bc1d94435ac158d30c67ec5ba6b062944039c`.
- A valid Reply could arrive while a retransmission was waiting for a token. If IA application or the configuration script then failed, the callback scheduled a bounded local retry, but the stale `rate_limit_pending` fast path could bypass that delay and send immediately when a token became available.
- Clear the superseded retransmission state immediately after the Reply passes retryable Status-Code handling and before IA/script work. Added the policy helper, GNU89 regression cases and exact source-order assertions.
- Exact SHA Reply script retry #52339492759 and IA publication/source integration #52339492714 PASS; rate-limit policy compile/run and source checker PASS. XY-C1 #52339492718 was still building at checkpoint; TRX/artifact pending.

## 2026-12-28 — Preserve the DHCPv6 Advertise collection deadline under rate limiting

- Parent main: `c9ff7d1901f96c9dead6c5883c94e4ab25bb1ba8`; result: `22a194c5f8656104cb25ef94804ea2339ca458cc`.
- The token-wait timer replaces the expired Solicit timer. When the first Advertise arrived, calculating the collection interval from that replacement timer extended the already-expired Solicit retransmission deadline.
- Capture whether the incoming Advertise supersedes a deferred Solicit before clearing the pending flag. The policy helper now returns zero collection delay for that expired exchange and otherwise retains the normal remaining interval. Added GNU89 boundary tests and source-order checks.
- Exact-SHA validation passed, including DHCPv6 policy/integration checks and XY-C1 Build, TRX verification and artifact upload on this product-source SHA. This evidence predates later source fixes.

## 2026-12-28 — Advance DHCPv6 Solicit after an accepted Advertise

- Parent main: `404d711bd0c67a7314bbc78f0bdd2d8a83b5aa34`; result: `c9ff7d1901f96c9dead6c5883c94e4ab25bb1ba8`.
- An accepted Advertise did not supersede a queued Solicit retransmission. The timer fast path could therefore resend the old Solicit rather than progressing to the selected server's Request.
- Added a state-specific pending-retry transition: clear only for an accepted Advertise while the exchange is SOLICIT; preserve pending state for unrelated exchanges. Added GNU89 policy cases and source-integration assertions.
- Exact-head DHCPv6 regression/source checks passed. Later follow-ups refined the Advertise collection deadline and valid-Reply local retry handling; the newest SHA remains the current firmware-validation target.

## 2026-12-28 — Revalidate WireGuard remote starts against live AP/router mode

- Parent main: `4c31abc67bd653b7985fb435dc45cc6dc34bf4a8`; result: `f2aa97c24bb33e9dc7b1ee56a565b5f2a2c7c66c`.
- Found a router-to-AP race in the generic remote-listener launch gate. WireGuard relied on the process-local `vpn_server_runtime_start_allowed` snapshot from boot or the last firewall refresh; unlike VPN-server startup, this gate did not read live AP/router mode. A queued WireGuard restart could run before the mode-transition firewall/WAN notification and reuse a stale router grant.
- Added a checked live-mode policy function and made `services_remote_listener_start_status()` fail closed on AP or unreadable mode, latching cached authorization to denied until a successful firewall/WAN refresh grants it again. Added GNU89 policy cases and tightened the remote-listener source checker.
- Exact-SHA Firewall Startup #52318729309 PASS, including compilation/execution of `firewall_startup_policy.c` and the updated source checker; WireGuard lifecycle #52318729716 PASS. An isolated GNU89 `-Wall -Wextra -Werror -fsanitize=address,undefined` policy regression also PASS. At last exact-head poll, 36/45 workflows completed PASS, 9 were still running, and no failures were reported.
- XY-C1 #52318729378 and DBDC #52318729852 were still building on this source SHA; Build/TRX/artifact L3 is not yet claimed. No full local checkout was available (clone failed because github.com DNS could not resolve); router L4 remains NOT VERIFIED.

---

## 2026-12-28 — Propagate factory EEPROM post-write verification failures

- Parent main: `2059bc6a39d48687443b5f0096171c46d9f90e22`; result: THIS COMMIT.
- Caller review found that `set_wired_mac`, `set_wireless_mac`, and `set_wireless_cc` invoked their corresponding EEPROM read/validation helpers after a successful MTD write but discarded the helpers' failure status. A failed or invalid readback therefore still returned CLI status 0 and falsely reported the setter as successful.
- Added `eeprom_mtd_write_verify_status()`; all three setters now preserve write failures and propagate readback failures, printing an explicit verification error and returning nonzero. The EEPROM policy regression exercises success, negative/positive write errors, and negative/positive readback errors; the existing source checker pins all three caller paths.
- The existing EEPROM MTD workflow already compiles the GNU89 policy regression and runs the production integration checker on changes to these files. Parent firmware validation: XY-C1 #52315867514 passed Build/TRX/artifact; DBDC #52315867363 passed both board Build/TRX/artifact jobs. This source change requires its own exact-SHA firmware/build checks; hardware L4 remains NOT VERIFIED.

---

## 2026-12-28 — Align radio restart CI contracts with PID 1 dispatch

- Parent main: `d1205500fc7507507d44e98168c7f6aafde3d6e8`; result: THIS COMMIT.
- Exact push SHA `d120550` had two checker-only failures after the radio restart applets were routed through PID 1: HTTPD Authentication #52315867462 still required the child applets to call `restart_wifi_rt/wl()` directly; Wireless Radio State #52315867665 still required the child applets to resolve scheduled targets and invoke restart helpers themselves. The existing PID 1 handler assertions already verify checked target resolution and band-specific restart execution.
- Updated both inline workflow contracts to require `notify_rc_status(RCN_RESTART_WIFI2/5)` in each child applet and forbid the old direct-child calls. No product source changed in this validation repair.
- Rotated the 119-entry root log per protocol: preserved the oldest 100 complete records verbatim in `docs/dev-log/2026/12/part-090.md` and retained the newest 19 plus this milestone (20 root records). XY-C1 #52315867514 and Wireless DBDC #52315867363 were still building on product/source SHA `d120550` at preparation time.

---

## 2026-12-28 — Serialize full radio restarts through PID 1

- Parent main: `16c08715ba3ee7ac38f05145a473805d05325258`; result: THIS COMMIT.
- Caller review found `radio2_restart` and `radio5_restart` ran `restart_wifi_rt/wl(..., 1)` directly in short-lived RC applets. Those full config/driver transitions have no enclosing cross-process lifecycle lock; parallel band restart applets could interleave stop/start and DBDC peer recovery. PID 1 already has `RCN_RESTART_WIFI2/5` handlers with checked scheduled-target resolution and the same restart functions, processed through its serialized notification loop.
- Routed both aliases through `notify_rc_status(RCN_RESTART_WIFI2/5)`. Extended `check_rc_service_alias_dispatch.py` to assert both child-to-PID1 handoffs and the retained checked target/restart dispatch; wired it into Wireless Radio State push/PR validation. DHCP AP-host preflight checks remain intact.
- Exact parent `16c0871` Actions: 10/10 completed PASS, including DNSMasq lifecycle, AI handoff and related MiniUPnP/HTTPD/802.1x checks. XY-C1 #52313562881 and DBDC #52313562880 remain in progress on product-source SHA `dcad132e`; no MIPS L3 or physical-router L4 is claimed.

---

## 2026-12-28 — Align Wing lifecycle contract with PID 1 DHCP dispatch

- Parent main: `fb28d1bb28ce691763b0260a79fd67e2a17b3197`; result: THIS COMMIT.
- Exact push run `#52314257630` failed only at `scripts/check_wing_dnsmasq_lifecycle.py:68`: all preceding DNSMasq C/policy regressions and Wing shell regressions passed, but this second checker still required the `restart_dhcpd` child alias to call `restart_dhcpd()` directly.
- Updated that assertion to require `notify_rc_status(RCN_RESTART_DHCPD)` and forbid the stale direct return path. The existing check that the underlying `restart_dhcpd(void)` function owns the DNSMasq lifecycle lock is retained; no product source behavior changed in this validation-only repair.
- New push Actions must validate the updated checker. MIPS L3 and physical-router L4 are not claimed by this script-only commit.

---

## 2026-12-28 — Align DNSMasq source contract with PID 1 DHCP restart dispatch

- Parent main: `dcad132e84d8c49726e7091d09d179078877027c`; result: THIS COMMIT.
- Exact-head Actions for `dcad132e84d8c49726e7091d09d179078877027c`: 60 runs observed (28 success, 11 in progress, 20 queued, 1 failure). DNSMasq lifecycle run #52313562900 was the only completed failure at this poll.
- Its daemon-start/status regression had passed the earlier C compile and runtime policy regressions, then failed at inline Python `<stdin>:284` on the stale assertion `ret = restart_dhcpd();`. The child alias now correctly queues `RCN_RESTART_DHCPD`; PID 1 owns the AP/router mode check and AP-mode host refresh. Replaced the stale assertion with a required `notify_rc_status(RCN_RESTART_DHCPD)` check and a prohibition on the old direct return path. The dedicated `check_rc_service_alias_dispatch.py` independently validates the PID 1 handler's fail-closed mode handling and host-refresh ordering.
- Caller-backed review of the remaining direct `restart_dns` and `restart_networkmap` aliases found their lifecycle-locked helpers use process inventory/identity validation and live bridge-readiness checks, not PID 1-only boot snapshots. No speculative routing change was made.
- The new commit needs a fresh exact-head Actions run. No complete local checkout, local compile, MIPS L3 or router L4 is claimed.

---

## 2026-12-28 — Route DHCP daemon restart alias through PID 1

- Parent main: `8a56bf821f4e914bac3611f523427413de60f2f9`; result: THIS COMMIT.
- Caller-backed review found that the short-lived `restart_dhcpd` RC applet called `restart_dhcpd()` directly, bypassing PID 1's `RCN_RESTART_DHCPD` dispatch. That dispatch performs a checked AP/router-mode read, refreshes AP-mode hosts, and starts DNSMasq only after the host refresh succeeds. The service's own lifecycle lock did not provide this PID 1 mode/host context.
- Routed the applet through `notify_rc_status(RCN_RESTART_DHCPD)`. Added `scripts/check_rc_service_alias_dispatch.py` to pin the child queueing contract and PID 1's unknown-mode fail-closed / AP-host-refresh / router-mode behavior; wired the checker and path filter into Firewall Startup push and pull_request validation.
- No complete repository checkout or firmware build is available here. Exact-head Actions must validate this commit; MIPS Build/TRX/artifact L3 and physical-router L4 are not claimed.

---

## 2026-12-28 21:53 UTC+8 — Remove the remaining inline-firewall CLI source expectation

- Parent main: `08f9b619500adf61832b880cf57505cc015d0510`; result: THIS COMMIT.
- Exact-head checks on `08f9b619500adf61832b880cf57505cc015d0510` validated the telnetd checker, VPN checker, modem/WAN source contract, notification-queue workflow, and AI handoff contract. Firewall Startup still found a second, older inline Python assertion later in the same step that required the `restart_firewall` alias to run the full firewall lifecycle in the child process.
- Replaced that stale assertion with the same queue contract: the alias must enqueue `RCN_RESTART_FIREWALL` and must not call the firewall refresh implementation. Existing assertions separately inspect the PID 1 notification handler for NAT reload, serialized firewall rebuild, protected-listener refresh, and result propagation.
- At checkpoint, the Firewall Startup step was the sole confirmed fail on this SHA; XY-C1 cross-build and several lifecycle jobs remained in progress. No firmware result is claimed.
- No local checkout is available. Re-run the corrected Firewall Startup workflow on the new exact SHA, then close out the still-running jobs and continue independent caller-backed review.

---

## 2026-12-28 21:51 UTC+8 — Align legacy source contracts with PID 1 RC alias dispatch

- Parent main: `e1537ebd1f93f0b677f2b8ea7696cf6a95c5a79e`; result: THIS COMMIT.
- Exact-SHA Actions for `e1537ebd1f93f0b677f2b8ea7696cf6a95c5a79e` exposed stale source contracts, not runtime or compile failures. Telnetd lifecycle expected the CLI alias to call `run_telnetd()`; VPN server lifecycle expected a direct `restart_vpn_server()`; the modem/WAN checker expected the CLI alias to perform the firewall lifecycle inline; the notification-queue workflow also expected the old direct telnetd call. Those expectations contradict the deliberate PID 1 queue handoff.
- Updated the affected scripts/workflows to require `notify_rc_status(RCN_RESTART_TELNETD)`, `notify_rc_status(RCN_RESTART_VPNSVR)`, or `notify_rc_status(RCN_RESTART_FIREWALL)` in the short-lived alias while retaining assertions that PID 1 handlers perform the operation and aggregate results.
- Corrected the Firewall Startup regression's VPN dispatch slice to inspect bytes immediately following the exact `RCN_RESTART_VPNSVR` handler marker. The former end-marker split was brittle.
- Parent-SHA Actions: Firewall Startup, VPN server lifecycle, telnetd lifecycle, modem/WAN, PID 1 notification queue, and Process inventory failed at source assertions. Related focused C compile/regression steps passed before these failures. The six stale source-contract failures are being corrected together.
- No full local checkout is available; no local build/host test is claimed. Fresh exact-head Actions are required; firmware results from older SHAs do not carry forward.

---

## 2026-12-28 21:45 UTC+8 — Keep direct VPN server restart in PID 1

- Parent main: `7952825e215644d88460a39488b490c4b5eae181`; result: THIS COMMIT.
- Continued the RC alias caller trace and found `/sbin/restart_vpn_server` called `restart_vpn_server()` in the short-lived alias process. `start_vpn_server_locked()` checks `services_remote_listener_start_status()`, which reads PID 1's process-local firewall/WAN authorization snapshot. In a child process that flag is default-denied; restart can stop the running server and then refuse to relaunch it even when PID 1 had verified the prerequisites. The PID 1 `RCN_RESTART_VPNSVR` handler already owns the intended restart.
- Changed the alias to enqueue `RCN_RESTART_VPNSVR`. Extended the Firewall Startup source contract to assert the direct alias forwards and the PID 1 handler dispatches `restart_vpn_server()`.
- Exact parent-SHA `7952825e215644d88460a39488b490c4b5eae181` push Actions were queried: 60 runs returned, with no FAIL observed at the poll; most relevant runs were still queued/in progress. Those do not validate this commit. Local checkout/host suite unavailable; no compile or MIPS firmware result is claimed. Check fresh exact-head Firewall Startup and XY-C1/DBDC Actions.

---

## 2026-12-28 21:43 UTC+8 — Route context-sensitive service aliases through PID 1

- Parent main: `6a5fd6b486711ba153fa5f409f5c6cf7c37ecde2`; result: THIS COMMIT.
- Caller-backed review found `/sbin/run_telnetd` and `/sbin/restart_firewall` are links to the shared RC binary and execute in short-lived processes. Those processes do not own PID 1's `services_set_protected_listeners_boot_policy()` snapshot: the runtime gate therefore sees default-denied state, while direct firewall refresh can run containment stops against live daemons using an uninitialized boot context. The direct firewall branch also omitted the PID 1 handler's NAT-module reload.
- Changed both aliases to enqueue `RCN_RESTART_TELNETD` / `RCN_RESTART_FIREWALL`; PID 1 now performs the existing locked service/firewall path with its persistent boot context. Extended the Firewall Startup workflow's source contract to require forwarding from the child aliases and verify that PID 1 retains the actual telnetd, NAT, firewall and listener-refresh dispatch.
- Local checkout/host suite unavailable; no local compile or host regression is claimed. Exact-head push Actions must validate this commit. MIPS firmware L3 and hardware L4 are not claimed.

---

## 2026-12-28 — Preserve unknown MiniUPnP interface-index errors

- Parent main: `41b97a6aa2a6e765f27620169fde082578ea3874`; result: `272b455fd8fb2884885e82ab9c59a22d620f1a91`.
- Caller-backed review found `miniupnpd_lan_interface_check_live()` classified every zero return from `if_nametoindex()` as a missing interface. That collapsed permission, resource, and errno-less failures into MISSING rather than UNKNOWN/UNAVAILABLE.
- Added `miniupnpd_lan_interface_index_status()`: a nonzero index is READY; only ENODEV/ENXIO are MISSING; all other zero-index results are UNAVAILABLE. The live probe clears errno before lookup, classifies the result before opening the ioctl socket, and preserves the errno or uses EIO when none is available.
- Added cases for READY, ENODEV/ENXIO, EACCES/EPERM/EIO, and errno-less failure. The MiniUPnP workflow enforces helper behavior, source ordering, and regression cases.
- Focused GNU89 / `-Wall -Wextra -Werror` / ASan / UBSan host regression PASS. Exact SHA 272 Actions: 23 PASS, 0 FAIL, 1 PENDING; DBDC both boards Build/TRX/artifact PASS, XY-C1 #52300109967 still pending. No full local firmware build or hardware L4 is claimed.

## 2026-12-28 — Align process lifecycle checker with hardened log regression

- Parent main: `1783c83add0c3aa99c24d27ce6adba969abe23d6`; result: `41b97a6aa2a6e765f27620169fde082578ea3874`.
- `shutils_log_errno.c` uses `logmessage("errno-test", "probe %d: %s", 17, untrusted_value)`, while `check_process_lifecycle_integration.py` still expected the former two-argument marker. Updated the checker to the exact test call; no production source changed.
- Exact Process inventory/fail-closed #52299576100, service ESRCH race #52299576104, LLTD lifecycle #52299576170 and HTTPD #52299576174 PASS.

## 2026-12-28 — Repair mdev SIGUSR2 checker and preserve IPv6 output contracts

- PID 1 consumers had moved to the four-output `init_signals()` contract. `1c5ce0a67cc14e6cb3d97d2dbfaecdc27c889148` updated the five stale mdev workflow call markers and SIGUSR2 assertions; `1783c83add0c3aa99c24d27ce6adba969abe23d6` fixed malformed embedded Python assertion syntax. Exact mdev #52299507904 PASS.
- The IPv6 restart policy regression retained both legacy WAN-route and new DNSMasq stop-gate output markers in `4e5fded0594d31092e869085851401edeb8e7acc`. WAN route #52299330053, IPv6 service-type #52299330082, Process inventory #52299330078, AP/router #52299330162, HTTPD #52299330121 and NVRAM #52299330526 PASS.
- XY-C1 #52299330047 was host-only for that checker/test-only SHA: Build, TRX, and artifact steps were SKIPPED, not firmware L3 evidence.

## 2026-12-28 — Repair dependent workflow and PID 1 source-check contracts

- `655d74133a7d46a0c1bb461bcb60fcd977243234` removed a duplicate `net_wan.c` path from Firewall Startup workflow triggers.
- `fe4257ff47aece9cbb584c9fbd81798153cb6eba` aligned PID 1 boot and NVRAM transaction checkers with the four-output SIGUSR2 status contract. `8e11cfbe04764f8b6f37c41e223dc18609239d2e` repaired the dependent WAN-route IPv6 output marker.
- These were checker/workflow-only repairs, not product-source builds. Firmware L3 must always be tied to the exact production-source SHA.

---

## 2026-12-28 — Align SIGUSR2 and IPv6 restart checker contracts

- Parent main: `7ae4c12c86d81da922aa21369c0560e7ca310c66`; result: THIS COMMIT.
- Exact-head checks on `7ae4c12c`: DNSMasq lifecycle #52298210915 PASS; Firewall Startup #52298210933 PASS; Process lifecycle inventory #52298211040 PASS; WAN DHCP callback #52298211086 PASS; HTTPD security #52298210941 PASS; AP/router checked-consumer #52298211010 PASS; IPv6 service-type #52298210863 PASS. XY-C1 #52298210965, Wireless DBDC #52298211042, Process inventory #52298210812 and NVRAM #52298211032 were still IN_PROGRESS at inspection.
- Two exact-head checker failures were isolated:
  - PID 1 / mdev / process consumers failed in `scripts/check_dev_init_boot.py` at the SIGUSR2 merge assertion because `sigusr2_block` is whitespace-collapsed, but the expected token incorrectly includes a space immediately after `pid1_signal_status_merge(`. Production `init.c` calls `pid1_signal_status_merge(signal_status, sigusr2_safety_status)`; corrected the source contract to match that exact compact form. The PID 1 clock-init and dev_init shell regressions passed before the checker error.
  - WAN route #52298211002 passed all C policy regressions and failed only its final inline checker: the expected IPv6 policy-test output still used the previous message, while the new DNSMasq stop-gate test correctly prints `IPv6 restart runtime-mode, DHCPv6 stop-failure and DNSMasq stop gate policy: PASS`. Updated the workflow assertion to the actual output; the new production stop gate and unit cases remain unchanged.
- This commit changes only two test contracts. Structural pre-commit checks verified the exact production SIGUSR2 merge spelling and the IPv6 test's current PASS string. Re-run Process/mdev/Aliyun WebDAV/ WAN-route Actions on this exact commit. No firmware build or hardware validation is claimed.

---

## 2026-12-28 20:37 UTC+8 — Revoke AP-boot listener exception on a WAN-only router-mode transition

- Parent main: `60acc090c0a6f94948357593712b964265f44623`; result: THIS COMMIT.
- Exact-head Actions for `60acc090c0a6f94948357593712b964265f44623`: 10/10 push workflows completed SUCCESS, 0 pending, 0 failures. This includes FRP asynchronous lifecycle, HTTPD authentication/security, process and MiniUPnP regressions, 802.1x, and the AI handoff contract.
- Caller-backed review found a listener authorization gap. `full_restart_wan_with_start_status()` documents that a WAN restart can be the only notification for an AP/router mode transition. It revoked listeners on unreadable-mode and current-AP exits, but the current-router path proceeded without refreshing the listener runtime policy. When PID 1 had booted in AP mode, protected local listeners retained the AP boot exception and could later be restarted after entering router mode without a router INPUT firewall refresh. The existing policy already explicitly rejects AP-boot authorization in router mode; this path simply failed to invoke it.
- Added a policy predicate for the verified AP-boot -> router-mode transition and a service helper that uses the existing runtime revocation machinery with firewall status `EIO` (fail closed). The WAN restart invokes it before interface/route reads and aborts if listener containment fails. Router boots are unaffected; unknown mode and AP-mode paths retain their existing handling. Added a host regression for transition predicates, source-contract checks, and included `services.c` / `net_wan.c` in push path filters so future fixes trigger this workflow.
- Local validation: isolated C policy regression compiled with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined` and passed. Full repository firewall startup unit and static checker are delegated to exact-head Actions; no full firmware build or hardware validation is claimed.

---

## 2026-12-28 20:19 UTC+8 — Align FRP idempotence source-check anchor

- Parent main: `615c21134f17b9dd68bafad463ff496111470bbd`; result: THIS COMMIT.
- Exact-head FRP run `52293231376` reran the complete download, extraction, asynchronous startup, crontab, boot, config, process-stop, lock, and CA-seeding regressions successfully. The final Python source-contract step failed because the checker searched for the old comment text `# A complete package is reused;` after the test comment changed to `# A complete package is reused by the extractor ...`. Its case extraction therefore returned an empty string; the test itself passed.
- Updated the checker anchor to the current test comment. The direct extractor invocation and no-Make requirement remain enforced. AI handoff contract `52293231222` passed on the same parent SHA.
- Validation: inspected the exact failing traceback and source strings; verified the corrected anchor selects the idempotence block and its direct extractor call. Full FRP workflow must rerun on this commit. No product source changed; L3/L4 are not applicable.

---

## 2026-12-28 20:17 UTC+8 — Isolate FRP extraction idempotence from downloader cache validation

- Parent main: `4e04afe9b517383875328174013443a2938dc6c6`; source/test baseline: `bd3c88101b717e76a0ef25bc3c935294b827806b`; result: THIS COMMIT.
- Exact-head FRP workflow `52292437713` on the source/test baseline failed at the extraction-idempotence case. The test prepended a tar mock that rejects every tar command, then invoked `make extra_test`; the newly required `download_test` prerequisite correctly re-validates the cached archive with `tar -tzf`, rejects it under the mock, and attempts the real release URL (404 in CI). This is a test-isolation defect, not a demonstrated production extraction failure.
- The idempotence fixture now invokes `frp_extract.sh` directly while the tar mock rejects all tar use. The standalone FRP source checker requires that isolated invocation and rejects reintroducing the Make downloader prerequisite into this case. Other Make-based fixtures continue to verify their pinned local archive cache.
- Local validation: `sh -n` on the complete production `frp_extract.sh` and an isolated complete-package idempotence invocation with tar forbidden both PASS. The full repository regression was not run locally because a complete checkout is unavailable; verify the exact-head FRP Actions on this commit. No product firmware source changed; L3/L4 are not applicable to this test-only correction.

---

## 2026-12-28 20:22 UTC+8 — Adapt FRP extraction tests to verified-download prerequisite

- Parent main: `6cc508d45afb3c1e85ebcd193dbfebd1708476e1`; result: THIS COMMIT.
- Exact-head FRP workflow `52291768838` on `729ac13f210047f0002c34af9fe1153330f5eb63` passed all archive download/checksum/cache tests and shell syntax checks, then failed at the first extraction test because the isolated Makefile fixture did not include the newly required `frp_download.sh` prerequisite. The failure is a harness setup mismatch; the production Make dependency is still needed to serialize parallel builds.
- Each Make-based fixture now copies the downloader as well as the extractor, computes the generated fixture archive's SHA-256, and passes it through to the prerequisite. The downloader therefore validates and reuses the local archive cache without network access before the extraction regression runs. The checker enforces this for the normal, partial-failure and traversal fixtures.
- Re-run the FRP lifecycle workflow on this exact commit; the previous run's download regression was PASS and extraction failed before reaching the extractor.
 
---

## 2026-12-28 20:09 UTC+8 — Fix PID 1 boot checker whitespace normalization

- Exact-head `1eae0a3dc1ae70234b2127cdae6be4cec1c6621e` passed the RC boot/WAN/firewall/LAN policy regression, but mdev configuration failed in `scripts/check_dev_init_boot.py:695`. Three copies normalized source using `" ".join(loop.split())` but compared the four-argument `init_signals()` call and the preceding SIGUSR1 block using whitespace-free tokens.
- Added a separate `loop_minified` source view in all three checker sections and routed only the no-whitespace call/order assertions through it. Kept `loop_compact` unchanged for assertions that intentionally retain token spacing. No firmware source changed.
- The exact-head failure is mdev workflow run `#52291599878`, job `#161716243089`, step 13. A later main commit `729ac13f210047f0002c34af9fe1153330f5eb63` independently fixed FRP archive sequencing; this checker patch is based on that current main. Fresh PID1/mdev and HTTPD checks are required.

---

## 2026-12-28 20:16 UTC+8 — Serialize FRP archive download before extraction

- Parent main: `1eae0a3dc1ae70234b2127cdae6be4cec1c6621e`; result: THIS COMMIT.
- Found a parallel-build race in `trunk/user/frp/Makefile`: `all` listed `download_test` and `extra_test` as independent prerequisites. A normal `make -j` may start archive extraction before the verified download/cache publication has completed, causing intermittent missing/partial archive failures.
- Make `all` depend on `extra_test`, and make `extra_test` explicitly depend on `download_test`; declare the command targets phony so stale same-named files cannot suppress either operation. Extend `check_frp_lifecycle.py` to enforce the dependency graph and phony declarations.
- The FRP lifecycle workflow already covers both changed paths and runs its source checker plus archive download/extraction regressions; exact-head Actions are required. This is a build-order fix; release version, HTTPS and pinned SHA-256 remain unchanged.
 
---

