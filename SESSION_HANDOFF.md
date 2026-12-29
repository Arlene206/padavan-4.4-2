## 2026-12-28 continuation checkpoint — current

## Current repository state

- Current main before this handoff-only commit: `6928ad6e30ce9226bc993299105f130b2ae83b37`. It contains the partial-eject recovery source from `36056def7c492b9078d09584ef236ad66d891cff`, the post-restore storage-app notification fix from `de90212dc7548738a4ebeef850900b724a8acd66`, and the latest storage checker corrections from `dc3c05d67bf898fecc3522f8f51cc2641b0c24b0` and `6928ad6e30ce9226bc993299105f130b2ae83b37`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write to it. Startup recovery and archive audit were completed once; do not repeat.
- Main-only writes: all blobs → complete tree → one commit → non-forced ref update with `expected_sha`. Re-fetch live main before every write because parallel sessions may advance it.

## Active task

Validate the P1 firmware-abort storage rollback slice on the exact current head, then continue only from a concrete caller-backed defect.

- `36056def...` transfers the pre-eject disk snapshot after storage apps stopped and eject began, even if per-device/fallback/remaining-mount verification later fails. `flash_firmware()` restores that snapshot on safe-remove failure.
- Restore skips ADD for targets whose mount/swap survived; if ADD is needed, fresh inventory must confirm the exact target became active. Whole-device targets and active child partitions are handled independently, with first-error preservation.
- `eabb02de...` fixed duplicate Optware `/opt` teardown: the hook may already unmount it. C now verifies a complete fresh mount inventory, skips duplicate unmount when already detached, and fails closed on foreign/incomplete ownership.
- `de90212...` fixed another concrete rollback gap: if all targets survived, no mdev ADD occurs, so no normal hotplug event would wake PID 1 to restart storage applications. After the entire inventory is restored successfully, rollback now queues `on_hotplug_mass_storage` through the retry-capable notifier. Failed/uncertain restores do not start services.
- `dc3c05d...` corrected the source checker to recognize the production combined declaration of `storage_apps_stopped` and `storage_eject_attempted`.
- `6928ad6...` corrected another stale checker predicate: snapshot ownership now depends on `storage_safe_remove_snapshot_transfer_allowed(storage_apps_stopped, storage_eject_attempted)`, not the obsolete `snapshot_out && eject_status` condition. No production source changed in these two latest checker commits.

## Verification boundary

- Exact push SHA `6928ad6e30ce9226bc993299105f130b2ae83b37`: storage hotplug #52452615364 and XY-C1 #52452615348 were still running at last poll. HTTPD #52452615435 and MiniUPnP select #52452615400 were also running. PASS: MiniUPnP options #52452615312, NFQUEUE #52452615385, M-SEARCH #52452615417, network/lease #52452615387, UDP framing #52452615338, and 802.1x #52452615363. AI handoff docs #52452615391 FAILED because this handoff omitted the exact required phrase `one atomic main commit`; this handoff-only commit restores the protocol phrase and refreshes the checkpoint. Verify the new exact-head AI run.
- The prior exact-head AI check on `a4d174...` passed (#52452026967), but a subsequent handoff edit removed a validator-required phrase; that historical PASS does not validate the current handoff.
- Do not mark storage hotplug PASS until #52452615364 (or a newer exact-head run) finishes successfully. Do not claim target L3 unless Build XY-C1, TRX verification, and artifact upload all PASS on one production-source SHA. No physical-router L4 test has been performed.

## Exact first action for the next GPT

Poll the exact-head Actions started by this handoff commit, especially storage hotplug, XY-C1, and AI handoff docs. If storage host tests pass, continue by checking the raw whole-disk restore edge: current automount intentionally skips mounting a whole disk when a partition table exists, so a snapshot containing both an active raw-disk target and active partitions must either be proven representable or explicitly remain fail-closed with a regression. Do not repeat startup recovery or the already-fixed duplicate Optware unmount / app-start notification work.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and the next action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Continue implementation across conversations; recover once, then execute. Use small atomic commits for real source/test slices. Each logical task must land as one atomic main commit, with all blobs and one complete tree, then a non-forced expected-SHA update. Before context exhaustion, finish the active safe slice and leave a factual first action. Do not ask the user what to do next.

