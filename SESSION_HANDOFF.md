# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — revalidate missing PID-file authority after procfs no-match

- Production source/test SHA: `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1`, commit `fix(shared): recheck missing pidfile after procfs scan`, parent `0ce06cc3c49dfe8c47726b783398cd336426766f`.
- Defect: when the initial PID-file read returned ENOENT, `process_pidfile_read_identity()` scanned procfs and returned ABSENT on a no-match snapshot without checking whether the PID-file authority had been published after the scan passed that PID. A concurrent daemon start could therefore leave a newly published authority unnoticed by the old scan.
- Fix: after a no-match inventory, re-read the PID-file path. Return ABSENT only if it is still ENOENT; a newly published, replaced, malformed or unreadable authority returns UNKNOWN. RUNNING and incomplete scans remain UNKNOWN, preserving EAGAIN/the inventory error. The returned `process_identity` object is not modified on UNKNOWN/ABSENT.
- Added `process_pidfile_missing_snapshot_result()` policy and regression cases for still-missing, appeared, unreadable, errno-less, RUNNING, UNKNOWN and invalid inventory states. The actual production reader calls the post-scan re-read before deciding; the source-order checker pins this sequence.
- The initial exact-source umbrella run `51609319419` failed only in its Python source checker: the assertion searched for escaped newline text instead of anchoring the actual `recheck_result = process_pidfile_read(` call. Its C PID-file GNU89/`-Werror` ASan/UBSan regression had already passed. Workflow-only follow-up `bbf43d602b83b63b62050eee69cba69cbafa6db9` corrected the assertion to check scan → recheck → decision; exact follow-up umbrella run `51609612845` then passed.
- Exact source SHA `8b74da4`: 9 of 11 push workflows passed; NVRAM audit `51609319417`, process inventory subworkflow `51609319423`, VPN server lifecycle, detect_link, HTTPD, AP/router, watchdog, AI docs and file-size guard passed. The only completed failure was the corrected checker-only run `51609319419`; XY-C1 Firmware Validation `51609319435` was still in progress in `Build XY-C1` at checkpoint. No TRX or artifact result is claimed for this source SHA yet.
- Exact checker-follow-up SHA `bbf43d6`: all four triggered workflows passed — process umbrella `51609612845`, HTTPD security `51609612835`, AI handoff contract `51609612865`, and workflow-file size guard `51609612870`. The follow-up changed only `.github/workflows/process-lifecycle-regression.yml`, not firmware product inputs.
- Earlier source SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b` remains a separately verified L3 baseline: 20/20 push Actions PASS; XY-C1 build/TRX/artifact PASS, artifact `17775619213`, archive SHA-256 `e3f6976b9f5a5babf338e40bb1ad156abb6089e863d95552e4615d9ec1fad01c`, TRX SHA-256 `daad381d2beaa078268bac4b3a73e0b1d992dbc5753d107650d3767719fe7604`. That artifact does not validate the newer PID-file source SHA.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only. No physical-router L4 claim.

## Previous checkpoint — synchronous _eval() child cancellation after repeated wait interruption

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
- Current `main`: `bbf43d602b83b63b62050eee69cba69cbafa6db9` (workflow-only correction to the PID-file recheck source-order assertion).
- Latest production source/test SHA: `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1` (missing PID-file authority revalidation after a no-match procfs snapshot).
- Latest code/checker commits: `8b74da4` is the multi-file source/test/workflow commit; `bbf43d6` is the source-checker-only workflow correction whose exact-SHA Actions passed.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Exact-SHA XY-C1 Build/TRX/artifact for production SHA `8b74da4` remains pending at run `51609319435`; this is the outstanding L3 gate. The earlier `edd8b7f` firmware artifact is a prior baseline only.
- Multi-file work uses all blobs → one complete Git tree → one commit whose sole parent is the observed main SHA → non-force `update_ref` with `expected_sha`. Never force-push or change the frozen backup.

## Active task

The missing-PID-file race after procfs enumeration is fixed on production source/test SHA `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1`. The checker-only follow-up is `bbf43d602b83b63b62050eee69cba69cbafa6db9`. The exact corrected Process umbrella workflow passed on the follow-up SHA. Do not repeat this completed source review absent new evidence.

- Source behavior: initial ENOENT → complete procfs inventory → when inventory is ABSENT, second read of PID-file path → ABSENT only if still ENOENT. Newly published or unreadable/replaced file remains UNKNOWN. The scan error and first error are not collapsed.
- Regression coverage: C policy matrix and real reader tests; exact Process umbrella run `51609612845` passed all steps, including `process_pidfile.c` GNU89/`-Wall -Wextra -Werror` ASan/UBSan compile/run and the corrected production source-order checker.
- The earlier SHA `8b74da4` umbrella run `51609319419` was a checker-only failure caused by over-escaped newline matching; its C regression steps were green. The workflow-only correction in `bbf43d6` and its exact rerun passed.
- Outstanding: XY-C1 Firmware Validation `51609319435` for production source SHA `8b74da4`, last observed running `Build XY-C1`. No TRX, artifact, or L3 claim is available yet.
- Next: poll that exact run; if it fails, inspect the failed step/log and fix only a real defect; if it passes, verify TRX output and artifact. While it remains pending, continue an independent, evidence-backed P1 task rather than waiting.
- Previously closed slices remain closed absent a new failure: switch-PHY fail-closed; _eval child cancellation/reap; RWFS Optware; Samba SIGCHLD; ebtables; USB printer; PPPD; rp-l2tp/LPRng/vsftpd/SkipDBv2/XUPnPD; PID 1 startup result; WAN route/callback; VLAN; wireless readiness; and the USB hotplug/notification queue review.

## Verification boundary

For production source/test SHA `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1` and checker-follow-up SHA `bbf43d602b83b63b62050eee69cba69cbafa6db9`:

- Process PID-file identity C regression: **PASS** on the exact follow-up run `51609612845`; GNU89, `-Wall -Wextra -Werror`, ASan and UBSan compile/run completed, including the missing-authority policy cases and actual reader behavior.
- The exact Process umbrella source checker passed on `bbf43d6` after its multiline assertion was corrected. Full umbrella run `51609612845`: **PASS**. HTTPD security `51609612835`, AI handoff contract `51609612865`, and workflow-file size guard `51609612870`: **PASS**.
- Exact source SHA `8b74da4`: NVRAM transaction boundary `51609319417`, Process inventory `51609319423`, VPN server lifecycle `51609319570`, detect_link `51609319407`, HTTPD `51609319429`, AP/router `51609319424`, watchdog `51609319440`, AI docs `51609319486`, and file-size guard `51609319315`: **PASS**.
- Process umbrella run `51609319419` on `8b74da4`: **FAIL in Python source-checker assertion only**; the compiled C regression earlier in that job passed. The incorrect string escape was fixed in `bbf43d6`; exact follow-up umbrella run passed.
- XY-C1 run `51609319435` on production SHA `8b74da4`: **PENDING**, last seen inside `Build XY-C1`. TRX verification/upload not yet run; do not claim firmware L3.
- Previous independent production SHA `edd8b7f`: all 20 push workflows and XY-C1 Build/TRX/artifact passed; artifact details are in the latest checkpoint above. No physical-router/hardware L4 validation is claimed for any SHA.

## Exact first action for the next GPT

Fetch live `main` and frozen backup once. Confirm main contains this handoff update and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Poll exact-SHA XY-C1 run `51609319435` for production source `8b74da48f96a4e86c6fd1bcbeddcf6f396a74da1`. If successful, verify TRX and artifact before recording L3; if failed, inspect exact failed step/log; if pending, continue a separate P1 task instead of waiting. Do not reopen the PID-file recheck source slice or repeat the checker fix absent new evidence.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
