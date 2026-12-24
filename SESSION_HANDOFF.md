# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — fail-closed WAN PHY after partial switch power-up

- Source/test/checker checkpoint: `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`, child of the prior handoff checkpoint `2b050170cdc7e372a4cbb2a21ce46a5dc8e05e92`.
- Defect: the boot bridge initializer called `phy_ports_power(1)` to enable all switch PHYs. A multi-port driver operation may fail after partially enabling ports, including WAN. The old reconciliation helper returned that error without a compensating WAN-PHY shutdown, leaving a possible physical forwarding path even though WAN readiness was rejected.
- Fix: after a failed all-port power-up, `rc_bridge_init_switch_phy_reconcile()` now always attempts `phy_ports_wan_power(0)`. It preserves the original power-up failure as the primary return value and returns the cleanup result separately. `init_bridge()` records/logs a failed re-quiesce distinctly; WAN readiness still receives the primary failure and remains blocked.
- Regression coverage adds ordered assertions for power-all failure followed by WAN-off retry, successful cleanup, failed cleanup, initial topology-failure quiesce, missing cleanup callback and missing power-all callback. The source checker pins helper and production-caller wiring.
- A local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy fixture passed. Exact-SHA Actions bridge run `51606509977` passed: production `bridge_init_policy.c` GNU89/ASan/UBSan regression, EINTR-safe service-wait regression and `check_bridge_init_waits.py`.
- At this checkpoint, 18 of 20 push workflows attached to `edd8b7f` completed successfully, none failed, and two remained in progress: NVRAM transaction boundary audit `51606509965` and XY-C1 Firmware Validation `51606509956`. No firmware artifact or hardware/L4 result is claimed.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged and read-only.
- Do not reopen the completed switch-PHY slice absent a new exact-SHA failure or concrete evidence.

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
- Development branch: `main`.
- Latest source/test/checker checkpoint: `edd8b7fb6f4de810c4735c5dd52b61e6a404566b` (boot bridge WAN PHY fail-closed fix).
- `SESSION_HANDOFF.md` and `dev_log.md` are being updated as one documentation checkpoint whose parent is the above source commit.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only, never move or rewrite.
- Recent source chain: `edd8b7f` re-quiesces WAN after partial switch PHY power-up failure; it follows the documentation checkpoint `2b05017`, which followed source/test SHA `019e870` for bounded _eval child cleanup. Earlier RWFS Optware, Samba and process-lifecycle slices remain documented in `dev_log.md`.
- Multi-file work uses all blobs → one complete Git tree → one commit whose sole parent is the observed main SHA → non-force `update_ref` with `expected_sha`. Never force-push or change the frozen backup.

## Active task

The boot switch-PHY re-quiesce slice is implemented and regression-tested on source/test/checker SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`. Do not repeat this review absent a new failure.

- A failed `phy_ports_power(1)` now immediately triggers `phy_ports_wan_power(0)`; the original power-up error remains primary and a cleanup error is separately recorded/logged.
- The focused bridge/settle workflow `51606509977` passed all GNU89/ASan/UBSan tests and the source contract checker on this exact SHA.
- Eighteen of twenty exact-SHA push workflows passed. The remaining NVRAM audit `51606509965` and XY-C1 validation `51606509956` were still in progress at checkpoint; no exact-SHA failures were observed.
- Prior slices remain closed unless new evidence shows regression: bounded _eval cancellation/reap; RWFS Optware zombie-group and result-FD cleanup; Samba PID1 SIGCHLD; ebtables static build; USB printer lifecycle; PPPD lock serialization; rp-l2tp/LPRng/vsftpd/SkipDBv2/XUPnPD lifecycle; PID1 startup-result propagation; WAN route/callback; switch/VLAN checked status; and wireless readiness.
- Next: inspect the two remaining Actions runs on exact SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`. If either is pending, work an independent evidence-backed defect; if failed, inspect the exact failing job/log before changing code. Then continue P1 network/wireless or service-lifecycle review without repeating completed audits.

## Verification boundary

For exact source/test/checker SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`:

- LAN bridge and wireless settle wait regression `51606509977`: **PASS**. The actual workflow compiled and ran `bridge_init_policy.c` and `service_wait_policy.c` with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; the source contract checker also passed.
- 17 companion runs were also complete and successful at the last exact-head query: HTTPD security `51606509831`, WAN DHCP callback `51606509892` (later marked completed-success), Manual LAN resolver `51606509901`, Process lifecycle inventory `51606509888`, detect_internet `51606509955`, IPv6 service-type `51606509938`, Switch CLI `51606510033`, wireless radio `51606510005`, detect_link `51606510007`, watchdog `51606509885`, Samba `51606509874`, DNSMasq lifecycle `51606509834`, WAN route `51606509990`, AP/router `51606509932`, RTL8367C VLAN `51606509906`, firewall startup `51606509881`. Total at checkpoint: **18/20 completed PASS**, zero failures.
- NVRAM transaction boundary audit `51606509965`: **PENDING**.
- XY-C1 Firmware Validation `51606509956`: **PENDING**; no firmware build/TRX/artifact result is claimed.
- Local standalone policy fixture compiled in GNU89 with Werror and ASan/UBSan and passed. This is supplemental to, not a replacement for, the exact Actions result.
- No physical-router test or hardware L4 validation is claimed.

## Exact first action for the next GPT

Fetch the live refs once and confirm `main` contains this handoff update while frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Check exact-head runs `51606509965` (NVRAM transaction audit) and `51606509956` (XY-C1 Firmware Validation) for SHA `edd8b7fb6f4de810c4735c5dd52b61e6a404566b`. If pending, continue an independent evidence-backed task rather than waiting; if failed, inspect the failing job and log; if passed, record only the verified result. Do not rerun the bridge regression or already-passing companion checks absent a new failure.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
