# Session handoff — 2026-12-26

## Cross-session execution mandate

Continue on live `main` as the same autonomous developer. Recover branch/handoff once, then implement the next concrete defect. For each logical slice: inspect source/callers/tests; modify source; add regression coverage; run focused checks; create all blobs and one complete tree; create one atomic commit; update `main` with `expected_sha` and `force=false`. Pending Actions do not block independent work. Never force-push, create/use development branches or PRs, publish incomplete multi-file changes, or claim unobserved results.

## Repository checkpoint

- Repository `Arlene206/padavan-4.4-2`; development is authorized only on `main`.
- This checkpoint is committed with the current storage-race fix; parent main SHA `d05f1806bfbff8b6fa184c185567da91c42c4f38`. Re-fetch live main at next takeover.
- Immutable archive: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, delete, rename or develop from it.
- Legacy PR #1 remains closed/unmerged; its CA trust-store bootstrap work is already on main. Do not create/use PRs.
- No local target toolchain/build or physical-router test is claimed. Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash compatibility.

## Active storage fix — committed with this checkpoint

`flash_firmware()` previously took `read_disk_data_checked(&snapshot)` before entering the safe-eject routine. The eject routine then acquired the shared `storage` operation lock, also used by `mdev_sd_main()` and `mdev_mmc_main()`. A hotplug ADD/REMOVE could alter topology between rollback snapshot and eject; abort could restore stale mounted/swap state.

Added `safe_remove_all_stor_devices_with_snapshot()`. It acquires the shared lock before the checked inventory read, retains that inventory through staged per-device unmount, generic fallback and final mount postcondition, and transfers ownership only after physical eject completion is verified. Transfer occurs before unlock; a later independent `restore_home_dir()` failure still returns the exact pre-eject snapshot. Incomplete/unknown ejects transfer nothing. Existing checked-status and historical eject APIs remain compatibility wrappers. Firmware update now receives its snapshot from the lock-owning eject call and uses it for immediate and later abort rollback.

### Changed paths

- `trunk/user/rc/src/services_stor.c` — lock-boundary inventory capture, retained ownership, verified transfer and compatibility wrappers.
- `trunk/user/rc/src/rc.c` — remove unlocked snapshot and use exact locked inventory for rollback.
- `trunk/user/rc/src/rc.h` — declare snapshot-aware API.
- `scripts/check_storage_safe_remove.py` — assert lock → inventory → stop → unmount/fallback → postcondition → transfer and no unlocked flash snapshot.
- `dev_log.md`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md` — milestone, dashboard and checkpoint.

## Validation boundary

- L1 source-order/ownership review: PASS. The repository Python regression and exact-head Actions have not yet executed on this commit; do not call L1 an L2 pass.
- Storage hotplug run `51921996764` passed on earlier b446 source only; not evidence for this change.
- XY-C1 `51921541717` passed Build, TRX verification and artifact upload on earlier production SHA `b67a0f634a79aa6fc9cb0e68d3081ef81217e801`; artifact `17902450474`, 13,038,501 bytes, SHA-256 `bf412ca07f974e13fbec632540a679c922c56a4347f7ab4ae7f87b765ca07603`. Later production changes mean current source is NOT L3 verified.
- Current commit's exact-head Actions: PENDING until queried after publication. Record actual run IDs, head SHA and outcomes after lookup. Router hardware L4 NOT VERIFIED.

## First action for the next GPT

1. Fetch live main and list push-triggered Actions for that exact SHA. Check storage hotplug first; inspect the first causal failure and fix genuine code defects or stale contracts without weakening coverage. Also verify AI handoff, HTTPD, workflow-size, Process/NVRAM and XY-C1 runs. Do not wait idly on pending checks.
2. Ensure the checker proves inventory read occurs only after `storage_operation_lock_acquire(file_lock)`, and the same snapshot is transferred only after the complete eject postcondition. If exact-head storage validation fails, inspect its first causal log.
3. Once this slice passes, continue P1 RC/PID 1 startup-result propagation from the roadmap: trace `init.c` boot entry points and service-start callers through `rc.c`, optional/fatal prerequisites, checked NVRAM, cleanup, retries and first-error preservation. The `stop_services()` / `stop_services_lan_wan()` firmware/shutdown caller review is complete; do not repeat without new evidence.

## Mandatory end-of-session checkpoint

Before stopping, re-fetch live main; distinguish current commit from the last verified product-source SHA; record exact Actions outcomes or pending run IDs/head SHA; keep the active task and first action accurate. Update roadmap only for material global status/priority changes; keep root dev log between 20 and 119 records. Never claim a current L3/L4 pass from an older SHA.
