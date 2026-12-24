# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — synchronous _eval() child cancellation after repeated wait interruption

- Source/test/checker checkpoint: `019e87075f685c05f6b420f10b555e5d2166590c`. The bounded-cleanup behavior was added at `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b`; `019e870` corrects the policy comment to match the bounded fallback.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Defect: `shutils_sync_waitpid_with_retry()` deliberately bounds interrupted `waitpid()` retries. When that budget was exhausted, synchronous `_eval()` returned `EINTR` while its command child could continue executing; a caller could proceed as if that command had stopped.
- Fix: before restoring SIGCHLD, the `_eval()` EINTR path queries the child's process group. It sends SIGKILL to the group only when `getpgid(child_pid) == child_pid`; otherwise it targets only the exact child. It then tries to reap that exact child. Successful cleanup accepts `ECHILD` as already collected and preserves the prior errno.
- Follow-up: the cleanup wait itself now uses the shared bounded `PROCESS_IO_MAX_INTERRUPTS` retry budget. If another signal storm exhausts that budget after SIGKILL was sent, it returns `EINTR` rather than keeping PID 1 in an unbounded cleanup loop; `_eval()` restores SIGCHLD so the central reaper can finish collecting the child. This fallback is an error, not a claimed synchronous reap.
- Regression: injected tests cover private-group versus exact-child targeting, group lookup failure, ESRCH/ECHILD, kill failure, bounded EINTR during exact-child reaping, and invalid arguments. Two real fork tests exercise the actual getpgid/kill/waitpid callbacks with SIGCHLD blocked: one isolated session leader and one non-leader child.
- Focused workflow compiles both shared _eval regressions as GNU89 with `-Wall -Wextra -Werror`, ASan and UBSan, then runs the production source contract checker.
- Atomic commit chain:
  1. `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` — production cancellation helper and _eval integration, callback-policy cases, workflow filters, static wiring checks.
  2. `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` — scope the source-order checker to the EINTR cleanup branch, rather than the earlier fork-error mask restore.
  3. `5f351eaedbe18196ec38344efb575d537fefbe8a` — add real-process cancellation tests.
  4. `f9b9d7dd849b3ae46516703b95300879256be48c` — correct the test's escaped NUL readiness-byte initializer after strict GNU89 compilation caught an embedded NUL byte.
  5. `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b` — bound cleanup wait EINTR retries and add the exhaustion regression.
  6. `019e87075f685c05f6b420f10b555e5d2166590c` — clarify the fallback ownership contract in the policy comment.
- Verification corrections: the first `5a3fae8` focused run failed only at the source checker because its ordering assertion matched an earlier fork-error restore; the corrected checker passed on `02b5d68`. Run `51602831169` caught an embedded-NUL test initializer at strict compilation; it was corrected in `f9b9d7d`.
- On exact SHA `019e87075f685c05f6b420f10b555e5d2166590c`: Shared _eval regression `51604964191`, AP/router checked-consumer `51604964213`, process lifecycle inventory `51604964117`, process inventory/fail-closed `51604964190`, HTTPD security `51604964217`, and NVRAM transaction-boundary audit `51604964214` all **PASS**. The Shared _eval job's C compile/run and source-checker steps all passed.
- XY-C1 Firmware Validation `51604964199` is **PENDING** on the same SHA; its active step is `Build XY-C1`. Do not claim a firmware artifact until that run completes and the artifact is confirmed.
- No physical-router execution or hardware L4 test is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Latest source/test/checker checkpoint: `019e87075f685c05f6b420f10b555e5d2166590c`.
- This handoff update will be a documentation-only child of that source checkpoint.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Recent source commits in the active chain include `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b` (bounded cleanup wait) and `019e87075f685c05f6b420f10b555e5d2166590c` (policy comment correction), preceded by the _eval cancellation/test commits listed above; earlier RWFS Optware and Samba commits remain documented in `dev_log.md`.
- Multi-file work uses all blobs → one complete Git tree → one commit whose sole parent is the observed main SHA → non-force `update_ref` with `expected_sha`. Never force-push or change the frozen backup.

## Active task

The synchronous _eval interrupted-child cleanup slice is implemented and regression-tested on exact source SHA `019e87075f685c05f6b420f10b555e5d2166590c`. Do not reopen it unless a new exact-SHA failure or concrete source evidence appears.

- On the original bounded `waitpid()` EINTR exhaustion, the caller now cancels the private command group when proven, otherwise only the exact child, then attempts exact-child reap before restoring SIGCHLD.
- Cleanup retries are themselves bounded. On repeated EINTR after SIGKILL, it returns an error and releases SIGCHLD for PID 1's normal reaper; it no longer risks an unbounded wait loop. The fallback is not reported as a successful exact reap.
- Callback tests and real-process tests cover the leader/non-leader branches; an injected test confirms cleanup EINTR exhaustion stops at the shared retry limit.
- The focused Shared _eval workflow plus AP/router, process inventory, lifecycle, HTTPD and NVRAM companion checks passed on the exact SHA. XY-C1 is still running.
- Previously completed slices remain closed unless new evidence identifies a regression: RWFS Optware worker zombie-group reaping and result-FD close-once cleanup; Samba smbpasswd/PID1 SIGCHLD ownership; ebtables static build failure propagation; USB printer child lifecycle; PPPD sidecar-lock serialization; rp-l2tp exact-child reap; LPRng/vsftpd/SkipDBv2/XUPnPD process lifecycle; Shadowsocks PID-unique ChinaDNS fixtures; PID 1 startup-result propagation; shared stdio/redirection and descriptor policies.
- Next: check the existing XY-C1 run `51604964199` on `019e87075f685c05f6b420f10b555e5d2166590c`; otherwise move to a distinct, unreviewed defect only with concrete evidence and deterministic regression coverage. Do not repeat completed lifecycle audits without a new failure.

## Verification boundary

For exact source/test/checker SHA `019e87075f685c05f6b420f10b555e5d2166590c`:

- Shared _eval redirection and interrupted-child cleanup `51604964191`: **PASS**, including both GNU89/ASan/UBSan C tests and the production source contract checker.
- AP/router mode checked-consumer regression `51604964213`: **PASS**.
- Process lifecycle inventory `51604964117`: **PASS**.
- Process inventory and lifecycle fail-closed regression `51604964190`: **PASS**.
- HTTPD Authentication and Security Regression `51604964217`: **PASS**.
- NVRAM transaction boundary audit `51604964214`: **PASS**.
- XY-C1 Firmware Validation `51604964199`: **PENDING**; job is at `Build XY-C1`. No firmware artifact claim.
- Earlier exact-SHA failures on `5a3fae8` (checker ordering) and `5f351ea` (test-source NUL literal) were diagnosed and corrected by subsequent commits; they are not current failures.
- No physical-router test or hardware L4 validation is claimed.

## Exact first action for the next GPT

Fetch the live refs once. Confirm `main` contains this handoff update and the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`. Then inspect XY-C1 run `51604964199` for exact source SHA `019e87075f685c05f6b420f10b555e5d2166590c`: if it is still pending, continue an independent evidence-backed task rather than waiting; if it failed, inspect the failing step/log and distinguish toolchain/runner issues from source regressions; if it passed, record only the verified result. Do not rerun the completed _eval, process-inventory, lifecycle or NVRAM checks unless a new failure appears.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
