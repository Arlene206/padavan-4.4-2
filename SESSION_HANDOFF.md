# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent `main` for the current storage-daemon error-preservation slice: `656d9827a337c7fd04a3dd350b9598e202a0dada`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout was used.

## Current production change

The current slice addresses a demonstrated errno-loss defect in public storage-daemon operations:

- `logmessage()` may overwrite `errno`; `service_start_status.h` explicitly documents this and provides `rc_service_lifecycle_restore_errno()`.
- Several storage-daemon operation wrappers did not follow that contract when `storage_operation_lock_acquire(file_lock)` failed. They logged the failure and then returned, causing callers to receive an unrelated errno; the restart wrappers returning `errno ? errno : EIO` could even return a logger-induced value.
- Updated `services_stor.c` to capture the lock error before logging and restore it after diagnostics for FTP/Samba/NFS stop/start/reload/restart, MiniDLNA restart, Firefly restart, Transmission restart and Aria restart.
- Extended the existing storage policy regression to exercise both a captured lock errno and the errno-less EIO fallback after a simulated clobber.
- Extended `check_storage_service_stop_errno.py` to check the ordering for all ten public operation wrappers. Existing daemon final-state, destructive-follow-up and stop errno checks remain intact.
- Parent source blobs: `services_stor.c` `b5b611f56280fd607b3535e181094d46e32f67a3`; `storage_service_stop_policy.c` `4c52df1940e43c4cf1a414b0d4b4b6e5c1410c47`.

## Exact first action for the next GPT

1. Fetch live `main` and check every Action for this slice's commit SHA. The `storage-service-stop-errno.yml` workflow must compile and run the policy test and pass the exact-source checker. Inspect job logs if anything fails.
2. If PASS, continue to inspect the broader storage orchestrator around `storage_start_applications()` and its lock-failure event/error contract (around the former `services_stor.c:7511` site). That startup wrapper also logs a lock failure then returns `-1` without restoring captured errno; confirm whether a caller relies on errno before changing it, and add focused regression coverage if so.
3. Continue the next independent, caller-backed storage operation issue; do not repeat the NFS process/mount inventory audit, which is already heavily covered by `nfsd_start_lifecycle.sh`.
4. Use source/test → one atomic commit → exact-SHA push Actions. Pending is not PASS. No force push or speculative edits.

## Verification boundary

- The code in this commit is checked by the repository's host policy test and source-contract workflow; exact Actions state is recorded by the next session after querying the commit SHA.
- The production source is distinct from the earlier firmware-validated SIGCHLD fix `5dac71981e4ac616052ff455f113ebf9aafb078a`.
- No local build/test, MIPS/uClibc build, TRX, physical-router or L4 result is claimed for this slice.

## Prior completed verification

- `5dac71981e4ac616052ff455f113ebf9aafb078a`: XY-C1 build, TRX verification, artifact upload and associated host regressions completed SUCCESS.
- `632c1635920b4d0ad9e12b0e9eca8db4faf10ae4`: all listed push Actions completed SUCCESS; XY-C1 Build/TRX steps on that checker/docs-only SHA were skipped by path gating.
- Immutable backup `72f4f157a084f8184b9597ca5bf334b8080e5807` has not been modified.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the active task, production source baseline, exact-SHA Actions states and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If these facts and the exact first action remain accurate, leave the handoff untouched and do not create a no-op commit.
