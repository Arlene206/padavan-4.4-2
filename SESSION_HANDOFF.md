# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — wireless manual radio OFF fail-safe + DHCPv6 callback L3 verified

- Fixed a confirmed radio-control defect in `manual_toggle_radio_operation()`: it previously required a successful checked `radio_x` NVRAM read before it even sampled current power. This contradicted the existing safety contract that a disabled band must still be switch-off capable if hardware remains active. An NVRAM read error could block explicit OFF and the toggle-from-ON path.
- Production now reads checked runtime power first, resolves a toggle into ON/OFF, then applies `wireless_radio_manual_toggle_enable_gate()`. An unreadable enable flag still rejects ON with the original errno; OFF is permitted because it cannot power the radio up. Successful reads retain the normal enabled/disabled gating. Ignored OFF-read failure clears stale errno before later control work.
- Added GNU89 policy regression coverage for explicit OFF, toggle resolving OFF, negative and positive read failures on ON, normal disabled/enabled reads, and NULL output. Updated the wireless source contract to assert power-before-enable ordering and the helper/test contract.
- Atomic source/test/workflow commit: `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5` — `fix(rc): allow manual radio-off when enable flag is unreadable`.
- Exact-SHA Wireless radio state regression `51617546363` **PASS**; job `159544957342`, step 6 compiled and verified the radio-state policy suite; the run log reports `Wireless radio and interface lifecycle policies: PASS`. All 22 substantive steps passed.
- Exact SHA `3a8b945` current Actions snapshot: 10 workflows **PASS** — Wireless radio state `51617546363`, AP/router mode `51617546514`, Wireless restart marker `51617546275`, iNIC signal lifecycle `51617546307`, workflow-size guard `51617546419`, USB modem identity `51617546319`, AI handoff `51617546394`, watchdog signal lifecycle `51617546377`, Process inventory `51617546284`, and HTTPD security `51617546282`. NVRAM transaction audit `51617546304` and the broader Process lifecycle regression `51617546336` subsequently completed **PASS** as well.
- Exact-SHA XY-C1 build `51617546235` remains **PENDING** at job `159544956311`, step 55 `Build XY-C1`; the two-board DBDC cross-build `51617546326` remains **PENDING** at jobs `159544956895` (JCG-836PRO/MT7615) and `159544957294` (JCG-Q10Pro/MT7915). No current-commit L3 TRX/artifact claim until completed and verified.
- Prior DHCPv6 callback fencing production source/policy SHA `6a752f5097ce47520c488108ab5e421d1bad27a1` remains L3 verified: XY-C1 run `51613863713` PASS; TRX `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261224.trx`, 13,059,783 bytes, SHA-256 `2f14998e9ef063ebfa3fc9bd6a005a7414c0dc455a7637f8fc7e928c97f2b4ca`; U-Boot header CRC `0xccb33b77`, data CRC `0x66bfd0e6`. This does not substitute for the new source SHA build.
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
- Current `main` before this docs refresh: `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5`.
- Current production radio fix is in `3a8b945`; source file `net_wifi.c`, policy header, C regression, and wireless Actions contract were committed atomically.
- Exact focused wireless regression `51617546363` passed. Current-main initial CI wave had ten passes; NVRAM boundary audit `51617546304` and process lifecycle `51617546336` also passed after the first snapshot.
- Exact current-source XY-C1 build `51617546235` and DBDC builds `51617546326` are pending. Current-source L3 has not been claimed.
- Earlier DHCPv6 callback fencing source `6a752f5` has a separately verified XY-C1 L3 TRX; details above.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Source/test/workflow changes used complete Git trees and atomic commits, then non-force expected-SHA ref advancement. No force push and no backup mutation.

## Active task

The manual radio OFF/NVRAM failure slice is implemented and its exact focused host regression passes. Do not reopen it absent new evidence.

- Defect fixed: an unreadable `radio_x` value no longer prevents an explicit OFF or a toggle that resolves to OFF after a checked runtime-power snapshot. ON remains rejected when authorization cannot be read.
- C policy regression and source-contract workflow passed on exact source SHA `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5`.
- Do not treat the prior DHCPv6 XY-C1 result as L3 for this source. Current-source XY-C1 build `51617546235` and DBDC cross-build `51617546326` must be inspected to completion; verify any TRX and artifact before recording L3.
- Continue independent work while builds are pending. Avoid repeating completed DHCPv6 fencing, Aria2 identity, RC notification queue, or radio OFF slices absent new evidence.

## Verification boundary

For production source SHA `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5`:

- Wireless radio state `51617546363`: **PASS**; job `159544957342`; step 6 compiled and verified radio-state policy regressions, and the test program printed `Wireless radio and interface lifecycle policies: PASS`.
- AP/router mode `51617546514`, wireless restart marker `51617546275`, iNIC signal lifecycle `51617546307`, workflow-size guard `51617546419`, USB modem identity `51617546319`, AI handoff `51617546394`, watchdog signal lifecycle `51617546377`, Process inventory `51617546284`, and HTTPD security `51617546282`: **PASS**.
- NVRAM transaction boundary audit `51617546304` and broader Process lifecycle regression `51617546336`: **PASS**.
- XY-C1 `51617546235`: **PENDING**, job `159544956311`, last seen `Build XY-C1` step 55.
- DBDC `51617546326`: **PENDING**, jobs `159544956895` and `159544957294`, last seen in `Cross-build firmware`.
- No failed workflow was observed on this SHA at the last exact-head query. No current-source TRX/artifact L3 and no physical L4 result are claimed.
- DHCPv6 source `6a752f5` prior L3 TRX/artifact is verified separately, not to be conflated with current SHA.
- Backup remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Exact first action for the next GPT

Fetch live `main` and frozen backup once. Confirm main contains this handoff update and backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Poll exact-current-source XY-C1 run `51617546235` and DBDC run `51617546326`; inspect failed logs or verify TRX/artifact output if they complete. While they are pending, continue one independent source task from the roadmap rather than waiting. Do not repeat the completed radio OFF or DHCPv6 fencing slices.

## Commit and verification discipline

- For each logical task, create all blobs, one complete Git tree, and one commit whose sole parent is the observed main SHA. Update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new head and reconcile. Never force-push; keep the frozen backup read-only.
- Regression tests must be deterministic and compiled in the project's supported GNU89 mode where relevant. Report only tests and Actions actually observed.
- Keep `dev_log.md` newest-first with 20–119 dated root entries; archive the oldest 100 before adding entry 120.
- Before context exhaustion, inspect live refs and exact-head Actions, update this handoff only when its first action or material facts changed, and leave one accurate first action for the next GPT.

# Cross-session execution mandate

Continue the same repository development across GPT conversations. Complete source fixes with regression coverage and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Before context exhaustion, verify the refs, CI state and next concrete action. Do not ask the user what to do next.
