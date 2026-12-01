# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; implementation parent before this slice: `7981354034a976ee8b888bbca373aee1065bbc8c` (`test(busybox): encode GNU tar extension terminators correctly`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and untouched.
- Startup protocol recovery is complete. Continue only on `main`; use complete-tree atomic commits and expected-SHA non-forced ref updates. No side branches, PRs or force pushes.
- Exact-head corrected BusyBox fixture SHA `7981354034a976ee8b888bbca373aee1065bbc8c`: Process #46574472150 and storage-hotplug #46574472183 were IN_PROGRESS at slice creation. The prior SHA `9e1a09e4992dbf8f05e2037ee496e63a78c60856` storage run #46574305595 failed in a newly added GNU long-hardlink test because it used a two-byte `\\0` padding string; current main corrects it to the one-byte NUL escape. Do not infer a pass before exact-head rerun finishes.
- Parent SHA `92b292030b19fcd206d0186badda175c7c20cbfe`: Process #46573705595, NVRAM #46573705619 and storage-hotplug #46573705522 PASS; XY-C1 #46573705677 was IN_PROGRESS at last poll.
- RStats speed-ring catch-up SHA `d065152c0ef5b1646cacf339e874185a21247d1c` exact Actions PASS: RStats #46572412261, Process #46572412260, AI handoff #46572412311 and XY-C1 #46572412316, including Build/TRX/artifact. That slice is closed; do not repeat it.

## Active task — Revalidate NFS mount ownership before startup state reset

- Current main's `trunk/user/nfs-utils/nfsd.sh` checked the reserved `/proc/fs/nfsd` and `/var/lib/nfs/rpc_pipefs` mount tuples at `func_start()` entry, then performed process checks and directory preparation before truncating `etab`, `rmtab` and `xtab`. A mount replacement during that interval could stale the original preflight before recovery-state mutation.
- This slice adds start-side mount-inventory revalidation before export-state setup and immediately before each of the three recovery-file truncations. Conflicting or unreadable inventory aborts before the next destructive write.
- The regression injects a conflicting rpc_pipefs mount during mocked directory preparation, before the first recovery-file reset; it verifies all three sentinel files remain unchanged and no module-load, mount or export action follows.
- This narrows the window but does not provide an atomic kernel mount transaction. A privileged mount replacement may still race a userspace check-to-use interval; an earlier file already reset before a later race cannot be restored by this guard.

## Verification boundary

- This NFS production/source-contract slice requires exact-head NFS lifecycle, AI handoff, Process inventory and XY-C1 Actions. No test or target build result is claimed at commit creation.
- The parent corrected BusyBox fixture SHA `7981354034a976ee8b888bbca373aee1065bbc8c` had Process and storage-hotplug Actions IN_PROGRESS at last poll. Revisit those exact SHA runs rather than transferring results from the failed fixture SHA.
- No physical-router NFS behavior L4 is verified.

## Exact first action for the next GPT

1. Refresh live `main` and inspect exact-SHA NFS lifecycle, AI handoff, Process inventory and XY-C1 Actions for this mount-revalidation commit. Diagnose any failed job from its exact log.
2. Re-poll Process/storage and any XY-C1 run on corrected BusyBox SHA `7981354034a976ee8b888bbca373aee1065bbc8c`; the earlier storage failure was test-only and has a source-corrected retry.
3. Continue broad userland reliability/security coverage while independent Actions are pending; do not repeat RStats speed-ring catch-up or completed NFS stop-signal race work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main`, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, process-identity checks, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Continue the same implementation stream across GPT conversations. Finish a safe slice, verify exact-SHA Actions and leave a precise first action before context exhaustion. Do not ask the user what to do next.
