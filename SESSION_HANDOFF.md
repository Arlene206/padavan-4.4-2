# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this vsftpd security slice was `78e2516a9e63ec173bf3a843d87fb04c9f6768ca`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup and handoff contract recovery are complete. Main-only atomic commits; no feature branches, PRs or force pushes.
- QMI credentials write/unlink hardening passed USB modem run #46565042381 and AI handoff run #46565042397 on `1081a2a6e7149a32d348844b72842f43d93fa42d`. QMI production firmware validation passed Build, TRX verification and artifact upload on exact production source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`, artifact #15447673291 (12,880,094 bytes). Later commits changed only tests, checker and docs.

## Active task

- **VSFTPD device-node open race:** ACL metadata reader and existing STOR target open paths performed pathname `fstatat()` followed by `openat()`. A concurrent replacement could change the leaf to a device node between these steps; the later `fstat()` rejection came after the device open callback. `O_NONBLOCK` protects against FIFO hangs but does not make device opens side-effect free.
- Added `ftp_acl_path_open_pinned_regular_file_at()`: pin with `O_PATH | O_NOFOLLOW`, validate regular type and single-link identity, reopen via `/proc/self/fd/N`, then compare the still-published leaf's device/inode/link count. Reused it for existing ACL reads, bounded metadata reads and existing STOR targets. New-file creation remains atomic `O_CREAT | O_EXCL`.
- Added /dev/null syscall-counter tests and updated the vsftpd workflow's inline source-contract checks. This source slice has not yet been validated by exact-head CI.

## Verification boundary

- NVRAM migration-plan preflight fix `78e2516a9e63ec173bf3a843d87fb04c9f6768ca` adds complete-plan validation before any `ops->set()`, rejects replacement targets equal to the source key, and tests malformed later entries/source-key alias. It also adds a GNU89/Werror/ASan/UBSan run step. Its exact-head workflows were pending at the last check; fetch the exact run results before closing that task.
- The current vsftpd descriptor-pinning source/test/workflow changes are pending exact-SHA validation. Require `vsftpd-stability` host compile/test, especially `ftp_acl_path_policy.c`, plus the workflow's inline source-contract check.
- Require exact-head AI handoff docs PASS. XY-C1 may report production inputs unchanged for host-only ACL changes; if so, record host-only status. If production inputs changed, require Build, TRX verification and artifact upload.
- No local full-router build or physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh main; inspect exact-head VSFTPD stability, AI handoff and NVRAM transaction boundary Actions. If a job fails, inspect that exact run's job log and repair only the reported problem.
2. Confirm /dev/null tests prove no non-`O_PATH` pathname open and no proc-fd reopen occurs for special files, while regular ACL reads, existing STOR, append and descriptor identity tests remain green.
3. Recheck NVRAM validation tests and record their status. Continue an independent stability/security fix while jobs are pending; do not wait idly.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
