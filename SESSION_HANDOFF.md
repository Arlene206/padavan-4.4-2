# Current session handoff — 2026-12-03

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this SQM stop-status slice: `d3ed2b5b6e4933bfbcc641b0017240bd9d2b4940`, which corrected the USB-storage source checker for the intentional optional Shadowsocks tunnel guard.
- Production source baseline for that checker repair: `2a74207ed3ca93adde015eb96142251348ab6224`; it includes the Shadowsocks absent-helper guard. Earlier SQM startup fix: `27b6610efddb914bae5bcd4eb0deb765bf8d333e`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; untouched.
- Use main-only atomic Git Data writes: all blobs → one complete tree → one commit with observed parent → update `main` using `force:false` and exact `expected_sha`. No force-push, branches or PRs.

## Active task

Verify SQM stop state-marker failure propagation, reconcile the storage-checker correction, and finish exact-source XY-C1 verification.

### Completed source slices

- SQM startup: `27b6610efddb914bae5bcd4eb0deb765bf8d333e` fixed `start-sqm` unconditional success after shaper or state-file failure. It returns the primary failure, best-effort cleans partial qdiscs, removes a partial state marker and has a branch regression.
- Shadowsocks legacy tunnel: `2a74207ed3ca93adde015eb96142251348ab6224` guards the stale `/usr/bin/ss-tunnel.sh` hook. Current UI/package omit the helper; ENOENT means the optional legacy feature is inactive, while other lookup errors fail closed. If present, the original start/stop calls still run; the legacy NVRAM gate and restart order remain.
- Storage checker correction: `d3ed2b5b6e4933bfbcc641b0017240bd9d2b4940` adds a dedicated `ss_tunnel` contract to `scripts/check_storage_safe_remove.py`, replacing an obsolete assumption that every stop function directly executes its helper. This addresses USB storage hotplug #47080535062, whose earlier failure occurred only at that final static contract; exact-head rerun is pending.

### New SQM stop fix

- Leaf `stop-sqm` previously discarded `rm -f "${STATE_FILE}"` failure and returned 0. A failed unlink could leave the authoritative state marker behind while `run.sh` and firmware-update teardown observe a successful stop.
- The fix preserves intentional best-effort qdisc/iptables deletion semantics (missing rules/qdiscs are normal during idempotent cleanup) but checks the final state-marker unlink, logs the exact failure status and returns it.
- Added `trunk/user/sqm-qos/tests/stop_status.sh`. It injects an `rm` failure with exit 29 through PATH and verifies the successful removal path, cleanup-before-unlink ordering, diagnostic, error propagation and retained marker.
- Process push/PR path filters and runtime step, XY-C1 push trigger and firmware-update source checker are updated. A mocked prototype passed `sh -n` and runtime tests locally; exact pushed-source Actions are still required.

### Exact-SHA CI evidence known before this slice

For production source SHA `2a74207ed3ca93adde015eb96142251348ab6224`:
- Shadowsocks proxy lifecycle #47080534795: PASS.
- Process lifecycle fail-closed regression #47080534823: PASS.
- Process lifecycle inventory #47080535070: PASS.
- AI handoff documentation contract #47080535003: PASS.
- Workflow file-size guard #47080535011: PASS.
- WAN ARP #47080534803, HTTPD auth/security #47080534959, DDNSTO #47080534815 and FRP #47080535067: PASS.
- XY-C1 #47080534880 was IN_PROGRESS at last inspection; host checks passed, Build was running, TRX/artifact pending.
- USB storage hotplug #47080535062 failed at its old stale tunnel static contract; the correction is on d3ed, pending exact-head validation.
- For earlier SHA `27b6610...`, XY-C1 #47079256254 completed Build, TRX and artifact upload. That does not cover later `services.c` or current `stop-sqm` changes.

## Verification boundary

- L1: source/history review; SQM startup/stop fixtures prototyped with mocked shell helpers and injected unlink failure.
- L2: source SHA `2a74207...` host suites listed above PASS; storage checker correction d3ed and new stop-sqm test need exact-head Actions.
- L3: only source SHA `27b6610...` has recorded XY-C1 Build/TRX/artifact success. XY-C1 for `2a74207...` was pending; this new stop-sqm source requires its own successful build.
- L4: physical router flash/boot and hardware validation NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and frozen backup refs; inspect Actions on the exact latest head for USB storage hotplug, Process lifecycle, AI handoff docs, file-size guard and inventory.
2. Confirm `tests/stop_status.sh` passes and firmware-update checker asserts `stop-sqm` propagates unlink status. Diagnose exact logs if a host workflow fails.
3. Re-check XY-C1 #47080534880 (source SHA `2a74207...`) and #47082259984 (d3ed checker-only descendant); verify Build, TRX and artifact status but do not attribute a doc/checker-only run to a different production source. Then check the new stop-sqm commit's own exact-SHA firmware run.
4. Continue distinct P1 RC/service lifecycle repairs only when supported by a reproducible defect. Keep commits atomic, update `dev_log.md`, and keep L4 unverified.

# Cross-session execution mandate

Before context exhaustion, finish each safe source/test slice in one atomic main commit per logical task, inspect exact-SHA Actions, and perform the mandatory end-of-session accuracy checkpoint. Do not ask the user what to do next or claim tests, firmware verification or hardware validation without evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before handing work to another GPT:
1. Re-read live `main` and frozen backup refs and record exact SHAs.
2. Inspect Actions for the exact current commit; mark PASS, FAIL and PENDING separately. A host-only run is not a firmware build.
3. Finish a safe source/test slice, inspect failures and fix root causes before claiming completion.
4. Keep the active task, first action, CI evidence and verification boundary accurate. Update `dev_log.md` for meaningful source/test work.
5. Do not make no-op documentation commits when checkpoint facts and first action are already accurate.
6. Never claim L3 or physical-router L4 without exact evidence.
7. Use one atomic Git tree and commit per logical slice, followed by a non-forced compare-and-swap update of `main`.
