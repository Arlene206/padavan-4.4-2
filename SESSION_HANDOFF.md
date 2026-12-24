# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — fail-closed DHCPv6 callback generation fencing

- Production defect: a successful `stop_dhcp6c()` could stop the old client but, when callback-generation publication failed, still release the sibling lock while the old token remained valid. A delayed callback could then publish state for a client that no longer existed. The same fencing failure could occur in startup rollback.
- Fail-closed fix: generation publication failure now removes the active token using bounded EINTR retries. ENOENT is already invalidated. If token removal also fails, the owner retains the process lock and marks callback handling poisoned; callback entry refuses processing while poisoned. A later start/stop reuses the retained descriptor rather than opening and closing another descriptor for the same inode, because POSIX record locks are process-associated and closing any descriptor for that inode can release the process's locks.
- The retained owner-lock decision is factored into `dhcp6c_callback_session_owner_lock_with()` so the same policy used by production has a standalone regression. The tests cover publish failure, successful and failed invalidation, bounded unlink EINTR, real fork-based lock contention, refusal when poisoned without a retained descriptor, retained-FD reuse, and unchanged generation identity.
- Atomic implementation and test chain:
  1. `9e9d4770e601a1e733541dc57d88781fc1b0318c` — fail-closed token invalidation and rollback/stop fencing tests.
  2. `2041ef044f7c644624a9375087be01940af478f4` — callback poison guard and safe lock release.
  3. `90358b7689a6e6d9193417b02e813946910edb22` — initial source-checker/workflow synchronization.
  4. `fe8b18ad74f83cf45f90e7fa093d4817a50843e6` — concurrent firewall checker correction (separate HTTPD assertion exposed by the same CI wave).
  5. `fe94c959bd13ae8d005a6b49616efffecc821dcf` — second WAN stop-order assertion updated for safe unlock.
  6. `ab2653d31a4567f46a09c01f224ac58d166c626f` — preserve and reuse the retained owner descriptor/generation across retries.
  7. `6a752f5097ce47520c488108ab5e421d1bad27a1` — move owner-lock selection into a testable policy and add policy regression coverage.
  8. `aa53ff63c0a845da1977ba10a4a596c35a655982` — align the WAN/route source contracts with the owner-lock wrapper.
  9. `eb4fd4ab3462c694bad78015e0769fb441a66b44` — prove the actual owner policy returns the same retained descriptor in the lock-contention regression.
  10. `57d95507a8d6675360f92bc29d98465b74595ed0` — correct the checker to assert the retained-generation assignment in the policy header.
  11. `3eaab47d57d227e88da467e347abc1f19c50fc61` — pin the retained-owner policy and tests in the WAN workflow.
- Exact-head focused verification on `3eaab47`: WAN DHCP callback regression `51614562890` **PASS**, including all 32 numbered steps. Step 28 compiled and ran the DHCPv6 callback generation/stop-fencing regression; step 29 ran the production start-readiness source contract. HTTPD security `51614562927`, AI handoff contract `51614562897`, and workflow-size guard `51614562805` also **PASS**. WAN route operation status `51614089959` **PASS** on `aa53ff6`.
- Checker-only failures on earlier exact SHAs were diagnosed: `ab2653d` and `6a752f5` still searched the pre-wrapper lock call; `aa53ff6` then exposed a checker looking for the cached-generation assignment in the source file rather than the policy header. Those contracts were corrected, and the full WAN callback workflow passed on `3eaab47`. The C fencing regression itself passed in the earlier runs as well.
- XY-C1 firmware runs `51613602336` (source SHA `ab2653d`) and `51613863713` (source SHA `6a752f5`) were last observed inside `Build XY-C1`. No current-slice TRX/artifact/L3 result is claimed until the newer `6a752f5` run finishes and its output is verified. NVRAM boundary runs on those two source SHAs were cancelled during concurrent pushes.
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
- Current `main`: `3eaab47d57d227e88da467e347abc1f19c50fc61`.
- Latest production source/policy SHA: `6a752f5097ce47520c488108ab5e421d1bad27a1`; later commits `eb4fd4a`, `57d9550`, and `3eaab47` respectively strengthen the regression, source contract, and workflow contract without changing firmware production behavior.
- Exact current-main focused CI: WAN DHCP callback `51614562890`, HTTPD security `51614562927`, AI handoff `51614562897`, and workflow-size guard `51614562805` all PASS. WAN route status `51614089959` passed on the prior `aa53ff6` checker-sync SHA.
- XY-C1 build verification for the latest production source SHA `6a752f5` remains pending at job `159532577558`, step `Build XY-C1`. Older production SHA `ab2653d` also has an in-progress build `159531698958`; do not substitute its result for the newer source.
- NVRAM transaction boundary audits `51613602383` and `51613863633` were cancelled during concurrent branch updates. No result is claimed for those runs.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- All multi-file source/test changes were created as complete trees and atomic commits, then advanced with non-force expected-SHA ref updates. No force-push and no backup mutation.

## Active task

The DHCPv6 callback generation-fencing slice is implemented and its focused exact-head Actions are green. Do not reopen it without new evidence.

- The owner lock descriptor is now preserved across repeated start/stop retries when token invalidation cannot be confirmed. A policy-level test proves the retained FD is returned unchanged; the same regression uses a forked process to prove external waiters remain blocked.
- The exact focused WAN workflow on `3eaab47` passed all steps, including the C fencing regression and the production source-order contract. The earlier checker failures on `ab2653d`, `6a752f5`, and `aa53ff6` were static-contract mismatches and have been fixed by the later checker/workflow commits.
- Outstanding L3 gate: poll XY-C1 run `51613863713` for production source SHA `6a752f5097ce47520c488108ab5e421d1bad27a1`. It was running `Build XY-C1` at the last observation. Verify the TRX and artifact before recording L3; do not claim hardware-router L4.
- While the firmware run is pending, continue a separate evidence-backed P1 review. Prefer an actionable RC/PID 1 or process-lifecycle defect with a deterministic GNU89 regression over repeated audits of completed slices.
- Previously closed process/control slices remain closed absent new evidence: PID-file identity recheck; shared `_eval()` child cancellation; Optware worker teardown; PPPD sidecar lock; DHCPv6 IA publication; WAN native-route rollback; DHCP callback fencing; Firefly PID generation; SkipDBv2 startup ACK; LPRng, vsftpd and related daemon child ownership.

## Verification boundary

For current main `3eaab47d57d227e88da467e347abc1f19c50fc61` and latest production source/policy SHA `6a752f5097ce47520c488108ab5e421d1bad27a1`:

- DHCPv6 callback fencing C regression and source contract: **PASS** on exact current-main WAN workflow `51614562890`; step 28 compiled/ran the C regression and step 29 passed the production source checker.
- Exact current-main HTTPD Authentication/Security `51614562927`, AI handoff document contract `51614562897`, and workflow file-size guard `51614562805`: **PASS**.
- WAN route operation status regression `51614089959`: **PASS** on `aa53ff63c0a845da1977ba10a4a596c35a655982`, after the checker was changed to follow the new session-lock owner wrapper.
- Exact source SHA `ab2653d`: the focused C test passed, as did AP/router, IPv6 static DNS, DHCPv6 durability, process inventory, IPv6 service-type, 6rd, IA publication, native-route rollback and HTTPD checks. WAN callback and WAN route checks failed only because their static scripts still searched for the old lock call; those were synchronized afterward. XY-C1 remained in progress; NVRAM audit was cancelled.
- Exact source SHA `6a752f5`: AP/router, static DNS, DHCPv6 durability, process inventory, IPv6 service-type, 6rd, IA publication, native-route rollback and HTTPD checks passed. WAN callback and WAN route checks again exposed the same stale source strings; subsequent commits corrected them. XY-C1 remained in progress; NVRAM audit was cancelled.
- Exact `aa53ff6`: WAN route `51614089959`, HTTPD `51614089901`, AI handoff `51614089949`, and file-size guard `51614089934` passed. WAN callback `51614089913` failed only because the checker expected a cached-generation assignment in `net_wan6.c` after it had been moved into the tested policy header; `57d9550` corrected that assertion.
- Exact current-main `3eaab47`: WAN callback, HTTPD, AI handoff and workflow-size all **PASS**. No failures or pending runs remain on that SHA.
- XY-C1 run `51613863713` for latest production source `6a752f5` remains **PENDING**, last seen in `Build XY-C1`; TRX/artifact not yet verified. Older run `51613602336` for `ab2653d` is not a substitute. NVRAM audits on those two source SHAs were cancelled.
- No physical-router boot or hardware L4 validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and frozen backup once. Confirm main contains this handoff update and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Poll exact XY-C1 run `51613863713` for production source SHA `6a752f5097ce47520c488108ab5e421d1bad27a1`. If it passes, verify the TRX and uploaded artifact before recording L3; if it fails, inspect the exact failed step/log. Do not wait on it before continuing an independent P1 source task. Do not repeat completed DHCPv6 callback fencing work absent new evidence.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
