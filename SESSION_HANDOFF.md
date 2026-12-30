# Cross-session execution mandate

Continue autonomous development on `main`. Recover the repository once per handoff, then implement. Use one atomic commit per logical source/test/checker task. Before context exhaustion, finish the safe slice and leave an exact checkpoint. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `789975f0211c51f1250d4dd4d8350a9c5a626a1c`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; confirmed unchanged at this checkpoint. Never modify it.
- PR #1 is closed.
- No force-pushes, development branches, or partial file commits. For multi-file changes, create all blobs and one complete tree, create one commit, then advance `main` with `force=false` and `expected_sha` equal to the immediately re-read parent.
- Preserve GNU89, uClibc/MIPS and legacy ABI constraints. Regressions must exercise caller-backed behavior; do not weaken checks to get green CI.

## Work completed in the current continuation

### AP-client reconnect contract

- `b6857800656d5393d74c0d9b0f36a9fa1d02d1b3` — `test(wifi): match AP-client errno restoration helper`. The source-contract checker now verifies `rc_service_lifecycle_restore_errno(-interface_status)` rather than a stale direct `errno` assignment.
- `c6d054c7a7b8ecc286c2ff430731cfe5378ad4b5` — `test(wifi): match AP-client reconnect command wrapper`. The checker now verifies the wrapper `wireless_apcli_reconnect_command_status()` after the absent-interface gate, rather than looking for a direct `doSystem("iwpriv")` call.
- Exact Wireless radio regression #52652091094 on `c6d054c`: PASS.
- `aaf95ce35aa877ee53f8b4bdf30e39d15cd16b11` was an interim attempt to skip function prototypes in the checker; the following `b685780` restored the original parser after confirming there is only one `reconnect_apcli()` definition. Do not carry that parser change forward as a required fix.

### Watchdog wireless cache invalidation

- `84ac015368e512f1b7ad8ccd74225bba7330bf5a` — `fix(watchdog): share pending wireless cache invalidation`.
- Confirmed defect: the manual `watchdog_update_wireless_cache()` path could fail both the temporary reload-marker clear and readback, return with stale `svcStatus`, and lose that uncertainty because its pending latch was separate from the timer's function-local latch. If the clear had actually committed, a later timer read of zero could miss the invalidation and suppress a real radio/guest transition.
- Fix: shared per-band file-scope `watchdog_wireless_reload_reset_pending[2]` between manual and timer paths. Failed/unknown manual readback records pending before return; the timer retains it across read failures and consumes it only on a valid read, invalidating radio and guest caches. A fresh manual snapshot after a confirmed clear resets the latch.
- Added policy helper `watchdog_wireless_reload_marker_retry_pending_after_write()` and GNU89 regression `test_manual_cache_clear_failure_sets_shared_scheduler_pending()`.
- `74271e19ae7c93bda75662e5d890e288c0f5a196` — `test(watchdog): check shared marker retry gate`. First workflow checker correction. Its exact watchdog run still failed because two additional assertions retained the former local `reload_reset_pending` symbol.
- `65da645089ac53b323eb5d108426b461b7f43cbb` — `test(watchdog): align scheduler pending-latch assertions`. Corrected both remaining source-order assertions to the shared symbol; exact watchdog run #52654142261: PASS.
- `2bd0c9f30200ab6c8ad52f186d7265e02409669c` — `test(watchdog): cover invalid marker retry states`. Added GNU89 edge cases: a successful marker write does not leave pending state even if readback is unavailable; invalid persisted marker values (2 and -1) remain UNKNOWN and retain pending state.
- Exact watchdog run #52654244654 on current `main`: PASS. This includes the compiled/running GNU89 sanitizer-backed regression and the corrected source-order contract.
- Earlier checker failures are resolved, not production failures: #52653784909 used a stale manual/timer retry matcher; #52653868624 still asserted the old local pending symbol. The fixes are in `74271e1` and `65da645` respectively.

## Exact-head verification boundary

Latest product/source snapshot is still the `84ac015` tree; descendants `74271e1`, `65da645`, and `2bd0c9f` after it changed only workflow/test/log files, not firmware production inputs.

On exact current head `2bd0c9f30200ab6c8ad52f186d7265e02409669c`, last observed Actions:
- Watchdog signal lifecycle #52654244654: PASS.
- Process lifecycle inventory #52654244655: PASS.
- AI handoff documentation contract #52654244832: PASS.
- 802.1x event-loop/descriptor/RADIUS #52654244826: PASS.
- HTTPD Authentication/Security #52654244776: PASS.
- AP/router mode checked-consumer #52654244693: PASS.
- MiniUPnP UDP datagram #52654244676, select descriptor #52654244702, SSDP M-SEARCH #52654244795, NFQUEUE framing #52654244717, network/lease input #52654244667, options parser #52654244728: PASS.
- NVRAM transaction boundary audit #52654244741: PASS. Its raw userland ioctl/kernel NVRAM API caller audit completed successfully, as did the preceding lock, compaction/flash-capacity, malformed-image rollback, concurrent commit ordering, unlocked-snapshot, device-node and checked-integer regressions.
- XY-C1 validation #52654244951 on this test-only descendant: SUCCESS as host-only validation. Firmware input detector passed; Build XY-C1, TRX verification, and artifact upload were SKIPPED because no firmware production inputs changed. This is not L3 firmware validation.
- Handoff-contract validation for interim handoff commit #789975f0211c51f1250d4dd4d8350a9c5a626a1c, run #52654644799: IN_PROGRESS at the last poll.
- The product-source XY-C1 run #52653785000 is on exact source SHA `84ac015`: firmware-input detector passed; `Build XY-C1` was IN_PROGRESS, TRX verification and artifact upload PENDING at last poll. This is the relevant L3 run because `84ac015` changed production C and later descendants did not change firmware inputs. Recheck all three steps before recording L3.
- No local full firmware checkout/build or physical-router test was performed in this connector session. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Recheck live `main` and frozen backup; do not repeat the rest of startup recovery.
2. Finish checking XY-C1 run #52653785000 on source SHA `84ac015368e512f1b7ad8ccd74225bba7330bf5a`: inspect the Build, TRX verification, and artifact-upload steps. NVRAM audit #52654244741 is already PASS; do not repeat it.
3. Continue the outstanding PID 1 / deferred Optware startup slice. Start from `trunk/user/rc/src/init.c` around the SIGALRM deferred-work dispatch and the real implementations/callers of `start_rwfs_optware()`, `retry_rwfs_optware()`, and `stop_rwfs_optware()`; trace retry scheduling, worker completion/UNKNOWN handling, listener-denial and stop-failure paths against `storage_optware_start_policy.h`, `storage_optware_revoke_policy.h`, their tests, `scripts/check_dev_init_boot.py`, and `.github/workflows/init-mdev-security.yml`. Do not assume a defect until the implementation/caller shows a reproducible gap. Do not repeat the completed PID 1 startup protocol audit or the watchdog work above.

## Mandatory execution rules

- Recover once per handoff, then implement; do not loop on completed audits or use documentation as a substitute for source fixes.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection. PENDING workflows do not block independent work.
- One logical task, one atomic commit. Never create partial per-file commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
