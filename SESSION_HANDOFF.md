# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — XY-C1 firmware build and TRX verified on the WAN-PHY fix

- Source/test/checker SHA: `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`; the WAN PHY partial-power-up defect and regression fix are described below in the previous checkpoint.
- Exact-SHA GitHub Actions: **20/20 push workflows completed PASS**, zero failures, zero pending. Dedicated bridge/settle workflow `51606509977` passed its GNU89, `-Wall -Wextra -Werror`, ASan/UBSan policy tests and production source checker. NVRAM transaction-boundary audit `51606509965` also completed successfully.
- XY-C1 firmware validation run `51606509956`, job `159507862703`: **PASS**. The exact SHA was checked out; `Build XY-C1`, `Verify TRX output`, and artifact upload all completed successfully. No build step was skipped.
- Uploaded artifact `XY-C1-firmware-edd8b7fb6f4de810c4735c5dd52b61e6a404566b`, artifact ID `17775619213`, size 13,012,042 bytes. GitHub API SHA-256 for the ZIP: `e3f6976b9f5a5babf338e40bb1ad156abb6089e863d95552e4615d9ec1fad01c`; downloaded archive hash matched.
- Archive contains `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261224.trx`, 13,059,115 bytes. Extracted TRX SHA-256: `daad381d2beaa078268bac4b3a73e0b1d992dbc5753d107650d3767719fe7604`. Independent uImage header/data CRC32 calculations matched the embedded values (header `282a0c87`, data `593d8554`); GitHub's TRX verification step passed as well.
- Validation boundary: **L3 cross-build/TRX/artifact PASS** for this exact source SHA. No physical router boot, network throughput, or hardware L4 validation is claimed.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- This is a verification/handoff update only; the verified firmware corresponds to source SHA `edd8b7f`, not to a newly modified source tree.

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
- Development branch: `main`; current documentation parent before this update: `5accf8a8b6dca65301af41c5ab83537bca6a8567`.
- Latest source/test/checker SHA: `edd8b7fb6f4de810c4735c5dd52b61e6a404566b` (boot bridge WAN PHY fail-closed fix).
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Exact-SHA firmware validation and all 20 push Actions for `edd8b7f` have completed successfully. The XY-C1 TRX artifact and archive digest are recorded in the latest checkpoint.
- Recent source chain: `edd8b7f` re-quiesces WAN after partial switch PHY power-up failure; it follows documentation checkpoint `2b05017`, which followed source/test SHA `019e870` for bounded _eval child cleanup. Earlier RWFS Optware, Samba and process-lifecycle slices remain documented in `dev_log.md`.
- Multi-file work uses all blobs → one complete Git tree → one commit whose sole parent is the observed main SHA → non-force `update_ref` with `expected_sha`. Never force-push or change the frozen backup.

## Active task

The boot switch-PHY re-quiesce slice is implemented and regression-tested on `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`. The exact-SHA validation is complete: 20/20 push Actions pass, including XY-C1 Build, TRX verification and uploaded artifact. Do not reopen this slice absent a new failure or concrete evidence.

- A failed `phy_ports_power(1)` now immediately triggers `phy_ports_wan_power(0)`; the original power-up error remains primary and a cleanup error is separately recorded/logged.
- This session also inspected the deferred USB hotplug marker consumer in `services_stor.c` and the PID 1 notification dequeue/completion path. No new reproducible defect was confirmed; do not repeat that broad review without new evidence.
- Prior slices remain closed unless new evidence shows regression: bounded _eval cancellation/reap; RWFS Optware zombie-group and result-FD cleanup; Samba PID1 SIGCHLD; ebtables static build; USB printer lifecycle; PPPD lock serialization; rp-l2tp/LPRng/vsftpd/SkipDBv2/XUPnPD lifecycle; PID1 startup-result propagation; WAN route/callback; switch/VLAN checked status; and wireless readiness.
- Next: choose a distinct, unreviewed P1 network or service-lifecycle path. Implement only a concrete source defect with a focused regression and exact-SHA Actions check. Do not wait on already-complete workflows or reopen completed audits.

## Verification boundary

For exact source/test/checker SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`:

- All **20/20** push-triggered workflows completed **successfully**; no failed or pending runs remain.
- LAN bridge settle workflow `51606509977`: PASS. Actual project `bridge_init_policy.c` and `service_wait_policy.c` compiled and ran with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; `scripts/check_bridge_init_waits.py` passed.
- NVRAM transaction boundary audit `51606509965`: PASS.
- XY-C1 Firmware Validation `51606509956`, job `159507862703`: PASS. Exact source checkout, build, TRX output verification and upload all succeeded.
- Artifact ID `17775619213`; ZIP SHA-256 `e3f6976b9f5a5babf338e40bb1ad156abb6089e863d95552e4615d9ec1fad01c`; extracted TRX SHA-256 `daad381d2beaa078268bac4b3a73e0b1d992dbc5753d107650d3767719fe7604`, size 13,059,115 bytes. Independent uImage header/data CRC32 matched `282a0c87` / `593d8554`.
- **L3 cross-build/TRX/artifact validation: PASS** for `edd8b7f`. No physical router/hardware L4 validation has been performed or claimed.
- Deferred USB marker consumer and PID 1 queue path were inspected, but no extra source change was justified.

## Exact first action for the next GPT

Fetch live `main` and the frozen backup ref once. Confirm the docs update landed and the backup is still `72f4f157a084f8184b9597ca5bf334b8080e5807`. Check the exact-head Actions attached to the resulting documentation commit; then begin a distinct P1 network/service-lifecycle review. The previous source SHA `edd8b7f` is fully validated, including its XY-C1 artifact; do not rerun its successful suite or repeat the completed USB hotplug queue inspection absent new evidence.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
