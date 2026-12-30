# Cross-session execution mandate

Continue autonomous development on `main`. Recover the repository once per handoff, then implement. Use one atomic commit per logical source/test/checker task. Before context exhaustion, finish the safe slice and leave an exact checkpoint. The frozen backup branch is immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Last observed `main` before this handoff refresh: `35e8873765109c2a822e943998df964a4ec59ace`.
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

Product/source validation baseline:
- `84ac015368e512f1b7ad8ccd74225bba7330bf5a` contains the watchdog shared-latch production correction. Its watchdog regression passed on current ancestors; the host policy test includes sanitizer-backed GNU89 coverage.
- Concurrent commit `e0fdf46ab055c2d03b18cd56173f066e5cc5f547` corrected `eval()` / `_eval()` child-exit handling: positive shell wait statuses are not errno. The shared `_eval` regression #52655432303 passed on `2e3c566`.
- Concurrent commit `c02d2756a3882b6dd6ffc86e3ad2eab2c4c571d9` expanded this normalization to multiple daemon launch paths and added `rc_service_eval_failure_errno()` regression coverage. Current `35e8873` is a checker/log-only descendant of `c02d275`; no firmware source inputs changed after `c02d275`.

Latest observed Actions before the current handoff correction:
- On exact `main` `2e3c56634d414f99a407f9d8df4395fe90599bad`: Shared `_eval` redirection regression #52655432303 PASS; HTTPD Authentication/Security #52655432374 PASS.
- On `c02d2756a3882b6dd6ffc86e3ad2eab2c4c571d9`, Telnetd lifecycle #52656022304 failed only in `scripts/check_telnetd_lifecycle.py`: the compiled GNU89 ASAN/UBSAN process-lock regression passed, but the checker still expected `rc_service_start_failure_errno()` instead of the new eval-specific helper. Commit `35e8873765109c2a822e943998df964a4ec59ace` updates the two stale checker references; exact rerun #52656416424 on `35e8873` was QUEUED at last poll.
- XY-C1 firmware validation #52656022297 on source SHA `c02d2756a3882b6dd6ffc86e3ad2eab2c4c571d9`: IN_PROGRESS at last poll. Verify Build XY-C1, TRX verification, and artifact upload before claiming L3.
- NVRAM transaction boundary audit #52654244741: PASS. Watchdog shared-latch regression #52654244654: PASS. The Optware startup/result-channel/child-reaper host regression was added to the process-lifecycle workflow by `ef95888`; obtain the current relevant exact-head result after subsequent source/test changes.
- Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- No physical-router test was performed. Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Recheck live `main` and the frozen backup; do not repeat the rest of startup recovery.
2. Inspect exact-head Actions for `35e8873765109c2a822e943998df964a4ec59ace`, especially Telnetd rerun #52656416424 and AI handoff contract #52656416436 (queued at last poll). Check whether XY-C1 run #52656022297 on production source SHA `c02d2756a3882b6dd6ffc86e3ad2eab2c4c571d9` has completed; inspect its Build, TRX and artifact steps. Host-only skips are not firmware L3.
3. Continue the PID 1 / deferred Optware caller audit at `trunk/user/rc/src/common_ex.c`: inspect `rwfs_optware_start_worker()`, `retry_rwfs_optware()`, `start_rwfs_optware()`, and `stop_rwfs_optware()` (approximately lines 1500–2280), together with `trunk/user/rc/src/init.c` SIGALRM dispatch around line 1945. Trace real callers, result/control pipes, fork/exec failure and UNKNOWN states, retry scheduling, listener-denial, stop/revoke failure, and acknowledgement paths against `storage_optware_start_policy.h`, `storage_optware_revoke_policy.h`, their GNU89 host tests, `scripts/check_dev_init_boot.py`, and `.github/workflows/process-lifecycle-regression.yml`. This audit is incomplete; no new source defect has yet been confirmed. Implement only a reproduced caller-backed gap.

## Mandatory handoff checkpoint

**The checkpoint is mandatory; a document edit is conditional.** Before ending a session, inspect live `main` and the frozen backup, compare the engineering/source baseline with this file, and recheck relevant exact-head Actions. Verify the active task, validation boundary, blockers, and the exact first action for the next GPT.

If any next-session-critical fact is missing, stale, or changed, update this file and commit the correction. Record relevant Actions that move from PENDING to PASS/FAIL. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not manufacture a documentation-only commit when the checkpoint is already accurate.

## Mandatory execution rules

- Recover once per handoff, then implement; do not loop on completed audits or use documentation as a substitute for source fixes.
- Work in this order: source change → targeted regression → atomic commit → exact-SHA Actions inspection. PENDING workflows do not block independent work.
- One logical task, one atomic commit. Never create partial per-file commits, force-push, or modify the frozen backup.
- Never claim tests, Actions, firmware artifacts, or hardware validation that were not directly observed.
- Keep this handoff complete and update it before the next session ends.
