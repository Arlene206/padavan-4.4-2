# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main production-source head: `e46099e19e6e7b6cda5fab332450f2c5998343cd`; it adds the lifecycle notification errno fix to the prior storage fix.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and re-confirmed unchanged.
- No local firmware checkout/compiler or physical router is available. No local C/shell compilation or hardware L4 is claimed.
- Legacy PR #1 is closed/unmerged. Do not port its superseded CA/HMAC work.

## Active task

- The latest production-source head is `e46099e19e6e7b6cda5fab332450f2c5998343cd`. Its Process inventory and lifecycle regression, Process lifecycle inventory, AI handoff docs and NVRAM audit are PASS.
- Exact-head XY-C1 run `47755906086` is still at `Build XY-C1`; TRX verification and artifact upload are pending. Continue independent review while it runs; require all three firmware steps on the same SHA for L3.
- No additional actionable WAN or MTD defect was confirmed in this slice of review. Next code change must be grounded in another concrete caller path, not speculative hardening.

## Completed source slice A — storage home-link restoration rejects unrelated symlinks

- `trunk/user/rc/src/services_stor.c::restore_home_dir()` previously called stat-based `check_if_dir_exist_status("/home/admin", ...)` before validating the exact managed symlink. Because `stat()` follows symlinks, an unrelated symlink to an existing directory looked like a real directory and incorrectly returned success.
- The fix classifies with `lstat()`: preserve a real directory or exact `/home/root` symlink; reject unrelated symlinks/files/special nodes; treat only ENOENT as confirmed absence; propagate other inspection/readlink errors. It creates the managed symlink without an intervening unlink, avoiding deletion of a raced-in entry.
- Added `storage_home_link_policy.h` and GNU89 C regressions for directory/link identity, unrelated symlink to directory, missing vs inaccessible path, non-directory nodes, readlink failures, creation errors and invalid inputs. Updated Python and workflow source contracts.
- Production-source commit `9a81d396c6064012fb1089a4febb540eda8580e4` (parent `a96bbabf56dd0aeecce28eb82af2cd1906d16244`, tree `cb3d0a9ef7bbc2499b69d348282bd348e3f12bce)); six files atomically committed and pushed via non-force expected-SHA update.
- **PASS** — USB storage hotplug stability #47754224840; job #146413814704 completed all steps, including compiling/running `storage_home_link_policy.c` under GNU89, Werror, ASan and UBSan.
- **PASS / L3 VERIFIED on this exact source SHA only** — XY-C1 #47754224875: Build XY-C1, TRX verification and artifact upload all passed. Physical router L4 remains NOT VERIFIED.

## Completed source slice B — preserve errno across lifecycle notification snapshot release

- Found that `service_lifecycle_stop()` saved errno around `service_lifecycle_release_targets()`, but `service_lifecycle_notify()` did not. Its target-release callback could overwrite the original failure errno (notably EAGAIN for changed process identity or EACCES for UNKNOWN validation) before callers received it.
- Updated `service_lifecycle_notify()` to snapshot errno immediately after `service_lifecycle_notify_targets()`, release all captured targets, then restore errno for non-STOPPED results.
- Added a fake snapshot-release callback that deliberately changes errno to EBUSY. Regressions verify that EAGAIN after changed-identity preflight and EACCES after UNKNOWN validation survive target cleanup. Extended the source integration checker to enforce save → release → restore ordering.
- Production-source commit `e46099e19e6e7b6cda5fab332450f2c5998343cd`, parent `0564404361fe7be3f7bd892ff548c586164acbd4`, tree `681bba7d533743f169f279cc90643b21ca9fda94`; four files atomically committed and pushed with non-forced expected-SHA update:
  `service_lifecycle_policy.h`, `tests/service_lifecycle_policy.c`, `scripts/check_process_lifecycle_integration.py`, `dev_log.md`.

### Exact-head Actions for source SHA `e46099e19e6e7b6cda5fab332450f2c5998343cd`

- **PASS** — Process inventory and lifecycle fail-closed regression #47755906060 (job #146419085823, all 141 steps completed).
- **PASS** — Process lifecycle inventory #47755906160.
- **PASS** — AI handoff documentation contract #47755906059.
- **PASS** — NVRAM transaction boundary audit #47755906176.
- **PASS** — additional exact-head host regressions returned for Inadyn, HTTPD authentication, MiniUPnP descriptor/UDP/NFQUEUE, AP/router mode, LLTD, 802.1x, Crond and watchdog.
- **IN_PROGRESS at checkpoint** — XY-C1 Firmware Validation #47755906086, job #146419085669. Firmware input detection passed; step 44 `Build XY-C1` is running; step 45 TRX verification and step 46 artifact upload have not run yet. Do not claim L3 for this source until all three pass on this exact SHA.
- Combined-status API returned no status contexts; no PASS is inferred from that endpoint.
- Storage host test and L3 results on `9a81...` remain valid for that exact earlier source SHA; do not transfer them to `e460...`.

## Verification boundary

- No local compiler/test result is claimed. Host Actions PASS are identified by exact SHA above.
- Firmware L3 for `9a81...` is VERIFIED. Firmware L3 for current source `e460...` is pending the exact-head Build/TRX/artifact result. Physical-router L4 is NOT VERIFIED.
- Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` must remain untouched.

# Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical multi-file slice: create all blobs, one complete Git tree and one parented commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push or modify the frozen backup. On PASS continue; on FAIL inspect the job log and repair; on PENDING continue an independent task. Do not ask what to do next.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main, frozen backup, relevant exact-head Actions and the active task. Record material changes only; if this handoff remains accurate, do not rewrite it. Before context exhaustion, finish the current safe slice and leave exact source SHA/test/CI status. Never create a docs-only follow-up commit merely to chase completed CI.

## Exact first action for the next GPT

1. Re-poll exact-source XY-C1 run `47755906086` for `e46099e19e6e7b6cda5fab332450f2c5998343cd`.
2. Require Build XY-C1, TRX verification and artifact upload all to pass on this SHA before recording firmware L3. On failure, inspect the job log and determine whether it is source/build or infrastructure.
3. Continue a distinct caller-backed P1/P2 RC, WAN, storage or configuration-boundary defect. The storage home-link and notification errno slices above are complete; do not repeat their audits.
4. Use full Git trees and non-forced expected-SHA updates only. Keep `72f4f157a084f8184b9597ca5bf334b8080e5807` read-only.
