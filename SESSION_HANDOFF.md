# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — fail-closed DHCPv6 callback generation fencing + verified XY-C1 L3

- Production defect: a successful `stop_dhcp6c()` could stop the old client but, when callback-generation publication failed, still release the sibling lock while the old token remained valid. A delayed callback could then publish state for a client that no longer existed. The same fencing failure could occur in startup rollback.
- Fail-closed fix: generation publication failure now removes the active token using bounded EINTR retries. ENOENT is already invalidated. If token removal also fails, the owner retains the process lock and marks callback handling poisoned; callback entry refuses processing while poisoned. A later start/stop reuses the retained descriptor rather than opening and closing another descriptor for the same inode, because POSIX record locks are process-associated and closing any descriptor for that inode can release the process's locks.
- The retained owner-lock decision is factored into `dhcp6c_callback_session_owner_lock_with()` so the same policy used by production has a standalone regression. Tests cover publish failure, successful and failed invalidation, bounded unlink EINTR, fork-based lock contention, poison without an owner descriptor, retained-FD reuse, and generation identity.
- Atomic implementation/test chain:
  1. `9e9d4770e601a1e733541dc57d88781fc1b0318c` — fail-closed token invalidation and rollback/stop fencing tests.
  2. `2041ef044f7c644624a9375087be01940af478f4` — callback poison guard and safe lock release.
  3. `90358b7689a6e6d9193417b02e813946910edb22` — initial source-checker/workflow synchronization.
  4. `fe8b18ad74f83cf45f90e7fa093d4817a50843e6` — concurrent HTTPD firewall checker correction.
  5. `fe94c959bd13ae8d005a6b49616efffecc821dcf` — second WAN stop-order assertion updated for safe unlock.
  6. `ab2653d31a4567f46a09c01f224ac58d166c626f` — preserve and reuse retained owner descriptor/generation.
  7. `6a752f5097ce47520c488108ab5e421d1bad27a1` — testable owner-lock policy and regression.
  8. `aa53ff63c0a845da1977ba10a4a596c35a655982` — WAN/route source contracts follow owner-lock wrapper.
  9. `eb4fd4ab3462c694bad78015e0769fb441a66b44` — prove exact retained-FD reuse under lock contention.
  10. `57d95507a8d6675360f92bc29d98465b74595ed0` — retained-generation checker correction.
  11. `3eaab47d57d227e88da467e347abc1f19c50fc61` — pin retained-owner policy/tests in WAN workflow.
- Exact-head focused checks on `3eaab47`: WAN DHCP callback regression `51614562890` **PASS** (all 32 steps; step 28 compiled/ran the C fencing regression; step 29 ran the production source contract); HTTPD `51614562927`, AI handoff `51614562897`, and file-size guard `51614562805` also **PASS**. WAN route operation status `51614089959` **PASS** on checker-sync SHA `aa53ff6`.
- Exact current documentation main `70972e40ee06539a65e404baae8a69d4d7417d41`: all eight triggered Actions **PASS** — MiniUPnP select descriptor bounds `51615178696`, NFQUEUE SSDP framing `51615178415`, SSDP M-SEARCH header bounds `51615178610`, AI handoff docs `51615178561`, network/lease text input safety `51615178692`, options parser whitespace/pointer safety `51615178537`, UDP datagram receive framing `51615178522`, and 802.1x event-loop/descriptor/RADIUS safety `51615178647`.
- XY-C1 exact-source build run `51613863713` for production source/policy `6a752f5097ce47520c488108ab5e421d1bad27a1`: **PASS**; job `159532577558` completed success, including Build XY-C1, TRX output verification and artifact upload. Artifact `17779194819` (`XY-C1-firmware`) ZIP SHA-256: `5545d75d2af50cb180526fed14ca432c19b035dd491ec5ff218e5c3f8cdd2672`. TRX `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261224.trx`: 13,059,783 bytes; SHA-256 `2f14998e9ef063ebfa3fc9bd6a005a7414c0dc455a7637f8fc7e928c97f2b4ca`; legacy uImage magic and payload length valid; header CRC expected/computed `0xccb33b77`; data CRC expected/computed `0x66bfd0e6`; payload length 13,059,719 bytes. L3 cross-build/package/artifact gate is **PASS**.
- Earlier checker-only failures on `ab2653d`, `6a752f5`, and `aa53ff6` were diagnosed and corrected by later source-contract commits; no C fencing regression failure remains. NVRAM boundary runs `51613602383` and `51613863633` were cancelled during concurrent pushes; no result claimed.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only. No physical-router boot or hardware L4 claim.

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
- Current `main` before this handoff refresh: `70972e40ee06539a65e404baae8a69d4d7417d41`; this commit updated handoff/dev log only.
- Latest production source/policy SHA: `6a752f5097ce47520c488108ab5e421d1bad27a1`.
- Exact current-main `70972e4` Actions: all eight triggered workflows PASS (run IDs are recorded in the latest checkpoint above).
- Exact-source XY-C1 run `51613863713` for production SHA `6a752f5`: **PASS**, including build, TRX verification and artifact upload. Verified L3 output details are recorded above.
- NVRAM transaction boundary audits `51613602383` and `51613863633` were cancelled during concurrent pushes; no result claimed for those audits.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- All multi-file source/test changes were created as complete trees and atomic commits, then advanced with non-force expected-SHA ref updates. No force-push and no backup mutation.

## Active task

The DHCPv6 callback generation-fencing slice is implemented, its exact focused Actions pass, and its production source has a verified XY-C1 L3 artifact. Do not reopen it without new evidence.

- Production source/policy SHA: `6a752f5097ce47520c488108ab5e421d1bad27a1`; source/test/workflow contract chain is listed in the latest checkpoint.
- The build job produced a verified XY-C1 TRX with matching U-Boot header and data CRCs. This establishes L3 cross-build/package/artifact only; no physical-router L4 boot or runtime test is claimed.
- Continue the next independent evidence-backed review. The prior PID1 RC notification queue scan did not prove a defect. Wireless radio/restart review is in progress; inspect real callers and behavior before changing semantics. One candidate to substantiate is whether a manual radio-OFF request should still be applied when the checked `radio_x` NVRAM read fails; current code aborts before querying power, but this may be intentional. Do not change it without caller/API evidence and a regression.
- Previously closed process/control slices remain closed absent new evidence: PID-file identity recheck; shared `_eval()` child cancellation; Optware worker teardown; PPPD sidecar lock; DHCPv6 IA publication; WAN native-route rollback; DHCP callback fencing; Firefly PID generation; SkipDBv2 startup ACK; LPRng, vsftpd and related daemon child ownership.

## Verification boundary

For current documentation main `70972e40ee06539a65e404baae8a69d4d7417d41`, production source/policy SHA `6a752f5097ce47520c488108ab5e421d1bad27a1`:

- DHCPv6 callback fencing C regression and production source contract: **PASS** on exact main ancestor `3eaab47`, WAN workflow `51614562890`; step 28 compiled/ran the C test and step 29 passed the source checker.
- HTTPD security `51614562927`, AI handoff `51614562897`, workflow-size guard `51614562805`, and WAN route status `51614089959` (on `aa53ff6` checker-sync SHA): **PASS**.
- Exact docs main `70972e4`: all eight triggered Actions PASS — `51615178696`, `51615178415`, `51615178610`, `51615178561`, `51615178692`, `51615178537`, `51615178522`, `51615178647`.
- XY-C1 run `51613863713` on exact production source SHA `6a752f5`: **PASS**. Job `159532577558` completed success. Artifact `17779194819` verified; TRX 13,059,783 bytes; SHA-256 `2f14998e9ef063ebfa3fc9bd6a005a7414c0dc455a7637f8fc7e928c97f2b4ca`; header CRC `0xccb33b77` and data CRC `0x66bfd0e6` both independently match. Artifact ZIP SHA-256 `5545d75d2af50cb180526fed14ca432c19b035dd491ec5ff218e5c3f8cdd2672`.
- Earlier exact-SHA checker failures were static-contract mismatches fixed by later commits. No C fencing test failure remains.
- NVRAM transaction audits `51613602383` and `51613863633` were cancelled; no result claimed. No physical-router boot or hardware L4 validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and frozen backup once. Confirm main contains this handoff refresh and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Then continue the wireless manual-radio transition review: inspect all real callers of `manual_toggle_radio_rt/wl()` and the old UI/API contract to determine whether checked NVRAM failure should block an explicit OFF request. If there is no proof of a defect, close that review without a code change and move to the next independent source slice. Do not repeat the completed DHCPv6 callback fencing work or the already-passed L3 build.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
