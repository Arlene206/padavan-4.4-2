## 2026-12-28 continuation checkpoint — current

## Current repository state

- Live `main`: `a4d17435c817149b3cd89da58d38dd54aacda336`. Partial-firmware-eject rollback source fix: `36056def7c492b9078d09584ef236ad66d891cff`; VPN checker alignment: `df6310b2b8adc82acc4a4daf87a23a77f3d85e4e`; storage checker alignment: `fcc37d61a001324a4a86e2077d98e439382830e6`; post-restore service-start notification fix: `de90212dc7548738a4ebeef850900b724a8acd66`; active-task handoff correction: `a4d17435c817149b3cd89da58d38dd54aacda336`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not touch it. Startup recovery and archive audit were already completed; do not repeat.
- Continue main-only atomic writes: all blobs → complete tree → single commit → non-forced ref update with `expected_sha`. Re-fetch live main before every commit because other sessions may advance it.

## Active task

Repair one remaining false-negative assertion in the storage hotplug workflow and validate the partial-eject recovery slice.

- `36056...` returns the pre-eject disk snapshot after storage apps stop and eject begins, even when an unmount stage fails; firmware abort restores that snapshot. ADD replay checks current mount/swap state to avoid tearing down targets that survived partial eject.
- `de902...` fixed a real follow-up: if all pre-eject targets survived, restore skipped all ADD operations but failed to emit `on_hotplug_mass_storage`, leaving storage apps stopped. It now queues the retry-capable service-start event after a complete successful restore; GNU89/Werror/ASan/UBSan policy tests cover notification success/failure gating.
- Exact-head storage workflow #52451899383 on `de902...` passed steps 1–65, including the new restore notification policy test and source caller graph, then failed only at source-check line 1160. The checker looked for the literal `storage_apps_stopped = 0;`, but production correctly declares both flags together as `int storage_apps_stopped = 0, storage_eject_attempted = 0;`. This commit changes the checker to validate the combined declaration using a whitespace-tolerant regex. No production-code defect was indicated by this failure.
- Exact-head handoff check on `a4d...` passed (#52452026967); all eight workflows triggered by the handoff/doc update passed on that SHA. These were docs-only validations and do not validate storage source.
- On `de902...`, PASS included process lifecycle (#52451899455), HTTPD auth (#52451899373), MiniUPnP parser/network/UDP/SSDP/select/NFQUEUE (#52451899346, #52451899356, #52451899380, #52451899377, #52451899369, #52451899520), AP/router checked consumer (#52451899474), NVRAM audit (#52451899353), and 802.1x (#52451899473). PENDING at last poll: XY-C1 (#52451899440) and Wireless DBDC build (#52451899414). FAIL: storage hotplug (#52451899383, the checker assertion above) and handoff (#52451899385, subsequently fixed and passing on `a4d...`).
- Previous `fcc37...` storage run was cancelled after main moved; it is not a PASS. Earlier `36056...` storage failure was a different stale assertion and is superseded by the updated checker.

## Completed partial-eject rollback slice

- `services_stor.c::safe_remove_all_stor_devices_with_snapshot()` transfers the checked pre-eject disk inventory after storage applications have stopped and eject begins, covering partial per-disk unmount, fallback unmount, and final mount-inventory failures. A stop failure before eject does not transfer the snapshot.
- `rc.c::flash_firmware()` restores from the snapshot on any safe-remove failure when one was returned, not only after full eject completion.
- `hotplug_stor.c::storage_hotplug_restore_one_device()` checks fresh mount/swap state before replaying ADD; already-active and completely absent targets are skipped.
- `restore_storage_devices_after_firmware_update_abort()` queues `on_hotplug_mass_storage` only after the entire restore succeeded, including the all-targets-survived case. Failed/uncertain restore must not trigger storage service startup.
- Added GNU89 policy tests for snapshot-transfer gating, retained-target avoidance, and post-restore service-start notification. The source checker verifies the caller and state-transition ordering.

## Verification boundary

- Do not mark storage hotplug PASS until the new checker commit's exact-head storage workflow completes successfully. Inspect job logs for any subsequent failure.
- Do not claim target MIPS build/TRX/artifact or physical-router validation unless the same-source XY-C1 workflow completes Build, TRX verification and artifact upload. L3/L4 remain NOT VERIFIED.
- A pass on a previous SHA does not validate current main.

## Exact first action for the next GPT

Poll exact-head Actions for the newly committed checker fix. If storage host validation passes, check the current XY-C1 and Wireless DBDC results on their own head SHA. Then continue P1 RC/PID 1 startup-result propagation only from a concrete caller-backed issue; earlier inspections of `init_router()`, `start_services_once()`, `stop_services_internal()`, `stop_services_lan_wan()`, and `stop_misc()` did not establish a dropped result, so do not invent one. Implement one bounded source fix with regression and exact-SHA verification.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. If current facts and the next action remain accurate, leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

Continue implementation across conversations; recover once, then execute. Use small atomic commits for real source/test slices. Before context exhaustion, finish the current safe slice and leave a factual first action. Do not ask the user what to do next.
