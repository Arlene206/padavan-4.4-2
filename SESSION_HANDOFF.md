# Current session handoff — 2026-12-03

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Production-source baseline: `2a74207ed3ca93adde015eb96142251348ab6224` (`services.c` legacy tunnel helper guard); the preceding `c5483f82074b6cfd56761f37d67dfe3191d1b1f1` main commit only checkpointed documentation. The source history also includes SQM startup repair `27b6610efddb914bae5bcd4eb0deb765bf8d333e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; it remains untouched.
- Do not create branches/PRs or force-push. For each logical task use all blobs → one complete Git tree → one commit with the observed parent → `update_ref(force:false, expected_sha:<parent>)` on `main`.

## Active task

Verify the current source SHA's XY-C1 production build; reconcile and re-run the USB storage hotplug checker after correcting its stale Shadowsocks tunnel expectation; then continue distinct RC/service lifecycle repairs.

### Completed source slices

- SQM rollback: `27b6610efddb914bae5bcd4eb0deb765bf8d333e` fixes `start-sqm` unconditionally returning 0 after a failed shaper launch or state-file write. It returns the primary failure, tries partial-setup cleanup, removes a partial state marker and has a three-branch shell regression.
- Shadowsocks tunnel teardown: `2a74207ed3ca93adde015eb96142251348ab6224` fixes a stale `stop_ss_tunnel()` reference to `/usr/bin/ss-tunnel.sh`, which is no longer shipped or represented in the current UI. Missing helper (`ENOENT`) now treats the legacy optional feature as inactive; permission and other lookup errors still fail closed. If the helper exists and is executable, the original stop/start operations remain. The old NVRAM gate and stop-before-start restart order remain unchanged.
- The Shadowsocks source checker and workflow path filters now validate the `services.c` guard. No legacy tunnel implementation was restored.

### Exact-SHA CI evidence

For source SHA `2a74207ed3ca93adde015eb96142251348ab6224`:
- Shadowsocks proxy lifecycle #47080534795: PASS.
- Process lifecycle fail-closed regression #47080534823: PASS.
- Process lifecycle inventory #47080535070: PASS.
- AI handoff documentation contract #47080535003: PASS.
- Workflow file-size guard #47080535011: PASS.
- WAN ARP #47080534803, HTTPD auth/security #47080534959, DDNSTO #47080534815 and FRP #47080535067: PASS.
- XY-C1 Firmware Validation #47080534880: IN_PROGRESS at last inspection. Host-side steps passed; `Build XY-C1` was running; TRX verification and artifact upload were pending. This source SHA is not yet L3 verified.
- USB storage hotplug #47080535062: FAIL only in its final `check_storage_safe_remove.py` static contract. Earlier setup and test steps passed. The checker still required `stop_ss_tunnel()` to call the script directly, conflicting with the intentional ENOENT guard. That checker now has an explicit `ss_tunnel` branch in THIS COMMIT; exact-head rerun is pending.

For prior source SHA `27b6610efddb914bae5bcd4eb0deb765bf8d333e`, XY-C1 #47079256254 has completed `Build XY-C1`, `Verify TRX output` and artifact upload successfully. This L3 evidence applies only to that earlier source and does not cover the later `services.c` change.

## Verification boundary

- L1: source/history review and prototype SQM shell-flow execution with mocked helpers.
- L2: current SHA `2a74207...` Shadowsocks, Process, inventory, AI-doc and workflow-size runs listed above PASS.
- L3: current SHA awaits its own XY-C1 Build + TRX + artifact success. Prior SHA `27b6610...` passed those three steps.
- L4: physical router flash/boot and hardware validation NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and backup refs; confirm the new head and that backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains unchanged.
2. Inspect exact-head Actions for THIS COMMIT, especially the USB storage hotplug regression and AI handoff contract; confirm the stale checker assertion is resolved.
3. Revisit XY-C1 run #47080534880 on production-source SHA `2a74207ed3ca93adde015eb96142251348ab6224`: verify `Build XY-C1`, TRX verification and artifact upload, and fix any real failure before claiming L3.
4. Continue the P1 RC/service lifecycle queue only on a distinct unreviewed caller or reproducible defect. Keep L4 hardware validation explicitly unverified.

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before handing work to another GPT:
1. Re-read live `main` and frozen backup refs and record exact SHAs.
2. Inspect Actions for the exact current commit; mark PASS, FAIL and PENDING separately. A host-only run is not a firmware build.
3. Finish a safe source/test slice, inspect failing logs and fix root causes before claiming completion.
4. Keep the active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` for meaningful source/test work.
5. Do not make no-op documentation commits when checkpoint facts and first action are already accurate.
6. Never claim L3 or physical-router L4 without exact evidence.
7. Use one atomic Git tree and commit per logical slice, followed by a non-forced compare-and-swap update of `main`.
