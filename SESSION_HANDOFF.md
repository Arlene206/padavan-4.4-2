# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — synchronous _eval() child cancellation after repeated wait interruption

- Source/test/checker checkpoint: `f9b9d7dd849b3ae46516703b95300879256be48c`.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; it is unchanged and read-only.
- Defect: `shutils_sync_waitpid_with_retry()` intentionally bounds retries for interrupted `waitpid()`. When that budget was exhausted, synchronous `_eval()` returned `EINTR` after restoring the original signal mask, while the command child could continue executing. PID 1's normal reaper would eventually collect it, but the synchronous caller had already been told the operation was interrupted and could proceed as if it had stopped.
- Fix: before restoring SIGCHLD, the `_eval()` EINTR path now queries the child's process group. It sends SIGKILL to the private group only when `getpgid(child_pid) == child_pid`; otherwise it targets only the exact child. It then reaps that exact child, retrying cleanup waits on EINTR and accepting ECHILD as already collected. Signal/cleanup failures are preserved and reported.
- Regression: the shared wait policy now has injected tests for private-group versus exact-child targeting, group lookup failure, ESRCH/ECHILD, kill failure, EINTR during exact reaping, and argument validation. Two real fork tests exercise the actual getpgid/kill/waitpid callbacks with SIGCHLD blocked: one isolated session leader and one non-leader child.
- Focused workflow compiles both shared _eval regressions as GNU89 with `-Wall -Wextra -Werror`, ASan and UBSan, then runs the production source contract checker.
- Atomic commit chain:
  1. `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` — production cancellation helper and _eval integration, callback-policy cases, workflow filters, static wiring checks.
  2. `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` — scope the source-order checker to the EINTR cleanup branch, rather than the earlier fork-error mask restore.
  3. `5f351eaedbe18196ec38344efb575d537fefbe8a` — add real-process cancellation tests.
  4. `f9b9d7dd849b3ae46516703b95300879256be48c` — correct the test's escaped NUL readiness-byte initializer after strict GNU89 compilation caught an embedded NUL byte.
- Verification corrections: on `5a3fae8`, focused run `51602407207` failed only in the source checker because its initial ordering assertion compared against the earlier fork-error restore; the C regression steps passed. The corrected checker passed on `02b5d68` in run `51602550134`. On `5f351ea`, run `51602831169` caught the embedded-NUL test initializer at compile time; it was corrected in `f9b9d7d`.
- On exact SHA `f9b9d7dd849b3ae46516703b95300879256be48c`, focused _eval regression `51603008942`, AP/router checked-consumer `51603009240`, process lifecycle inventory `51603009036`, HTTPD security `51603008991`, process inventory/fail-closed `51603008988`, and NVRAM transaction-boundary audit `51603008993` all **PASS**.
- No firmware image, physical-router execution, or hardware test is claimed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main`.
- Source/test/checker checkpoint before this documentation commit: `f9b9d7dd849b3ae46516703b95300879256be48c`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Recent source commits in this active chain: `c37c80c2cbda0c2e86d2873e39b64325dc1946a5` (Samba comment-guard correction), `639ee09660c8e748fb2668cfd749790e2566b778`, `0c00f8073b518277108cbcb3e2899901599e991d`, `c4b899fd406b8b39d96308c77d37b1013c877ac8`, and `b439f76d64bbec24f31af0ced4d1c9e9e1a4ab87` (RWFS Optware cleanup/close-once chain); see earlier dated `dev_log.md` entries for the individual regressions and exact runs.
- Multi-file work uses all blobs → one complete Git tree → one commit whose sole parent is the observed main SHA → non-force `update_ref` with `expected_sha`. Never force-push or change the frozen backup.

## Active task

The synchronous _eval interrupted-child slice is implemented, regression-tested and validated on exact SHA `f9b9d7dd849b3ae46516703b95300879256be48c`. Do not reopen it unless a new exact-SHA regression or source evidence appears.

- The bounded wait retry no longer lets a synchronous child outlive an EINTR return: the caller cancels the private process group when proven, otherwise the exact child, then reaps it before SIGCHLD is restored.
- Callback and real-process tests cover both group-leader and non-leader cases. The focused Shared _eval workflow and all current-head process/NVRAM/security checks passed.
- Previously completed slices remain closed unless new evidence identifies a regression: RWFS Optware worker zombie-group reaping and result-FD close-once cleanup; Samba smbpasswd/PID1 SIGCHLD ownership; ebtables static build failure propagation; USB printer child lifecycle; PPPD sidecar-lock serialization; rp-l2tp exact-child reap; LPRng/vsftpd/SkipDBv2/XUPnPD process lifecycle; Shadowsocks PID-unique ChinaDNS fixtures; PID 1 startup-result propagation; shared stdio/redirection and descriptor policies.
- Next work: choose a distinct, unreviewed source defect only with concrete evidence and deterministic regression coverage. Do not repeat the direct fork/wait scan or previously completed lifecycle audits without a new failure.

## Verification boundary

For source/test/checker SHA `f9b9d7dd849b3ae46516703b95300879256be48c`:

- Shared _eval redirection and interrupted-child cleanup regression `51603008942`: **PASS** (both GNU89/ASan/UBSan C tests and source contract checker).
- AP/router mode checked-consumer regression `51603009240`: **PASS**.
- Process lifecycle inventory `51603009036`: **PASS**.
- HTTPD Authentication and Security Regression `51603008991`: **PASS**.
- Process inventory and lifecycle fail-closed regression `51603008988`: **PASS**.
- NVRAM transaction boundary audit `51603008993`: **PASS**.
- Earlier exact-SHA failures on `5a3fae8` (checker ordering) and `5f351ea` (test-source NUL literal) were diagnosed and corrected by the subsequent commits; do not reopen unless they recur.
- No firmware artifact, physical-router test, or hardware L4 validation is claimed.

## Exact first action for the next GPT

Fetch live refs once. Confirm `main` contains this handoff commit and the frozen backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`. The source checkpoint `f9b9d7dd849b3ae46516703b95300879256be48c` has all six listed exact-SHA Actions **PASS**. Move directly to a distinct, evidence-backed defect; do not rerun or reopen the completed _eval, process-lifecycle or NVRAM checks. If a new main commit appeared, inspect its diff and handoff first, then continue from that live head.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
