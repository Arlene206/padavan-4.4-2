# SESSION HANDOFF

## Latest active slice — Harden XUPnPD Lua files and writable config directories

- Parent main before this atomic slice: `a6d00d3717034d2ed76d3be1fdafd906ee37313b`.
- `xupnpd_config_tempfile_open()` previously inherited group/world write bits from existing Lua configs. It now rejects existing non-regular paths and group/world-writable files with `EPERM` before staging, while preserving secure modes on existing regular files.
- `start_xupnpd_locked()` now validates `/etc/storage/xupnpd`, its generated `config` child, and copied `plugins`/`profiles` roots as effective-UID-owned directories without group/world write access. Low-storage mode continues to allow only exact validated ROM source symlinks.
- Added a GNU89 regression for 0660 and 0606 existing Lua files. It requires `EPERM`, unchanged last-good contents/modes, and no temporary-path allocation. Updated the XUPnPD config-security workflow, startup checker and process-lifecycle checker.
- Parent SHA `a6d00d3717034d2ed76d3be1fdafd906ee37313b`: AI handoff #47712423812 PASS; MiniUPnP UDP #47712423713 PASS; NFQUEUE #47712423742 PASS; 802.1x #47712423692 PASS; MiniUPnP select #47712423679 remained IN_PROGRESS. Inherited Process lifecycle #47712153933 failed at stale whitespace-sensitive `/etc/storage` marker after all earlier regressions passed. NVRAM #47712153861 PASS on earlier parent `c349bb50de0c0041917ffc9fd53bb5cd55a6f9d9`; XY-C1 #47712153749 on that same PPP parent remained at Build with TRX/artifact pending.
- No local checkout; GNU89/ASan/UBSan execution NOT RUN. Exact-head XUPnPD security, Process lifecycle and XY-C1 Build/TRX/artifact are required for this new SHA. Physical router L4 NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before this slice: `a6d00d3717034d2ed76d3be1fdafd906ee37313b`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Root dev_log.md had 68 dated records before this slice and has 69 after it, below the 120-record rotation threshold.

## Active task

1. P0 — Inspect exact-head XUPnPD config-security run; require the new 0660/0606 regression and trusted-directory checks to pass.
2. Verify the same SHA's Process lifecycle integration run. The previous failure was a stale whitespace-sensitive source-contract marker, not a C regression.
3. Inspect the same SHA's XY-C1 Build, TRX verification and artifact upload; all three must pass before firmware L3.
4. Do not transfer PASS results from parent SHA `a6d00d3717034d2ed76d3be1fdafd906ee37313b` or PPP SHA `c349bb50de0c0041917ffc9fd53bb5cd55a6f9d9` to this new commit.

## Verification boundary

- Local compile/test NOT RUN because no checkout is available. Exact-head XUPnPD and Process Actions are the host regression gate.
- Parent AI handoff #47712423812 PASS and other MiniUPnP/802.1x runs above apply only to `a6d00d3717034d2ed76d3be1fdafd906ee37313b`. NVRAM PASS #47712153861 and XY-C1 pending #47712153749 apply only to PPP parent `c349bb50de0c0041917ffc9fd53bb5cd55a6f9d9`.
- Firmware L3 requires Build, TRX validation and artifact upload all SUCCESS on this exact SHA. Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect the exact-head `xupnpd-config-security` and Process lifecycle runs. Confirm the 0660/0606 last-good-file regression and trusted app/config/copied-directory assertions. Then inspect only the same SHA's XY-C1 Build/TRX/artifact, and continue independent source-backed work while CI is pending.

## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state, exact-head Actions, root dev-log count and frozen backup branch before ending.

The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
