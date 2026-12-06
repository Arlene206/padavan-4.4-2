# SESSION HANDOFF

## Latest active slice — Prevent XUPnPD cleanup from unlinking an unowned mkstemp path

- Parent main before this atomic slice: cf27828082bdc5618c3d3023416e3e30b9106cb9.
- xupnpd_config_tempfile_open() left its mutable template nonempty after mkstemp() failure. The caller, start_xupnpd_locked(), executes common prepare-failure cleanup and calls dnsmasq_file_discard() for nonempty common_stage and runtime_stage; this could unlink a pathname that the failed allocation never created.
- Added an injectable allocator and clear the output path before returning from failed setup/formatting. Preserve original allocator errno. Owned stages continue to be cleaned normally.
- Added a GNU89 sentinel regression: the allocator mutates the template to an existing file then returns EEXIST; the output must be empty, caller's nonempty-path cleanup guard must skip unlink, sentinel and last-good config must remain unchanged. XUPnPD security workflow and Process lifecycle source checker assert this ownership contract.
- Parent SHA cf27828082bdc5618c3d3023416e3e30b9106cb9: AI handoff #47713909851 PASS. Process lifecycle #47713909950 was still IN_PROGRESS at last poll; its IGMPproxy, XUPnPD and shared-library/RC checks were not yet complete. Exact-head Actions are required for this new commit.
- No local checkout; GNU89/ASan/UBSan NOT RUN locally. Physical router L4 NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before this slice: cf27828082bdc5618c3d3023416e3e30b9106cb9.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged/read-only.
- Root dev_log.md had 74 dated records before this slice and has 75 after it, below the 120-record rotation threshold.

## Active task

1. P0 — Inspect exact-head XUPnPD config-security workflow; require the failed-mkstemp collision-sentinel binary and static clear-before-return contract to pass under GNU89/ASan/UBSan.
2. Poll Process lifecycle #47713909950 only as parent evidence for SHA cf27828082bdc5618c3d3023416e3e30b9106cb9. It must finish IGMPproxy, XUPnPD and shared-library/RC regressions; any result does not validate this new commit.
3. Continue with another source-backed fix while independent Actions are pending. Keep all results tied to exact SHAs.

## Verification boundary

- No local checkout; no local compile/test is claimed.
- Parent AI handoff #47713909851 PASS on cf27828082bdc5618c3d3023416e3e30b9106cb9. Parent Process lifecycle #47713909950 was pending at last poll. These statuses do not validate this commit.
- Physical router L4 remains NOT VERIFIED; do not infer firmware L3 from host checks.

## Exact first action for the next GPT

Fetch live main and inspect exact-head XUPnPD config-security and Process lifecycle runs. Confirm failed-mkstemp preserves the collision sentinel, static source assertions verify path clearing before caller cleanup, and later XUPnPD/RC integration checks pass. Continue independent source-backed work while unrelated Actions remain pending.

## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state, exact-head Actions, root dev-log count and frozen backup ref before ending.

The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
