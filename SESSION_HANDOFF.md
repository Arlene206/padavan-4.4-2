# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent `main` for the current storage-hotplug checker correction: `06a5e57052664fdc7fa452e5763b6d58ada46189`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- PR #1 remains closed/unmerged. No complete local checkout was used.

## Active task

- Storage-daemon lock-failure errno preservation was committed at `4e57daaaed334794e46d0f018e68c7c81da87bfe`; `storage-service-stop-errno` Action #52150420704 passed.
- The handoff heading repair was committed at `314dd7d646c6ce90fed08bf7b821bdb8c38875fb`; exact AI handoff documentation Action #52150765688 passed.
- Concurrent main commit `06a5e57052664fdc7fa452e5763b6d58ada46189` further preserves Samba/MiniDLNA restart and Samba process-inventory probe errno across diagnostics and storage-lock release. Its exact `storage-service-stop-errno` #52151113866 and multiple related Actions passed; `USB storage hotplug` #52151113872, Process inventory #52151113911, NVRAM audit #52151114459, XY-C1 #52151113832 and Wireless DBDC #52151114218 were still IN_PROGRESS at the last poll.
- The 4e57 exact `USB storage hotplug` Action #52150420493 failed only at a stale inline source assertion requiring `return errno ? errno : EIO;` in four restart wrappers. Those wrappers now correctly use `lock_errno` capture → log → restore → return. All earlier compiled/runtime checks in that job passed. This commit updates the workflow assertion to enforce the new contract; no production C is changed in this slice.
- The earlier `try_start_stor_apps()` lock-failure path was traced to both callers: neither consumes errno; both retain the unacknowledged `usb_hotplug_ms` event and schedule retry. No errno patch is warranted there. Do not repeat this audit.
## Current production change

The current slice addresses a demonstrated errno-loss defect in public storage-daemon operations:

- `logmessage()` may overwrite `errno`; `service_start_status.h` explicitly documents this and provides `rc_service_lifecycle_restore_errno()`.
- Several storage-daemon operation wrappers did not follow that contract when `storage_operation_lock_acquire(file_lock)` failed. They logged the failure and then returned, causing callers to receive an unrelated errno; the restart wrappers returning `errno ? errno : EIO` could even return a logger-induced value.
- Updated `services_stor.c` to capture the lock error before logging and restore it after diagnostics for FTP/Samba/NFS stop/start/reload/restart, MiniDLNA restart, Firefly restart, Transmission restart and Aria restart.
- Extended the existing storage policy regression to exercise both a captured lock errno and the errno-less EIO fallback after a simulated clobber.
- Extended `check_storage_service_stop_errno.py` to check the ordering for all ten public operation wrappers. Existing daemon final-state, destructive-follow-up and stop errno checks remain intact.
- Parent source blobs: `services_stor.c` `b5b611f56280fd607b3535e181094d46e32f67a3`; `storage_service_stop_policy.c` `4c52df1940e43c4cf1a414b0d4b4b6e5c1410c47`.

## Exact first action for the next GPT

1. Query every push Action for the storage-hotplug checker correction commit SHA and require the `USB storage hotplug stability regression` to pass; inspect any failed job log before changing assertions.
2. Reconcile the remaining exact `06a5e57052664fdc7fa452e5763b6d58ada46189` Actions, especially XY-C1 Build/TRX/artifact and Wireless DBDC cross-build. Do not count the parent or a checker-only descendant as firmware validation for a different production SHA.
3. When the exact-head CI state is reconciled, take the next distinct, caller-backed P1 task from `REFACTOR_ROADMAP.md`. Do not repeat `try_start_stor_apps()` errno or the storage lock errno audit.
4. Continue source/test → one atomic full Git tree/commit → exact-SHA Actions. Pending CI does not block independent work; no speculative edits or force push.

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
