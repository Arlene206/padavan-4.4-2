## 2026-11-29 10:10:00 CST (UTC+8) — Repair PPPoE rollback integration checker

- Parent SHA: `d0c76a0ee43526eea15d30021b109e054720ad77`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Exact-head Process lifecycle run #46211092408 failed only in `check_process_lifecycle_integration.py`: the checker expected the old one-argument PPPoE readiness function and obsolete `return wait_status;` branch. The new rollback policy binary and its source contract passed; all earlier scanner and lifecycle steps passed.
- Updated the checker to use the existing C-aware function extractor, match the new `(launch_status, launch_errno)` signature and assert the rollback callback/identity-safe stop path. Production source was not changed.
- Exact-parent Process inventory #46211092452, AI handoff #46211092456 and DNSMasq lifecycle #46211092407 passed. XY-C1 #46211092445 passed PPPoE-MWAN changed-input checks and remained in Build; TRX/artifact had not started.
- Exact-head rerun required. No local firmware or device claim.
- Result: THIS COMMIT.

---

## 2026-11-29 09:50:00 CST (UTC+8) — Roll back failed PPPoE relay launches safely

- Parent SHA: `c325c2eb310e529f812f35d9a4d63ec3cb4c40ad`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent Process inventory/lifecycle #46210700287 and AI handoff #46210700452 passed. The older XY-C1 run was still in progress; its result does not apply to this source change.
- `pppoe_relay_confirm_started()` previously skipped process discovery entirely when the launcher returned failure, and readiness scan/sleep failures could leave a detached relay alive. Added tri-state failed-start rollback: scan first; invoke identity-validating `kill_services()` only if RUNNING is positively observed; rescan and require ABSENT. UNKNOWN and residual RUNNING remain explicit cleanup failures; primary startup failure is preserved.
- Added injected GNU89 rollback state tests under ASan/UBSan and a production `net.c` source contract. The production file was already covered by both Process and XY-C1 path filters.
- No local target firmware build. Exact-head Process and XY-C1 Actions are the validation gates.
- Result: THIS COMMIT.

---

## 2026-11-29 09:34:00 CST (UTC+8) — Fix BusyBox procps source-checker NameError

- Parent SHA: `5d9d415dac0004d8d65ffe647703915e3640e400`. Process lifecycle run #46210508463 failed only at "Verify BusyBox procfs readers use bounded interrupted-open retries": the step referenced `function_body`, which was defined later in another Python step and thus not in this interpreter. The preceding BusyBox source/policy test passed.
- Defined the balanced-brace `function_body()` helper inside the failing step before both `procps_scan()` and `find_pid_by_name()` extraction. Kept all EINTR, directory EOF/error, cleanup and regression assertions unchanged.
- Workflow-only fix, exact-head validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:25:00 CST (UTC+8) — Retry interrupted BusyBox procfs directory reads

- Parent SHA: `91e45d261131fd527ae48393c8fc29acd37253b1`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent BusyBox procps open/read regression #46210353541 passed; Process lifecycle #46210353581 had its open/read policy test step pass. The parent Process inventory, documentation, NVRAM, storage and XY-C1 workflows were still in progress at last status check.
- BusyBox procps used raw `readdir()` for /proc and optional task directories. A signal-interrupted readdir could be mistaken for EOF, truncating the PID inventory. Added an eight-interruption retry wrapper, preserves terminal errno across scanner cleanup, and changed `find_pid_by_name()` to free/decline partial PID results when enumeration ends with an error. Added host ASan/UBSan fault-injection cases and exact workflow contracts/path filters.
- No local target build. Exact-head Process and XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:15:00 CST (UTC+8) — Retry interrupted BusyBox procfs opens

- Parent SHA: `18700320f2666fbc8e5c2b7699d0d272efc50a3a`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The preceding shared scanner open-retry commit had exact-head Process Actions running; predecessor firmware result was not yet available.
- BusyBox 1.24's separate procps scanner still used raw `open()` for each `/proc/PID/stat` even though its read helper already retries EINTR. This could transiently skip a live process in PID enumeration. Added bounded open retry to `procps_io_policy.h`, wired `procps.c`, and added ASan/UBSan injected retry, budget, errno and argument tests with push/PR path and integration assertions.
- No local target build. Exact-head process/XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:05:00 CST (UTC+8) — Retry interrupted procfs file opens

- Parent SHA: `030443d34c3de37cc07a897f6f86ed83eb3e67aa`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head Process, AI handoff, NVRAM and USB storage Actions passed. XY-C1 firmware validation remained in progress with the build step running; no TRX/artifact conclusion was available.
- `proc_default_read_file()` returned immediately when `open(path, O_RDONLY)` was interrupted by a signal, despite the process scanner otherwise using bounded EINTR retries. Added an eight-interruption open wrapper; successful retry, exhausted retry budget, non-EINTR errno preservation and invalid callback are covered by the GNU89 ASan/UBSan test binary.
- Full local compile was not run; the exact-head Process workflow is the build/test gate. Target firmware and hardware status are not yet known.
- Result: THIS COMMIT.

---

## 2026-11-29 08:50:00 CST (UTC+8) — Propagate procfs directory-close failures

- Parent SHA: `8b720dd5ee49e5c92f6bf3cd002838415d23feef`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head USB storage, USB modem identity, Process inventory and AI handoff Actions passed; XY-C1 firmware validation and NVRAM transaction audit were still running.
- The shared process inventory ignored `closedir()` failure because the injected directory-close operation returned void. Converted the callback to status-bearing; a failed close now returns UNKNOWN and discards the complete-snapshot result rather than silently publishing RUNNING/ABSENT. Added injected EIO and successful-close assertions and an exact-source workflow contract.
- Local compiler execution was not available in this tool session; the Process workflow compiles the production scanner plus fault-injection test as GNU89 with ASan/UBSan. Exact-head Actions pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:43:00 CST (UTC+8) — Fail closed on incomplete USB topology reads

- Parent SHA: `0f16ce624a885bc7a66577a1810cd966f90e2e23`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head checks: IAPP #46208560761 PASS, AI handoff #46208560804 PASS, Process inventory #46208560756 PASS, NVRAM transaction audit #46208560736 PASS. Older XY-C1 firmware #46208422743 was IN_PROGRESS for source SHA `5acc453...`, not this upcoming commit.
- Fixed `get_usb_info()` so read error, full-buffer unterminated record, malloc failure, or fclose failure discards and frees the entire partial list; the API now returns NULL with a failure errno instead of publishing an incomplete topology.
- Added `usb_inventory_snapshot_is_complete()` and a GNU89 regression that accepts only all-zero status and rejects each individual failure/negative status. The standalone test compiled and passed locally under ASan/UBSan with leak detection. Wired it into `storage-hotplug-stability.yml` and added source integration assertions. Full libdisk/XY-C1 build not run locally.
- Exact-head CI for the resulting commit pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:37:00 CST (UTC+8) — Add cyclic FT hash-chain boundedness test

- Parent SHA: `5acc4530ecb025d4cd318a1d7075ad17a6e503d4`. Parent results: IAPP #46208422805 PASS (both host/source-contract and XY-C1 optional target compile), AI docs #46208422767 PASS, Process inventory #46208422747 PASS; XY-C1 firmware #46208422743, NVRAM #46208422741 and Process fail-closed #46208422762 were running at last poll.
- Added a cycle fixture for the actual `ft_client_hash_policy.h` helpers. A two-node cycle must cause append and missing-node unlink to return false after the capacity bound and leave the cyclic links untouched. The checker requires this regression, and the already-wired IAPP GNU89 ASan/UBSan run executes it.
- Test/checker/docs-only; no production source change. Exact-head CI pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:36:00 CST (UTC+8) — Fail closed when the IAPP FT client cache cannot record a station

- Parent SHA: `dfd9ae2477c432df16ff88047b7d0b3f936fb429`. Exact QMI checks on `dfd9ae2...`: USB #46207711529 PASS, AI handoff #46207711526 PASS. IAPP source-identical baseline `a3d886a...`: IAPP lifecycle #46169864077 PASS (host regression/source contract and optional XY-C1 MIPS compile); XY-C1 firmware #46169863881 PASS.
- Corrected both `FT_KDP_SIG_FT_ASSOCIATION` and `FT_KDP_SIG_FT_REASSOCIATION`: a NULL `mt_iapp_ft_client_insert()` result now aborts before ADD/MOVE transmission or L2 update. This prevents peer-visible roaming state from being published without local station-to-radio identity.
- Added `tests/ft_client_hash_policy.c` and wired its GNU89 ASan/UBSan execution into the IAPP lifecycle suite. The Python source contract requires both null checks to precede all notification side effects. Local execution is NOT RUN; exact-head Actions are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:35:00 CST (UTC+8) — Fix QMI checker extraction scope

- Parent SHA: `f21ac401d0f48ab22eaaefd0e36636e2269dcf12`. Exact-head USB run `#46207571317` failed in the final source-contract step with `NameError: name 'qmi_control_function' is not defined`; AI handoff run `#46207571331` passed. The GNU89 modem identity/metadata test binary, including all newly added QMI filesystem tests, had passed earlier in the same failed job.
- Root cause: `qmi_control_function` was extracted in a separate workflow step, so it was not in the failing step's Python namespace. This fix extracts the dispatcher body and calculates its local start offset in the correct step before asserting marker-absence and owner-removal ordering.
- Workflow-only change; no product or test source changed. Exact-head rerun required.
- Result: THIS COMMIT.

---

## 2026-11-29 08:34:00 CST (UTC+8) — Fix QMI owner-reservation checker NameError

- Parent SHA: `31631a7f8120d8afd61da94d43c44f85b8ce6b52`. USB modem Actions `#46207458057` failed at the final Python source-contract assertion with `NameError: name 'qmi_control' is not defined`. All preceding compile/run steps, including the GNU89 modem identity/metadata regression binary containing the new QMI filesystem cases, passed. Parent exact-head run statuses: AI handoff documentation contract#46207458047=success; Process lifecycle inventory - 31631a7f8120d8afd61da94d43c44f85b8ce6b52#46207458039=success; USB modem WDM/NDIS physical identity stability#46207458057=failure; XY-C1 Firmware Validation#46207458133=in_progress; NVRAM transaction boundary audit#46207458194=in_progress; HTTPD Authentication and Security Regression#46207458046=success.
- Corrected the source checker to use its existing `qmi_control_function` extraction variable in both owner-reservation assertions. This is a workflow-only defect; production and C test sources are unchanged.
- New exact-head USB / AI / XY-C1 Actions required for verification.
- Result: THIS COMMIT.

---

## 2026-11-29 08:33:00 CST (UTC+8) — Test ambiguous QMI start rollback identity retention

- Parent SHA: `f955244fbba32ba8ef076048cd118ccae4c8d6f7`. Exact-head Actions before this slice: XY-C1 Firmware Validation#46207361169=in_progress; NVRAM transaction boundary audit#46207361139=in_progress; AI handoff documentation contract#46207361187=success; USB modem WDM/NDIS physical identity stability#46207361164=success; Process lifecycle inventory - f955244fbba32ba8ef076048cd118ccae4c8d6f7#46207361123=success; HTTPD Authentication and Security Regression#46207361142=success.
- Added a filesystem-backed pending-PDH test using the production atomic pending-marker publisher and secure status reader. It proves a failed ambiguous start requires a stop using the same persisted WDS CID; a failed rollback preserves the pending marker and physical owner for retry.
- Extended the USB workflow source contract to enforce pending publication before `uqmi --start-network`, ambiguity detection before rollback, and owner retirement only after positive absence of both recovery markers.
- No product source changed. Local test is NOT RUN; exact-head GitHub Actions are the verification gate. No hardware L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:32:00 CST (UTC+8) — Test interleaved WDM ADD/REMOVE owner arbitration

- Parent SHA: `1a2439af8ebe6d5a76dfccd7cae0924e492407df`. Exact-head run statuses at the time of this slice: NVRAM transaction boundary audit#46207183471=in_progress; USB modem WDM/NDIS physical identity stability#46207183499=success; AI handoff documentation contract#46207183505=success; Process lifecycle inventory - 1a2439af8ebe6d5a76dfccd7cae0924e492407df#46207183485=success; HTTPD Authentication and Security Regression#46207183487=success; XY-C1 Firmware Validation#46207183474=success.
- Added a real-filesystem two-device QMI interleaving regression to `tests/modem_node_file.c`: same-owner ADD/REMOVE with active PDH does not erase the CID, foreign ADD/REMOVE cannot clear the first device's state, and exact-owner REMOVE can clean the CID only after PDH absence and then retire the owner after positive two-marker absence.
- Extended the USB workflow's source contract to verify this test is registered and that the production WDM path re-reads both recovery markers before owner removal. No production code changes. Local test execution is NOT RUN; Actions are the verification gate.
- Result: THIS COMMIT.

---

## 2026-11-29 08:31:00 CST (UTC+8) — Add QMI stop teardown retry-state regression

- Parent SHA: `0484a170307ced6e1ba7dbc775d44525fe0217a0`. Parent exact-head checks: AI handoff documentation contract#46206768767=success; Process lifecycle inventory - 0484a170307ced6e1ba7dbc775d44525fe0217a0#46206767958=success; USB modem WDM/NDIS physical identity stability#46206768037=success; HTTPD Authentication and Security Regression#46206768002=success; XY-C1 Firmware Validation#46206768172=success; NVRAM transaction boundary audit#46206768115=success.
- Added a filesystem-backed GNU89 regression in `tests/modem_node_file.c` using the production QMI status-file reader and owner-file helper. It proves stop/PDH/CID cleanup failures preserve the persisted CID and physical owner for retry, that a surviving marker prevents owner retirement, and that complete marker absence permits cleanup.
- Extended `.github/workflows/usb-modem-identity-stability.yml` to execute the regression and assert the production teardown ordering. Product source behavior is unchanged; local test execution is NOT RUN because no repository checkout is available.
- Result: THIS COMMIT.

---

## 2026-11-29 08:30:54 CST (UTC+8) — Test global QMI flock blocking across processes

- Parent SHA: `d0a9ab1ba74fd62ab877595dccc447da80115b47`. The previous commit `d0a9ab1...` adds a filesystem-level two-modem owner-preflight regression; its exact Actions must be inspected independently.
- Added a fork/pipe/poll GNU89 regression around `modem_qmi_session_lock_acquire()`: while the parent holds the actual lock, the child confirms nonblocking flock contention, emits a marker and blocks; only after parent release can it emit the acquired marker. The workflow contract verifies both child flock attempts and the registered test invocation.
- No local host test, firmware build, TRX or hardware result is claimed. Exact-head Actions for this lock test are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:28:28 CST (UTC+8) — Add executable two-device QMI owner preflight regression

- Parent SHA: `5b8b88ec4b7635b9fac0dfbbbeb9a5855898212a`. Exact USB #46206333013 PASS and AI #46206332987 PASS on this SHA after the escaped-newline contract repair.
- Extended `tests/modem_node_file.c` to exercise the real persisted QMI owner file against the WAN owner-preflight policy for two physical USB identities. Active CID/PDH state rejects the non-owner, ownerless legacy markers fail closed, unreadable/malformed owner metadata is rejected, and a new modem can claim only after both global markers are absent. The USB Python source contract checks that the executable regression is registered.
- XY-C1 #46205901306 remains IN_PROGRESS at its ancestor SHA `37ea1d4...`; no L3/TRX/artifact result is claimed. This test update has not yet run on Actions; no local test is claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:25:32 CST (UTC+8) — Fix Python newline escapes in USB QMI source contract

- Parent SHA: `76cacdab09b051b67e380be809a6334d58adf5d7`. USB #46206136901 failed source-contract step 32 with `ValueError: substring not found`; the preceding 31 regression/source-contract steps passed. The two helper-boundary strings contained doubled backslash-n sequences, making Python search for literal characters rather than the newline in the C definitions.
- Replaced the doubled escapes with single Python newline escapes in both boundary searches; no production source or test behavior changed.
- Exact `76cacda...`: USB #46206136901 FAIL at the malformed boundary lookup; AI #46206136814 PASS. XY-C1 #46205901306 on `37ea1d4...` remains IN_PROGRESS at `Build XY-C1` after all 37 preparatory steps passed; TRX and artifact stages are pending. Process inventory #46205901253 PASS on the same ancestor SHA.
- This checker repair is awaiting exact-head Actions. No L3/L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:23:02 CST (UTC+8) — Update USB WDM workflow contract for extracted QMI stop

- Parent SHA: `d364dd36951d7ea0cf36b8159384af02bc473557`. USB #46206018725 failed step 32 after 31 prior regression/source-contract steps passed. The remaining assertion sliced the stop logic out of the public `qmi_control_network()`, although it was moved to `qmi_control_network_stop_locked()`.
- Updated workflow assertions to check public lock/identity/owner/start ordering separately and keep the exact WDS CID, PDH cleanup and release-order checks bound to the locked stop helper.
- At the time of repair: AI #46206018655 PASS; parent source `37ea1d4...` Process inventory #46205901253 PASS, XY-C1 #46205901306 in actual build after 37 earlier steps passed, AI #46205901269 and Firewall #46205901268 PASS. USB #46205901285 failed at a different private-credential source checker; fixed in the parent of this task but the new SHA still needs verification.
- No L3 artifact result or physical L4 result is asserted here.
- Result: THIS COMMIT.

---

## 2026-11-29 08:21:36 CST (UTC+8) — Update QMI credential checker for lock-held stop helper

- Parent SHA: `37ea1d49a8bb70c488b23bd385cd987d06f2b6b6`. USB run #46205901285 failed at the private-credentials source checker after the parser, staging integration and sanitizer regressions passed. The failing assertion looked for PDH cleanup inside the public QMI dispatcher even though the stop body was extracted into `qmi_control_network_stop_locked()`; a second stale assertion expected recursive public-dispatcher rollback, which is no longer safe under flock.
- Updated the checker to validate global lock/identity/owner/start sequencing in the public dispatcher, and validate exact WDS CID, stop-network, PDH cleanup and release ordering in the locked stop helper. Rollback assertion now requires reuse of the already-locked stop function.
- On `37ea1d4...`: AI #46205901269 PASS, Firewall #46205901268 PASS, USB #46205901285 FAIL at the stale checker, Process #46205901253 and XY-C1 #46205901306 IN_PROGRESS. No target firmware build result yet.
- Result: THIS COMMIT.

---

## 2026-11-29 08:20:09 CST (UTC+8) — Align WAN/QMI source checker with lock-held stop helper

- Parent SHA: `4c08212e4d175157793415619ed5fd533c85da38`. USB workflow #46205754332 failed at `scripts/check_modem_wan_start_status.py:1637` after all 13 GNU89 tests and the new WDM owner/lock source contract passed; AI handoff #46205754326 passed. The checker still expected the persisted-CID stop implementation inside the public dispatcher, while it now lives in `qmi_control_network_stop_locked()`.
- Updated source checks to validate public lock/identity/owner/start ordering and non-recursive rollback against the dispatcher, and validate persisted WDS CID, PDH, stop-network and final owner cleanup in the lock-held stop function.
- Ancestor `06436d8...` HTTPD #46205642725 and NVRAM #46205642870 passed; Process #46205642794 and XY-C1 #46205642768 failed at the same stale assertion. No target build was reached. This fix's exact-head checks are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:18:15 CST (UTC+8) — Fix stale WDM source-contract count

- Parent main SHA: `06436d802b1cb783d30d7e38c2736d07147a1ceb`. USB workflow #46205642776 failed after all C unit/regression steps passed; embedded Python line 262 mapped to an inherited assertion requiring at least three direct calls to `modem_node_file_remove(MODEM_NODE_DIR, device_name)`. New WDM code intentionally centralizes all remove/failure paths at one shared label, leaving one call site.
- Corrected that contract to require the single shared cleanup call and removed a duplicate status-header assertion. Production code is unchanged and no regression assertion was relaxed.
- This follow-up commit's exact-head USB/HTTPD/XY-C1/NVRAM/Process/AI checks are pending. No target build or hardware test claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:16:43 CST (UTC+8) — Serialize QMI sessions by persisted physical USB owner

- Parent main SHA: `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03`. Predecessor exact SHA `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03` had USB modem #46205371155 PASS, Process #46205371182 PASS and AI handoff #46205371158 PASS; HTTPD #46205371146, XY-C1 #46205371152 and NVRAM #46205371178 were pending.
- Wired persisted USB portid+devnum ownership and a stable global flock into QMI start/stop and WDM add/remove. Owner metadata is written before WDS CID allocation; preflight checks the owner against CID/PDH state under lock; rollback reuses an already-locked stop implementation.
- Stop retains ownership until stop-network, PDH removal, exact WDS CID release, CID removal and final confirmation that both markers are absent. WDM ADD never clears a CID; exact-owner REMOVE may reconcile a CID only after PDH is confirmed absent. Lock opens are nonblocking/no-follow and reject unsafe inode types.
- Added GNU89 policy tests and exact USB workflow source-order contracts. This commit's exact-head CI is pending; no local test, target firmware or hardware validation claimed.
- Result: THIS COMMIT.

---

## 2026-11-28 — Test QMI lock-file object validation

- Extended the GNU89 modem metadata regression to reject a symlink lock path, a FIFO lock path and a hard-linked regular lock file. The tests verify symlink targets are not opened or changed and that non-regular/multi-link objects fail closed.
- The existing mutual-exclusion test still confirms a second descriptor cannot take the flock until the first lock is released. Exact-SHA USB workflow will compile and run the expanded regression.
- Current implementation status and previous SHA-specific validation remain in the sections below.

## 2026-11-29 08:06:32 CST (UTC+8) — Restore mandatory pre-exhaustion handoff wording

- Base main SHA: `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`. Exact-source USB modem #46204639861 PASS and HTTPD security #46204639838 PASS, confirming the corrected GNU89 and metadata source-contract regressions. AI handoff contract #46204639828 failed only because the handoff omitted its required literal phrase `Before context exhaustion`.
- Restored the mandatory wording under the existing cross-session execution section; no source code or source-test behavior changed.
- The next AI documentation-only exact-SHA run must pass. Production-source checks passed on `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`; no new target firmware build is required for this documentation-only correction.
- Result: THIS COMMIT.

---

## 2026-11-29 08:04:33 CST (UTC+8) — Repair exact-head USB identity validation contracts

- Base main SHA: `aa794c2dfc38d7374e83fef98e74861920d1f725`. Exact push run USB modem #46204447831 failed in the embedded Python contract before completion because `metadata_reader` had 20 spaces of indentation inside a 10-space block (`IndentationError`, stdin line 187). The same SHA's HTTPD security run #46204447827 passed its preceding 21 steps and failed the shared USB metadata contract at the stale assertion `devnum >= 1 && devnum <= 127`; the production validator now correctly expresses the equivalent fail-closed rejection as `devnum < 1 || devnum > 127`.
- Corrected the USB workflow indentation. Updated the HTTPD contract to verify the new exclusive 1..127 bound and retain checks for the 1..63 ASCII port-id alphabet, accepted punctuation and slash rejection. No production-source behavior or test assertion was weakened.
- Parent exact-SHA results: USB #46204447831 FAIL (Python indentation only; C identity test passed); HTTPD #46204447827 FAIL (stale source assertion after all earlier steps passed, including USB metadata C regression); AI handoff #46204447807 PASS; Process inventory #46204447834 PASS; NVRAM #46204447798 and XY-C1 #46204447835 were IN_PROGRESS at last check. This follow-up's Actions are pending; no local host test or target build is claimed.
- The QMI owner and lock helper remains unwired into production `qmi_control_network()` and `mdev_wdm_main()`. Integrate only after exact-head helper/contract checks pass.
- Result: THIS COMMIT.

---

## 2026-11-28 — Reject unsafe USB port-id values in shared identity policy

- Exact-SHA USB modem #46203889090 and HTTPD security #46203888993 both failed because the owner-file writer accepted `invalid/port`. The common USB identity predicate checked only non-empty string + devnum range, while the metadata parser independently enforced a restricted port-id alphabet.
- Tightened `modem_node_usb_identity_is_valid()` to require 1–63 ASCII alphanumeric, hyphen, dot or underscore characters. Added regression cases for slash, newline, embedded space and 64-character values; the preexisting owner-file test now verifies that a rejected overwrite leaves the last good owner unchanged.
- Moved the persistent QMI lock pathname into the protected `/tmp/modem` metadata directory and made owner-file removal idempotent when the record is already absent. Added exact workflow checks and ensured the owner header is a trigger path for both push and pull-request events.
- No production QMI owner integration yet. Exact-SHA USB/HTTPD/AI results are pending.

---

## 2026-11-28 — Add QMI owner-state policy, metadata helpers and process lock

- Added fail-closed QMI owner preflight: any non-ENOENT CID or PDH state requires a valid persisted physical portid/devnum owner. Ownerless legacy state fails with EIO; owner mismatch fails with EXDEV; unreadable owner state propagates the error.
- Added `modem_qmi_owner_file.h` for atomically reading/writing/removing the root-managed owner record and for a persistent, no-follow flock lock. The lock file is never unlinked.
- Extended GNU89 regressions to cover marker combinations, missing/invalid/mismatched owners, owner-file round-trip and lock mutual exclusion. USB workflow now compiles the updated tests and checks the helper contract.
- Parent `9033c2119f54912dfe086be1cbb73f7164979fef`: USB identity #46203570250 PASS and AI handoff #46203570275 PASS. Production QMI start/stop and WDM paths remain to be wired; this commit alone does not enforce ownership.

---

## 2026-11-28 — Repair metadata-reader checker and mandatory handoff heading

- USB modem identity #46203448122 reached the final source-contract check and failed because the assertion searched for `port_id_out[0]` in the reader instead of the parser. The reader clears `port_id[0]`; the parser clears `port_id_out[0]`. Updated the checker to verify both at their actual function scopes.
- HTTPD security #46203448130 passed on parent `afedb747d747a4af9fbc5a3b8fdf9a2a3a9a6a42`.
- AI handoff #46203448112 failed because a prior rewrite replaced the protocol's required literal `## Current repository state` with `## Current implementation`. Restored the required heading while preserving content.
- Parent XY-C1 #46203448285, NVRAM #46203448152 and Process inventory #46203448173 were still in progress; follow-up exact-SHA results pending.

---

## 2026-11-28 — Fix GNU89 unused-function failures in complete modem identity reader

- Exact-SHA USB modem run #46203358202 and HTTPD security run #46203358165 both failed while compiling `modem_node_file.h` under `-Werror`: the old internal `modem_node_file_parse_devnum()` adapter became unused after the hardened `modem_node_file_read_identity()` took over parsing.
- Removed the unused adapter and its stale embedded source-checker assertion. Kept the legacy externally used `modem_node_file_read_devnum()` API, which delegates to the shared identity reader. The checker still inspects the actual parser and reader.
- Parent AI handoff #46203358119 PASS; XY-C1 #46203358214 and Process inventory #46203358186 were still in progress. Follow-up exact-SHA validations pending.

---

## 2026-11-28 — Expose complete USB modem identity from protected metadata

- Added `modem_node_file_read_identity()` to return validated USB `portid` and `devnum` together from the existing root-managed metadata record. It keeps the hardened pinned-parent, O_NOFOLLOW, O_NONBLOCK, owner/mode/link-count and bounded-read checks.
- The parser now builds results in local variables and publishes outputs only after all required fields validate; failures clear both outputs. The old `modem_node_file_read_devnum()` remains as a compatibility wrapper.
- Expanded `tests/modem_node_file.c` for exact port identity, short caller buffers, malformed duplicate fields and zeroed outputs; updated the USB workflow's embedded source-contract checks.
- Parent `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`: Networkmap #46203154505, AI handoff #46203154548, Process inventory #46203154515 PASS; NVRAM #46203154507 and XY-C1 #46203154551 were in progress. Exact-SHA USB check pending.

---

## 2026-11-28 — Reject non-contiguous Networkmap subnet masks

- `inet_aton()` accepts dotted IPv4 masks with discontiguous one-bits (such as `255.0.255.0`). The Networkmap scanner uses the inverse mask to derive its scan range, so the accepted string could produce an invalid scan/subnet boundary.
- Added `networkmap_arp_netmask_is_contiguous()` and a check in `nmap_init()` before timeout setup or scan state is used. The GNU89 ARP policy regression covers valid /0, /16, /24, /31, /32 masks and rejects non-contiguous masks.
- Parent SHA `35f567046d162e56070b35b693bc39aa2151a139`: Networkmap workflow #46202900747, AI #46202900743 and Process inventory #46202900738 PASS; XY-C1 #46202900749 and NVRAM #46202900756 were in progress at last poll. Exact-SHA result for this follow-up is pending.

---

## 2026-11-28 — Reject non-unicast router MAC in Networkmap

- Networkmap LAN-init source/contract run #46202731092 passed on parent SHA `6ecd48605f0141f9100086b7179136c1eb456c81`; AI handoff #46202731104 and Process inventory #46202731099 also passed.
- Hardened `nmap_init()` to require the parsed local LAN MAC to pass the existing nonzero/unicast validator; a zero, multicast or broadcast NVRAM MAC can no longer become the source/destination identity for the ARP scanner. The GNU89 policy test already covers these invalid MAC classes, and the checker now asserts the initialization call site uses the predicate.
- Exact-SHA checks for this follow-up are pending. NVRAM #46202731135 and XY-C1 #46202731080 remained in progress on the parent; the older `74fa07c1...` firmware L3 result applies only to that SHA.

---

## 2026-11-28 — Fail closed on invalid Networkmap LAN initialization

- `nmap_init()` previously fell through after invalid/missing `lan_hwaddr`, `lan_ipaddr_t` or `lan_netmask_t`; the only return value was SO_RCVTIMEO setup, so a valid setsockopt masked the configuration failure and allowed the daemon to proceed with zero/stale LAN identity.
- Added an explicit triad validation policy returning EINVAL unless the hardware address, IPv4 address and netmask all parse successfully. Startup and later refreshes now propagate init failure; refresh performs the check before clearing the existing static-IP snapshot and only rebuilds the large-subnet ARP cache after a valid reset.
- Added GNU89 test cases for each missing/invalid field, and strengthened `check_networkmap_signals.py` source-order assertions. The existing Networkmap workflow already filters all touched paths, so no workflow edit was needed.
- Parent `ef1dbda593f386e386503b751485b52049e689ed` exact-SHA QMI/Process/AI/NVRAM/HTTPD/USB-storage checks were PASS. XY-C1 #46202474660 was still at Build when polled; no same-SHA L3 is claimed. Older SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` is confirmed L3 via #46201627592 (Build/TRX/artifact PASS, artifact #15285754424). Networkmap exact-SHA result is pending.

---

## 2026-11-28 — Preserve QMI WDS CID while packet-data state may exist

- `mdev_wdm_main()` previously removed `/tmp/qmi-client-id` for every WDM add and remove event. When `/tmp/qmi-handle` was valid, pending, malformed or unreadable, that discarded the only persisted WDS CID capable of stopping the corresponding session; QMI stop preflight then rejected the PDH-only state with `EIO`.
- Added a fail-closed cleanup gate: read the PDH marker with the hardened status-file reader and clear the CID only when the read returns `ENOENT`. Preserve the CID for every present or uncertain PDH state.
- Added policy regressions for absent, present, malformed and unreadable PDH status, and tightened the USB modem workflow source contract to require the read/gate ordering before CID unlink. Updated the P1 roadmap row and handoff.
- This protects exact-session stop authority but does not yet encode physical USB owner identity; stale-PDH cleanup after a different modem replaces the old device remains a separate follow-up. Exact-SHA USB modem Actions pending; no device runtime claim.

---

## 2026-11-28 — Restore required next-action heading in session handoff

- The source-validation follow-up `931cc3032b8637f0fa33077f47f13acc8f81234e` passed OpenVPN certificate private-key permissions run #46202106161 and VPN server lifecycle run #46202106110.
- AI handoff run #46202106120 failed solely because the rewritten handoff omitted the exact required heading `## Exact first action for the next GPT`; the content had been folded into the active-task section. Restored the literal section and an actionable sequence without changing product source or test code.
- The latest XY-C1 run #46201627592 still targeted `74fa07c1c98a633660a453e15d4a6b40ee233606`; Build remained in progress and TRX/artifact had not completed at last observation. No same-SHA L3 is claimed.

---

## 2026-11-28 — Repair OpenVPN crypto validation regressions

- The parent SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` exposed two CI-only contract defects after the RSA/DH hardening: the fake-OpenSSL shell regression had an unterminated DH grep and a duplicated trailing copy; the VPN lifecycle checker expected the old CCD publish signature.
- Restored explicit checks for the DH-2048 generation command, SHA-256-only signing, absence of SHA-1, generated DH material and mode-0600 private keys. Removed the duplicated test tail so the regression exits after one complete PASS marker.
- Updated the VPN ACL checker to verify the current staged CCD publication call passes the opened parent-directory fd (`&ccf_dir_fd`), preserving the durability contract instead of asserting an obsolete signature.
- Parent exact-SHA runs: key permissions #46201627639 FAIL at shell parse; VPN stability #46201627589 FAIL at the stale source assertion; AI handoff #46201627590 PASS; Process lifecycle #46201627641 PASS; XY-C1 #46201627592 still in Build with TRX/artifact pending. Follow-up exact-SHA runs are required; no production target or physical-router result is claimed.

---

## 2026-11-28 — Raise OpenVPN RSA/DH strength and remove SHA-1 downgrade

- `openvpn-cert.sh` defaulted generated RSA and DH parameters to 1024 bits and silently selected SHA-1 when OpenSSL lacked SHA-256. Existing non-empty RSA keys were chmod-protected and reused without checking their actual size, so weak legacy CA/server keys remained active after updates.
- Defaults are now RSA-2048 and DH-2048. Numeric `-b` overrides require canonical 2048..8192 values while named EC/Ed algorithms remain supported. Reused RSA keys are parsed and rejected if size verification fails or the key is below 2048 bits. SHA-256 is mandatory; no SHA-1 fallback remains.
- Existing DH material is size-checked. Weak legacy parameters are regenerated in a same-directory temporary file, verified at 2048 bits and atomically replaced only after success; the legacy `dh1024.pem` filename remains for config compatibility.
- Extended fake-OpenSSL regressions for default sizes, SHA-256-only operation, invalid numeric overrides, weak/unparseable RSA rejection, weak-DH upgrade and failed-upgrade preservation. Exact-SHA OpenVPN/VPN/AI/Process/NVRAM/XY-C1 results pending; no target crypto runtime claimed.

---

## 2026-11-28 — Make HTTPD LAN/VPN trust classification strict

- HTTPD used `atoi(ifname + 3) >= 10` to trust PPP interfaces. This accepted malformed names such as `ppp10guest` and `ppp+10` as trusted LAN/VPN interfaces, because `atoi()` accepts a numeric prefix and ignores trailing bytes. The trusted-interface allowlist now accepts only canonical decimal `pppN` names with N >= 10, plus the exact bridge and configured OpenVPN tunnel names; integer overflow and non-digit suffixes fail closed.
- The `getifaddrs()` address classifier also dereferenced `ifa_netmask` without checking it. Entries lacking a netmask are now skipped before either IPv4 or IPv6 mask access, avoiding a null dereference and preventing unclassifiable interfaces from being treated as trusted.
- Added GNU89/ASan/UBSan tests for canonical and malformed interface names and a source contract for the netmask guard and workflow filters. Exact-SHA HTTPD, AI, Process, NVRAM and XY-C1 results pending; no physical-router ACL test claimed.

---

## 2026-11-28 — Bind LAN discovery replies to the queried endpoint

- ASUS discovery used `recv()` on a wildcard-bound UDP socket, so any host able to send an IBOX-shaped payload to the scanner's client port could be reported as the queried ASUS device. NBNS checked only source IP and accepted replies from an arbitrary source port.
- ASUS and NBNS now capture the UDP peer with `recvfrom()` and require a complete IPv4 sockaddr whose source address and service port exactly match the queried endpoint before parsing the response or changing device metadata.
- Added a GNU89/ASan/UBSan policy regression for matching peers, wrong addresses, wrong ports, wrong families, malformed sockaddr lengths and NULL input. The Networkmap workflow/source contract now covers both discovery protocols and both push/PR path filters. Exact-SHA Actions pending; no physical LAN spoofing test claimed.

---

## 2026-11-28 — Correct Networkmap workflow pull-request path filters

- Exact-SHA Networkmap run #46200306980 on `00cb9c3239b3ace33c68226cbc5080e442833845` completed all five C compile/run steps successfully, including the new ASan/UBSan symlink/atomic-publication regression. The final Python source contract failed specifically because the new output-policy header and test were present in the push filter but absent from the pull-request filter.
- Added both paths to the pull-request filter. No production source or assertions were weakened. Exact-SHA Networkmap and AI reruns are pending. The 00cb9 C regression PASS and source-contract FAIL remain attributed only to that SHA.

---

## 2026-11-28 — Publish networkmap static-IP snapshots without following /tmp symlinks

- `net_clients_reset()` and `net_clients_update()` previously opened predictable root-owned `/tmp/static_ip.inf` and `/tmp/static_ip.num` paths using `fopen("w")`. A pre-created symlink could redirect those privileged writes whenever a final path was absent or replaced.
- Networkmap now writes each snapshot to an exclusive same-directory `mkstemp()` file, sets the web-reader-compatible mode to 0644, checks flush/close status, and publishes using `rename()`. The final symlink is replaced rather than followed; a failed write/rename leaves the prior snapshot untouched. The count is published only after the client table succeeds.
- Added GNU89/ASan/UBSan tests for symlink-target preservation, file mode, aborted writes, failed-rename cleanup and temp-path bounds, plus source/workflow contracts. Exact-SHA Networkmap, AI handoff, Process and XY-C1 validation pending; no router runtime test claimed.

---

## 2026-11-28 — Preserve RAETH RX DMA ownership on skb allocation failure

- The PDMA receive path, four RSS receive paths and HW-LRO receive path all staged and DMA-mapped a replacement buffer before calling `raeth_build_skb()`. When skb metadata allocation failed, the old code dropped the original ring backing page even though the descriptor was re-armed with its still-live DMA address, creating a hardware use-after-free; it also leaked the replacement buffer and its mapping.
- All six paths now unmap and free only the staged replacement on `build_skb()` failure, keep the original buffer/mapping attached to the descriptor for retry, and use the exact original mapped size for successful `dma_unmap_single()` calls rather than the received packet length.
- Extended `check_raeth_rx_ring_cleanup.py` to assert buffer ownership, staged-map cleanup, descriptor reuse and exact DMA map/unmap size pairing across all six receive implementations. Exact-SHA Switch CLI, AI handoff and XY-C1 firmware validation are pending. No local kernel compile or physical-router test is claimed.

---

## 2026-11-28 — Restore dev_log history after handoff-gate retention failure

- Base main SHA: d461fea5d5a20100853f583858b59ffa9bbeab1f. Documentation-only correction; the SmartDNS route include security fix and its shell regression are unchanged.
- Exact-SHA DNSMasq lifecycle run #46199009260 completed SUCCESS; Process inventory #46199009303 completed SUCCESS. The AI handoff run #46199009312 failed because dev_log.md retained only the newly-written 1,652-byte entry instead of the existing 73-entry history; the validator requires at least 20 complete newest entries.
- Restored the full dev_log.md from parent 5c46f3a (73 entries), then prepended both the SmartDNS symlink-clobber implementation entry and this retention-repair entry. No historical entries were edited or removed.
- Exact-SHA Process lifecycle run #46199009275 remained IN_PROGRESS during RC UPnP restart stop-result regression. XY-C1 #46199009417 remained IN_PROGRESS during dependency installation; USB storage hotplug #46199009263 was still running its BusyBox/ash regression. These jobs do not block this independent documentation repair.
- The new SmartDNS symlink regression passed within DNSMasq lifecycle run #46199009260. No local shell execution or physical-router result is claimed.

---

## 2026-11-28 — Eliminate predictable SmartDNS route include symlink writes

- Base main SHA: 5c46f3af6d08cb0f044e45a55e658244692543ec. Changed SmartDNS route generation, its shell regression, the source-contract checker, SESSION_HANDOFF.md and dev_log.md.
- Confirmed privileged-file clobber risk: Get_sdns_conf() truncated fixed /tmp/whitelist.conf and /tmp/blacklist.conf before populating them. A local user could pre-create either name as a symlink and redirect the root shell's truncation to another writable file.
- Removed both fixed-path writes and their conf-file references. The existing private mktemp SmartDNS staging config now receives whitelist-ip and blacklist-ip directives directly, preserving directive order while eliminating the attacker-predictable pathname.
- Added a regression that creates both old names as symlinks to sentinel files, invokes Get_sdns_conf(), verifies both targets and links remain unchanged and checks that both directive types are emitted inline. The source checker now rejects any reintroduction of those fixed paths.
- Existing dnsmasq-lifecycle workflow triggers already cover smartdns.sh, smartdns_config_file.sh and scripts/check_smartdns_dnsmasq_config.py; no workflow edit required. Exact-SHA Actions were pending at commit creation.
- Parent 5c46f3a AdGuard config-security #46198653246, Process inventory #46198653302 and AI handoff #46198653281 passed. Its XY-C1 #46198653205 completed host-only validation SUCCESS while Build, TRX and artifact upload were skipped; no L3 claim. Last full L3 remains 9a89a0d.
- No local shell execution or physical-router test is available in this API-only session.

---

## 2026-11-28 — Keep AdGuardHome procfs test fixture consistent with stopped state

- Base main SHA: 10b2c57af2c305fbade6dd901f3fc5e7848e60ae; result: THIS COMMIT. Changed only the AdGuardHome lifecycle regression fixture plus SESSION_HANDOFF.md and dev_log.md.
- Exact-SHA AdGuard config-security run #46198464364 on 10b2: launcher `sh -n` passed; secret-config, workdir, resolver, lock, redirect and selector subtests passed; the combined detached-startup postcondition block failed. Process inventory #46198464369 and AI handoff #46198464362 passed. XY-C1 #46198464511 was still in progress.
- Failure diagnosis: the pre-existing fake pidof returned ABSENT for `stopped` but left a fake numeric procfs directory from the immediately preceding intentionally stuck-daemon test. The new complete procfs scanner correctly sees that directory as an extant candidate; the old pidof-only logic had hidden the stale fixture inconsistency.
- Corrected the pidof test double so a declared `stopped` state removes the fake process directories before returning status 1. This makes the fake procfs inventory agree with the modeled process state; it does not weaken the production scanner. The fixture-only change needs exact-SHA reruns.
- No local test execution or physical-router behavior is claimed.

---

## 2026-11-28 — Require complete procfs inventory for AdGuardHome lifecycle state

- Base main SHA: c2358f4e8a721284fac4f0f9d07fc0070408b0c0; result: THIS COMMIT. Changed AdGuardHome launcher, shell regression, source-contract checker, SESSION_HANDOFF.md and dev_log.md.
- Confirmed lifecycle flaw: adg_process_state() trusted pidof as exhaustive and used a readable /proc/1/stat file as proof of ABSENT. If BusyBox pidof omits a live AdGuardHome PID, start can launch a duplicate and stop can remove resolver/firewall state while the existing daemon remains active.
- Added complete numeric procfs enumeration. Every visible numeric PID must have a valid single-line stat whose embedded PID matches its directory; task state and start_time are validated. Only comm=AdGuardHome candidates proceed to exact executable/config/workdir argv and start_time identity checks.
- pidof is now a validated hint/candidate cross-check, not an authoritative inventory. Failed/partial directory listing, missing/malformed numeric stat, unreadable matching executable/argv, or PID replacement between stat and identity inspection is UNKNOWN. ABSENT requires two complete scans.
- Added shell regressions for a live daemon omitted by pidof, a numeric proc directory with missing stat and partial ls output. Tests assert duplicate-start refusal and PID-scoped TERM of the procfs-discovered process.
- Parent c2358f4 AI handoff #46198089703 completed SUCCESS after the literal one atomic main commit wording was restored. Parent 6479f03 Process inventory #46197993339 and Process lifecycle #46197993453 completed SUCCESS; parent XY-C1 #46197993295 remained in progress at last observation. This source slice's exact-SHA tests are pending; no local or physical-router validation is claimed.

---

## 2026-11-28 — Restore exact atomic-commit wording required by AI handoff gate

- Base main SHA: 6479f037ec126cb7b1c70cc2bdfc25c8352ec4d0. No source change; repaired SESSION_HANDOFF.md wording and recorded the gate failure here.
- Exact AI handoff run #46197993367 failed because the handoff's execution section described creating one complete tree and one commit but did not contain the validator's required literal phrase "one atomic main commit". Updated the cross-session rule to state that phrase and retain the non-force/expected-SHA and no-partial-commit constraints.
- On SHA 6479f03, the caller-PID regression's shell syntax and shared process lifecycle test steps passed in process lifecycle run #46197993453; that broad job remained in progress at the time of this correction. The process inventory run #46197993339 and XY-C1 run #46197993295 also remained in progress. iperf3 #46197993288, DNS Forwarder #46197993282 and DDNSTO #46197993290 completed SUCCESS. The failed AI docs gate must pass on this correction's exact SHA.
- No local shell test or target firmware build was run in the API-only session. Physical-router verification is NOT VERIFIED.

---

## 2026-11-28 — Exclude the caller PID from procfs process-pattern matches

- Base main SHA: 3bd07f61726594745185a412b7a9554548088456. Updated trunk/user/shared/scripts/process_lifecycle.sh and trunk/user/shared/tests/process_lifecycle.sh, plus SESSION_HANDOFF.md and this log.
- Review found a mismatch between process discovery paths: pl_process_pattern_state() rejected its own PID in pgrep output, but when pgrep returned ABSENT the procfs fallback scanned every command line, including the calling shell. If that shell's argv happened to contain the searched pattern, the fallback could falsely report a package client as RUNNING and prevent a safe lifecycle transition.
- The fallback now validates the caller's /proc stat record as before, then excludes PID $$ from command-line matching. Added a fake-procfs regression where the caller cmdline contains /usr/bin/ipkg.sh while pgrep reports ABSENT; the expected state remains confirmed ABSENT.
- The process-lifecycle workflow already watches both changed source/test paths. Exact-SHA run is pending at commit creation. Parent 3bd07f6 Switch CLI #46197352482, AI handoff #46197352497, Process inventory #46197352487 and NVRAM audit #46197352485 passed; parent XY-C1 #46197352507 was still at Build XY-C1 (TRX/artifact pending).
- No local checkout: shell regression and firmware build are NOT RUN locally. Physical-device behavior NOT VERIFIED.

---

## 2026-11-28 — Pair QDMA TSO page mappings with descriptor lifetime

- Base main SHA: 4cce4e33d2330a4c9a048c3601a756ea6a9e1691; result: THIS COMMIT. Changed raether_qdma.c, raether.h, raeth_qdma_tx_map_rollback_policy.h, its C regression/source checker, XY-C1 input filters, SESSION_HANDOFF.md and dev_log.md.
- Confirmed DMA API lifetime gap: QDMA TSO mapped skb page fragments with dma_map_page(), but successful transmissions had no matching dma_unmap_page() during TX completion or teardown. MIPS dma_unmap_page() must be paired with dma_map_page() for platform/DMA-ops post-DMA handling and DMA-debug accounting, even where a platform-specific unmap hook is empty.
- Added per-descriptor sidecar metadata containing the exact DMA address, length and ownership flag. Successful maps are recorded before descriptor staging; metadata collision reaps any stale slot record and the current map, then aborts.
- Rollback now takes/unmaps sidecar records instead of reconstructing the DMA tuple from descriptor bitfields. Completion housekeeping takes and clears the NDP-reached descriptor record before skb cleanup/free-list reuse. TX teardown drains outstanding records after close/reset and before freeing the TXD ring or skbs, then frees the sidecar.
- Added GNU89 regression cases for tuple retention, take-once behavior, duplicate/zero-length rejection, valid zero DMA address and slot reuse; source assertions cover sidecar allocation failure plus rollback/completion/teardown unmap ordering. XY-C1 path filtering now includes raether.h.
- Exact-head Switch CLI and AI handoff runs for this source slice are pending at commit creation. XY-C1 #46196540846 on older SHA 15aaad4 was still at Build XY-C1 at its last observation; NVRAM #46196540894 on 15aaad4 passed. No local kernel/firmware build is claimed; L3/L4 remain unverified.

---

## 2026-11-28 — Correct QDMA checker parser ordering and handoff section contract

- Base main SHA: 66bfd4c039ddd9f476ae1e8e832b540e12175121; result: THIS COMMIT. Changed scripts/check_raeth_qdma_tso_map_rollback.py, SESSION_HANDOFF.md, and dev_log.md; no production source changed.
- Exact Switch CLI run #46196787568 failed after the QDMA rollback GNU89 ASan/UBSan executable and earlier RAETH source checks passed. The newly inserted parser fixture executed before function_body was defined and raised NameError. Rewrote the checker in definition-before-use order and added a C-aware scanner that masks comments and string/character literals without shifting source offsets or line endings; fixture covers braces in all three non-code forms.
- Exact AI handoff run #46196787537 failed only because the handoff heading was written as '## Active engineering task' rather than the required literal '## Active task'. Restored the exact contract heading. The earlier exact Switch CLI run #46196540844 on parent 15aaad4 failed before this parser correction on braces inside commented code.
- XY-C1 run #46196540846 on 15aaad4 was still building XY-C1 at checkpoint; Verify TRX and artifact upload were pending. NVRAM run #46196540894 on 15aaad4 completed SUCCESS. Neither result is transferable to this new SHA.
- No local checkout or local C/kernel build is available in this session. Exact-head Switch CLI and AI handoff checks must pass before treating the QDMA rollback slice as verified. L3 requires Build XY-C1, Verify TRX and artifact upload on one identical SHA; L4 physical-router testing remains NOT VERIFIED.

---

## 2026-11-28 — Make QDMA TSO source checker brace-aware

- Base main SHA: 15aaad4c7c215e2d66b4551b572ea2eccc9afb4e; result: THIS COMMIT. Changed scripts/check_raeth_qdma_tso_map_rollback.py, SESSION_HANDOFF.md, and dev_log.md; no production source changed.
- Exact Switch CLI run #46196540844 checked out the exact 15aaad4 head. The GNU89 ASan/UBSan rollback-policy executable and preceding RAETH source contracts passed, then the source checker failed while extracting ei_qdma_start_xmit(): a commented-out if (...) { was counted as a real brace, so the function parser reported an unterminated function. This is a checker false negative, not a compiler or runtime source failure.
- Updated function extraction to mask C block/line comments and string/character literals while preserving offsets/newlines, then locate braces only in code. Added a focused parser fixture with brace characters embedded in comments.
- Exact-head Switch CLI rerun and XY-C1 run #46196540846 are pending for the corrected source-contract commit; NVRAM audit #46196540894 on parent 15aaad4 was in progress at checkpoint. Previous 15aaad4 Switch run was FAIL; no L3 claim for current TSO work. Parent 9a89a0d remains L3 verified.
- Local compile/test NOT RUN because this session has no local checkout. Physical-router validation NOT VERIFIED. Next source task remains successful QDMA TSO page-map lifetime: pair successful map calls with descriptor-completion and teardown unmaps, after confirming stop/reset contract.

---

## 2026-11-28 — Fail closed on QDMA TSO fragment DMA-map errors

- Base main SHA: `9a89a0dd330593e611fe0a6086195bfd04d608bc`; result: THIS COMMIT. Changed `raether_qdma.c`, added a descriptor-ordinal rollback policy/header regression and source checker, wired Switch CLI host CI and XY-C1 production-input filtering, and refreshed handoff/log state.
- Confirmed defect: `rt2880_qdma_eth_send_tso()` logged a failed `dma_map_page()` but continued to write the invalid mapping into the descriptor and could publish an incomplete chain. Since QDMA TSO descriptors are staged until tail publication, mapping failure can be unwound before hardware sees the chain.
- On failure, the new rollback unmaps only previously successful fragment chunks, skips linear and failed descriptors, clears all reserved skb markers, restores the per-ring free-list head/count and returns `-EIO`. The xmit wrapper increments `tx_dropped` and frees the skb exactly once.
- Added a shared descriptor-ordinal policy and GNU89 regression for first-map, linear-only, partial and multi-chunk failure shapes; a source checker verifies the error branch, mapping cleanup, free-list restoration, publication ordering and xmit drop path. Switch CLI runs the host regression under ASan/UBSan; XY-C1 path filters track the new production header.
- Parent QDMA idle commit `9a89a0d` is fully validated: Switch CLI `#46195097208`, AI handoff `#46195097224`, Process inventory `#46195097227`, NVRAM audit `#46195097332`, and XY-C1 `#46195097205` all SUCCESS on the exact SHA. XY-C1 Build, TRX verification and artifact upload passed; artifact ID `15283731502`.
- No local checkout exists; no local compile is claimed. Exact-SHA validation for THIS COMMIT is pending. Physical hardware remains NOT VERIFIED.
- Successful-path QDMA mapping lifetime is a distinct follow-up: inspect target MIPS DMA ops and TX completion before changing the current no-explicit-unmap path.

---

## 2026-11-28 — Bound RAETH QDMA DMA-idle startup polling

- Base main SHA: `6ffb1ac058fdcf652d8ef606448c4df04418945a`; result: THIS COMMIT. Changed `raether_qdma.c`, added a shared QDMA idle policy/header regression and source contract checker, wired Switch CLI host CI and XY-C1 production-input filtering, and refreshed handoff/log state.
- Concrete fault: `fe_qdma_wait_dma_idle()` used `while (1)` and continued forever when `RX_DMA_BUSY` or `TX_DMA_BUSY` remained asserted. Unlike its PDMA counterpart, it had no timeout. Both `ei_init_qtx_prx()` and `ei_init_qtx_qrx()` call it during initialization and already propagate a nonzero result before RX allocation.
- The new policy caps polling at 1000 reads, checks both busy bits, and returns `-ETIMEDOUT` with the last QDMA_GLO_CFG value logged. Added a GNU89 status/timeout-boundary regression and source checker for the finite loop plus both caller error paths. Switch CLI runs the host test under ASan/UBSan; XY-C1 path filters include the production policy header and driver.
- No local checkout is available, so no local compile is claimed. Exact-SHA Switch CLI and XY-C1 actions for THIS COMMIT determine host/firmware status; no device behavior is claimed.
- AI handoff run `#46194466775` on parent `6ffb1ac` is SUCCESS. WAN DHCP regression `#46194202250` on `6b2c218` is SUCCESS. Product Build run `#46194049713` on `f5f67d2` remained IN_PROGRESS at last observation; docs-only XY run `#46194202225` on `6b2c218` skipped Build/TRX/artifact and is not L3.
- PR #1 closed/unmerged preservation inventory is complete: all implementation/test/workflow/checker paths are represented on main; stale PR documentation was not ported. Next candidate after this bounded wait: map QDMA TSO fragment `dma_map_page()` error handling and matching unmap/lifetime.

---

## 2026-11-28 — Complete handoff execution contract and correct current validation state

- Base main SHA: `a532375c46e0ccb86cc03f7a8553801062d81f01`; this is a documentation checkpoint correction.
- AI handoff run `#46194342589` on `a532375c` failed because the handoff lacked the exact required phrase `Before context exhaustion`. The handoff now contains that phrase alongside the mandatory accuracy-checkpoint and one-atomic-main-commit wording.
- WAN DHCP exact-head run `#46194202250` on `6b2c218` PASS. Process lifecycle `#46194049649` and Process inventory `#46194049706` on production SHA `f5f67d2` PASS.
- XY-C1 run `#46194049713` on production SHA `f5f67d2` was still IN_PROGRESS at Build XY-C1 at last observation. XY run `#46194202225` on `6b2c218` is not L3 evidence because Build, TRX and upload steps were SKIPPED by path filtering.
- PR #1 preservation inventory is complete. Next source task after active CI gates: inspect RAETH DMA/RX descriptor ownership for a concrete reliability defect; no code change until the unsafe path is demonstrated.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-28 — Handoff contract and LAN DHCP verification checkpoint

- Base main SHA: `6b2c218b3e72ededbc663c75970dc97b837dfcb2`; result: THIS COMMIT.
- WAN DHCP run `#46194202250` on exact SHA `6b2c218` is SUCCESS. Its GNU89 DHCP lease policy step and full LAN source checker completed successfully, validating malformed DNS/WINS/domain recovery.
- AI handoff run `#46194202206` on exact SHA `6b2c218` failed because the handoff expressed the commit rule without the exact contract phrase `one atomic main commit`. This update adds the explicit wording.
- XY-C1 run `#46194202225` on exact SHA `6b2c218` remained IN_PROGRESS at last observation. Prior `f5f67d2` XY-C1 run `#46194049713` also remained IN_PROGRESS at last observation; no Build/TRX/artifact completion is claimed.
- PR #1 closed/unmerged preservation review is complete: every non-document implementation/test/workflow/checker file is present on main; PR-only documentation snapshots are stale and were not ported.
- The next engineering task after exact-head verification is the unreviewed RAETH DMA/RX path. Do not repeat USB storage/hotplug, LAN optional-field, or PR #1 audits.

---

## 2026-11-28 — Correct LAN DHCP checker whitespace and handoff gate

- Base main SHA: `f5f67d2dc299adb1bf532880aa0f6e8d79feb2c3`; result: THIS COMMIT. Only `scripts/check_lan_dhcp_deconfig.py`, `SESSION_HANDOFF.md` and `dev_log.md` change; no production source changes.
- Exact-head WAN DHCP run `#46194049694` compiled and ran the new GNU89 DHCP regression successfully (`DHCP lease input policy regression: OK`), then failed because the source checker expected compacted arguments without spaces while `compact()` normalizes whitespace to one space. Corrected the assertion to match actual normalized text.
- Exact-head AI handoff run `#46194049555` failed because the handoff used an equivalent but non-literal checkpoint description; the checker requires `The checkpoint is mandatory; a document edit is conditional.` The exact contract sentence is now present.
- The exact-head Process run `#46194049649` and XY-C1 run `#46194049713` were still IN_PROGRESS at last check. Recheck them and the follow-up SHA; do not call any overall workflow or firmware result PASS prematurely.
- PR #1 is closed and unmerged, but its 10 non-document implementation/test/workflow files are all present on main. The two Makefiles are identical; main's other copies include the HMAC EVP_MAC helper, process-argument privacy test, CA bootstrap test and workflow/checker, with later hardening/extensions. The old PR roadmap/handoff/log snapshots are stale and should not be ported.

---

## 2026-11-28 — Preserve last-known-good LAN DHCP optional values

- Base main SHA: `5392b2c6fdeaf23d52b79579f5fbca4dbfad6db5`; result: THIS COMMIT. Changed `trunk/user/rc/src/net_lan.c`, `trunk/user/rc/src/tests/dhcp_lease_policy.c`, `scripts/check_lan_dhcp_deconfig.py`, `SESSION_HANDOFF.md`, and this log.
- Confirmed LAN DHCP callback defect: malformed non-empty DNS/WINS/domain options were sanitized to empty and published, erasing previously valid values during bound/renew despite the shared policy requiring malformed candidates to retain a valid prior value. Wired that policy into all three LAN option paths. Missing or valid-empty options still withdraw; invalid prior snapshots are never carried forward.
- Added GNU89 policy cases for malformed DNS/WINS/domain values, valid replacement, explicit withdrawal and corrupt prior values; extended the LAN production source contract to require all three selection callsites and prior-value validation.
- Local compile/test NOT RUN (API-only session with no local checkout). On exact SHA `f5f67d2`, the GNU89 DHCP lease regression compiled and printed `DHCP lease input policy regression: OK`; WAN run `#46194049694` then failed only in the new checker because its matcher ignored `compact()`'s normalized spaces. AI handoff run `#46194049555` failed because the handoff omitted the exact sentence required by the documentation contract. Both non-production false negatives are corrected in the follow-up; XY-C1 `#46194049713` and Process `#46194049649` were IN_PROGRESS at last check. L3 and physical-router L4 are not claimed.
- Existing workflow path filters cover all changed production/test/checker paths; no filter update was necessary.

---

## 2026-11-28 — Harden USB storage hotplug and automount boundaries

- SD/MMC removal now queues the global eject worker only for canonical whole-disk names; MMC boot0/boot1/RPMB/GPP and partition nodes are excluded. SD partition-base derivation is validated before tuning/mount, rejecting malformed identities such as `sda1x2` → `sda1x`.
- Replaced permissive mdev action handling with exact `add`/`remove` parsing across all six USB and two storage handlers. Unknown/case-variant/empty actions fail closed before side effects; WDM rejects before QMI client identity unlink. Added GNU89/Werror/ASan/UBSan parser regression and source-order contracts.
- Automount placeholders are limited to one direct child below trusted `/media`, reject symlinks/non-directories/nested paths and are forced to mode 0700 under umask 077. FAT/NTFS/ext checker output now uses private mktemp files and safely publishes final result names without following attacker-created /tmp symlinks. PID 1 mounts /media tmpfs with mode 0755 and enforces the mode before `mdev -s`, preventing unprivileged mountpoint precreation.
- Atomic source commits: `d527dd2`, `9a699d8`, `b8d38e5`, `41070ad`, `40f2a7f`, `c36d560`, `f9ea52b`, `817b3aa`, `beecbd8`, `9d25d83`, `3693c17`; a concurrent checker correction `1f4e567` was retained. XY-C1 trigger correction `e373a44` adds the strict action policy header to the firmware path filter.
- Exact Actions: storage hotplug `#46192825342`, Process lifecycle `#46192825367`, WebDAV `#46192825349`, HTTPD `#46192825322`, and Process inventory `#46192825353` PASS on production source SHA `3693c17b6b0826ee80a155cac20e1bc180eed17e`. On current main `e373a443bdbf2d283cd8622f2af7fe5829d4f859`, AI handoff `#46192972684` and Process `#46192972690` PASS; XY-C1 `#46192972688` was IN_PROGRESS with Build still running and TRX/artifact pending at checkpoint.
- No physical-router or modem hardware L4 test was performed. The current exact-head firmware build must not be reported successful until Build, TRX and artifact upload all pass.

---

## 2026-11-28 — Shell process identity hardening across userland

- Fixed a lossy argv parsing flaw shared by shell lifecycle helpers: `/proc/PID/cmdline` separates arguments with NUL, but converting NUL to LF and then matching lines is ambiguous if one argv element itself contains LF. That could let a decoy process spoof an exact script path or role/config argument and be signalled or counted as the managed daemon.
- Added pre-conversion embedded-LF rejection and regression/static checks for ZeroTier (`598f98c37a644cc7a6fdb85c5a39357fbd8ca70e`), Adbyby (`9070b55cea564121b651d59d5011cb40e8093734`), SmartDNS (`50f2b5c4f8e418d67e229f428501ac7c76c13064`) and Shadowsocks (`2f73e7e598c8c08f6011645dfcf44034f99a0d91`). AliDDNS received the same argv guard plus UNKNOWN handling for live unreadable cmdline and robust PID-stop revalidation; its commit family is `aeb89f8f1eb88f99e64be2ca5231d860df92dfbb`, `511b13ca7764db2615f0ac0986482cf946cc50a7`, `d3973822a7adbf48b5c59acd27fcb27f95df0637`, `fe4870012eafcfc1d11dd50c20af4d6ac4ed47ff`, `d1dbc81ac682ed67277af4eddb855e374abe540d`.
- Exact-SHA CI: AliDDNS lifecycle #46185602590 PASS; ZeroTier #46186148540 and process inventory #46186148523 PASS; Adbyby #46186789715, process inventory #46186789824, process fail-closed #46186789746, HTTPD auth #46186789802 and DNSMasq lifecycle #46186789702 PASS; SmartDNS #46186952078 and process inventory #46186952057 PASS; Shadowsocks #46187407375 and process inventory #46187407273 PASS.
- XY-C1 on current source SHA `2f73e7e598c8c08f6011645dfcf44034f99a0d91` remained IN_PROGRESS at last query (#46187407301): Build XY-C1 in progress; TRX verification and artifact upload pending. Earlier exact-source XY-C1 passed on `fe4870012eafcfc1d11dd50c20af4d6ac4ed47ff` (#46185551948) and `598f98c37a644cc7a6fdb85c5a39357fbd8ca70e` (#46186148553).
- Investigated USB modem hotplug TTY/NET removal ordering but did not prove a defect; no speculative source edit was made. Next inspect the implementation of `get_usb_modem_wan_status()` relative to metadata removal before considering an ordering change.
- No local host tests, local firmware build or physical-router validation were run; only the recorded GitHub Actions results are verified.
- Current main before this documentation checkpoint: `2f73e7e598c8c08f6011645dfcf44034f99a0d91`; backup branch remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-11-28 — DHCP rollback, udhcpc expiry, and WAN build correction

- Fixed cross-callback DHCP NVRAM rollback by snapshotting the exact failed tuple under the original transaction and rejecting recovery if any field changed before reacquiring the lock. Covered LAN DHCP, PPP WAN, WAN DHCP and IPTV/deconfig; added regression coverage for a newer lease overlapping old/candidate values.
- Fixed udhcpc failed event-script handling when script runtime crosses the active lease expiry. The client now deconfigures and returns to discovery rather than retrying with an expired address; tests cover inclusive expiry and monotonic wraparound.
- Corrected REQUESTING/ARP source-check expectations and updated the storage hotplug workflow call-site count to the actual twelve production references.
- Removed a duplicate `wan_dhcp_bound_snapshot_add()` definition in `net_wan.c` which blocked the XY-C1 C build, and added a single-definition source assertion.
- Commits: `767cf5d87860707bed5ce44388f9c189ffcd4fbc`, `3aeda2750fcf92c519b61c5b742ea0df05c7bda3`, `efbd8b93ed6101605d012ad9605ebf78c1cc82b0`, `8268d331f8b001b7750b3a653f2a626a5f9ef42d`, `7673fcd2967ef0400b258fc599440b6fa02894ce`, `b8dba3024bc8a002d24d9536abc059aeed0c6890`, `05f7252d2205daae2b778dc390dee8ffedf91053`.
- CI: WAN DHCP callback and WAN deconfig/route checks passed on `3aeda2750fcf92c519b61c5b742ea0df05c7bda3`; udhcpc script-status passed on `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`. The XY-C1 run on `8268d331f8b001b7750b3a653f2a626a5f9ef42d` failed while the duplicate helper existed; exact-SHA verification after its removal is still required. See `SESSION_HANDOFF.md` for current run IDs and the next task.

## 2026-11-28 — Close XY-C1 L3 for current source and confirm handoff contract

- XY-C1 Firmware Validation run #46169863881 completed SUCCESS on exact production/source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01. Build XY-C1, Verify TRX output and actions/upload-artifact all completed SUCCESS. This closes L3 for the current source tree; physical-router L4 remains NOT VERIFIED.
- Exact documentation-only handoff validation run #46170671298 completed SUCCESS on main SHA 12fd0c29b2a596ecdc38af0e4dfcc4db6dc4ff53. The earlier #46170447735 failure was fixed by matching the validator's exact lowercase atomic-commit phrase; the corrected rerun #46170541291 also passed on 3485a586.
- Main source changes remain those recorded above; current descendants 94eade28, 3485a586 and 12fd0c29 change only SESSION_HANDOFF.md and dev_log.md. No production source change occurred after the a3d886ab firmware build, so the L3 result remains applicable.
- The LAN DHCP leasefail/NAK stubs and BusyBox NAK transition were inspected; they are advisory/logging hooks while BusyBox owns deconfiguration/retry. No concrete defect was demonstrated in those stubs, so no speculative change was made. The end-to-end LAN bound/renew callback and lease-timer failure path remains the next focused candidate.
- Parent main SHA: 12fd0c29b2a596ecdc38af0e4dfcc4db6dc4ff53; result: THIS COMMIT.
- Exact first action: inspect the state transaction in net_lan.c::udhcpc_lan_bound against BusyBox dhcpc.c script-failure/lease-expiry retry transitions. Prove a concrete mismatch before altering behavior; then add a regression and perform the exact-SHA test/commit/Actions loop.

---

## 2026-11-28 — Fix NVRAM profile table-key allowlist and latch WAN DHCP retry intent

- Found a profile-restore allowlist bypass in trunk/user/nvram/src/nvram.c: is_sys_param() used strstr(profile_key, table_default), so a key such as evil_vts_port_x0 or vts_port_x0_evil could match a privileged table prefix. Replaced it with a bounded grammar: exact table key or exact table prefix plus one or more decimal digits. Added GNU89 unit cases for valid indexed names and adversarial substring/malformed names; added source-contract checks in scripts/check_nvram_transaction_boundary.py.
- Exact fix history: ece26900a4222fea00df67e7e22bf5446ce35f5e introduced the matcher; exact NVRAM/HTTPD checks then exposed an over-escaped C NUL literal ('\\0', a multi-character constant). Corrected that literal and its checker contract in cc4a1f0e8c89d13e449c0a461af765181f78c11b. The first correction commit accidentally omitted the base tree; immediately restored the complete repository tree in a3d886abb7a8283c54f7d4af86208e4d38de9c01 with the corrected policy/checker overlaid. Compare ece26900...a3d886ab shows only those two files modified. Root contents and trunk/user/uqmi/data/gen-code.pl mode 100755 were verified in the restored tree.
- Separate WAN defect: udhcpc_bound() and udhcpc_viptv_bound() previously mutated interface/routes before persisting retry intent. Added a preflight that latches all three retry markers before any network mutation and aborts without changing the current network state if a marker cannot be written. Added policy/unit regression coverage and the WAN callback checker/workflow. Production commit d3f2df55e178e963ce18bd7052f49c3c0cb6b441; checker/test correction 4d4f92ee5fcfbb2b221dafbdabcf300ad3a560ee; push/PR filter completion c1cf294e20e8ce1eebd63276ced4e92750998a99.
- Corrected current-source exact-head Actions on a3d886ab: NVRAM transaction #46169863993 PASS; profile durability #46169863880 PASS; HTTPD security #46169863888 PASS; USB modem/QMI/WMS #46169862694 PASS; WAN DHCP #46169862583 PASS; Process inventory #46169862509 PASS; AI handoff #46169862597 PASS. Initial NVRAM/HTTPD failures #46169563996/#46169564038 were caused by the over-escaped literal and are superseded by the corrected SHA results.
- XY-C1 run #46169863881 was still IN_PROGRESS at checkpoint: prerequisite host checks passed, Build XY-C1 was running, TRX and artifact upload pending. Do not claim L3 until all are successful on a3d886ab. Earlier WAN exact-source XY run #46168950571 passed Build/TRX/artifact; SmartDNS production source XY run #46167232588 passed. DNSMasq #46167655699 and AI handoff #46167655697 passed on 9e6c3df5.
- No local build/test was run in this GitHub-API-only session; the cited checks are GitHub Actions results. Physical router L4 remains NOT VERIFIED.
- AI handoff run #46170447735 on documentation SHA 94eade28 failed because the validator checks the exact lowercase phrase one atomic main commit; the previous sentence began with uppercase One. Corrected the canonical rule wording in 3485a586; exact-doc AI rerun #46170541291 then PASSED.
- Parent main SHA: a3d886abb7a8283c54f7d4af86208e4d38de9c01; result: THIS COMMIT.
- Exact first action: poll XY-C1 run #46169863881 on the exact a3d886ab SHA; diagnose any failure or record L3 only after Build, TRX and artifact upload PASS. Then investigate LAN DHCP leasefail/renew/NAK/deconfig only if a concrete transition defect is demonstrated; do not change the advisory leasefail behavior speculatively.

---

## 2026-11-28 — Close SmartDNS redirect-reconciliation L2 validation

- Exact DNSMasq lifecycle run #46167655699 and AI handoff run #46167655697 both completed SUCCESS on main SHA `9e6c3df539604df9ac41905486b50a9c39724370`. All shell regression steps, source-contract assertions and handoff-document checks passed after the shell-comment parser correction.
- The production SmartDNS change remains `b13ebe5df8506fee36987e928cc32a0969fb47e3`; later descendants through `9e6c3df539604df9ac41905486b50a9c39724370` only adjust checker/handoff/log. XY-C1 firmware run #46167232588 is still `IN_PROGRESS` on the exact production source SHA; L3 remains pending until Build, TRX and artifact upload complete.
- LAN DHCP leasefail/live lease transitions remain a roadmap follow-up, but this focused review found no new defect to justify changing the explicitly advisory `leasefail` callback.
- Hardware DNS traffic and physical router L4 remain NOT VERIFIED. No local build/test command was run in this API-only session.

---

## 2026-11-28 — Restrict source comment parsing to shell syntax

- Exact DNSMasq run #46167519858 on `56a081a` again passed the complete SmartDNS shell regression suite, then the Python checker failed while parsing `smartdns_config_publish_deduplicated`.
- The previous generic scanner treated the valid shell glob pattern `*/*` as the start of a C block comment (`/*`). The function-body parser is used on shell sources, so C/C++ comment skipping was unnecessary and incorrect. It now skips only unquoted shell comments beginning with `#`, while leaving glob tokens untouched.
- Exact AI handoff #46167519851 PASS on `56a081a`. Exact-head DNSMasq and AI reruns are required for this correction. Local Python/shell execution NOT RUN.
- Parent main SHA: `56a081a8869d2b0aeaa6077bd73c79deb0065992`; result: THIS COMMIT.

---

## 2026-11-28 — Fix newline scanning in SmartDNS comment-aware checker

- Exact DNSMasq run #46167387634 on `f989bde` passed every SmartDNS shell regression, including redirect reconciliation, then the Python checker failed at `smartdns_dnsmasq_ensure_stage_separator`.
- The comment-skipper added in `f989bde` searched for literal backslash+n instead of a newline because the Python source literal was over-escaped. It therefore skipped from the first shell comment to end-of-file. Both line-comment branches now search for an actual newline.
- Exact AI handoff #46167387655 PASS on `f989bde`. The corrected checker requires another exact-head DNSMasq/AI run. Local Python execution NOT RUN.
- Parent main SHA: `f989bde7bae783e11aa9f54e3155121b784da6a1`; result: THIS COMMIT.

---

## 2026-11-28 — Make SmartDNS source-contract parser comment-aware

- DNSMasq lifecycle run #46167232557 on `b13ebe5` executed every SmartDNS shell regression successfully, including the four new redirect-reconciliation cases, then failed in `check_smartdns_dnsmasq_config.py` because its generic function-body scanner treated the apostrophe in a shell comment ("Change_iptable's") as an opening quote and reported an unterminated function.
- This was a checker parsing defect, not a SmartDNS runtime/test failure. The scanner now skips C block comments, C++ line comments and shell/preprocessor-style comments before balancing quotes/braces.
- Exact AI handoff run #46167232634 PASS on `b13ebe5`. USB storage, Process inventory and XY-C1 runs were still pending at the last status check. This checker correction requires exact-head DNSMasq and AI reruns.
- Local checker execution NOT RUN in this GitHub-API-only session.
- Parent main SHA: `b13ebe5df8506fee36987e928cc32a0969fb47e3`; result: THIS COMMIT.

---

## 2026-11-28 — Reconcile saved SmartDNS redirects before restart

- A SmartDNS restart persisted the new redirect mode/port but only added mode-2 firewall rules when the previous mode was not 2. A mode-2 port change (or TCP/IPv6 listener change) therefore left the old rule set active; a mode-2 to non-redirect transition also failed to remove it. The next stop used the newly saved port and could not remove rules targeting the old port.
- Added a saved-state reconciliation step before stopping the old daemon or replacing the saved tuple. It removes all possible mode-2 rules on every mode-2 restart, and removes mode-1 rules when leaving that mode. Only successful cleanup clears the previous-mode marker so the desired mode-2 listener set is reinstalled. A failed/unknown delete leaves the old saved state and running daemon intact for retry.
- Added shell regressions for 6053→5353, mode-2→mode-1, mode-1→mode-2, and a deletion failure; the source checker verifies reconciliation occurs before daemon stop and state replacement.
- Local shell execution NOT RUN in this GitHub-API-only session. The DNSMasq lifecycle workflow must pass on the resulting exact SHA; runtime router DNS ownership / physical L4 remain NOT VERIFIED.
- Previous main SHA: `191875127d08cc8ba99e0e969efeba6e974b56ce`; result: THIS COMMIT.

---

## 2026-11-28 — Match the case-sensitive atomic handoff rule

- Exact AI handoff run #46166377809 on `fcc4a0a` failed with: `handoff is missing cross-session execution rule: one atomic main commit`. The handoff contained “One atomic…” with an uppercase O; the validator checks the required literal case-sensitively.
- Changed the rule's initial capitalization to the exact required token. Also recorded that NVRAM audit #46166255407 passed and XY-C1 workflow #46166255402 completed host-only with Build/TRX/artifact steps skipped; no L3 firmware validation is claimed.
- Exact-head AI validation is required after this correction.
- Parent main SHA: `fcc4a0ab5fcec835a30b8fa5e0bd86df0af16c66`; result: THIS COMMIT.

---

## 2026-11-28 — Restore mandatory end-of-session handoff contract

- Exact AI handoff run #46166255470 on `146f5c8` failed because the current handoff had replaced the validator-required `Mandatory handoff checkpoint` and `Cross-session execution mandate` sections with a short “Execution contract”.
- Restored the mandatory accuracy checkpoint, no-op protection, atomic complete-tree commit rule, expected-SHA non-forced update, PASS/FAIL/PENDING loop and verification honesty. No source behavior changed.
- On parent `146f5c8`, NVRAM profile #46166255440, HTTPD #46166255377 and Process inventory #46166255445 passed; AI failed solely on the handoff contract. NVRAM transaction audit #46166255407 and XY-C1 #46166255402 were pending at the last check.
- Exact-head AI validation is required for this repair.
- Parent main SHA: `146f5c8adca30ff4ac1ad37db6d5a68dfaae04a0`; result: THIS COMMIT.

---

## 2026-11-28 — Correct NVRAM profile directory-fsync regression fixture

- Exact-head NVRAM profile workflow #46166058191 and HTTPD security workflow #46166058223 both reached the new host test, then failed because the second test case retained the prior directory-fsync counter. Reset all injected fault state before the new-target case.
- Exact-head AI handoff #46166058167 independently failed because the new roadmap line pushed the document to 131251 bytes (>131072). Removed the redundant roadmap entry; the detailed change and validation remain in dev_log.md and SESSION_HANDOFF.md.
- Process inventory #46166058183 PASS. NVRAM transaction audit #46166058234 and XY-C1 #46166058296 were still in progress at checkpoint.
- Local execution NOT RUN; rerun exact-head profile, HTTPD, AI, NVRAM audit and XY-C1 checks after this correction.
- Parent main SHA: `2cf0b5d2b9414a285d7e76bfd8bd22b335c9b7e6`; result: THIS COMMIT.

---

## 2026-11-28 — Sync the NVRAM profile directory after atomic rename

- The NVRAM profile publisher fsynced and closed its private staging file, then renamed it over the target and returned success without syncing the containing directory. A completed nvram save could therefore lose the new directory entry after sudden power loss even though the file contents had been synchronized.
- Added a bounded-EINTR fsync helper and a containing-directory sync after successful rename. Parent-directory sync errors now return failure rather than claiming a durable save; the already-renamed complete file remains visible because no rollback snapshot exists.
- Extended the GNU89/Werror/ASan/UBSan host regression to assert both file and directory fsyncs, inject a directory-only EIO, and verify that the error is surfaced after atomic publication. Added a push/PR workflow for the NVRAM source subtree.
- Local execution NOT RUN in this GitHub-API-only session. Exact-head profile durability Actions pending; this is an L2 regression candidate, not a firmware or hardware verification.
- Parent main SHA: `36dd2270def0044528223a2bf9c63b5b378bc323`; result: THIS COMMIT.

---

## 2026-11-28 — Restore executable mode on QMI code generator

- Exact XY-C1 firmware runs #46164684483 (`7d67423`) and #46164829528 (`c6d166e`) both compiled uqmi core sources and then failed at `data/gen-code.pl: Permission denied`. This was not a C compile error: the complete-tree update had recreated the edited Perl generator as mode `100644`, while the Makefile invokes it directly as an executable.
- Restored `trunk/user/uqmi/data/gen-code.pl` to mode `100755` without changing its blob content. This preserves its interpreter shebang and the build's direct invocation contract.
- Exact-head USB and AI checks on `ba732e5` both passed (#46165254614 and #46165254612). The XY-C1 workflow did not trigger on that docs/workflow-only follow-up. This mode-restoration commit must receive fresh XY-C1 Build/TRX/artifact validation.
- Local full firmware build NOT RUN in this API-only session. The prior XY failure is diagnosed from the job log; no firmware artifact is claimed.
- Parent main SHA: `ba732e53204f690d799e971e32419ce70a8a3579`; result: THIS COMMIT.

---

## 2026-11-28 — Correct WMS source-contract function boundary

- Exact USB run #46165058741 reached and passed every QMI/WMS regression, including the new odd/even semi-octet test and all WMS byte-layout source assertions through production call-site validation.
- The final Python checker then raised `ValueError: substring not found` because it tried to locate a later `#define cmd_wms_` after `cmd_wms_send_message_prepare()`; that function is currently the final function in `commands-wms.c`. The checker now takes the remainder of the file rather than assuming a following macro. No production code changed.
- The exact WMS GNU89/Werror/ASan/UBSan test passed in the local isolated run; rerun the exact-head USB workflow to validate the corrected Python source contract.
- Parent main SHA: `066d7fd5839f00c327f9b456baf4faadf74428e6`; result: THIS COMMIT.

---

## 2026-11-28 — Fix odd-digit WMS semi-octet PDU length accounting

- `pdu_encode_semioctet()` wrote an odd final digit into a complete byte with the required high-nibble `0xf` filler but returned only the number of complete digit pairs. For odd-length SMSC/recipient numbers, the following TPDU field could overwrite the final digit and the SMSC length byte was short by one.
- Added a shared checked BCD encoder that validates the entire decimal string before writing, uses low-nibble-first digit order, includes the final filler byte in its returned length and rejects invalid/empty/null input without partial writes.
- The production number encoder now consumes and checks the full octet count; SMSC and destination call sites abort preparation on an unexpected encoding failure. Added exact byte/count tests for 1–5 digits and invalid-input sentinel preservation, plus workflow source-contract assertions.
- Local host execution NOT RUN for this exact test file yet; predecessor QMI arena arithmetic regression passed locally. Exact-head USB/AI/XY-C1 Actions are required. Physical SMS send/receive L4 NOT VERIFIED.
- Parent main SHA: `c6d166ea6e0d4ba1a1062fe77ae077c65938d196`; result: THIS COMMIT.

---

## 2026-11-28 — Correct generated TLV iterator declaration

- While reviewing the just-created `7d67423` generator diff before relying on its asynchronous build, found that the replacement inserted `unsigned int ofs = 0` before the TLV read but left the old declaration after it. The generated response parser would redeclare the same local in one scope and fail compilation.
- Removed the stale second declaration and extended the source checker to require exactly one offset declaration, placed before TLV parsing. No runtime behavior changed; this is a generator compile-correctness follow-up.
- The isolated GNU89/ASan/UBSan arena arithmetic regression executed locally and passed. Full workflow checks for `7d67423` were still in progress at last inspection; exact-head validation is required for this follow-up.
- Parent main SHA: `7d67423199644d5dee4bdbb82e8202ac48d8329a`; result: THIS COMMIT.

---

## 2026-11-28 — Bound QMI generated response parsing and arena allocation

- Generated response parsing copied peer-sized strings into a fixed 2048-byte arena through an unchecked `__qmi_copy_string()`; variable arrays multiplied peer-controlled element counts without checking remaining capacity. A malformed modem response could overrun the arena or abort uqmi.
- Generated parsers treated an incomplete trailing TLV header as normal end-of-stream. The shared result-status scanner also returned immediately after finding the result TLV and skipped later malformed bytes.
- Added checked byte/array reservations, non-aborting response allocators, generated allocation and malformed-TLV error paths, full-stream status validation, and parser-result guards at all 10 CLI response callbacks plus the CTL client-ID allocation callback.
- Added GNU89 ASan/UBSan boundary tests and a source checker tying the policy to the allocator, generator, parser loop and callback sites. Local host execution NOT RUN in this API-only session; exact-head USB and XY-C1 checks are required. Physical modem/router L4 NOT VERIFIED.
- Parent main SHA: `13d765deb2aa1f941a0c726dac4752981fcf2c59`; result: THIS COMMIT.

---

## 2026-11-28 — Align WMS GSM septet workflow contract and handoff validator

- On parent `8718963033aaf0d188ba64699203dd999be9e84d`, exact USB run #46163111045 passed the WMS GNU89 ASan/UBSan classification test but failed its Python source contract: a negative substring assertion also matched the valid `(*cursor >= 0x25U && *cursor <= 0x3fU)` predicate. Removed that redundant assertion and obsolete references to the superseded ASCII-only helper; retained the positive current-policy checks.
- Exact AI handoff run #46163111012 failed because a previous handoff edit dropped the mandatory `one atomic main commit` cross-session rule. Restored the full execution mandate.
- Local execution NOT RUN; this checker/handoff repair requires fresh exact-head USB and AI Actions. XY-C1 Build/TRX/artifact status remains separately pending.

---

## 2026-11-28 — Repair malformed WMS GSM-alphabet policy comment

- Exact-head USB modem run #46162928879 for `c43c21e66d8b36cb8f736ae8dba06de0ae25290e` failed while compiling the WMS address-policy test. The explanatory comment contained a broken quoted escape, prematurely ending the header comment and leaving text after the include guard.
- Replaced the malformed comment with plain-text documentation. No address-classification behavior changed; existing regression cases still cover rejected GSM characters.
- Parent main SHA: `c43c21e66d8b36cb8f736ae8dba06de0ae25290e`; result: THIS COMMIT. Exact-head USB modem regression must confirm the repair.

---

## 2026-11-28 — Reject QMI responses with inconsistent frame and TLV lengths

- `qmi_notify_read()` trusted the QMUX outer length for stream framing but passed the service-specific `tlv_len` directly to the status and generated TLV parsers without proving it fit inside that frame. A malformed modem response could therefore make TLV iteration read beyond the received packet.
- Validate the fixed QMUX header before field access, require the correct marker, select the CTL/service TLV offset only after that header is present, and require the declared TLV length to equal the bytes remaining in the advertised frame. Malformed frames are consumed and ignored before any parser runs.
- Added GNU89 ASan/UBSan policy boundaries for short headers, marker mismatch, truncated/overdeclared TLV payloads, and valid empty/nonempty CTL and service frames; added source-order integration checks to the USB modem workflow.
- Parent main SHA: `48086a2b3b70ae7453575352d652c68e2018e830`; result: THIS COMMIT. Local execution NOT RUN in this API-only session; exact-head USB modem and XY-C1 Actions required. L3/L4 NOT VERIFIED.

---

## 2026-11-28 — Exercise Samba complete-line scanning with adversarial config records

- Extracted the physical-line scanner used by `check_existed_share()` into `samba_share_config_stream_has_section()`; production and host tests now execute the same bounded scanner.
- Added GNU89 regression cases for an overlong line whose continuation contains a fake section header, scanning the next valid line after an overlong record, embedded NUL rejection, CRLF matching and a final newline-free header. The existing Samba workflow compiles/runs this policy test and now guards the shared scanner implementation.
- Parent main SHA: `13fe29e451cab7847a923e7dc65deb28bff0a326`; result: THIS COMMIT. Local C execution NOT RUN (GitHub API-only environment); exact-head Samba/AI/XY-C1 Actions required. L3/L4 NOT VERIFIED.

---

## 2026-11-28 — Harden BusyBox DHCP raw packet and server option parsing

- `udhcpc` raw IPv4/IPv6 readers previously checked peer-controlled total lengths too late: tiny IP/UDP lengths could underflow the signed receive count before `memcpy`. Added overflow-safe, exact IPv4/IPv6 and UDP length validation before subtraction/copy; zeroed raw packet and destination buffers. GNU89 ASan/UBSan tests cover the old underflow pairs, truncation, inconsistent lengths and trailing frame padding. Source commits: `4b84d069f4edb3285480f11d6e168ae6e379010d` and `fb1f82f116d4f10f563d155a9616a61c132183be`; exact udhcpc #46155870736 and DHCPv6 Reply #46155870708 PASS on `fb1f82f`.
- `udhcpd` previously used `udhcp_get_option32()`, whose NULL result conflated absent address options with malformed-present values. A malformed REQUESTED_IP could therefore masquerade as omission during DHCPRELEASE and free a live lease. Status-bearing lookups now reject parser errors and all present lengths other than four; DHCP_MESSAGE_TYPE must be present and exactly one byte. The GNU89 ASan/UBSan policy test and integration checker PASS in #46156530716 on `25f47f5655f53d1c0636328d3840571f86ca690e`. The first exact-head attempt #46156337300 passed C tests but failed a whitespace-sensitive checker; #125a216 normalized the checker and the latest run passed.
- Process inventory #46156530717 PASS on `25f47f`; NVRAM #46156530675, storage #46156530714 and XY-C1 #46156530715 were pending at last check. No L3 firmware claim until Build, TRX and artifact all pass on a production-source SHA; physical-router L4 remains unverified.

---

## 2026-11-28 — Normalize the WAN PID-identity checker call

- Exact-head WAN route workflow #46154974325 on `9fc2f1015f1f0f8933b1c02bb007711dc95e538b` passed the detached-daemon compile/run and preceding route regressions, then failed only because `check_wan_detect_wan_status.py` expected `process_pidfile_read_identity(...)` on one line while the C source wraps its arguments.
- Changed the assertion to remove whitespace from the callback body and match the complete function call and UNKNOWN/error clearing logic in normalized form. No production code changed.
- WAN ARP #46154974007 and AI handoff docs #46154974086 passed on `9fc2f10`; this checker correction requires fresh exact-head WAN route/docs reruns. XY-C1 #46154974176 was still building at the last poll; Build/TRX/artifact not yet verified.

---

## 2026-11-28 — Require PID-file identity for WAN monitor readiness

- Review of `detect_wan_main()` confirmed that the detached child calls `process_pidfile_write()` after `daemon()`. A generic procfs scan can see the new child before the PID record exists, so that scan alone is not a strict startup postcondition.
- Replaced the readiness callback with `process_pidfile_read_identity("/var/run/detect_wan.pid", "detect_wan", ...)`. It requires the published PID and recorded start-time to match a live process; ENOENT/stale identity retries as ABSENT, while malformed/unreadable state becomes UNKNOWN and fails closed.
- Strengthened `check_wan_detect_wan_status.py` to enforce the PID-file identity path. Exact-SHA WAN route/ARP and XY-C1 checks for this refinement are pending; no physical-router L4 claim.

---

## 2026-11-28 22:26 CST (UTC+8) — Restore the canonical handoff task heading

- Exact-head AI handoff run #46154469011 on main SHA `296f8a0781c10f51db08655d5683c9ad96496e93` failed because the prior documentation correction renamed the validator-required `## Active task` section to `## Completed source slice`. Restored the canonical heading and clarified that the WAN readiness source change is complete.
- Updated the WAN roadmap evidence: exact-source WAN route #46154268118 and ARP socket #46154268207 are PASS; NVRAM audit #46154268084 is PASS; XY-C1 #46154268098 remains IN_PROGRESS on source SHA `e0efa3a421051d24a21b8519983892ffdef75456`.
- Parent main SHA: `296f8a0781c10f51db08655d5683c9ad96496e93`; result: THIS COMMIT. Local `scripts/check_ai_handoff_docs.py` NOT RUN (API-only session); the exact-head AI documentation workflow is the required validation. Target Build/TRX/artifact remains pending; physical-router L4 NOT VERIFIED.

---

## 2026-11-28 — Keep the handoff roadmap below its byte limit

- Exact-SHA AI handoff check #46154268128 failed because the edited `REFACTOR_ROADMAP.md` reached 131180 UTF-8 bytes, exceeding the 131072-byte hard limit by 108. The validator reported no other defect.
- Condensed the WAN monitoring matrix row without dropping its new detached-`detect_wan` readiness status or the remaining L2/L3/L4 verification boundary. The resulting roadmap is 130807 UTF-8 bytes (265 bytes below the limit).
- Updated `SESSION_HANDOFF.md` with source commit `e0efa3a421051d24a21b8519983892ffdef75456`, exact-SHA workflow IDs/statuses and the next action. Documentation rerun after this follow-up commit pending.

---

## 2026-11-28 — Verify detached WAN gateway monitor startup

- `detect_wan_main()` daemonizes before PID-file publication. The WAN-up caller previously treated a zero `eval("detect_wan")` result as readiness, although that result can belong only to the short-lived daemonizing parent; the child may fail to publish its PID file and exit without the caller noticing.
- WAN-up now routes the launch through a bounded tri-state process-presence postcondition and requires the detached `detect_wan` child to be observed RUNNING. UNKNOWN inventory and timeout failures propagate into the WAN-up result. The sleep callback retains its remaining interval across EINTR.
- Reused the existing GNU89/ASan detached-daemon regression (delayed appearance, absent timeout, UNKNOWN, launcher failure and interrupted wait); strengthened `check_wan_detect_wan_status.py` to enforce the actual production path. Exact-head WAN/ARP/AI/XY-C1 results pending; no physical-router L4 claim. No DHCPACK or storage behavior changed.

---

## 2026-11-28 — Correct duplicate DHCPACK test-registration contract assertion

- The udhcpc host policy binary passed again on #46153023184, but the Python checker then reached a second, duplicate lease-time contract block and failed at line 407. The main() test registration is formatted as `test_lease_time_option_requires_exactly_one_uint32() != 0 ||`; normalize the source and expected token consistently.
- USB storage hotplug workflow #46152870433 passed on descendant `1d74edb` after correcting its stale retry-helper call count. This follow-up changes only the source contract/handoff; no production DHCP behavior changes.

---

## 2026-11-28 — Normalize udhcpc test-registration source assertion

- The exact-head run #46152870458 passed its GNU89/Werror/ASan/UBSan host binary but the Python source contract failed at line 275. The C test is registered in `main()`; only the expected assertion fragment was wrong because the checker had compacted whitespace out of the source and retained spaces in `!= 0`.
- Normalize both source and matcher to verify the actual `test_lease_time_option_requires_exactly_one_uint32()!=0||` condition. The storage workflow call-count fix remains under validation in #46152870433. No production code changed.

---

## 2026-11-28 — Align DHCP source-contract guards with the ACK retry path

- The first checker-only repair passed the host C regression but the exact-head Python checker still failed because it compared a whitespace-normalized policy expression with a spaced expected string. Normalize both sides before testing the absent/present option-length contract.
- The storage hotplug source contract also failed at its assertion that udhcpc contains exactly three retry-helper calls. The added malformed lease-time branch correctly makes four (subnet, lease time, ARP, callback); update the workflow's expected call graph.
- Production DHCP client behavior is unchanged in this commit. Fresh exact-head udhcpc, storage and AI documentation runs are required.

---

## 2026-11-28 — Repair stale DHCPACK lease-time checker contract

- Exact-head udhcpc workflow #46152329755 on `4652b6801ec4c04c0ccfd07c677d7dbec70b39ce` passed the GNU89/Werror/ASan/UBSan host regression and failed only because `scripts/check_udhcpc_script_status.py` still searched for the removed `udhcp_get_option32()` lease-time call. Production now correctly uses the length-reporting option parser.
- Updated the source contract to assert parse → strict status/length validation → retry on malformed presence → omission-only one-hour fallback or unaligned network-order decode. Also check the policy and test registration. No production behavior changed; fresh exact-head Actions pending.

---

## 2026-11-28 — Reject malformed DHCPACK lease-time option lengths

- Found a malformed-presence ambiguity in DHCPACK parsing: `udhcp_get_option32()` returns NULL both when option 51 is absent and when present with a non-four-byte length (including zero). The old code treated all such cases as "no lease time" and silently published a one-hour lease. That fallback remains for a truly absent option, but malformed presence must not be equivalent to absence.
- Switched the ACK path to the length-reporting option parser. Accept only status=absent/length=0 or status=present/length=4; reject malformed parser status and every other length, defer the ACK and use the existing acquisition/renewal retry policy. The four-byte value remains unaligned-safe and network-byte-order decoded; the legacy one-hour omission fallback is unchanged.
- Added GNU89 policy tests for absent, valid four-byte, malformed parser status, zero/one/three/five-byte and contradictory absent-length cases; added source-contract assertions for validation before decode/default. Local isolated GNU89/Werror/ASan/UBSan check PASS; exact-head udhcpc and XY-C1 Actions pending.

---

## 2026-11-28 — Bind Shadowsocks watchdog recovery to executable identity

- `ss-monitor` previously inferred daemon health from `ps | grep` command text. It could count unrelated commands, and its `ssr-retcp/reudp` strings are PID-file labels rather than actual `ss-redir/ssr-redir` executable names.
- Added role-specific targets combining the installed executable and config argv token; TCP, UDP, V2Ray/Xray/Trojan and local proxies sharing one executable no longer mask one another. Counts use the shared complete-procfs identity snapshot; UNKNOWN inventory or foreign same-comm executables log and skip recovery. Regression covers selector mapping, same-executable/different-config processes, text decoys and malformed metadata.
- Local shell/host execution NOT RUN because this API-only session has no checkout. The exact-head Shadowsocks lifecycle workflow must execute the shell regression, syntax checks and source contract; no firmware or hardware validation is claimed.

---

## 2026-11-28 — Throttle zero-interval unlimited udhcpc discovery retries

- Concrete busy-loop: `udhcpc_main()` accepts `-T 0` because `T+` permits zero, while `-t 0` means unlimited discovery retries. In `INIT_SELECTING`, the client sets `timeout = discover_timeout`; with both zero values the select wait becomes zero and the event loop immediately emits DHCPDISCOVER again, consuming CPU and flooding the LAN indefinitely while no offer arrives.
- Clamp the parsed discovery timeout through the existing one-second retry floor before entering the state machine. This preserves `-t 0` unlimited semantics and all positive `-T` values; only a zero/negative interval is throttled. Added GNU89 host policy coverage and a source-contract assertion that normalization occurs after getopt parsing but before `INIT_SELECTING`.
- Local isolated GNU89/Werror/ASan/UBSan regression PASS. Exact-head udhcpc workflow, AI docs and XY-C1 firmware checks pending. No hardware-router L4 claim.

---

## 2026-11-28 — Networkmap ProductID boundary fix reaches exact L1–L3 PASS

- Networkmap ASUS IBOX `ProductID[32]` fix `9fc0a65fdff1a8c315119200efb1976e6e9d181d` is verified: local GNU89/Werror/ASan/UBSan host regression PASS; networkmap source-contract/unit workflow #46149948622 PASS; NVRAM audit #46149948646 PASS; Process inventory #46149948705 PASS.
- XY-C1 workflow #46149948587 completed PASS on the same production-source SHA, including Build XY-C1, TRX verification and artifact upload. This establishes L3 for that exact firmware source tree; physical-router L4 remains unverified.
- AI handoff documentation #46150253122 PASS on documentation SHA `4e5117e18afbd51580f2b05ffa4f1fcf502c9eaf`. Two docs-only validator corrections do not alter the already validated production tree.
- Next source investigation: LAN DHCP client/AP-mode full live leasefail/renew/NAK/deconfig transitions. The `leasefail` script's exit status is intentionally advisory and is already logged centrally; do not change retry behavior without a concrete defect.

---

## 2026-11-28 — Match atomic-commit handoff mandate to exact validator token

- Exact-head AI handoff workflow #46150149400 on `307422cf470385e367e9968735ac08e6d902da6d` passed the checkpoint and archive checks up to cross-session wording, then failed because the required phrase `one atomic main commit` was capitalized in the handoff. Corrected the exact case-sensitive token; no production source changed.
- On the prior production SHA `9fc0a65fdff1a8c315119200efb1976e6e9d181d`, networkmap regression #46149948622 PASS, NVRAM boundary audit #46149948646 PASS and Process inventory #46149948705 PASS. XY-C1 #46149948587 remained in progress at Build XY-C1; TRX/artifact pending.
- Exact-head AI handoff rerun pending on this documentation correction.

---

## 2026-11-28 — Restore handoff accuracy checkpoint wording after exact-SHA validator failure

- Exact-head AI handoff documentation workflow #46149948625 failed on `9fc0a65fdff1a8c315119200efb1976e6e9d181d` because the active handoff omitted the required conditional checkpoint sentence and used a non-canonical active-task heading.
- Restored the exact end-of-session accuracy checkpoint language, `## Active task` section and cross-session execution mandate. This is a validator-driven documentation correction; production source is unchanged.
- At the parent SHA, networkmap packet-field regression/source contract #46149948622 PASS and Process inventory #46149948705 PASS; AI docs failed as above. XY-C1 #46149948587 and NVRAM audit #46149948646 were still in progress. Exact rerun pending.

---

## 2026-11-28 — Bound networkmap IBOX ProductID reads to the packet field

- The IBOX response defines `PKT_GET_INFO.ProductID` as a fixed 32-byte field. `asus_dd_query()` previously passed this peer-controlled field to `is_valid_hostname()` (which calls `strlen()`) and logged it with `%s` without proving a NUL existed inside the field. A malformed response could make those consumers absorb bytes from adjacent firmware-version/mode fields. This is a fixed-field boundary parsing defect, not a demonstrated out-of-buffer read: the receive buffer is zero-initialized.
- Added a bounded NUL-terminator predicate and require it before hostname validation/copy. The debug print now uses a precision equal to the field capacity. Added a GNU89/ASan/UBSan regression proving a NUL in the adjacent field cannot satisfy the ProductID boundary, including final-byte, empty, missing-terminator and null-input cases.
- The infosvr producer uses `snprintf()` with the destination size, preserving valid firmware-generated values. Local isolated sanitizer test PASS; exact-head networkmap and XY-C1 Actions pending. Physical-router L4 remains unverified.

---

## 2026-11-28 — Normalize multiline NVRAM value-slot checker assertions
### WAN/VIPTV DHCP release-before-stop fix

- Found a teardown asymmetry: WAN and IPTV udhcpc are launched without `-R`, but the shared stop helper previously sent only SIGTERM. A BOUND BusyBox client exits on SIGTERM without running `deconfig`; LAN shutdown already documents this behavior and requests SIGUSR2 before termination. WAN/VIPTV stop could therefore leave the DHCP-installed address, routes and lease metadata behind.
- Updated the shared WAN/VIPTV stop helper to request SIGUSR2 using the verified pidfile identity, allow 300 ms for the deconfig callback, and only then terminate gracefully. Missing/exited pidfiles are tolerated; unknown PID identity or a failed grace wait aborts teardown.
- Added GNU89 policy tests for release/wait success, ENOENT/ESRCH, unknown PID identity and wait errors. The WAN stability workflow compiles the new test and checks release → grace wait → termination order for both WAN and IPTV callers.
- Parent main SHA: `eb9b6a54b7116cd88d28fbfd18e237f7de03946e`; result: THIS COMMIT. Exact-head workflow checks pending; local compilation NOT RUN (no local checkout). Physical router behavior L4 NOT VERIFIED.

---


- Exact 93507 NVRAM run #46147635685 passed all CLI/kernel host policy binaries, including maximum assignment and sensitive value-slot replacement/release erasure, then failed the final semantic checker. The check searched for `nvram_sensitive_value_clear_tail(rt->value, rt->val_len, val_len)` as a contiguous substring although production code line-wraps the arguments.
- The checker now removes whitespace from the extracted `_nvram_realloc()` body before testing copy/wipe order. The first raw-regex literal was accidentally over-escaped; THIS COMMIT corrects it from `r"\\s+"` to the actual whitespace class `r"\s+"`.
- Parent main SHA: 13339bed554e334b2e9c0176533d6e4a97c7907e; checker follow-up `9c961e6` used an over-escaped normalizer; result of THIS COMMIT is the corrected single-backslash regex. 13339 AI handoff #46147869419 PASS; 13339 XY-C1 #46147869371 and Process inventory #46147869397 were IN_PROGRESS. 93507 XY-C1 #46147635745 remained IN_PROGRESS at Build XY-C1. Exact NVRAM rerun pending.

---

## 2026-11-28 — Trigger XY-C1 for NVRAM CLI and restore the handoff size limit

- The exact 2b/93507 handoff validator failures were the same measured issue: `REFACTOR_ROADMAP.md` contained 131271 UTF-8 bytes versus a 131072 hard limit. Condensed the NVRAM ledger row while retaining the checked kernel/userland scope, historical scan counts, and explicit external `nvram_get()`/global-atomicity limitations.
- Review of the XY-C1 push filters found a second CI gap: kernel NVRAM driver paths were included but production CLI sources under `trunk/user/nvram/**` were not. Added the subtree and a regression proving `trunk/user/nvram/src/nvram.c` is a production input.
- Parent main SHA: 93507a6a0ecdceb28259127917824b018642ced6; result: THIS COMMIT. On 93507, NVRAM #46147635685 was in progress at final caller audit, XY-C1 #46147635745 was in progress at Build, HTTPD #46147635675 PASS, and handoff #46147635700 failed only on the roadmap size limit. Exact reruns pending.

---

## 2026-11-28 — Erase stale NVRAM value-arena slots on replace and unset

- NVRAM values are appended into a shared kernel arena. `_nvram_realloc()` reused a larger old slot on shorter replacements with `strcpy()`, leaving the previous credential suffix beyond the new NUL; growth allocated a new slot but abandoned the old bytes; `_nvram_free()`/unset freed tuple metadata without wiping the arena slot. Compaction/reset/module-exit erasure happened later and did not protect the mutation interval.
- Added helpers for tail erasure after shorter in-place replacements and full `val_len + 1` slot erasure. Growth now copies into the new slot before wiping the previous slot, so allocation failure leaves the old value intact. Tuple release/unset wipes the full old slot before freeing metadata.
- Extended `nvram_compaction_policy.c` to verify exact wipe lengths, suffix removal, whole-slot release and invalid-range guards; added semantic source assertions to `check_nvram_transaction_boundary.py`. Existing workflow already compiles/runs this host test under GNU89/Werror/ASan/UBSan.
- Parent main: `2b1f66627886472ecd16a3e223505fe10e5a8d4c`. 0827 exact NVRAM CLI secure-free audit #46147228376 PASS; parent CLI assignment change on 2b1f has new exact-head NVRAM #46147499779 in progress. Local host tests NOT RUN in this API-only session; exact-head NVRAM and XY-C1 validation pending.

---
## 2026-11-28 — Allow the complete NVRAM CLI assignment ABI limit

- Found a functional mismatch: the shared parser accepts `NVRAM_MAX_PARAM_LEN - 1` (63) key bytes and `NVRAM_MAX_VALUE_LEN - 1` (4095) value bytes, but `set` and `settmp` each used `char buf[1024]`. Thus valid larger passwords/values were rejected before reaching the kernel.
- Replaced the two small branch-local arrays with one 4160-byte `NVRAM_MAX_PARAM_LEN + NVRAM_MAX_VALUE_LEN` workspace. Both branches wipe the full workspace after each parse/apply attempt, including invalid assignments. Added a max-boundary host regression and exact source guard for the single declaration, both parser callsites and both wipes.
- Parent main SHA: 2bbb25778ea99a2734e7916b4acc989ad38dc74a; result: THIS COMMIT. Local tests NOT RUN (no local checkout); exact-head NVRAM and XY-C1 verification pending.

---

## 2026-11-28 — Correct the NVRAM secure-free checker and source formatting

- Exact cd6 NVRAM run #46146966803 passed the new CLI sensitive-buffer erasure GNU89 regression and every existing NVRAM host test, then failed the added source guard. Its helper marker encoded a literal `\\n`, and the regex `r"\\s*"` sought a literal backslash, so the checker falsely reported missing wipes.
- Changed the helper check to a newline-independent signature fragment, corrected the whitespace regex to `r"\s*"`, and restored the expected indentation on every secure-clear/free pair. The source wipe coverage and buffer lengths are unchanged.
- Parent main SHA: 3652a142a82fd540a35bd871dd78b7e27d72208c; result: THIS COMMIT. Local build remains NOT RUN; exact-head NVRAM and XY-C1 Actions required.

---

## 2026-11-28 — Erase NVRAM CLI profile secrets before heap release

- Found credential-bearing buffers in `nvram_save()`, `nvram_restore()` and `nvram_show()` that were freed without explicit erasure. The restore profile is decoded in place and permanent/temporary snapshots contain the existing NVRAM credential set; the show/save getall buffers also carry NVRAM values.
- Added `nvram_cli_secure_clear()` using volatile byte stores. Every free path for the save buffer, all six restore profile exits, both restore snapshots, and both show-buffer exits now wipes the complete allocated span immediately before `free()`.
- Extended the GNU89 CLI policy regression to verify full-region zeroing and NULL/empty handling, and extended the NVRAM tree checker to pair every free in those three functions with the correct full-span wipe. The existing NVRAM Actions workflow already compiles and executes this host test.
- Parent main SHA: a606c54b09cda3fb70560e44571281ddd49c7f92; result: THIS COMMIT. Local host execution NOT RUN (no local checkout); exact-head NVRAM Actions and XY-C1 Build/TRX/artifact are pending. No L3/L4 claim is made.

---

## 2026-11-28 — Finish compacting Samba V2 recovery-order source assertions

- Exact-head a54 Samba #46146444805 progressed past the V2 tracking-flag matcher fixed in the previous follow-up, then failed because two V2 rollback order snippets still contained whitespace (`passdb_path, passdb_snapshot` and `group_path, group_snapshot`) despite the source body being normalized by `compact()`. Removed that whitespace; the checks still enforce reverse restore order config → passdb → group → passwd.
- Exact a54 AI handoff #46146444809 PASS. Production-source SHA `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a` XY-C1 #46145600745 SUCCESS (Build, TRX and artifact upload). This commit changes only the Samba checker and handoff/log.

---
## 2026-11-28 — Normalize remaining compact-body assertions in Samba V2 checker

- Exact-head a2 Samba job #46146271742 passed its C transaction regression, service failure-gate and account snapshot parity checks, plus the first two durability-checker sections; it then failed because the checker compared a whitespace-bearing expectation against a function body that had already been compacted.
- Normalized the V1/V2 tracking-flag assertions, V2 restore argument-order snippets and legacy recovery-call signature to the same no-whitespace representation used by compact(). This preserves the underlying state/ordering checks rather than suppressing them.
- Parent main SHA: a2f9fcb43a27ecec971ceea2b61f6ec8e8b0fb02; result: THIS COMMIT. Local execution remains NOT RUN because there is no local checkout. On the parent SHA, handoff validation #46146271744 PASS and HTTPD #46146271738 PASS. Fresh exact-head Samba/HTTPD/AI Actions are required.

---
## 2026-11-28 — Correct the final V2 Samba and HTTPD contract assertions

- Exact-head `b7f6cc478d495488a4ad3d9398ef5f5ac2e5fc57` Samba run #46145970956 passed the transaction C regression, account snapshot guard and earlier durability checks, then exposed a checker mistake: PASSWD/GROUP are fields inside one snprintf format string, so the correct contract is to require the field tokens without an extra leading quote. Repaired `scripts/check_samba_transaction_durability.py`.
- HTTPD #46145970832 failed only at its duplicate inline Samba ACL assertion expecting two `write_smb_conf_unlocked()` calls inside `run_samba()`; corrected it to one journaled publication. AI handoff #46145970861 failed because the new handoff header omitted the validator's required `## Current repository state` section; restored the canonical headings and retained the mandatory checkpoint/cross-session execution sections.
- On exact SHA `b7f6cc`, Process inventory #46145970859 PASS; XY-C1 #46145970921 SUCCESS but Build/TRX/artifact were SKIPPED (no firmware-input changes); NVRAM audit #46145970994 was IN_PROGRESS. Production-source SHA `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a` XY-C1 #46145600745 was still building at last check.

---
## 2026-11-28 — Repair V2 Samba journal regression expectations and source guards

- Diagnosed exact-head 5fc failures. The V2 COMMITTED-before-cleanup test correctly retains the marker generation, but subsequent first-boot and legacy-V1 rollback checks still expected the previous committed generation; updated them to assert restoration of the latest marker generation and normalized marker literals to newline escapes.
- The Samba workflow's account-snapshot source guard expected two config-writer calls inside `run_samba()` although the function makes one transactional call. Updated it to exactly one. Updated HTTPD identity and the standalone Samba durability checker to require the V2 `read_state_with_accounts` / `recover_with_accounts` / `begin_with_accounts` / `commit_with_accounts` / `abort_with_accounts` lifecycle in `run_samba()`, while retaining V1 checks for legacy callers.
- Parent main SHA: `5fc78cc0e312610ef27c61e42fb80d42b0de520a`. Exact-head Samba, HTTPD and XY-C1 validation is pending; the failing 5fc XY-C1 run stopped in the Samba transaction regression before firmware build.

---
## 2026-11-28 — Cover the V2 COMMITTED-before-cleanup crash window

- Extended the four-file Samba transaction regression to simulate power loss after the durable V2 COMMITTED marker is visible but before snapshot cleanup. Recovery must retain the new passdb, smb.conf, passwd and group contents rather than rolling any of them back.
- The existing regression also exercises PREPARED rollback, all-file commit, missing-original group removal, and V1 journal migration.
- Parent main SHA: `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a`. Exact-head host/Samba/XY-C1 verification pending.

---

## 2026-11-28 — Harden V2 journal file sync and function-specific CI guards

- Hardened the V2 trailing-byte read against EINTR and changed account/config regular-file synchronization to open writable descriptors before fsync, avoiding filesystems that reject fsync on an O_RDONLY descriptor. Existing no-follow, owner, inode and mode checks remain in force.
- Corrected the Samba embedded regression to select the account-aware transaction APIs specifically for `run_samba()`, while leaving other legacy two-file transaction callers on V1. Added explicit begin-before-passwd-before-credentials and config-before-commit assertions.
- Made the XY-C1 source guard select V2 recovery by inspecting the function body rather than relying on a loop-variable name.
- Parent main SHA: `dce5f27b1787abbf83a712159358215839c3cadc`. Exact-head host/Samba/XY-C1 verification pending; no router test claimed.

---

## 2026-11-28 — Journal Unix passwd/group with Samba passdb and smb.conf

- Found a second-order consistency defect in `run_samba()`: the account snapshot refactor updated `/etc/passwd` and `/etc/group` before the existing durable journal began. If `samba_prepare_private_passdb()`, `samba_run_smbpasswd()`, or smb.conf publication failed, the existing rollback covered only passdb/config and left the newly written Unix account files behind.
- Added V2 PREPARED/COMMITTED journal state with explicit original-file flags for passdb, smb.conf, passwd and group; recovery accepts legacy V1 journals but restores V2 in reverse publication order. V2 cleanup keeps all four rollback snapshots until the marker removal is durable.
- Moved the V2 begin point before `recreate_passwd_unix_snapshot()` and made commit/abort/recovery unconditional for both APP_SMBD36 and legacy Samba builds. Commit fsyncs passdb, smb.conf, passwd and group plus their parent directories before publishing COMMITTED.
- Added host regressions for four-file rollback, four-file commit, removal of a previously absent group file, and V1-to-V2 recovery compatibility. Updated Samba/XY-C1 source contracts to require transaction coverage before passwd generation.
- Parent main SHA: `7998946773b259ed78903896d041e87c260f364c`. Exact-head Samba, Process/AI and XY-C1 checks pending; no physical-router validation claimed.

---

## 2026-11-28 — Split HTTPD duplicate-account and NVRAM-key assertions by function

- Exact-SHA HTTPD regression after the snapshot-body extractor update reached the intended function, then failed because its final assertion still expected the NVRAM key format string `acc_username%d` inside the snapshot consumer. The consumer receives an already copied list; the compatibility wrapper now builds that key and snapshots it under one transaction.
- Corrected the regression to require duplicate-account filtering in the snapshot consumer and the indexed NVRAM-key format plus checked-copy read in the wrapper.
- Parent main SHA: cbbe470cce2e09ff94056c24d8f5682cb2bfaf6c. Re-run exact-head HTTPD security regression; no production code changed.

---

## 2026-11-28 — Update HTTPD account-identity contract for the passwd snapshot consumer

- Exact-SHA HTTPD security regression on the Samba snapshot change passed all earlier HTTPD and file-security checks, then failed in the final Samba/Unix identity contract: it still extracted `recreate_passwd_unix()` through `_eval`, but that wrapper now only snapshots NVRAM while reserved-name and /etc/passwd generation logic lives in `recreate_passwd_unix_snapshot()`.
- Updated the contract to validate account-name safety in the snapshot consumer and independently assert that the compatibility wrapper opens/ends one transaction and routes reads through the transaction callback.
- Parent main SHA: 4bc94f4fbf25492ec9cea221ab81f477ae79648c. Exact-head HTTPD/Samba/Process/XY-C1 checks remain the verification boundary; no production code changed in this regression-maintenance commit.

---

## 2026-11-28 — Align Samba ACL/passwd failure contract with snapshot API

- The corrected Samba workflow syntax ran successfully on SHA 369afd4a and its first Samba staging/failure-gate step passed. Its second passdb/ACL parity step still searched for the retired `recreate_passwd_unix(0)` call, causing a ValueError before it could check the existing failure gate.
- Updated that guard to anchor on `recreate_passwd_unix_snapshot()`; subsequent assertions still require password database rebuild failure to abort before passdb creation, smb.conf publication, cleanup or daemon startup.
- Parent main SHA: 369afd4a220190f0878b2cf120ecc06ec7c55325. The next exact-head Samba workflow run must execute both static steps and the transaction durability checker. No production C code changed in this CI contract commit.

---

## 2026-11-28 — Repair Samba workflow embedded-script indentation

- Exact-head validation found the Samba workflow file itself became invalid YAML: four newly added source assertions were inserted without the ten-space block indentation used by the embedded Python run step. GitHub created a workflow run named by the file path and no jobs were exposed. The assertions are retained and correctly indented inside the Python block.
- This is a CI harness syntax repair only; no production C behavior changed. Parent main SHA: 0a423aad49a2cfac0789f5f2bdc50d45618c04bb. The corrected Samba workflow and the preceding optional-app checker update must be rerun on a new exact SHA.
- Samba snapshot source SHA 9ffd and its follow-up a78 had XY-C1 jobs still in progress at the last poll; their exact build/TRX/artifact result remains outstanding.

---

## 2026-11-28 — Align remaining firmware/Samba regressions with implemented paths

- Exact-SHA CI on a78e02ff exposed two remaining stale source assertions: Samba's lifecycle contract still expected the old recreate_passwd_unix(0) call rather than the explicit snapshot consumer; Process lifecycle's optional-app checker still expected the old service-stop errno assignment instead of the ten-operation first-error helper.
- Updated Samba's contract to check recreate_passwd_unix_snapshot() and require router identity to be read unconditionally before the optional SMB-account loop, including the zero-account case. Updated the DNS Forwarder/optional-app contract to require exactly ten first-error captures, with service-stop capture after that operation and errno restoration before abort.
- Parent main SHA: a78e02ff07c7ea0686d666cd783b754b3b36c27f. Exact-head Samba, Process lifecycle and XY-C1 checks for this follow-up are pending. No local firmware or hardware test was performed.

---

## 2026-11-28 — Complete the Samba shared-account snapshot contract

- Exact-SHA CI on `9ffd787fddc38055a7b0f9af89b7aa7c0082035d` exposed stale integration details after the passwd-writer refactor: Samba workflow still expected the old `recreate_passwd_unix(0)` call; Process regression left file-publication assertions scoped to the compatibility wrapper instead of the snapshot consumer; and the checked-getter adapter was now unused.
- Updated both source-level contracts to check `recreate_passwd_unix_snapshot()`, moved password file publication assertions to that function, and removed the dead static adapter.
- Preserved the configured router identity when SMB account count is zero: `run_samba()` now copies `http_username` unconditionally under its already-held NVRAM transaction. A missing key still yields an empty copied value, and the snapshot consumer falls back to `SYS_USER_ROOT`, matching prior boot behavior.
- Parent main SHA: `9ffd787fddc38055a7b0f9af89b7aa7c0082035d`. Exact-head Process/Samba and XY-C1 checks are pending; the previous SHA's Process inventory and AI handoff checks passed. No local firmware or hardware test was performed.

---

## 2026-11-28
- Handoff checkpoint refreshed at parent main SHA `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`; see `SESSION_HANDOFF.md` for current UDHCP source/test state, exact-SHA CI snapshot, and next task.
- Fixed stale output propagation in the DHCP T1 callback planner: valid calls now zero `timeout` and `already_waited_sec` before returning, and the test seeds stale values before an after-T1 call.
- Local builds/tests remain unrun; use exact-SHA Actions for verification.
## 2026-11-29 09:50:00 CST (UTC+8) — Roll back failed PPPoE relay launches safely

- Parent SHA: `c325c2eb310e529f812f35d9a4d63ec3cb4c40ad`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent Process inventory/lifecycle #46210700287 and AI handoff #46210700452 passed. The older XY-C1 run was still in progress; its result does not apply to this source change.
- `pppoe_relay_confirm_started()` previously skipped process discovery entirely when the launcher returned failure, and readiness scan/sleep failures could leave a detached relay alive. Added tri-state failed-start rollback: scan first; invoke identity-validating `kill_services()` only if RUNNING is positively observed; rescan and require ABSENT. UNKNOWN and residual RUNNING remain explicit cleanup failures; primary startup failure is preserved.
- Added injected GNU89 rollback state tests under ASan/UBSan and a production `net.c` source contract. The production file was already covered by both Process and XY-C1 path filters.
- No local target firmware build. Exact-head Process and XY-C1 Actions are the validation gates.
- Result: THIS COMMIT.

---

## 2026-11-29 09:34:00 CST (UTC+8) — Fix BusyBox procps source-checker NameError

- Parent SHA: `5d9d415dac0004d8d65ffe647703915e3640e400`. Process lifecycle run #46210508463 failed only at "Verify BusyBox procfs readers use bounded interrupted-open retries": the step referenced `function_body`, which was defined later in another Python step and thus not in this interpreter. The preceding BusyBox source/policy test passed.
- Defined the balanced-brace `function_body()` helper inside the failing step before both `procps_scan()` and `find_pid_by_name()` extraction. Kept all EINTR, directory EOF/error, cleanup and regression assertions unchanged.
- Workflow-only fix, exact-head validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:25:00 CST (UTC+8) — Retry interrupted BusyBox procfs directory reads

- Parent SHA: `91e45d261131fd527ae48393c8fc29acd37253b1`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent BusyBox procps open/read regression #46210353541 passed; Process lifecycle #46210353581 had its open/read policy test step pass. The parent Process inventory, documentation, NVRAM, storage and XY-C1 workflows were still in progress at last status check.
- BusyBox procps used raw `readdir()` for /proc and optional task directories. A signal-interrupted readdir could be mistaken for EOF, truncating the PID inventory. Added an eight-interruption retry wrapper, preserves terminal errno across scanner cleanup, and changed `find_pid_by_name()` to free/decline partial PID results when enumeration ends with an error. Added host ASan/UBSan fault-injection cases and exact workflow contracts/path filters.
- No local target build. Exact-head Process and XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:15:00 CST (UTC+8) — Retry interrupted BusyBox procfs opens

- Parent SHA: `18700320f2666fbc8e5c2b7699d0d272efc50a3a`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The preceding shared scanner open-retry commit had exact-head Process Actions running; predecessor firmware result was not yet available.
- BusyBox 1.24's separate procps scanner still used raw `open()` for each `/proc/PID/stat` even though its read helper already retries EINTR. This could transiently skip a live process in PID enumeration. Added bounded open retry to `procps_io_policy.h`, wired `procps.c`, and added ASan/UBSan injected retry, budget, errno and argument tests with push/PR path and integration assertions.
- No local target build. Exact-head process/XY-C1 validation pending.
- Result: THIS COMMIT.

---

## 2026-11-29 09:05:00 CST (UTC+8) — Retry interrupted procfs file opens

- Parent SHA: `030443d34c3de37cc07a897f6f86ed83eb3e67aa`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head Process, AI handoff, NVRAM and USB storage Actions passed. XY-C1 firmware validation remained in progress with the build step running; no TRX/artifact conclusion was available.
- `proc_default_read_file()` returned immediately when `open(path, O_RDONLY)` was interrupted by a signal, despite the process scanner otherwise using bounded EINTR retries. Added an eight-interruption open wrapper; successful retry, exhausted retry budget, non-EINTR errno preservation and invalid callback are covered by the GNU89 ASan/UBSan test binary.
- Full local compile was not run; the exact-head Process workflow is the build/test gate. Target firmware and hardware status are not yet known.
- Result: THIS COMMIT.

---

## 2026-11-29 08:50:00 CST (UTC+8) — Propagate procfs directory-close failures

- Parent SHA: `8b720dd5ee49e5c92f6bf3cd002838415d23feef`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head USB storage, USB modem identity, Process inventory and AI handoff Actions passed; XY-C1 firmware validation and NVRAM transaction audit were still running.
- The shared process inventory ignored `closedir()` failure because the injected directory-close operation returned void. Converted the callback to status-bearing; a failed close now returns UNKNOWN and discards the complete-snapshot result rather than silently publishing RUNNING/ABSENT. Added injected EIO and successful-close assertions and an exact-source workflow contract.
- Local compiler execution was not available in this tool session; the Process workflow compiles the production scanner plus fault-injection test as GNU89 with ASan/UBSan. Exact-head Actions pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:43:00 CST (UTC+8) — Fail closed on incomplete USB topology reads

- Parent SHA: `0f16ce624a885bc7a66577a1810cd966f90e2e23`; frozen backup SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Parent exact-head checks: IAPP #46208560761 PASS, AI handoff #46208560804 PASS, Process inventory #46208560756 PASS, NVRAM transaction audit #46208560736 PASS. Older XY-C1 firmware #46208422743 was IN_PROGRESS for source SHA `5acc453...`, not this upcoming commit.
- Fixed `get_usb_info()` so read error, full-buffer unterminated record, malloc failure, or fclose failure discards and frees the entire partial list; the API now returns NULL with a failure errno instead of publishing an incomplete topology.
- Added `usb_inventory_snapshot_is_complete()` and a GNU89 regression that accepts only all-zero status and rejects each individual failure/negative status. The standalone test compiled and passed locally under ASan/UBSan with leak detection. Wired it into `storage-hotplug-stability.yml` and added source integration assertions. Full libdisk/XY-C1 build not run locally.
- Exact-head CI for the resulting commit pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:37:00 CST (UTC+8) — Add cyclic FT hash-chain boundedness test

- Parent SHA: `5acc4530ecb025d4cd318a1d7075ad17a6e503d4`. Parent results: IAPP #46208422805 PASS (both host/source-contract and XY-C1 optional target compile), AI docs #46208422767 PASS, Process inventory #46208422747 PASS; XY-C1 firmware #46208422743, NVRAM #46208422741 and Process fail-closed #46208422762 were running at last poll.
- Added a cycle fixture for the actual `ft_client_hash_policy.h` helpers. A two-node cycle must cause append and missing-node unlink to return false after the capacity bound and leave the cyclic links untouched. The checker requires this regression, and the already-wired IAPP GNU89 ASan/UBSan run executes it.
- Test/checker/docs-only; no production source change. Exact-head CI pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:36:00 CST (UTC+8) — Fail closed when the IAPP FT client cache cannot record a station

- Parent SHA: `dfd9ae2477c432df16ff88047b7d0b3f936fb429`. Exact QMI checks on `dfd9ae2...`: USB #46207711529 PASS, AI handoff #46207711526 PASS. IAPP source-identical baseline `a3d886a...`: IAPP lifecycle #46169864077 PASS (host regression/source contract and optional XY-C1 MIPS compile); XY-C1 firmware #46169863881 PASS.
- Corrected both `FT_KDP_SIG_FT_ASSOCIATION` and `FT_KDP_SIG_FT_REASSOCIATION`: a NULL `mt_iapp_ft_client_insert()` result now aborts before ADD/MOVE transmission or L2 update. This prevents peer-visible roaming state from being published without local station-to-radio identity.
- Added `tests/ft_client_hash_policy.c` and wired its GNU89 ASan/UBSan execution into the IAPP lifecycle suite. The Python source contract requires both null checks to precede all notification side effects. Local execution is NOT RUN; exact-head Actions are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:35:00 CST (UTC+8) — Fix QMI checker extraction scope

- Parent SHA: `f21ac401d0f48ab22eaaefd0e36636e2269dcf12`. Exact-head USB run `#46207571317` failed in the final source-contract step with `NameError: name 'qmi_control_function' is not defined`; AI handoff run `#46207571331` passed. The GNU89 modem identity/metadata test binary, including all newly added QMI filesystem tests, had passed earlier in the same failed job.
- Root cause: `qmi_control_function` was extracted in a separate workflow step, so it was not in the failing step's Python namespace. This fix extracts the dispatcher body and calculates its local start offset in the correct step before asserting marker-absence and owner-removal ordering.
- Workflow-only change; no product or test source changed. Exact-head rerun required.
- Result: THIS COMMIT.

---

## 2026-11-29 08:34:00 CST (UTC+8) — Fix QMI owner-reservation checker NameError

- Parent SHA: `31631a7f8120d8afd61da94d43c44f85b8ce6b52`. USB modem Actions `#46207458057` failed at the final Python source-contract assertion with `NameError: name 'qmi_control' is not defined`. All preceding compile/run steps, including the GNU89 modem identity/metadata regression binary containing the new QMI filesystem cases, passed. Parent exact-head run statuses: AI handoff documentation contract#46207458047=success; Process lifecycle inventory - 31631a7f8120d8afd61da94d43c44f85b8ce6b52#46207458039=success; USB modem WDM/NDIS physical identity stability#46207458057=failure; XY-C1 Firmware Validation#46207458133=in_progress; NVRAM transaction boundary audit#46207458194=in_progress; HTTPD Authentication and Security Regression#46207458046=success.
- Corrected the source checker to use its existing `qmi_control_function` extraction variable in both owner-reservation assertions. This is a workflow-only defect; production and C test sources are unchanged.
- New exact-head USB / AI / XY-C1 Actions required for verification.
- Result: THIS COMMIT.

---

## 2026-11-29 08:33:00 CST (UTC+8) — Test ambiguous QMI start rollback identity retention

- Parent SHA: `f955244fbba32ba8ef076048cd118ccae4c8d6f7`. Exact-head Actions before this slice: XY-C1 Firmware Validation#46207361169=in_progress; NVRAM transaction boundary audit#46207361139=in_progress; AI handoff documentation contract#46207361187=success; USB modem WDM/NDIS physical identity stability#46207361164=success; Process lifecycle inventory - f955244fbba32ba8ef076048cd118ccae4c8d6f7#46207361123=success; HTTPD Authentication and Security Regression#46207361142=success.
- Added a filesystem-backed pending-PDH test using the production atomic pending-marker publisher and secure status reader. It proves a failed ambiguous start requires a stop using the same persisted WDS CID; a failed rollback preserves the pending marker and physical owner for retry.
- Extended the USB workflow source contract to enforce pending publication before `uqmi --start-network`, ambiguity detection before rollback, and owner retirement only after positive absence of both recovery markers.
- No product source changed. Local test is NOT RUN; exact-head GitHub Actions are the verification gate. No hardware L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:32:00 CST (UTC+8) — Test interleaved WDM ADD/REMOVE owner arbitration

- Parent SHA: `1a2439af8ebe6d5a76dfccd7cae0924e492407df`. Exact-head run statuses at the time of this slice: NVRAM transaction boundary audit#46207183471=in_progress; USB modem WDM/NDIS physical identity stability#46207183499=success; AI handoff documentation contract#46207183505=success; Process lifecycle inventory - 1a2439af8ebe6d5a76dfccd7cae0924e492407df#46207183485=success; HTTPD Authentication and Security Regression#46207183487=success; XY-C1 Firmware Validation#46207183474=success.
- Added a real-filesystem two-device QMI interleaving regression to `tests/modem_node_file.c`: same-owner ADD/REMOVE with active PDH does not erase the CID, foreign ADD/REMOVE cannot clear the first device's state, and exact-owner REMOVE can clean the CID only after PDH absence and then retire the owner after positive two-marker absence.
- Extended the USB workflow's source contract to verify this test is registered and that the production WDM path re-reads both recovery markers before owner removal. No production code changes. Local test execution is NOT RUN; Actions are the verification gate.
- Result: THIS COMMIT.

---

## 2026-11-29 08:31:00 CST (UTC+8) — Add QMI stop teardown retry-state regression

- Parent SHA: `0484a170307ced6e1ba7dbc775d44525fe0217a0`. Parent exact-head checks: AI handoff documentation contract#46206768767=success; Process lifecycle inventory - 0484a170307ced6e1ba7dbc775d44525fe0217a0#46206767958=success; USB modem WDM/NDIS physical identity stability#46206768037=success; HTTPD Authentication and Security Regression#46206768002=success; XY-C1 Firmware Validation#46206768172=success; NVRAM transaction boundary audit#46206768115=success.
- Added a filesystem-backed GNU89 regression in `tests/modem_node_file.c` using the production QMI status-file reader and owner-file helper. It proves stop/PDH/CID cleanup failures preserve the persisted CID and physical owner for retry, that a surviving marker prevents owner retirement, and that complete marker absence permits cleanup.
- Extended `.github/workflows/usb-modem-identity-stability.yml` to execute the regression and assert the production teardown ordering. Product source behavior is unchanged; local test execution is NOT RUN because no repository checkout is available.
- Result: THIS COMMIT.

---

## 2026-11-29 08:30:54 CST (UTC+8) — Test global QMI flock blocking across processes

- Parent SHA: `d0a9ab1ba74fd62ab877595dccc447da80115b47`. The previous commit `d0a9ab1...` adds a filesystem-level two-modem owner-preflight regression; its exact Actions must be inspected independently.
- Added a fork/pipe/poll GNU89 regression around `modem_qmi_session_lock_acquire()`: while the parent holds the actual lock, the child confirms nonblocking flock contention, emits a marker and blocks; only after parent release can it emit the acquired marker. The workflow contract verifies both child flock attempts and the registered test invocation.
- No local host test, firmware build, TRX or hardware result is claimed. Exact-head Actions for this lock test are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:28:28 CST (UTC+8) — Add executable two-device QMI owner preflight regression

- Parent SHA: `5b8b88ec4b7635b9fac0dfbbbeb9a5855898212a`. Exact USB #46206333013 PASS and AI #46206332987 PASS on this SHA after the escaped-newline contract repair.
- Extended `tests/modem_node_file.c` to exercise the real persisted QMI owner file against the WAN owner-preflight policy for two physical USB identities. Active CID/PDH state rejects the non-owner, ownerless legacy markers fail closed, unreadable/malformed owner metadata is rejected, and a new modem can claim only after both global markers are absent. The USB Python source contract checks that the executable regression is registered.
- XY-C1 #46205901306 remains IN_PROGRESS at its ancestor SHA `37ea1d4...`; no L3/TRX/artifact result is claimed. This test update has not yet run on Actions; no local test is claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:25:32 CST (UTC+8) — Fix Python newline escapes in USB QMI source contract

- Parent SHA: `76cacdab09b051b67e380be809a6334d58adf5d7`. USB #46206136901 failed source-contract step 32 with `ValueError: substring not found`; the preceding 31 regression/source-contract steps passed. The two helper-boundary strings contained doubled backslash-n sequences, making Python search for literal characters rather than the newline in the C definitions.
- Replaced the doubled escapes with single Python newline escapes in both boundary searches; no production source or test behavior changed.
- Exact `76cacda...`: USB #46206136901 FAIL at the malformed boundary lookup; AI #46206136814 PASS. XY-C1 #46205901306 on `37ea1d4...` remains IN_PROGRESS at `Build XY-C1` after all 37 preparatory steps passed; TRX and artifact stages are pending. Process inventory #46205901253 PASS on the same ancestor SHA.
- This checker repair is awaiting exact-head Actions. No L3/L4 claim.
- Result: THIS COMMIT.

---

## 2026-11-29 08:23:02 CST (UTC+8) — Update USB WDM workflow contract for extracted QMI stop

- Parent SHA: `d364dd36951d7ea0cf36b8159384af02bc473557`. USB #46206018725 failed step 32 after 31 prior regression/source-contract steps passed. The remaining assertion sliced the stop logic out of the public `qmi_control_network()`, although it was moved to `qmi_control_network_stop_locked()`.
- Updated workflow assertions to check public lock/identity/owner/start ordering separately and keep the exact WDS CID, PDH cleanup and release-order checks bound to the locked stop helper.
- At the time of repair: AI #46206018655 PASS; parent source `37ea1d4...` Process inventory #46205901253 PASS, XY-C1 #46205901306 in actual build after 37 earlier steps passed, AI #46205901269 and Firewall #46205901268 PASS. USB #46205901285 failed at a different private-credential source checker; fixed in the parent of this task but the new SHA still needs verification.
- No L3 artifact result or physical L4 result is asserted here.
- Result: THIS COMMIT.

---

## 2026-11-29 08:21:36 CST (UTC+8) — Update QMI credential checker for lock-held stop helper

- Parent SHA: `37ea1d49a8bb70c488b23bd385cd987d06f2b6b6`. USB run #46205901285 failed at the private-credentials source checker after the parser, staging integration and sanitizer regressions passed. The failing assertion looked for PDH cleanup inside the public QMI dispatcher even though the stop body was extracted into `qmi_control_network_stop_locked()`; a second stale assertion expected recursive public-dispatcher rollback, which is no longer safe under flock.
- Updated the checker to validate global lock/identity/owner/start sequencing in the public dispatcher, and validate exact WDS CID, stop-network, PDH cleanup and release ordering in the locked stop helper. Rollback assertion now requires reuse of the already-locked stop function.
- On `37ea1d4...`: AI #46205901269 PASS, Firewall #46205901268 PASS, USB #46205901285 FAIL at the stale checker, Process #46205901253 and XY-C1 #46205901306 IN_PROGRESS. No target firmware build result yet.
- Result: THIS COMMIT.

---

## 2026-11-29 08:20:09 CST (UTC+8) — Align WAN/QMI source checker with lock-held stop helper

- Parent SHA: `4c08212e4d175157793415619ed5fd533c85da38`. USB workflow #46205754332 failed at `scripts/check_modem_wan_start_status.py:1637` after all 13 GNU89 tests and the new WDM owner/lock source contract passed; AI handoff #46205754326 passed. The checker still expected the persisted-CID stop implementation inside the public dispatcher, while it now lives in `qmi_control_network_stop_locked()`.
- Updated source checks to validate public lock/identity/owner/start ordering and non-recursive rollback against the dispatcher, and validate persisted WDS CID, PDH, stop-network and final owner cleanup in the lock-held stop function.
- Ancestor `06436d8...` HTTPD #46205642725 and NVRAM #46205642870 passed; Process #46205642794 and XY-C1 #46205642768 failed at the same stale assertion. No target build was reached. This fix's exact-head checks are pending.
- Result: THIS COMMIT.

---

## 2026-11-29 08:18:15 CST (UTC+8) — Fix stale WDM source-contract count

- Parent main SHA: `06436d802b1cb783d30d7e38c2736d07147a1ceb`. USB workflow #46205642776 failed after all C unit/regression steps passed; embedded Python line 262 mapped to an inherited assertion requiring at least three direct calls to `modem_node_file_remove(MODEM_NODE_DIR, device_name)`. New WDM code intentionally centralizes all remove/failure paths at one shared label, leaving one call site.
- Corrected that contract to require the single shared cleanup call and removed a duplicate status-header assertion. Production code is unchanged and no regression assertion was relaxed.
- This follow-up commit's exact-head USB/HTTPD/XY-C1/NVRAM/Process/AI checks are pending. No target build or hardware test claimed.
- Result: THIS COMMIT.

---

## 2026-11-29 08:16:43 CST (UTC+8) — Serialize QMI sessions by persisted physical USB owner

- Parent main SHA: `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03`. Predecessor exact SHA `d3e1b38a883c5d1801ae4ba2d37dc8bad3496d03` had USB modem #46205371155 PASS, Process #46205371182 PASS and AI handoff #46205371158 PASS; HTTPD #46205371146, XY-C1 #46205371152 and NVRAM #46205371178 were pending.
- Wired persisted USB portid+devnum ownership and a stable global flock into QMI start/stop and WDM add/remove. Owner metadata is written before WDS CID allocation; preflight checks the owner against CID/PDH state under lock; rollback reuses an already-locked stop implementation.
- Stop retains ownership until stop-network, PDH removal, exact WDS CID release, CID removal and final confirmation that both markers are absent. WDM ADD never clears a CID; exact-owner REMOVE may reconcile a CID only after PDH is confirmed absent. Lock opens are nonblocking/no-follow and reject unsafe inode types.
- Added GNU89 policy tests and exact USB workflow source-order contracts. This commit's exact-head CI is pending; no local test, target firmware or hardware validation claimed.
- Result: THIS COMMIT.

---

## 2026-11-28 — Test QMI lock-file object validation

- Extended the GNU89 modem metadata regression to reject a symlink lock path, a FIFO lock path and a hard-linked regular lock file. The tests verify symlink targets are not opened or changed and that non-regular/multi-link objects fail closed.
- The existing mutual-exclusion test still confirms a second descriptor cannot take the flock until the first lock is released. Exact-SHA USB workflow will compile and run the expanded regression.
- Current implementation status and previous SHA-specific validation remain in the sections below.

## 2026-11-29 08:06:32 CST (UTC+8) — Restore mandatory pre-exhaustion handoff wording

- Base main SHA: `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`. Exact-source USB modem #46204639861 PASS and HTTPD security #46204639838 PASS, confirming the corrected GNU89 and metadata source-contract regressions. AI handoff contract #46204639828 failed only because the handoff omitted its required literal phrase `Before context exhaustion`.
- Restored the mandatory wording under the existing cross-session execution section; no source code or source-test behavior changed.
- The next AI documentation-only exact-SHA run must pass. Production-source checks passed on `d7d481ccbc00b127bb4587319cf71d2fb0addfb1`; no new target firmware build is required for this documentation-only correction.
- Result: THIS COMMIT.

---

## 2026-11-29 08:04:33 CST (UTC+8) — Repair exact-head USB identity validation contracts

- Base main SHA: `aa794c2dfc38d7374e83fef98e74861920d1f725`. Exact push run USB modem #46204447831 failed in the embedded Python contract before completion because `metadata_reader` had 20 spaces of indentation inside a 10-space block (`IndentationError`, stdin line 187). The same SHA's HTTPD security run #46204447827 passed its preceding 21 steps and failed the shared USB metadata contract at the stale assertion `devnum >= 1 && devnum <= 127`; the production validator now correctly expresses the equivalent fail-closed rejection as `devnum < 1 || devnum > 127`.
- Corrected the USB workflow indentation. Updated the HTTPD contract to verify the new exclusive 1..127 bound and retain checks for the 1..63 ASCII port-id alphabet, accepted punctuation and slash rejection. No production-source behavior or test assertion was weakened.
- Parent exact-SHA results: USB #46204447831 FAIL (Python indentation only; C identity test passed); HTTPD #46204447827 FAIL (stale source assertion after all earlier steps passed, including USB metadata C regression); AI handoff #46204447807 PASS; Process inventory #46204447834 PASS; NVRAM #46204447798 and XY-C1 #46204447835 were IN_PROGRESS at last check. This follow-up's Actions are pending; no local host test or target build is claimed.
- The QMI owner and lock helper remains unwired into production `qmi_control_network()` and `mdev_wdm_main()`. Integrate only after exact-head helper/contract checks pass.
- Result: THIS COMMIT.

---

## 2026-11-28 — Reject unsafe USB port-id values in shared identity policy

- Exact-SHA USB modem #46203889090 and HTTPD security #46203888993 both failed because the owner-file writer accepted `invalid/port`. The common USB identity predicate checked only non-empty string + devnum range, while the metadata parser independently enforced a restricted port-id alphabet.
- Tightened `modem_node_usb_identity_is_valid()` to require 1–63 ASCII alphanumeric, hyphen, dot or underscore characters. Added regression cases for slash, newline, embedded space and 64-character values; the preexisting owner-file test now verifies that a rejected overwrite leaves the last good owner unchanged.
- Moved the persistent QMI lock pathname into the protected `/tmp/modem` metadata directory and made owner-file removal idempotent when the record is already absent. Added exact workflow checks and ensured the owner header is a trigger path for both push and pull-request events.
- No production QMI owner integration yet. Exact-SHA USB/HTTPD/AI results are pending.

---

## 2026-11-28 — Add QMI owner-state policy, metadata helpers and process lock

- Added fail-closed QMI owner preflight: any non-ENOENT CID or PDH state requires a valid persisted physical portid/devnum owner. Ownerless legacy state fails with EIO; owner mismatch fails with EXDEV; unreadable owner state propagates the error.
- Added `modem_qmi_owner_file.h` for atomically reading/writing/removing the root-managed owner record and for a persistent, no-follow flock lock. The lock file is never unlinked.
- Extended GNU89 regressions to cover marker combinations, missing/invalid/mismatched owners, owner-file round-trip and lock mutual exclusion. USB workflow now compiles the updated tests and checks the helper contract.
- Parent `9033c2119f54912dfe086be1cbb73f7164979fef`: USB identity #46203570250 PASS and AI handoff #46203570275 PASS. Production QMI start/stop and WDM paths remain to be wired; this commit alone does not enforce ownership.

---

## 2026-11-28 — Repair metadata-reader checker and mandatory handoff heading

- USB modem identity #46203448122 reached the final source-contract check and failed because the assertion searched for `port_id_out[0]` in the reader instead of the parser. The reader clears `port_id[0]`; the parser clears `port_id_out[0]`. Updated the checker to verify both at their actual function scopes.
- HTTPD security #46203448130 passed on parent `afedb747d747a4af9fbc5a3b8fdf9a2a3a9a6a42`.
- AI handoff #46203448112 failed because a prior rewrite replaced the protocol's required literal `## Current repository state` with `## Current implementation`. Restored the required heading while preserving content.
- Parent XY-C1 #46203448285, NVRAM #46203448152 and Process inventory #46203448173 were still in progress; follow-up exact-SHA results pending.

---

## 2026-11-28 — Fix GNU89 unused-function failures in complete modem identity reader

- Exact-SHA USB modem run #46203358202 and HTTPD security run #46203358165 both failed while compiling `modem_node_file.h` under `-Werror`: the old internal `modem_node_file_parse_devnum()` adapter became unused after the hardened `modem_node_file_read_identity()` took over parsing.
- Removed the unused adapter and its stale embedded source-checker assertion. Kept the legacy externally used `modem_node_file_read_devnum()` API, which delegates to the shared identity reader. The checker still inspects the actual parser and reader.
- Parent AI handoff #46203358119 PASS; XY-C1 #46203358214 and Process inventory #46203358186 were still in progress. Follow-up exact-SHA validations pending.

---

## 2026-11-28 — Expose complete USB modem identity from protected metadata

- Added `modem_node_file_read_identity()` to return validated USB `portid` and `devnum` together from the existing root-managed metadata record. It keeps the hardened pinned-parent, O_NOFOLLOW, O_NONBLOCK, owner/mode/link-count and bounded-read checks.
- The parser now builds results in local variables and publishes outputs only after all required fields validate; failures clear both outputs. The old `modem_node_file_read_devnum()` remains as a compatibility wrapper.
- Expanded `tests/modem_node_file.c` for exact port identity, short caller buffers, malformed duplicate fields and zeroed outputs; updated the USB workflow's embedded source-contract checks.
- Parent `ba019d481b1a65e25c8fc27cf8b624d4af462cd6`: Networkmap #46203154505, AI handoff #46203154548, Process inventory #46203154515 PASS; NVRAM #46203154507 and XY-C1 #46203154551 were in progress. Exact-SHA USB check pending.

---

## 2026-11-28 — Reject non-contiguous Networkmap subnet masks

- `inet_aton()` accepts dotted IPv4 masks with discontiguous one-bits (such as `255.0.255.0`). The Networkmap scanner uses the inverse mask to derive its scan range, so the accepted string could produce an invalid scan/subnet boundary.
- Added `networkmap_arp_netmask_is_contiguous()` and a check in `nmap_init()` before timeout setup or scan state is used. The GNU89 ARP policy regression covers valid /0, /16, /24, /31, /32 masks and rejects non-contiguous masks.
- Parent SHA `35f567046d162e56070b35b693bc39aa2151a139`: Networkmap workflow #46202900747, AI #46202900743 and Process inventory #46202900738 PASS; XY-C1 #46202900749 and NVRAM #46202900756 were in progress at last poll. Exact-SHA result for this follow-up is pending.

---

## 2026-11-28 — Reject non-unicast router MAC in Networkmap

- Networkmap LAN-init source/contract run #46202731092 passed on parent SHA `6ecd48605f0141f9100086b7179136c1eb456c81`; AI handoff #46202731104 and Process inventory #46202731099 also passed.
- Hardened `nmap_init()` to require the parsed local LAN MAC to pass the existing nonzero/unicast validator; a zero, multicast or broadcast NVRAM MAC can no longer become the source/destination identity for the ARP scanner. The GNU89 policy test already covers these invalid MAC classes, and the checker now asserts the initialization call site uses the predicate.
- Exact-SHA checks for this follow-up are pending. NVRAM #46202731135 and XY-C1 #46202731080 remained in progress on the parent; the older `74fa07c1...` firmware L3 result applies only to that SHA.

---

## 2026-11-28 — Fail closed on invalid Networkmap LAN initialization

- `nmap_init()` previously fell through after invalid/missing `lan_hwaddr`, `lan_ipaddr_t` or `lan_netmask_t`; the only return value was SO_RCVTIMEO setup, so a valid setsockopt masked the configuration failure and allowed the daemon to proceed with zero/stale LAN identity.
- Added an explicit triad validation policy returning EINVAL unless the hardware address, IPv4 address and netmask all parse successfully. Startup and later refreshes now propagate init failure; refresh performs the check before clearing the existing static-IP snapshot and only rebuilds the large-subnet ARP cache after a valid reset.
- Added GNU89 test cases for each missing/invalid field, and strengthened `check_networkmap_signals.py` source-order assertions. The existing Networkmap workflow already filters all touched paths, so no workflow edit was needed.
- Parent `ef1dbda593f386e386503b751485b52049e689ed` exact-SHA QMI/Process/AI/NVRAM/HTTPD/USB-storage checks were PASS. XY-C1 #46202474660 was still at Build when polled; no same-SHA L3 is claimed. Older SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` is confirmed L3 via #46201627592 (Build/TRX/artifact PASS, artifact #15285754424). Networkmap exact-SHA result is pending.

---

## 2026-11-28 — Preserve QMI WDS CID while packet-data state may exist

- `mdev_wdm_main()` previously removed `/tmp/qmi-client-id` for every WDM add and remove event. When `/tmp/qmi-handle` was valid, pending, malformed or unreadable, that discarded the only persisted WDS CID capable of stopping the corresponding session; QMI stop preflight then rejected the PDH-only state with `EIO`.
- Added a fail-closed cleanup gate: read the PDH marker with the hardened status-file reader and clear the CID only when the read returns `ENOENT`. Preserve the CID for every present or uncertain PDH state.
- Added policy regressions for absent, present, malformed and unreadable PDH status, and tightened the USB modem workflow source contract to require the read/gate ordering before CID unlink. Updated the P1 roadmap row and handoff.
- This protects exact-session stop authority but does not yet encode physical USB owner identity; stale-PDH cleanup after a different modem replaces the old device remains a separate follow-up. Exact-SHA USB modem Actions pending; no device runtime claim.

---

## 2026-11-28 — Restore required next-action heading in session handoff

- The source-validation follow-up `931cc3032b8637f0fa33077f47f13acc8f81234e` passed OpenVPN certificate private-key permissions run #46202106161 and VPN server lifecycle run #46202106110.
- AI handoff run #46202106120 failed solely because the rewritten handoff omitted the exact required heading `## Exact first action for the next GPT`; the content had been folded into the active-task section. Restored the literal section and an actionable sequence without changing product source or test code.
- The latest XY-C1 run #46201627592 still targeted `74fa07c1c98a633660a453e15d4a6b40ee233606`; Build remained in progress and TRX/artifact had not completed at last observation. No same-SHA L3 is claimed.

---

## 2026-11-28 — Repair OpenVPN crypto validation regressions

- The parent SHA `74fa07c1c98a633660a453e15d4a6b40ee233606` exposed two CI-only contract defects after the RSA/DH hardening: the fake-OpenSSL shell regression had an unterminated DH grep and a duplicated trailing copy; the VPN lifecycle checker expected the old CCD publish signature.
- Restored explicit checks for the DH-2048 generation command, SHA-256-only signing, absence of SHA-1, generated DH material and mode-0600 private keys. Removed the duplicated test tail so the regression exits after one complete PASS marker.
- Updated the VPN ACL checker to verify the current staged CCD publication call passes the opened parent-directory fd (`&ccf_dir_fd`), preserving the durability contract instead of asserting an obsolete signature.
- Parent exact-SHA runs: key permissions #46201627639 FAIL at shell parse; VPN stability #46201627589 FAIL at the stale source assertion; AI handoff #46201627590 PASS; Process lifecycle #46201627641 PASS; XY-C1 #46201627592 still in Build with TRX/artifact pending. Follow-up exact-SHA runs are required; no production target or physical-router result is claimed.

---

## 2026-11-28 — Raise OpenVPN RSA/DH strength and remove SHA-1 downgrade

- `openvpn-cert.sh` defaulted generated RSA and DH parameters to 1024 bits and silently selected SHA-1 when OpenSSL lacked SHA-256. Existing non-empty RSA keys were chmod-protected and reused without checking their actual size, so weak legacy CA/server keys remained active after updates.
- Defaults are now RSA-2048 and DH-2048. Numeric `-b` overrides require canonical 2048..8192 values while named EC/Ed algorithms remain supported. Reused RSA keys are parsed and rejected if size verification fails or the key is below 2048 bits. SHA-256 is mandatory; no SHA-1 fallback remains.
- Existing DH material is size-checked. Weak legacy parameters are regenerated in a same-directory temporary file, verified at 2048 bits and atomically replaced only after success; the legacy `dh1024.pem` filename remains for config compatibility.
- Extended fake-OpenSSL regressions for default sizes, SHA-256-only operation, invalid numeric overrides, weak/unparseable RSA rejection, weak-DH upgrade and failed-upgrade preservation. Exact-SHA OpenVPN/VPN/AI/Process/NVRAM/XY-C1 results pending; no target crypto runtime claimed.

---

## 2026-11-28 — Make HTTPD LAN/VPN trust classification strict

- HTTPD used `atoi(ifname + 3) >= 10` to trust PPP interfaces. This accepted malformed names such as `ppp10guest` and `ppp+10` as trusted LAN/VPN interfaces, because `atoi()` accepts a numeric prefix and ignores trailing bytes. The trusted-interface allowlist now accepts only canonical decimal `pppN` names with N >= 10, plus the exact bridge and configured OpenVPN tunnel names; integer overflow and non-digit suffixes fail closed.
- The `getifaddrs()` address classifier also dereferenced `ifa_netmask` without checking it. Entries lacking a netmask are now skipped before either IPv4 or IPv6 mask access, avoiding a null dereference and preventing unclassifiable interfaces from being treated as trusted.
- Added GNU89/ASan/UBSan tests for canonical and malformed interface names and a source contract for the netmask guard and workflow filters. Exact-SHA HTTPD, AI, Process, NVRAM and XY-C1 results pending; no physical-router ACL test claimed.

---

## 2026-11-28 — Bind LAN discovery replies to the queried endpoint

- ASUS discovery used `recv()` on a wildcard-bound UDP socket, so any host able to send an IBOX-shaped payload to the scanner's client port could be reported as the queried ASUS device. NBNS checked only source IP and accepted replies from an arbitrary source port.
- ASUS and NBNS now capture the UDP peer with `recvfrom()` and require a complete IPv4 sockaddr whose source address and service port exactly match the queried endpoint before parsing the response or changing device metadata.
- Added a GNU89/ASan/UBSan policy regression for matching peers, wrong addresses, wrong ports, wrong families, malformed sockaddr lengths and NULL input. The Networkmap workflow/source contract now covers both discovery protocols and both push/PR path filters. Exact-SHA Actions pending; no physical LAN spoofing test claimed.

---

## 2026-11-28 — Correct Networkmap workflow pull-request path filters

- Exact-SHA Networkmap run #46200306980 on `00cb9c3239b3ace33c68226cbc5080e442833845` completed all five C compile/run steps successfully, including the new ASan/UBSan symlink/atomic-publication regression. The final Python source contract failed specifically because the new output-policy header and test were present in the push filter but absent from the pull-request filter.
- Added both paths to the pull-request filter. No production source or assertions were weakened. Exact-SHA Networkmap and AI reruns are pending. The 00cb9 C regression PASS and source-contract FAIL remain attributed only to that SHA.

---

## 2026-11-28 — Publish networkmap static-IP snapshots without following /tmp symlinks

- `net_clients_reset()` and `net_clients_update()` previously opened predictable root-owned `/tmp/static_ip.inf` and `/tmp/static_ip.num` paths using `fopen("w")`. A pre-created symlink could redirect those privileged writes whenever a final path was absent or replaced.
- Networkmap now writes each snapshot to an exclusive same-directory `mkstemp()` file, sets the web-reader-compatible mode to 0644, checks flush/close status, and publishes using `rename()`. The final symlink is replaced rather than followed; a failed write/rename leaves the prior snapshot untouched. The count is published only after the client table succeeds.
- Added GNU89/ASan/UBSan tests for symlink-target preservation, file mode, aborted writes, failed-rename cleanup and temp-path bounds, plus source/workflow contracts. Exact-SHA Networkmap, AI handoff, Process and XY-C1 validation pending; no router runtime test claimed.

---

## 2026-11-28 — Preserve RAETH RX DMA ownership on skb allocation failure

- The PDMA receive path, four RSS receive paths and HW-LRO receive path all staged and DMA-mapped a replacement buffer before calling `raeth_build_skb()`. When skb metadata allocation failed, the old code dropped the original ring backing page even though the descriptor was re-armed with its still-live DMA address, creating a hardware use-after-free; it also leaked the replacement buffer and its mapping.
- All six paths now unmap and free only the staged replacement on `build_skb()` failure, keep the original buffer/mapping attached to the descriptor for retry, and use the exact original mapped size for successful `dma_unmap_single()` calls rather than the received packet length.
- Extended `check_raeth_rx_ring_cleanup.py` to assert buffer ownership, staged-map cleanup, descriptor reuse and exact DMA map/unmap size pairing across all six receive implementations. Exact-SHA Switch CLI, AI handoff and XY-C1 firmware validation are pending. No local kernel compile or physical-router test is claimed.

---

## 2026-11-28 — Restore dev_log history after handoff-gate retention failure

- Base main SHA: d461fea5d5a20100853f583858b59ffa9bbeab1f. Documentation-only correction; the SmartDNS route include security fix and its shell regression are unchanged.
- Exact-SHA DNSMasq lifecycle run #46199009260 completed SUCCESS; Process inventory #46199009303 completed SUCCESS. The AI handoff run #46199009312 failed because dev_log.md retained only the newly-written 1,652-byte entry instead of the existing 73-entry history; the validator requires at least 20 complete newest entries.
- Restored the full dev_log.md from parent 5c46f3a (73 entries), then prepended both the SmartDNS symlink-clobber implementation entry and this retention-repair entry. No historical entries were edited or removed.
- Exact-SHA Process lifecycle run #46199009275 remained IN_PROGRESS during RC UPnP restart stop-result regression. XY-C1 #46199009417 remained IN_PROGRESS during dependency installation; USB storage hotplug #46199009263 was still running its BusyBox/ash regression. These jobs do not block this independent documentation repair.
- The new SmartDNS symlink regression passed within DNSMasq lifecycle run #46199009260. No local shell execution or physical-router result is claimed.

---

## 2026-11-28 — Eliminate predictable SmartDNS route include symlink writes

- Base main SHA: 5c46f3af6d08cb0f044e45a55e658244692543ec. Changed SmartDNS route generation, its shell regression, the source-contract checker, SESSION_HANDOFF.md and dev_log.md.
- Confirmed privileged-file clobber risk: Get_sdns_conf() truncated fixed /tmp/whitelist.conf and /tmp/blacklist.conf before populating them. A local user could pre-create either name as a symlink and redirect the root shell's truncation to another writable file.
- Removed both fixed-path writes and their conf-file references. The existing private mktemp SmartDNS staging config now receives whitelist-ip and blacklist-ip directives directly, preserving directive order while eliminating the attacker-predictable pathname.
- Added a regression that creates both old names as symlinks to sentinel files, invokes Get_sdns_conf(), verifies both targets and links remain unchanged and checks that both directive types are emitted inline. The source checker now rejects any reintroduction of those fixed paths.
- Existing dnsmasq-lifecycle workflow triggers already cover smartdns.sh, smartdns_config_file.sh and scripts/check_smartdns_dnsmasq_config.py; no workflow edit required. Exact-SHA Actions were pending at commit creation.
- Parent 5c46f3a AdGuard config-security #46198653246, Process inventory #46198653302 and AI handoff #46198653281 passed. Its XY-C1 #46198653205 completed host-only validation SUCCESS while Build, TRX and artifact upload were skipped; no L3 claim. Last full L3 remains 9a89a0d.
- No local shell execution or physical-router test is available in this API-only session.

---

## 2026-11-28 — Keep AdGuardHome procfs test fixture consistent with stopped state

- Base main SHA: 10b2c57af2c305fbade6dd901f3fc5e7848e60ae; result: THIS COMMIT. Changed only the AdGuardHome lifecycle regression fixture plus SESSION_HANDOFF.md and dev_log.md.
- Exact-SHA AdGuard config-security run #46198464364 on 10b2: launcher `sh -n` passed; secret-config, workdir, resolver, lock, redirect and selector subtests passed; the combined detached-startup postcondition block failed. Process inventory #46198464369 and AI handoff #46198464362 passed. XY-C1 #46198464511 was still in progress.
- Failure diagnosis: the pre-existing fake pidof returned ABSENT for `stopped` but left a fake numeric procfs directory from the immediately preceding intentionally stuck-daemon test. The new complete procfs scanner correctly sees that directory as an extant candidate; the old pidof-only logic had hidden the stale fixture inconsistency.
- Corrected the pidof test double so a declared `stopped` state removes the fake process directories before returning status 1. This makes the fake procfs inventory agree with the modeled process state; it does not weaken the production scanner. The fixture-only change needs exact-SHA reruns.
- No local test execution or physical-router behavior is claimed.

---

## 2026-11-28 — Require complete procfs inventory for AdGuardHome lifecycle state

- Base main SHA: c2358f4e8a721284fac4f0f9d07fc0070408b0c0; result: THIS COMMIT. Changed AdGuardHome launcher, shell regression, source-contract checker, SESSION_HANDOFF.md and dev_log.md.
- Confirmed lifecycle flaw: adg_process_state() trusted pidof as exhaustive and used a readable /proc/1/stat file as proof of ABSENT. If BusyBox pidof omits a live AdGuardHome PID, start can launch a duplicate and stop can remove resolver/firewall state while the existing daemon remains active.
- Added complete numeric procfs enumeration. Every visible numeric PID must have a valid single-line stat whose embedded PID matches its directory; task state and start_time are validated. Only comm=AdGuardHome candidates proceed to exact executable/config/workdir argv and start_time identity checks.
- pidof is now a validated hint/candidate cross-check, not an authoritative inventory. Failed/partial directory listing, missing/malformed numeric stat, unreadable matching executable/argv, or PID replacement between stat and identity inspection is UNKNOWN. ABSENT requires two complete scans.
- Added shell regressions for a live daemon omitted by pidof, a numeric proc directory with missing stat and partial ls output. Tests assert duplicate-start refusal and PID-scoped TERM of the procfs-discovered process.
- Parent c2358f4 AI handoff #46198089703 completed SUCCESS after the literal one atomic main commit wording was restored. Parent 6479f03 Process inventory #46197993339 and Process lifecycle #46197993453 completed SUCCESS; parent XY-C1 #46197993295 remained in progress at last observation. This source slice's exact-SHA tests are pending; no local or physical-router validation is claimed.

---

## 2026-11-28 — Restore exact atomic-commit wording required by AI handoff gate

- Base main SHA: 6479f037ec126cb7b1c70cc2bdfc25c8352ec4d0. No source change; repaired SESSION_HANDOFF.md wording and recorded the gate failure here.
- Exact AI handoff run #46197993367 failed because the handoff's execution section described creating one complete tree and one commit but did not contain the validator's required literal phrase "one atomic main commit". Updated the cross-session rule to state that phrase and retain the non-force/expected-SHA and no-partial-commit constraints.
- On SHA 6479f03, the caller-PID regression's shell syntax and shared process lifecycle test steps passed in process lifecycle run #46197993453; that broad job remained in progress at the time of this correction. The process inventory run #46197993339 and XY-C1 run #46197993295 also remained in progress. iperf3 #46197993288, DNS Forwarder #46197993282 and DDNSTO #46197993290 completed SUCCESS. The failed AI docs gate must pass on this correction's exact SHA.
- No local shell test or target firmware build was run in the API-only session. Physical-router verification is NOT VERIFIED.

---

## 2026-11-28 — Exclude the caller PID from procfs process-pattern matches

- Base main SHA: 3bd07f61726594745185a412b7a9554548088456. Updated trunk/user/shared/scripts/process_lifecycle.sh and trunk/user/shared/tests/process_lifecycle.sh, plus SESSION_HANDOFF.md and this log.
- Review found a mismatch between process discovery paths: pl_process_pattern_state() rejected its own PID in pgrep output, but when pgrep returned ABSENT the procfs fallback scanned every command line, including the calling shell. If that shell's argv happened to contain the searched pattern, the fallback could falsely report a package client as RUNNING and prevent a safe lifecycle transition.
- The fallback now validates the caller's /proc stat record as before, then excludes PID $$ from command-line matching. Added a fake-procfs regression where the caller cmdline contains /usr/bin/ipkg.sh while pgrep reports ABSENT; the expected state remains confirmed ABSENT.
- The process-lifecycle workflow already watches both changed source/test paths. Exact-SHA run is pending at commit creation. Parent 3bd07f6 Switch CLI #46197352482, AI handoff #46197352497, Process inventory #46197352487 and NVRAM audit #46197352485 passed; parent XY-C1 #46197352507 was still at Build XY-C1 (TRX/artifact pending).
- No local checkout: shell regression and firmware build are NOT RUN locally. Physical-device behavior NOT VERIFIED.

---

## 2026-11-28 — Pair QDMA TSO page mappings with descriptor lifetime

- Base main SHA: 4cce4e33d2330a4c9a048c3601a756ea6a9e1691; result: THIS COMMIT. Changed raether_qdma.c, raether.h, raeth_qdma_tx_map_rollback_policy.h, its C regression/source checker, XY-C1 input filters, SESSION_HANDOFF.md and dev_log.md.
- Confirmed DMA API lifetime gap: QDMA TSO mapped skb page fragments with dma_map_page(), but successful transmissions had no matching dma_unmap_page() during TX completion or teardown. MIPS dma_unmap_page() must be paired with dma_map_page() for platform/DMA-ops post-DMA handling and DMA-debug accounting, even where a platform-specific unmap hook is empty.
- Added per-descriptor sidecar metadata containing the exact DMA address, length and ownership flag. Successful maps are recorded before descriptor staging; metadata collision reaps any stale slot record and the current map, then aborts.
- Rollback now takes/unmaps sidecar records instead of reconstructing the DMA tuple from descriptor bitfields. Completion housekeeping takes and clears the NDP-reached descriptor record before skb cleanup/free-list reuse. TX teardown drains outstanding records after close/reset and before freeing the TXD ring or skbs, then frees the sidecar.
- Added GNU89 regression cases for tuple retention, take-once behavior, duplicate/zero-length rejection, valid zero DMA address and slot reuse; source assertions cover sidecar allocation failure plus rollback/completion/teardown unmap ordering. XY-C1 path filtering now includes raether.h.
- Exact-head Switch CLI and AI handoff runs for this source slice are pending at commit creation. XY-C1 #46196540846 on older SHA 15aaad4 was still at Build XY-C1 at its last observation; NVRAM #46196540894 on 15aaad4 passed. No local kernel/firmware build is claimed; L3/L4 remain unverified.

---

## 2026-11-28 — Correct QDMA checker parser ordering and handoff section contract

- Base main SHA: 66bfd4c039ddd9f476ae1e8e832b540e12175121; result: THIS COMMIT. Changed scripts/check_raeth_qdma_tso_map_rollback.py, SESSION_HANDOFF.md, and dev_log.md; no production source changed.
- Exact Switch CLI run #46196787568 failed after the QDMA rollback GNU89 ASan/UBSan executable and earlier RAETH source checks passed. The newly inserted parser fixture executed before function_body was defined and raised NameError. Rewrote the checker in definition-before-use order and added a C-aware scanner that masks comments and string/character literals without shifting source offsets or line endings; fixture covers braces in all three non-code forms.
- Exact AI handoff run #46196787537 failed only because the handoff heading was written as '## Active engineering task' rather than the required literal '## Active task'. Restored the exact contract heading. The earlier exact Switch CLI run #46196540844 on parent 15aaad4 failed before this parser correction on braces inside commented code.
- XY-C1 run #46196540846 on 15aaad4 was still building XY-C1 at checkpoint; Verify TRX and artifact upload were pending. NVRAM run #46196540894 on 15aaad4 completed SUCCESS. Neither result is transferable to this new SHA.
- No local checkout or local C/kernel build is available in this session. Exact-head Switch CLI and AI handoff checks must pass before treating the QDMA rollback slice as verified. L3 requires Build XY-C1, Verify TRX and artifact upload on one identical SHA; L4 physical-router testing remains NOT VERIFIED.

---

## 2026-11-28 — Make QDMA TSO source checker brace-aware

- Base main SHA: 15aaad4c7c215e2d66b4551b572ea2eccc9afb4e; result: THIS COMMIT. Changed scripts/check_raeth_qdma_tso_map_rollback.py, SESSION_HANDOFF.md, and dev_log.md; no production source changed.
- Exact Switch CLI run #46196540844 checked out the exact 15aaad4 head. The GNU89 ASan/UBSan rollback-policy executable and preceding RAETH source contracts passed, then the source checker failed while extracting ei_qdma_start_xmit(): a commented-out if (...) { was counted as a real brace, so the function parser reported an unterminated function. This is a checker false negative, not a compiler or runtime source failure.
- Updated function extraction to mask C block/line comments and string/character literals while preserving offsets/newlines, then locate braces only in code. Added a focused parser fixture with brace characters embedded in comments.
- Exact-head Switch CLI rerun and XY-C1 run #46196540846 are pending for the corrected source-contract commit; NVRAM audit #46196540894 on parent 15aaad4 was in progress at checkpoint. Previous 15aaad4 Switch run was FAIL; no L3 claim for current TSO work. Parent 9a89a0d remains L3 verified.
- Local compile/test NOT RUN because this session has no local checkout. Physical-router validation NOT VERIFIED. Next source task remains successful QDMA TSO page-map lifetime: pair successful map calls with descriptor-completion and teardown unmaps, after confirming stop/reset contract.

---

## 2026-11-28 — Fail closed on QDMA TSO fragment DMA-map errors

- Base main SHA: `9a89a0dd330593e611fe0a6086195bfd04d608bc`; result: THIS COMMIT. Changed `raether_qdma.c`, added a descriptor-ordinal rollback policy/header regression and source checker, wired Switch CLI host CI and XY-C1 production-input filtering, and refreshed handoff/log state.
- Confirmed defect: `rt2880_qdma_eth_send_tso()` logged a failed `dma_map_page()` but continued to write the invalid mapping into the descriptor and could publish an incomplete chain. Since QDMA TSO descriptors are staged until tail publication, mapping failure can be unwound before hardware sees the chain.
- On failure, the new rollback unmaps only previously successful fragment chunks, skips linear and failed descriptors, clears all reserved skb markers, restores the per-ring free-list head/count and returns `-EIO`. The xmit wrapper increments `tx_dropped` and frees the skb exactly once.
- Added a shared descriptor-ordinal policy and GNU89 regression for first-map, linear-only, partial and multi-chunk failure shapes; a source checker verifies the error branch, mapping cleanup, free-list restoration, publication ordering and xmit drop path. Switch CLI runs the host regression under ASan/UBSan; XY-C1 path filters track the new production header.
- Parent QDMA idle commit `9a89a0d` is fully validated: Switch CLI `#46195097208`, AI handoff `#46195097224`, Process inventory `#46195097227`, NVRAM audit `#46195097332`, and XY-C1 `#46195097205` all SUCCESS on the exact SHA. XY-C1 Build, TRX verification and artifact upload passed; artifact ID `15283731502`.
- No local checkout exists; no local compile is claimed. Exact-SHA validation for THIS COMMIT is pending. Physical hardware remains NOT VERIFIED.
- Successful-path QDMA mapping lifetime is a distinct follow-up: inspect target MIPS DMA ops and TX completion before changing the current no-explicit-unmap path.

---

## 2026-11-28 — Bound RAETH QDMA DMA-idle startup polling

- Base main SHA: `6ffb1ac058fdcf652d8ef606448c4df04418945a`; result: THIS COMMIT. Changed `raether_qdma.c`, added a shared QDMA idle policy/header regression and source contract checker, wired Switch CLI host CI and XY-C1 production-input filtering, and refreshed handoff/log state.
- Concrete fault: `fe_qdma_wait_dma_idle()` used `while (1)` and continued forever when `RX_DMA_BUSY` or `TX_DMA_BUSY` remained asserted. Unlike its PDMA counterpart, it had no timeout. Both `ei_init_qtx_prx()` and `ei_init_qtx_qrx()` call it during initialization and already propagate a nonzero result before RX allocation.
- The new policy caps polling at 1000 reads, checks both busy bits, and returns `-ETIMEDOUT` with the last QDMA_GLO_CFG value logged. Added a GNU89 status/timeout-boundary regression and source checker for the finite loop plus both caller error paths. Switch CLI runs the host test under ASan/UBSan; XY-C1 path filters include the production policy header and driver.
- No local checkout is available, so no local compile is claimed. Exact-SHA Switch CLI and XY-C1 actions for THIS COMMIT determine host/firmware status; no device behavior is claimed.
- AI handoff run `#46194466775` on parent `6ffb1ac` is SUCCESS. WAN DHCP regression `#46194202250` on `6b2c218` is SUCCESS. Product Build run `#46194049713` on `f5f67d2` remained IN_PROGRESS at last observation; docs-only XY run `#46194202225` on `6b2c218` skipped Build/TRX/artifact and is not L3.
- PR #1 closed/unmerged preservation inventory is complete: all implementation/test/workflow/checker paths are represented on main; stale PR documentation was not ported. Next candidate after this bounded wait: map QDMA TSO fragment `dma_map_page()` error handling and matching unmap/lifetime.

---

## 2026-11-28 — Complete handoff execution contract and correct current validation state

- Base main SHA: `a532375c46e0ccb86cc03f7a8553801062d81f01`; this is a documentation checkpoint correction.
- AI handoff run `#46194342589` on `a532375c` failed because the handoff lacked the exact required phrase `Before context exhaustion`. The handoff now contains that phrase alongside the mandatory accuracy-checkpoint and one-atomic-main-commit wording.
- WAN DHCP exact-head run `#46194202250` on `6b2c218` PASS. Process lifecycle `#46194049649` and Process inventory `#46194049706` on production SHA `f5f67d2` PASS.
- XY-C1 run `#46194049713` on production SHA `f5f67d2` was still IN_PROGRESS at Build XY-C1 at last observation. XY run `#46194202225` on `6b2c218` is not L3 evidence because Build, TRX and upload steps were SKIPPED by path filtering.
- PR #1 preservation inventory is complete. Next source task after active CI gates: inspect RAETH DMA/RX descriptor ownership for a concrete reliability defect; no code change until the unsafe path is demonstrated.
- Backup `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-11-28 — Handoff contract and LAN DHCP verification checkpoint

- Base main SHA: `6b2c218b3e72ededbc663c75970dc97b837dfcb2`; result: THIS COMMIT.
- WAN DHCP run `#46194202250` on exact SHA `6b2c218` is SUCCESS. Its GNU89 DHCP lease policy step and full LAN source checker completed successfully, validating malformed DNS/WINS/domain recovery.
- AI handoff run `#46194202206` on exact SHA `6b2c218` failed because the handoff expressed the commit rule without the exact contract phrase `one atomic main commit`. This update adds the explicit wording.
- XY-C1 run `#46194202225` on exact SHA `6b2c218` remained IN_PROGRESS at last observation. Prior `f5f67d2` XY-C1 run `#46194049713` also remained IN_PROGRESS at last observation; no Build/TRX/artifact completion is claimed.
- PR #1 closed/unmerged preservation review is complete: every non-document implementation/test/workflow/checker file is present on main; PR-only documentation snapshots are stale and were not ported.
- The next engineering task after exact-head verification is the unreviewed RAETH DMA/RX path. Do not repeat USB storage/hotplug, LAN optional-field, or PR #1 audits.

---

## 2026-11-28 — Correct LAN DHCP checker whitespace and handoff gate

- Base main SHA: `f5f67d2dc299adb1bf532880aa0f6e8d79feb2c3`; result: THIS COMMIT. Only `scripts/check_lan_dhcp_deconfig.py`, `SESSION_HANDOFF.md` and `dev_log.md` change; no production source changes.
- Exact-head WAN DHCP run `#46194049694` compiled and ran the new GNU89 DHCP regression successfully (`DHCP lease input policy regression: OK`), then failed because the source checker expected compacted arguments without spaces while `compact()` normalizes whitespace to one space. Corrected the assertion to match actual normalized text.
- Exact-head AI handoff run `#46194049555` failed because the handoff used an equivalent but non-literal checkpoint description; the checker requires `The checkpoint is mandatory; a document edit is conditional.` The exact contract sentence is now present.
- The exact-head Process run `#46194049649` and XY-C1 run `#46194049713` were still IN_PROGRESS at last check. Recheck them and the follow-up SHA; do not call any overall workflow or firmware result PASS prematurely.
- PR #1 is closed and unmerged, but its 10 non-document implementation/test/workflow files are all present on main. The two Makefiles are identical; main's other copies include the HMAC EVP_MAC helper, process-argument privacy test, CA bootstrap test and workflow/checker, with later hardening/extensions. The old PR roadmap/handoff/log snapshots are stale and should not be ported.

---

## 2026-11-28 — Preserve last-known-good LAN DHCP optional values

- Base main SHA: `5392b2c6fdeaf23d52b79579f5fbca4dbfad6db5`; result: THIS COMMIT. Changed `trunk/user/rc/src/net_lan.c`, `trunk/user/rc/src/tests/dhcp_lease_policy.c`, `scripts/check_lan_dhcp_deconfig.py`, `SESSION_HANDOFF.md`, and this log.
- Confirmed LAN DHCP callback defect: malformed non-empty DNS/WINS/domain options were sanitized to empty and published, erasing previously valid values during bound/renew despite the shared policy requiring malformed candidates to retain a valid prior value. Wired that policy into all three LAN option paths. Missing or valid-empty options still withdraw; invalid prior snapshots are never carried forward.
- Added GNU89 policy cases for malformed DNS/WINS/domain values, valid replacement, explicit withdrawal and corrupt prior values; extended the LAN production source contract to require all three selection callsites and prior-value validation.
- Local compile/test NOT RUN (API-only session with no local checkout). On exact SHA `f5f67d2`, the GNU89 DHCP lease regression compiled and printed `DHCP lease input policy regression: OK`; WAN run `#46194049694` then failed only in the new checker because its matcher ignored `compact()`'s normalized spaces. AI handoff run `#46194049555` failed because the handoff omitted the exact sentence required by the documentation contract. Both non-production false negatives are corrected in the follow-up; XY-C1 `#46194049713` and Process `#46194049649` were IN_PROGRESS at last check. L3 and physical-router L4 are not claimed.
- Existing workflow path filters cover all changed production/test/checker paths; no filter update was necessary.

---

## 2026-11-28 — Harden USB storage hotplug and automount boundaries

- SD/MMC removal now queues the global eject worker only for canonical whole-disk names; MMC boot0/boot1/RPMB/GPP and partition nodes are excluded. SD partition-base derivation is validated before tuning/mount, rejecting malformed identities such as `sda1x2` → `sda1x`.
- Replaced permissive mdev action handling with exact `add`/`remove` parsing across all six USB and two storage handlers. Unknown/case-variant/empty actions fail closed before side effects; WDM rejects before QMI client identity unlink. Added GNU89/Werror/ASan/UBSan parser regression and source-order contracts.
- Automount placeholders are limited to one direct child below trusted `/media`, reject symlinks/non-directories/nested paths and are forced to mode 0700 under umask 077. FAT/NTFS/ext checker output now uses private mktemp files and safely publishes final result names without following attacker-created /tmp symlinks. PID 1 mounts /media tmpfs with mode 0755 and enforces the mode before `mdev -s`, preventing unprivileged mountpoint precreation.
- Atomic source commits: `d527dd2`, `9a699d8`, `b8d38e5`, `41070ad`, `40f2a7f`, `c36d560`, `f9ea52b`, `817b3aa`, `beecbd8`, `9d25d83`, `3693c17`; a concurrent checker correction `1f4e567` was retained. XY-C1 trigger correction `e373a44` adds the strict action policy header to the firmware path filter.
- Exact Actions: storage hotplug `#46192825342`, Process lifecycle `#46192825367`, WebDAV `#46192825349`, HTTPD `#46192825322`, and Process inventory `#46192825353` PASS on production source SHA `3693c17b6b0826ee80a155cac20e1bc180eed17e`. On current main `e373a443bdbf2d283cd8622f2af7fe5829d4f859`, AI handoff `#46192972684` and Process `#46192972690` PASS; XY-C1 `#46192972688` was IN_PROGRESS with Build still running and TRX/artifact pending at checkpoint.
- No physical-router or modem hardware L4 test was performed. The current exact-head firmware build must not be reported successful until Build, TRX and artifact upload all pass.

---

## 2026-11-28 — Shell process identity hardening across userland

- Fixed a lossy argv parsing flaw shared by shell lifecycle helpers: `/proc/PID/cmdline` separates arguments with NUL, but converting NUL to LF and then matching lines is ambiguous if one argv element itself contains LF. That could let a decoy process spoof an exact script path or role/config argument and be signalled or counted as the managed daemon.
- Added pre-conversion embedded-LF rejection and regression/static checks for ZeroTier (`598f98c37a644cc7a6fdb85c5a39357fbd8ca70e`), Adbyby (`9070b55cea564121b651d59d5011cb40e8093734`), SmartDNS (`50f2b5c4f8e418d67e229f428501ac7c76c13064`) and Shadowsocks (`2f73e7e598c8c08f6011645dfcf44034f99a0d91`). AliDDNS received the same argv guard plus UNKNOWN handling for live unreadable cmdline and robust PID-stop revalidation; its commit family is `aeb89f8f1eb88f99e64be2ca5231d860df92dfbb`, `511b13ca7764db2615f0ac0986482cf946cc50a7`, `d3973822a7adbf48b5c59acd27fcb27f95df0637`, `fe4870012eafcfc1d11dd50c20af4d6ac4ed47ff`, `d1dbc81ac682ed67277af4eddb855e374abe540d`.
- Exact-SHA CI: AliDDNS lifecycle #46185602590 PASS; ZeroTier #46186148540 and process inventory #46186148523 PASS; Adbyby #46186789715, process inventory #46186789824, process fail-closed #46186789746, HTTPD auth #46186789802 and DNSMasq lifecycle #46186789702 PASS; SmartDNS #46186952078 and process inventory #46186952057 PASS; Shadowsocks #46187407375 and process inventory #46187407273 PASS.
- XY-C1 on current source SHA `2f73e7e598c8c08f6011645dfcf44034f99a0d91` remained IN_PROGRESS at last query (#46187407301): Build XY-C1 in progress; TRX verification and artifact upload pending. Earlier exact-source XY-C1 passed on `fe4870012eafcfc1d11dd50c20af4d6ac4ed47ff` (#46185551948) and `598f98c37a644cc7a6fdb85c5a39357fbd8ca70e` (#46186148553).
- Investigated USB modem hotplug TTY/NET removal ordering but did not prove a defect; no speculative source edit was made. Next inspect the implementation of `get_usb_modem_wan_status()` relative to metadata removal before considering an ordering change.
- No local host tests, local firmware build or physical-router validation were run; only the recorded GitHub Actions results are verified.
- Current main before this documentation checkpoint: `2f73e7e598c8c08f6011645dfcf44034f99a0d91`; backup branch remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-11-28 — DHCP rollback, udhcpc expiry, and WAN build correction

- Fixed cross-callback DHCP NVRAM rollback by snapshotting the exact failed tuple under the original transaction and rejecting recovery if any field changed before reacquiring the lock. Covered LAN DHCP, PPP WAN, WAN DHCP and IPTV/deconfig; added regression coverage for a newer lease overlapping old/candidate values.
- Fixed udhcpc failed event-script handling when script runtime crosses the active lease expiry. The client now deconfigures and returns to discovery rather than retrying with an expired address; tests cover inclusive expiry and monotonic wraparound.
- Corrected REQUESTING/ARP source-check expectations and updated the storage hotplug workflow call-site count to the actual twelve production references.
- Removed a duplicate `wan_dhcp_bound_snapshot_add()` definition in `net_wan.c` which blocked the XY-C1 C build, and added a single-definition source assertion.
- Commits: `767cf5d87860707bed5ce44388f9c189ffcd4fbc`, `3aeda2750fcf92c519b61c5b742ea0df05c7bda3`, `efbd8b93ed6101605d012ad9605ebf78c1cc82b0`, `8268d331f8b001b7750b3a653f2a626a5f9ef42d`, `7673fcd2967ef0400b258fc599440b6fa02894ce`, `b8dba3024bc8a002d24d9536abc059aeed0c6890`, `05f7252d2205daae2b778dc390dee8ffedf91053`.
- CI: WAN DHCP callback and WAN deconfig/route checks passed on `3aeda2750fcf92c519b61c5b742ea0df05c7bda3`; udhcpc script-status passed on `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`. The XY-C1 run on `8268d331f8b001b7750b3a653f2a626a5f9ef42d` failed while the duplicate helper existed; exact-SHA verification after its removal is still required. See `SESSION_HANDOFF.md` for current run IDs and the next task.

## 2026-11-28 — Close XY-C1 L3 for current source and confirm handoff contract

- XY-C1 Firmware Validation run #46169863881 completed SUCCESS on exact production/source SHA a3d886abb7a8283c54f7d4af86208e4d38de9c01. Build XY-C1, Verify TRX output and actions/upload-artifact all completed SUCCESS. This closes L3 for the current source tree; physical-router L4 remains NOT VERIFIED.
- Exact documentation-only handoff validation run #46170671298 completed SUCCESS on main SHA 12fd0c29b2a596ecdc38af0e4dfcc4db6dc4ff53. The earlier #46170447735 failure was fixed by matching the validator's exact lowercase atomic-commit phrase; the corrected rerun #46170541291 also passed on 3485a586.
- Main source changes remain those recorded above; current descendants 94eade28, 3485a586 and 12fd0c29 change only SESSION_HANDOFF.md and dev_log.md. No production source change occurred after the a3d886ab firmware build, so the L3 result remains applicable.
- The LAN DHCP leasefail/NAK stubs and BusyBox NAK transition were inspected; they are advisory/logging hooks while BusyBox owns deconfiguration/retry. No concrete defect was demonstrated in those stubs, so no speculative change was made. The end-to-end LAN bound/renew callback and lease-timer failure path remains the next focused candidate.
- Parent main SHA: 12fd0c29b2a596ecdc38af0e4dfcc4db6dc4ff53; result: THIS COMMIT.
- Exact first action: inspect the state transaction in net_lan.c::udhcpc_lan_bound against BusyBox dhcpc.c script-failure/lease-expiry retry transitions. Prove a concrete mismatch before altering behavior; then add a regression and perform the exact-SHA test/commit/Actions loop.

---

## 2026-11-28 — Fix NVRAM profile table-key allowlist and latch WAN DHCP retry intent

- Found a profile-restore allowlist bypass in trunk/user/nvram/src/nvram.c: is_sys_param() used strstr(profile_key, table_default), so a key such as evil_vts_port_x0 or vts_port_x0_evil could match a privileged table prefix. Replaced it with a bounded grammar: exact table key or exact table prefix plus one or more decimal digits. Added GNU89 unit cases for valid indexed names and adversarial substring/malformed names; added source-contract checks in scripts/check_nvram_transaction_boundary.py.
- Exact fix history: ece26900a4222fea00df67e7e22bf5446ce35f5e introduced the matcher; exact NVRAM/HTTPD checks then exposed an over-escaped C NUL literal ('\\0', a multi-character constant). Corrected that literal and its checker contract in cc4a1f0e8c89d13e449c0a461af765181f78c11b. The first correction commit accidentally omitted the base tree; immediately restored the complete repository tree in a3d886abb7a8283c54f7d4af86208e4d38de9c01 with the corrected policy/checker overlaid. Compare ece26900...a3d886ab shows only those two files modified. Root contents and trunk/user/uqmi/data/gen-code.pl mode 100755 were verified in the restored tree.
- Separate WAN defect: udhcpc_bound() and udhcpc_viptv_bound() previously mutated interface/routes before persisting retry intent. Added a preflight that latches all three retry markers before any network mutation and aborts without changing the current network state if a marker cannot be written. Added policy/unit regression coverage and the WAN callback checker/workflow. Production commit d3f2df55e178e963ce18bd7052f49c3c0cb6b441; checker/test correction 4d4f92ee5fcfbb2b221dafbdabcf300ad3a560ee; push/PR filter completion c1cf294e20e8ce1eebd63276ced4e92750998a99.
- Corrected current-source exact-head Actions on a3d886ab: NVRAM transaction #46169863993 PASS; profile durability #46169863880 PASS; HTTPD security #46169863888 PASS; USB modem/QMI/WMS #46169862694 PASS; WAN DHCP #46169862583 PASS; Process inventory #46169862509 PASS; AI handoff #46169862597 PASS. Initial NVRAM/HTTPD failures #46169563996/#46169564038 were caused by the over-escaped literal and are superseded by the corrected SHA results.
- XY-C1 run #46169863881 was still IN_PROGRESS at checkpoint: prerequisite host checks passed, Build XY-C1 was running, TRX and artifact upload pending. Do not claim L3 until all are successful on a3d886ab. Earlier WAN exact-source XY run #46168950571 passed Build/TRX/artifact; SmartDNS production source XY run #46167232588 passed. DNSMasq #46167655699 and AI handoff #46167655697 passed on 9e6c3df5.
- No local build/test was run in this GitHub-API-only session; the cited checks are GitHub Actions results. Physical router L4 remains NOT VERIFIED.
- AI handoff run #46170447735 on documentation SHA 94eade28 failed because the validator checks the exact lowercase phrase one atomic main commit; the previous sentence began with uppercase One. Corrected the canonical rule wording in 3485a586; exact-doc AI rerun #46170541291 then PASSED.
- Parent main SHA: a3d886abb7a8283c54f7d4af86208e4d38de9c01; result: THIS COMMIT.
- Exact first action: poll XY-C1 run #46169863881 on the exact a3d886ab SHA; diagnose any failure or record L3 only after Build, TRX and artifact upload PASS. Then investigate LAN DHCP leasefail/renew/NAK/deconfig only if a concrete transition defect is demonstrated; do not change the advisory leasefail behavior speculatively.

---

## 2026-11-28 — Close SmartDNS redirect-reconciliation L2 validation

- Exact DNSMasq lifecycle run #46167655699 and AI handoff run #46167655697 both completed SUCCESS on main SHA `9e6c3df539604df9ac41905486b50a9c39724370`. All shell regression steps, source-contract assertions and handoff-document checks passed after the shell-comment parser correction.
- The production SmartDNS change remains `b13ebe5df8506fee36987e928cc32a0969fb47e3`; later descendants through `9e6c3df539604df9ac41905486b50a9c39724370` only adjust checker/handoff/log. XY-C1 firmware run #46167232588 is still `IN_PROGRESS` on the exact production source SHA; L3 remains pending until Build, TRX and artifact upload complete.
- LAN DHCP leasefail/live lease transitions remain a roadmap follow-up, but this focused review found no new defect to justify changing the explicitly advisory `leasefail` callback.
- Hardware DNS traffic and physical router L4 remain NOT VERIFIED. No local build/test command was run in this API-only session.

---

## 2026-11-28 — Restrict source comment parsing to shell syntax

- Exact DNSMasq run #46167519858 on `56a081a` again passed the complete SmartDNS shell regression suite, then the Python checker failed while parsing `smartdns_config_publish_deduplicated`.
- The previous generic scanner treated the valid shell glob pattern `*/*` as the start of a C block comment (`/*`). The function-body parser is used on shell sources, so C/C++ comment skipping was unnecessary and incorrect. It now skips only unquoted shell comments beginning with `#`, while leaving glob tokens untouched.
- Exact AI handoff #46167519851 PASS on `56a081a`. Exact-head DNSMasq and AI reruns are required for this correction. Local Python/shell execution NOT RUN.
- Parent main SHA: `56a081a8869d2b0aeaa6077bd73c79deb0065992`; result: THIS COMMIT.

---

## 2026-11-28 — Fix newline scanning in SmartDNS comment-aware checker

- Exact DNSMasq run #46167387634 on `f989bde` passed every SmartDNS shell regression, including redirect reconciliation, then the Python checker failed at `smartdns_dnsmasq_ensure_stage_separator`.
- The comment-skipper added in `f989bde` searched for literal backslash+n instead of a newline because the Python source literal was over-escaped. It therefore skipped from the first shell comment to end-of-file. Both line-comment branches now search for an actual newline.
- Exact AI handoff #46167387655 PASS on `f989bde`. The corrected checker requires another exact-head DNSMasq/AI run. Local Python execution NOT RUN.
- Parent main SHA: `f989bde7bae783e11aa9f54e3155121b784da6a1`; result: THIS COMMIT.

---

## 2026-11-28 — Make SmartDNS source-contract parser comment-aware

- DNSMasq lifecycle run #46167232557 on `b13ebe5` executed every SmartDNS shell regression successfully, including the four new redirect-reconciliation cases, then failed in `check_smartdns_dnsmasq_config.py` because its generic function-body scanner treated the apostrophe in a shell comment ("Change_iptable's") as an opening quote and reported an unterminated function.
- This was a checker parsing defect, not a SmartDNS runtime/test failure. The scanner now skips C block comments, C++ line comments and shell/preprocessor-style comments before balancing quotes/braces.
- Exact AI handoff run #46167232634 PASS on `b13ebe5`. USB storage, Process inventory and XY-C1 runs were still pending at the last status check. This checker correction requires exact-head DNSMasq and AI reruns.
- Local checker execution NOT RUN in this GitHub-API-only session.
- Parent main SHA: `b13ebe5df8506fee36987e928cc32a0969fb47e3`; result: THIS COMMIT.

---

## 2026-11-28 — Reconcile saved SmartDNS redirects before restart

- A SmartDNS restart persisted the new redirect mode/port but only added mode-2 firewall rules when the previous mode was not 2. A mode-2 port change (or TCP/IPv6 listener change) therefore left the old rule set active; a mode-2 to non-redirect transition also failed to remove it. The next stop used the newly saved port and could not remove rules targeting the old port.
- Added a saved-state reconciliation step before stopping the old daemon or replacing the saved tuple. It removes all possible mode-2 rules on every mode-2 restart, and removes mode-1 rules when leaving that mode. Only successful cleanup clears the previous-mode marker so the desired mode-2 listener set is reinstalled. A failed/unknown delete leaves the old saved state and running daemon intact for retry.
- Added shell regressions for 6053→5353, mode-2→mode-1, mode-1→mode-2, and a deletion failure; the source checker verifies reconciliation occurs before daemon stop and state replacement.
- Local shell execution NOT RUN in this GitHub-API-only session. The DNSMasq lifecycle workflow must pass on the resulting exact SHA; runtime router DNS ownership / physical L4 remain NOT VERIFIED.
- Previous main SHA: `191875127d08cc8ba99e0e969efeba6e974b56ce`; result: THIS COMMIT.

---

## 2026-11-28 — Match the case-sensitive atomic handoff rule

- Exact AI handoff run #46166377809 on `fcc4a0a` failed with: `handoff is missing cross-session execution rule: one atomic main commit`. The handoff contained “One atomic…” with an uppercase O; the validator checks the required literal case-sensitively.
- Changed the rule's initial capitalization to the exact required token. Also recorded that NVRAM audit #46166255407 passed and XY-C1 workflow #46166255402 completed host-only with Build/TRX/artifact steps skipped; no L3 firmware validation is claimed.
- Exact-head AI validation is required after this correction.
- Parent main SHA: `fcc4a0ab5fcec835a30b8fa5e0bd86df0af16c66`; result: THIS COMMIT.

---

## 2026-11-28 — Restore mandatory end-of-session handoff contract

- Exact AI handoff run #46166255470 on `146f5c8` failed because the current handoff had replaced the validator-required `Mandatory handoff checkpoint` and `Cross-session execution mandate` sections with a short “Execution contract”.
- Restored the mandatory accuracy checkpoint, no-op protection, atomic complete-tree commit rule, expected-SHA non-forced update, PASS/FAIL/PENDING loop and verification honesty. No source behavior changed.
- On parent `146f5c8`, NVRAM profile #46166255440, HTTPD #46166255377 and Process inventory #46166255445 passed; AI failed solely on the handoff contract. NVRAM transaction audit #46166255407 and XY-C1 #46166255402 were pending at the last check.
- Exact-head AI validation is required for this repair.
- Parent main SHA: `146f5c8adca30ff4ac1ad37db6d5a68dfaae04a0`; result: THIS COMMIT.

---

## 2026-11-28 — Correct NVRAM profile directory-fsync regression fixture

- Exact-head NVRAM profile workflow #46166058191 and HTTPD security workflow #46166058223 both reached the new host test, then failed because the second test case retained the prior directory-fsync counter. Reset all injected fault state before the new-target case.
- Exact-head AI handoff #46166058167 independently failed because the new roadmap line pushed the document to 131251 bytes (>131072). Removed the redundant roadmap entry; the detailed change and validation remain in dev_log.md and SESSION_HANDOFF.md.
- Process inventory #46166058183 PASS. NVRAM transaction audit #46166058234 and XY-C1 #46166058296 were still in progress at checkpoint.
- Local execution NOT RUN; rerun exact-head profile, HTTPD, AI, NVRAM audit and XY-C1 checks after this correction.
- Parent main SHA: `2cf0b5d2b9414a285d7e76bfd8bd22b335c9b7e6`; result: THIS COMMIT.

---

## 2026-11-28 — Sync the NVRAM profile directory after atomic rename

- The NVRAM profile publisher fsynced and closed its private staging file, then renamed it over the target and returned success without syncing the containing directory. A completed nvram save could therefore lose the new directory entry after sudden power loss even though the file contents had been synchronized.
- Added a bounded-EINTR fsync helper and a containing-directory sync after successful rename. Parent-directory sync errors now return failure rather than claiming a durable save; the already-renamed complete file remains visible because no rollback snapshot exists.
- Extended the GNU89/Werror/ASan/UBSan host regression to assert both file and directory fsyncs, inject a directory-only EIO, and verify that the error is surfaced after atomic publication. Added a push/PR workflow for the NVRAM source subtree.
- Local execution NOT RUN in this GitHub-API-only session. Exact-head profile durability Actions pending; this is an L2 regression candidate, not a firmware or hardware verification.
- Parent main SHA: `36dd2270def0044528223a2bf9c63b5b378bc323`; result: THIS COMMIT.

---

## 2026-11-28 — Restore executable mode on QMI code generator

- Exact XY-C1 firmware runs #46164684483 (`7d67423`) and #46164829528 (`c6d166e`) both compiled uqmi core sources and then failed at `data/gen-code.pl: Permission denied`. This was not a C compile error: the complete-tree update had recreated the edited Perl generator as mode `100644`, while the Makefile invokes it directly as an executable.
- Restored `trunk/user/uqmi/data/gen-code.pl` to mode `100755` without changing its blob content. This preserves its interpreter shebang and the build's direct invocation contract.
- Exact-head USB and AI checks on `ba732e5` both passed (#46165254614 and #46165254612). The XY-C1 workflow did not trigger on that docs/workflow-only follow-up. This mode-restoration commit must receive fresh XY-C1 Build/TRX/artifact validation.
- Local full firmware build NOT RUN in this API-only session. The prior XY failure is diagnosed from the job log; no firmware artifact is claimed.
- Parent main SHA: `ba732e53204f690d799e971e32419ce70a8a3579`; result: THIS COMMIT.

---

## 2026-11-28 — Correct WMS source-contract function boundary

- Exact USB run #46165058741 reached and passed every QMI/WMS regression, including the new odd/even semi-octet test and all WMS byte-layout source assertions through production call-site validation.
- The final Python checker then raised `ValueError: substring not found` because it tried to locate a later `#define cmd_wms_` after `cmd_wms_send_message_prepare()`; that function is currently the final function in `commands-wms.c`. The checker now takes the remainder of the file rather than assuming a following macro. No production code changed.
- The exact WMS GNU89/Werror/ASan/UBSan test passed in the local isolated run; rerun the exact-head USB workflow to validate the corrected Python source contract.
- Parent main SHA: `066d7fd5839f00c327f9b456baf4faadf74428e6`; result: THIS COMMIT.

---

## 2026-11-28 — Fix odd-digit WMS semi-octet PDU length accounting

- `pdu_encode_semioctet()` wrote an odd final digit into a complete byte with the required high-nibble `0xf` filler but returned only the number of complete digit pairs. For odd-length SMSC/recipient numbers, the following TPDU field could overwrite the final digit and the SMSC length byte was short by one.
- Added a shared checked BCD encoder that validates the entire decimal string before writing, uses low-nibble-first digit order, includes the final filler byte in its returned length and rejects invalid/empty/null input without partial writes.
- The production number encoder now consumes and checks the full octet count; SMSC and destination call sites abort preparation on an unexpected encoding failure. Added exact byte/count tests for 1–5 digits and invalid-input sentinel preservation, plus workflow source-contract assertions.
- Local host execution NOT RUN for this exact test file yet; predecessor QMI arena arithmetic regression passed locally. Exact-head USB/AI/XY-C1 Actions are required. Physical SMS send/receive L4 NOT VERIFIED.
- Parent main SHA: `c6d166ea6e0d4ba1a1062fe77ae077c65938d196`; result: THIS COMMIT.

---

## 2026-11-28 — Correct generated TLV iterator declaration

- While reviewing the just-created `7d67423` generator diff before relying on its asynchronous build, found that the replacement inserted `unsigned int ofs = 0` before the TLV read but left the old declaration after it. The generated response parser would redeclare the same local in one scope and fail compilation.
- Removed the stale second declaration and extended the source checker to require exactly one offset declaration, placed before TLV parsing. No runtime behavior changed; this is a generator compile-correctness follow-up.
- The isolated GNU89/ASan/UBSan arena arithmetic regression executed locally and passed. Full workflow checks for `7d67423` were still in progress at last inspection; exact-head validation is required for this follow-up.
- Parent main SHA: `7d67423199644d5dee4bdbb82e8202ac48d8329a`; result: THIS COMMIT.

---

## 2026-11-28 — Bound QMI generated response parsing and arena allocation

- Generated response parsing copied peer-sized strings into a fixed 2048-byte arena through an unchecked `__qmi_copy_string()`; variable arrays multiplied peer-controlled element counts without checking remaining capacity. A malformed modem response could overrun the arena or abort uqmi.
- Generated parsers treated an incomplete trailing TLV header as normal end-of-stream. The shared result-status scanner also returned immediately after finding the result TLV and skipped later malformed bytes.
- Added checked byte/array reservations, non-aborting response allocators, generated allocation and malformed-TLV error paths, full-stream status validation, and parser-result guards at all 10 CLI response callbacks plus the CTL client-ID allocation callback.
- Added GNU89 ASan/UBSan boundary tests and a source checker tying the policy to the allocator, generator, parser loop and callback sites. Local host execution NOT RUN in this API-only session; exact-head USB and XY-C1 checks are required. Physical modem/router L4 NOT VERIFIED.
- Parent main SHA: `13d765deb2aa1f941a0c726dac4752981fcf2c59`; result: THIS COMMIT.

---

## 2026-11-28 — Align WMS GSM septet workflow contract and handoff validator

- On parent `8718963033aaf0d188ba64699203dd999be9e84d`, exact USB run #46163111045 passed the WMS GNU89 ASan/UBSan classification test but failed its Python source contract: a negative substring assertion also matched the valid `(*cursor >= 0x25U && *cursor <= 0x3fU)` predicate. Removed that redundant assertion and obsolete references to the superseded ASCII-only helper; retained the positive current-policy checks.
- Exact AI handoff run #46163111012 failed because a previous handoff edit dropped the mandatory `one atomic main commit` cross-session rule. Restored the full execution mandate.
- Local execution NOT RUN; this checker/handoff repair requires fresh exact-head USB and AI Actions. XY-C1 Build/TRX/artifact status remains separately pending.

---

## 2026-11-28 — Repair malformed WMS GSM-alphabet policy comment

- Exact-head USB modem run #46162928879 for `c43c21e66d8b36cb8f736ae8dba06de0ae25290e` failed while compiling the WMS address-policy test. The explanatory comment contained a broken quoted escape, prematurely ending the header comment and leaving text after the include guard.
- Replaced the malformed comment with plain-text documentation. No address-classification behavior changed; existing regression cases still cover rejected GSM characters.
- Parent main SHA: `c43c21e66d8b36cb8f736ae8dba06de0ae25290e`; result: THIS COMMIT. Exact-head USB modem regression must confirm the repair.

---

## 2026-11-28 — Reject QMI responses with inconsistent frame and TLV lengths

- `qmi_notify_read()` trusted the QMUX outer length for stream framing but passed the service-specific `tlv_len` directly to the status and generated TLV parsers without proving it fit inside that frame. A malformed modem response could therefore make TLV iteration read beyond the received packet.
- Validate the fixed QMUX header before field access, require the correct marker, select the CTL/service TLV offset only after that header is present, and require the declared TLV length to equal the bytes remaining in the advertised frame. Malformed frames are consumed and ignored before any parser runs.
- Added GNU89 ASan/UBSan policy boundaries for short headers, marker mismatch, truncated/overdeclared TLV payloads, and valid empty/nonempty CTL and service frames; added source-order integration checks to the USB modem workflow.
- Parent main SHA: `48086a2b3b70ae7453575352d652c68e2018e830`; result: THIS COMMIT. Local execution NOT RUN in this API-only session; exact-head USB modem and XY-C1 Actions required. L3/L4 NOT VERIFIED.

---

## 2026-11-28 — Exercise Samba complete-line scanning with adversarial config records

- Extracted the physical-line scanner used by `check_existed_share()` into `samba_share_config_stream_has_section()`; production and host tests now execute the same bounded scanner.
- Added GNU89 regression cases for an overlong line whose continuation contains a fake section header, scanning the next valid line after an overlong record, embedded NUL rejection, CRLF matching and a final newline-free header. The existing Samba workflow compiles/runs this policy test and now guards the shared scanner implementation.
- Parent main SHA: `13fe29e451cab7847a923e7dc65deb28bff0a326`; result: THIS COMMIT. Local C execution NOT RUN (GitHub API-only environment); exact-head Samba/AI/XY-C1 Actions required. L3/L4 NOT VERIFIED.

---

## 2026-11-28 — Harden BusyBox DHCP raw packet and server option parsing

- `udhcpc` raw IPv4/IPv6 readers previously checked peer-controlled total lengths too late: tiny IP/UDP lengths could underflow the signed receive count before `memcpy`. Added overflow-safe, exact IPv4/IPv6 and UDP length validation before subtraction/copy; zeroed raw packet and destination buffers. GNU89 ASan/UBSan tests cover the old underflow pairs, truncation, inconsistent lengths and trailing frame padding. Source commits: `4b84d069f4edb3285480f11d6e168ae6e379010d` and `fb1f82f116d4f10f563d155a9616a61c132183be`; exact udhcpc #46155870736 and DHCPv6 Reply #46155870708 PASS on `fb1f82f`.
- `udhcpd` previously used `udhcp_get_option32()`, whose NULL result conflated absent address options with malformed-present values. A malformed REQUESTED_IP could therefore masquerade as omission during DHCPRELEASE and free a live lease. Status-bearing lookups now reject parser errors and all present lengths other than four; DHCP_MESSAGE_TYPE must be present and exactly one byte. The GNU89 ASan/UBSan policy test and integration checker PASS in #46156530716 on `25f47f5655f53d1c0636328d3840571f86ca690e`. The first exact-head attempt #46156337300 passed C tests but failed a whitespace-sensitive checker; #125a216 normalized the checker and the latest run passed.
- Process inventory #46156530717 PASS on `25f47f`; NVRAM #46156530675, storage #46156530714 and XY-C1 #46156530715 were pending at last check. No L3 firmware claim until Build, TRX and artifact all pass on a production-source SHA; physical-router L4 remains unverified.

---

## 2026-11-28 — Normalize the WAN PID-identity checker call

- Exact-head WAN route workflow #46154974325 on `9fc2f1015f1f0f8933b1c02bb007711dc95e538b` passed the detached-daemon compile/run and preceding route regressions, then failed only because `check_wan_detect_wan_status.py` expected `process_pidfile_read_identity(...)` on one line while the C source wraps its arguments.
- Changed the assertion to remove whitespace from the callback body and match the complete function call and UNKNOWN/error clearing logic in normalized form. No production code changed.
- WAN ARP #46154974007 and AI handoff docs #46154974086 passed on `9fc2f10`; this checker correction requires fresh exact-head WAN route/docs reruns. XY-C1 #46154974176 was still building at the last poll; Build/TRX/artifact not yet verified.

---

## 2026-11-28 — Require PID-file identity for WAN monitor readiness

- Review of `detect_wan_main()` confirmed that the detached child calls `process_pidfile_write()` after `daemon()`. A generic procfs scan can see the new child before the PID record exists, so that scan alone is not a strict startup postcondition.
- Replaced the readiness callback with `process_pidfile_read_identity("/var/run/detect_wan.pid", "detect_wan", ...)`. It requires the published PID and recorded start-time to match a live process; ENOENT/stale identity retries as ABSENT, while malformed/unreadable state becomes UNKNOWN and fails closed.
- Strengthened `check_wan_detect_wan_status.py` to enforce the PID-file identity path. Exact-SHA WAN route/ARP and XY-C1 checks for this refinement are pending; no physical-router L4 claim.

---

## 2026-11-28 22:26 CST (UTC+8) — Restore the canonical handoff task heading

- Exact-head AI handoff run #46154469011 on main SHA `296f8a0781c10f51db08655d5683c9ad96496e93` failed because the prior documentation correction renamed the validator-required `## Active task` section to `## Completed source slice`. Restored the canonical heading and clarified that the WAN readiness source change is complete.
- Updated the WAN roadmap evidence: exact-source WAN route #46154268118 and ARP socket #46154268207 are PASS; NVRAM audit #46154268084 is PASS; XY-C1 #46154268098 remains IN_PROGRESS on source SHA `e0efa3a421051d24a21b8519983892ffdef75456`.
- Parent main SHA: `296f8a0781c10f51db08655d5683c9ad96496e93`; result: THIS COMMIT. Local `scripts/check_ai_handoff_docs.py` NOT RUN (API-only session); the exact-head AI documentation workflow is the required validation. Target Build/TRX/artifact remains pending; physical-router L4 NOT VERIFIED.

---

## 2026-11-28 — Keep the handoff roadmap below its byte limit

- Exact-SHA AI handoff check #46154268128 failed because the edited `REFACTOR_ROADMAP.md` reached 131180 UTF-8 bytes, exceeding the 131072-byte hard limit by 108. The validator reported no other defect.
- Condensed the WAN monitoring matrix row without dropping its new detached-`detect_wan` readiness status or the remaining L2/L3/L4 verification boundary. The resulting roadmap is 130807 UTF-8 bytes (265 bytes below the limit).
- Updated `SESSION_HANDOFF.md` with source commit `e0efa3a421051d24a21b8519983892ffdef75456`, exact-SHA workflow IDs/statuses and the next action. Documentation rerun after this follow-up commit pending.

---

## 2026-11-28 — Verify detached WAN gateway monitor startup

- `detect_wan_main()` daemonizes before PID-file publication. The WAN-up caller previously treated a zero `eval("detect_wan")` result as readiness, although that result can belong only to the short-lived daemonizing parent; the child may fail to publish its PID file and exit without the caller noticing.
- WAN-up now routes the launch through a bounded tri-state process-presence postcondition and requires the detached `detect_wan` child to be observed RUNNING. UNKNOWN inventory and timeout failures propagate into the WAN-up result. The sleep callback retains its remaining interval across EINTR.
- Reused the existing GNU89/ASan detached-daemon regression (delayed appearance, absent timeout, UNKNOWN, launcher failure and interrupted wait); strengthened `check_wan_detect_wan_status.py` to enforce the actual production path. Exact-head WAN/ARP/AI/XY-C1 results pending; no physical-router L4 claim. No DHCPACK or storage behavior changed.

---

## 2026-11-28 — Correct duplicate DHCPACK test-registration contract assertion

- The udhcpc host policy binary passed again on #46153023184, but the Python checker then reached a second, duplicate lease-time contract block and failed at line 407. The main() test registration is formatted as `test_lease_time_option_requires_exactly_one_uint32() != 0 ||`; normalize the source and expected token consistently.
- USB storage hotplug workflow #46152870433 passed on descendant `1d74edb` after correcting its stale retry-helper call count. This follow-up changes only the source contract/handoff; no production DHCP behavior changes.

---

## 2026-11-28 — Normalize udhcpc test-registration source assertion

- The exact-head run #46152870458 passed its GNU89/Werror/ASan/UBSan host binary but the Python source contract failed at line 275. The C test is registered in `main()`; only the expected assertion fragment was wrong because the checker had compacted whitespace out of the source and retained spaces in `!= 0`.
- Normalize both source and matcher to verify the actual `test_lease_time_option_requires_exactly_one_uint32()!=0||` condition. The storage workflow call-count fix remains under validation in #46152870433. No production code changed.

---

## 2026-11-28 — Align DHCP source-contract guards with the ACK retry path

- The first checker-only repair passed the host C regression but the exact-head Python checker still failed because it compared a whitespace-normalized policy expression with a spaced expected string. Normalize both sides before testing the absent/present option-length contract.
- The storage hotplug source contract also failed at its assertion that udhcpc contains exactly three retry-helper calls. The added malformed lease-time branch correctly makes four (subnet, lease time, ARP, callback); update the workflow's expected call graph.
- Production DHCP client behavior is unchanged in this commit. Fresh exact-head udhcpc, storage and AI documentation runs are required.

---

## 2026-11-28 — Repair stale DHCPACK lease-time checker contract

- Exact-head udhcpc workflow #46152329755 on `4652b6801ec4c04c0ccfd07c677d7dbec70b39ce` passed the GNU89/Werror/ASan/UBSan host regression and failed only because `scripts/check_udhcpc_script_status.py` still searched for the removed `udhcp_get_option32()` lease-time call. Production now correctly uses the length-reporting option parser.
- Updated the source contract to assert parse → strict status/length validation → retry on malformed presence → omission-only one-hour fallback or unaligned network-order decode. Also check the policy and test registration. No production behavior changed; fresh exact-head Actions pending.

---

## 2026-11-28 — Reject malformed DHCPACK lease-time option lengths

- Found a malformed-presence ambiguity in DHCPACK parsing: `udhcp_get_option32()` returns NULL both when option 51 is absent and when present with a non-four-byte length (including zero). The old code treated all such cases as "no lease time" and silently published a one-hour lease. That fallback remains for a truly absent option, but malformed presence must not be equivalent to absence.
- Switched the ACK path to the length-reporting option parser. Accept only status=absent/length=0 or status=present/length=4; reject malformed parser status and every other length, defer the ACK and use the existing acquisition/renewal retry policy. The four-byte value remains unaligned-safe and network-byte-order decoded; the legacy one-hour omission fallback is unchanged.
- Added GNU89 policy tests for absent, valid four-byte, malformed parser status, zero/one/three/five-byte and contradictory absent-length cases; added source-contract assertions for validation before decode/default. Local isolated GNU89/Werror/ASan/UBSan check PASS; exact-head udhcpc and XY-C1 Actions pending.

---

## 2026-11-28 — Bind Shadowsocks watchdog recovery to executable identity

- `ss-monitor` previously inferred daemon health from `ps | grep` command text. It could count unrelated commands, and its `ssr-retcp/reudp` strings are PID-file labels rather than actual `ss-redir/ssr-redir` executable names.
- Added role-specific targets combining the installed executable and config argv token; TCP, UDP, V2Ray/Xray/Trojan and local proxies sharing one executable no longer mask one another. Counts use the shared complete-procfs identity snapshot; UNKNOWN inventory or foreign same-comm executables log and skip recovery. Regression covers selector mapping, same-executable/different-config processes, text decoys and malformed metadata.
- Local shell/host execution NOT RUN because this API-only session has no checkout. The exact-head Shadowsocks lifecycle workflow must execute the shell regression, syntax checks and source contract; no firmware or hardware validation is claimed.

---

## 2026-11-28 — Throttle zero-interval unlimited udhcpc discovery retries

- Concrete busy-loop: `udhcpc_main()` accepts `-T 0` because `T+` permits zero, while `-t 0` means unlimited discovery retries. In `INIT_SELECTING`, the client sets `timeout = discover_timeout`; with both zero values the select wait becomes zero and the event loop immediately emits DHCPDISCOVER again, consuming CPU and flooding the LAN indefinitely while no offer arrives.
- Clamp the parsed discovery timeout through the existing one-second retry floor before entering the state machine. This preserves `-t 0` unlimited semantics and all positive `-T` values; only a zero/negative interval is throttled. Added GNU89 host policy coverage and a source-contract assertion that normalization occurs after getopt parsing but before `INIT_SELECTING`.
- Local isolated GNU89/Werror/ASan/UBSan regression PASS. Exact-head udhcpc workflow, AI docs and XY-C1 firmware checks pending. No hardware-router L4 claim.

---

## 2026-11-28 — Networkmap ProductID boundary fix reaches exact L1–L3 PASS

- Networkmap ASUS IBOX `ProductID[32]` fix `9fc0a65fdff1a8c315119200efb1976e6e9d181d` is verified: local GNU89/Werror/ASan/UBSan host regression PASS; networkmap source-contract/unit workflow #46149948622 PASS; NVRAM audit #46149948646 PASS; Process inventory #46149948705 PASS.
- XY-C1 workflow #46149948587 completed PASS on the same production-source SHA, including Build XY-C1, TRX verification and artifact upload. This establishes L3 for that exact firmware source tree; physical-router L4 remains unverified.
- AI handoff documentation #46150253122 PASS on documentation SHA `4e5117e18afbd51580f2b05ffa4f1fcf502c9eaf`. Two docs-only validator corrections do not alter the already validated production tree.
- Next source investigation: LAN DHCP client/AP-mode full live leasefail/renew/NAK/deconfig transitions. The `leasefail` script's exit status is intentionally advisory and is already logged centrally; do not change retry behavior without a concrete defect.

---

## 2026-11-28 — Match atomic-commit handoff mandate to exact validator token

- Exact-head AI handoff workflow #46150149400 on `307422cf470385e367e9968735ac08e6d902da6d` passed the checkpoint and archive checks up to cross-session wording, then failed because the required phrase `one atomic main commit` was capitalized in the handoff. Corrected the exact case-sensitive token; no production source changed.
- On the prior production SHA `9fc0a65fdff1a8c315119200efb1976e6e9d181d`, networkmap regression #46149948622 PASS, NVRAM boundary audit #46149948646 PASS and Process inventory #46149948705 PASS. XY-C1 #46149948587 remained in progress at Build XY-C1; TRX/artifact pending.
- Exact-head AI handoff rerun pending on this documentation correction.

---

## 2026-11-28 — Restore handoff accuracy checkpoint wording after exact-SHA validator failure

- Exact-head AI handoff documentation workflow #46149948625 failed on `9fc0a65fdff1a8c315119200efb1976e6e9d181d` because the active handoff omitted the required conditional checkpoint sentence and used a non-canonical active-task heading.
- Restored the exact end-of-session accuracy checkpoint language, `## Active task` section and cross-session execution mandate. This is a validator-driven documentation correction; production source is unchanged.
- At the parent SHA, networkmap packet-field regression/source contract #46149948622 PASS and Process inventory #46149948705 PASS; AI docs failed as above. XY-C1 #46149948587 and NVRAM audit #46149948646 were still in progress. Exact rerun pending.

---

## 2026-11-28 — Bound networkmap IBOX ProductID reads to the packet field

- The IBOX response defines `PKT_GET_INFO.ProductID` as a fixed 32-byte field. `asus_dd_query()` previously passed this peer-controlled field to `is_valid_hostname()` (which calls `strlen()`) and logged it with `%s` without proving a NUL existed inside the field. A malformed response could make those consumers absorb bytes from adjacent firmware-version/mode fields. This is a fixed-field boundary parsing defect, not a demonstrated out-of-buffer read: the receive buffer is zero-initialized.
- Added a bounded NUL-terminator predicate and require it before hostname validation/copy. The debug print now uses a precision equal to the field capacity. Added a GNU89/ASan/UBSan regression proving a NUL in the adjacent field cannot satisfy the ProductID boundary, including final-byte, empty, missing-terminator and null-input cases.
- The infosvr producer uses `snprintf()` with the destination size, preserving valid firmware-generated values. Local isolated sanitizer test PASS; exact-head networkmap and XY-C1 Actions pending. Physical-router L4 remains unverified.

---

## 2026-11-28 — Normalize multiline NVRAM value-slot checker assertions
### WAN/VIPTV DHCP release-before-stop fix

- Found a teardown asymmetry: WAN and IPTV udhcpc are launched without `-R`, but the shared stop helper previously sent only SIGTERM. A BOUND BusyBox client exits on SIGTERM without running `deconfig`; LAN shutdown already documents this behavior and requests SIGUSR2 before termination. WAN/VIPTV stop could therefore leave the DHCP-installed address, routes and lease metadata behind.
- Updated the shared WAN/VIPTV stop helper to request SIGUSR2 using the verified pidfile identity, allow 300 ms for the deconfig callback, and only then terminate gracefully. Missing/exited pidfiles are tolerated; unknown PID identity or a failed grace wait aborts teardown.
- Added GNU89 policy tests for release/wait success, ENOENT/ESRCH, unknown PID identity and wait errors. The WAN stability workflow compiles the new test and checks release → grace wait → termination order for both WAN and IPTV callers.
- Parent main SHA: `eb9b6a54b7116cd88d28fbfd18e237f7de03946e`; result: THIS COMMIT. Exact-head workflow checks pending; local compilation NOT RUN (no local checkout). Physical router behavior L4 NOT VERIFIED.

---


- Exact 93507 NVRAM run #46147635685 passed all CLI/kernel host policy binaries, including maximum assignment and sensitive value-slot replacement/release erasure, then failed the final semantic checker. The check searched for `nvram_sensitive_value_clear_tail(rt->value, rt->val_len, val_len)` as a contiguous substring although production code line-wraps the arguments.
- The checker now removes whitespace from the extracted `_nvram_realloc()` body before testing copy/wipe order. The first raw-regex literal was accidentally over-escaped; THIS COMMIT corrects it from `r"\\s+"` to the actual whitespace class `r"\s+"`.
- Parent main SHA: 13339bed554e334b2e9c0176533d6e4a97c7907e; checker follow-up `9c961e6` used an over-escaped normalizer; result of THIS COMMIT is the corrected single-backslash regex. 13339 AI handoff #46147869419 PASS; 13339 XY-C1 #46147869371 and Process inventory #46147869397 were IN_PROGRESS. 93507 XY-C1 #46147635745 remained IN_PROGRESS at Build XY-C1. Exact NVRAM rerun pending.

---

## 2026-11-28 — Trigger XY-C1 for NVRAM CLI and restore the handoff size limit

- The exact 2b/93507 handoff validator failures were the same measured issue: `REFACTOR_ROADMAP.md` contained 131271 UTF-8 bytes versus a 131072 hard limit. Condensed the NVRAM ledger row while retaining the checked kernel/userland scope, historical scan counts, and explicit external `nvram_get()`/global-atomicity limitations.
- Review of the XY-C1 push filters found a second CI gap: kernel NVRAM driver paths were included but production CLI sources under `trunk/user/nvram/**` were not. Added the subtree and a regression proving `trunk/user/nvram/src/nvram.c` is a production input.
- Parent main SHA: 93507a6a0ecdceb28259127917824b018642ced6; result: THIS COMMIT. On 93507, NVRAM #46147635685 was in progress at final caller audit, XY-C1 #46147635745 was in progress at Build, HTTPD #46147635675 PASS, and handoff #46147635700 failed only on the roadmap size limit. Exact reruns pending.

---

## 2026-11-28 — Erase stale NVRAM value-arena slots on replace and unset

- NVRAM values are appended into a shared kernel arena. `_nvram_realloc()` reused a larger old slot on shorter replacements with `strcpy()`, leaving the previous credential suffix beyond the new NUL; growth allocated a new slot but abandoned the old bytes; `_nvram_free()`/unset freed tuple metadata without wiping the arena slot. Compaction/reset/module-exit erasure happened later and did not protect the mutation interval.
- Added helpers for tail erasure after shorter in-place replacements and full `val_len + 1` slot erasure. Growth now copies into the new slot before wiping the previous slot, so allocation failure leaves the old value intact. Tuple release/unset wipes the full old slot before freeing metadata.
- Extended `nvram_compaction_policy.c` to verify exact wipe lengths, suffix removal, whole-slot release and invalid-range guards; added semantic source assertions to `check_nvram_transaction_boundary.py`. Existing workflow already compiles/runs this host test under GNU89/Werror/ASan/UBSan.
- Parent main: `2b1f66627886472ecd16a3e223505fe10e5a8d4c`. 0827 exact NVRAM CLI secure-free audit #46147228376 PASS; parent CLI assignment change on 2b1f has new exact-head NVRAM #46147499779 in progress. Local host tests NOT RUN in this API-only session; exact-head NVRAM and XY-C1 validation pending.

---
## 2026-11-28 — Allow the complete NVRAM CLI assignment ABI limit

- Found a functional mismatch: the shared parser accepts `NVRAM_MAX_PARAM_LEN - 1` (63) key bytes and `NVRAM_MAX_VALUE_LEN - 1` (4095) value bytes, but `set` and `settmp` each used `char buf[1024]`. Thus valid larger passwords/values were rejected before reaching the kernel.
- Replaced the two small branch-local arrays with one 4160-byte `NVRAM_MAX_PARAM_LEN + NVRAM_MAX_VALUE_LEN` workspace. Both branches wipe the full workspace after each parse/apply attempt, including invalid assignments. Added a max-boundary host regression and exact source guard for the single declaration, both parser callsites and both wipes.
- Parent main SHA: 2bbb25778ea99a2734e7916b4acc989ad38dc74a; result: THIS COMMIT. Local tests NOT RUN (no local checkout); exact-head NVRAM and XY-C1 verification pending.

---

## 2026-11-28 — Correct the NVRAM secure-free checker and source formatting

- Exact cd6 NVRAM run #46146966803 passed the new CLI sensitive-buffer erasure GNU89 regression and every existing NVRAM host test, then failed the added source guard. Its helper marker encoded a literal `\\n`, and the regex `r"\\s*"` sought a literal backslash, so the checker falsely reported missing wipes.
- Changed the helper check to a newline-independent signature fragment, corrected the whitespace regex to `r"\s*"`, and restored the expected indentation on every secure-clear/free pair. The source wipe coverage and buffer lengths are unchanged.
- Parent main SHA: 3652a142a82fd540a35bd871dd78b7e27d72208c; result: THIS COMMIT. Local build remains NOT RUN; exact-head NVRAM and XY-C1 Actions required.

---

## 2026-11-28 — Erase NVRAM CLI profile secrets before heap release

- Found credential-bearing buffers in `nvram_save()`, `nvram_restore()` and `nvram_show()` that were freed without explicit erasure. The restore profile is decoded in place and permanent/temporary snapshots contain the existing NVRAM credential set; the show/save getall buffers also carry NVRAM values.
- Added `nvram_cli_secure_clear()` using volatile byte stores. Every free path for the save buffer, all six restore profile exits, both restore snapshots, and both show-buffer exits now wipes the complete allocated span immediately before `free()`.
- Extended the GNU89 CLI policy regression to verify full-region zeroing and NULL/empty handling, and extended the NVRAM tree checker to pair every free in those three functions with the correct full-span wipe. The existing NVRAM Actions workflow already compiles and executes this host test.
- Parent main SHA: a606c54b09cda3fb70560e44571281ddd49c7f92; result: THIS COMMIT. Local host execution NOT RUN (no local checkout); exact-head NVRAM Actions and XY-C1 Build/TRX/artifact are pending. No L3/L4 claim is made.

---

## 2026-11-28 — Finish compacting Samba V2 recovery-order source assertions

- Exact-head a54 Samba #46146444805 progressed past the V2 tracking-flag matcher fixed in the previous follow-up, then failed because two V2 rollback order snippets still contained whitespace (`passdb_path, passdb_snapshot` and `group_path, group_snapshot`) despite the source body being normalized by `compact()`. Removed that whitespace; the checks still enforce reverse restore order config → passdb → group → passwd.
- Exact a54 AI handoff #46146444809 PASS. Production-source SHA `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a` XY-C1 #46145600745 SUCCESS (Build, TRX and artifact upload). This commit changes only the Samba checker and handoff/log.

---
## 2026-11-28 — Normalize remaining compact-body assertions in Samba V2 checker

- Exact-head a2 Samba job #46146271742 passed its C transaction regression, service failure-gate and account snapshot parity checks, plus the first two durability-checker sections; it then failed because the checker compared a whitespace-bearing expectation against a function body that had already been compacted.
- Normalized the V1/V2 tracking-flag assertions, V2 restore argument-order snippets and legacy recovery-call signature to the same no-whitespace representation used by compact(). This preserves the underlying state/ordering checks rather than suppressing them.
- Parent main SHA: a2f9fcb43a27ecec971ceea2b61f6ec8e8b0fb02; result: THIS COMMIT. Local execution remains NOT RUN because there is no local checkout. On the parent SHA, handoff validation #46146271744 PASS and HTTPD #46146271738 PASS. Fresh exact-head Samba/HTTPD/AI Actions are required.

---
## 2026-11-28 — Correct the final V2 Samba and HTTPD contract assertions

- Exact-head `b7f6cc478d495488a4ad3d9398ef5f5ac2e5fc57` Samba run #46145970956 passed the transaction C regression, account snapshot guard and earlier durability checks, then exposed a checker mistake: PASSWD/GROUP are fields inside one snprintf format string, so the correct contract is to require the field tokens without an extra leading quote. Repaired `scripts/check_samba_transaction_durability.py`.
- HTTPD #46145970832 failed only at its duplicate inline Samba ACL assertion expecting two `write_smb_conf_unlocked()` calls inside `run_samba()`; corrected it to one journaled publication. AI handoff #46145970861 failed because the new handoff header omitted the validator's required `## Current repository state` section; restored the canonical headings and retained the mandatory checkpoint/cross-session execution sections.
- On exact SHA `b7f6cc`, Process inventory #46145970859 PASS; XY-C1 #46145970921 SUCCESS but Build/TRX/artifact were SKIPPED (no firmware-input changes); NVRAM audit #46145970994 was IN_PROGRESS. Production-source SHA `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a` XY-C1 #46145600745 was still building at last check.

---
## 2026-11-28 — Repair V2 Samba journal regression expectations and source guards

- Diagnosed exact-head 5fc failures. The V2 COMMITTED-before-cleanup test correctly retains the marker generation, but subsequent first-boot and legacy-V1 rollback checks still expected the previous committed generation; updated them to assert restoration of the latest marker generation and normalized marker literals to newline escapes.
- The Samba workflow's account-snapshot source guard expected two config-writer calls inside `run_samba()` although the function makes one transactional call. Updated it to exactly one. Updated HTTPD identity and the standalone Samba durability checker to require the V2 `read_state_with_accounts` / `recover_with_accounts` / `begin_with_accounts` / `commit_with_accounts` / `abort_with_accounts` lifecycle in `run_samba()`, while retaining V1 checks for legacy callers.
- Parent main SHA: `5fc78cc0e312610ef27c61e42fb80d42b0de520a`. Exact-head Samba, HTTPD and XY-C1 validation is pending; the failing 5fc XY-C1 run stopped in the Samba transaction regression before firmware build.

---
## 2026-11-28 — Cover the V2 COMMITTED-before-cleanup crash window

- Extended the four-file Samba transaction regression to simulate power loss after the durable V2 COMMITTED marker is visible but before snapshot cleanup. Recovery must retain the new passdb, smb.conf, passwd and group contents rather than rolling any of them back.
- The existing regression also exercises PREPARED rollback, all-file commit, missing-original group removal, and V1 journal migration.
- Parent main SHA: `670e513d99fa0e2d48dfc382ea795ab5c8f6ba1a`. Exact-head host/Samba/XY-C1 verification pending.

---

## 2026-11-28 — Harden V2 journal file sync and function-specific CI guards

- Hardened the V2 trailing-byte read against EINTR and changed account/config regular-file synchronization to open writable descriptors before fsync, avoiding filesystems that reject fsync on an O_RDONLY descriptor. Existing no-follow, owner, inode and mode checks remain in force.
- Corrected the Samba embedded regression to select the account-aware transaction APIs specifically for `run_samba()`, while leaving other legacy two-file transaction callers on V1. Added explicit begin-before-passwd-before-credentials and config-before-commit assertions.
- Made the XY-C1 source guard select V2 recovery by inspecting the function body rather than relying on a loop-variable name.
- Parent main SHA: `dce5f27b1787abbf83a712159358215839c3cadc`. Exact-head host/Samba/XY-C1 verification pending; no router test claimed.

---

## 2026-11-28 — Journal Unix passwd/group with Samba passdb and smb.conf

- Found a second-order consistency defect in `run_samba()`: the account snapshot refactor updated `/etc/passwd` and `/etc/group` before the existing durable journal began. If `samba_prepare_private_passdb()`, `samba_run_smbpasswd()`, or smb.conf publication failed, the existing rollback covered only passdb/config and left the newly written Unix account files behind.
- Added V2 PREPARED/COMMITTED journal state with explicit original-file flags for passdb, smb.conf, passwd and group; recovery accepts legacy V1 journals but restores V2 in reverse publication order. V2 cleanup keeps all four rollback snapshots until the marker removal is durable.
- Moved the V2 begin point before `recreate_passwd_unix_snapshot()` and made commit/abort/recovery unconditional for both APP_SMBD36 and legacy Samba builds. Commit fsyncs passdb, smb.conf, passwd and group plus their parent directories before publishing COMMITTED.
- Added host regressions for four-file rollback, four-file commit, removal of a previously absent group file, and V1-to-V2 recovery compatibility. Updated Samba/XY-C1 source contracts to require transaction coverage before passwd generation.
- Parent main SHA: `7998946773b259ed78903896d041e87c260f364c`. Exact-head Samba, Process/AI and XY-C1 checks pending; no physical-router validation claimed.

---

## 2026-11-28 — Split HTTPD duplicate-account and NVRAM-key assertions by function

- Exact-SHA HTTPD regression after the snapshot-body extractor update reached the intended function, then failed because its final assertion still expected the NVRAM key format string `acc_username%d` inside the snapshot consumer. The consumer receives an already copied list; the compatibility wrapper now builds that key and snapshots it under one transaction.
- Corrected the regression to require duplicate-account filtering in the snapshot consumer and the indexed NVRAM-key format plus checked-copy read in the wrapper.
- Parent main SHA: cbbe470cce2e09ff94056c24d8f5682cb2bfaf6c. Re-run exact-head HTTPD security regression; no production code changed.

---

## 2026-11-28 — Update HTTPD account-identity contract for the passwd snapshot consumer

- Exact-SHA HTTPD security regression on the Samba snapshot change passed all earlier HTTPD and file-security checks, then failed in the final Samba/Unix identity contract: it still extracted `recreate_passwd_unix()` through `_eval`, but that wrapper now only snapshots NVRAM while reserved-name and /etc/passwd generation logic lives in `recreate_passwd_unix_snapshot()`.
- Updated the contract to validate account-name safety in the snapshot consumer and independently assert that the compatibility wrapper opens/ends one transaction and routes reads through the transaction callback.
- Parent main SHA: 4bc94f4fbf25492ec9cea221ab81f477ae79648c. Exact-head HTTPD/Samba/Process/XY-C1 checks remain the verification boundary; no production code changed in this regression-maintenance commit.

---

## 2026-11-28 — Align Samba ACL/passwd failure contract with snapshot API

- The corrected Samba workflow syntax ran successfully on SHA 369afd4a and its first Samba staging/failure-gate step passed. Its second passdb/ACL parity step still searched for the retired `recreate_passwd_unix(0)` call, causing a ValueError before it could check the existing failure gate.
- Updated that guard to anchor on `recreate_passwd_unix_snapshot()`; subsequent assertions still require password database rebuild failure to abort before passdb creation, smb.conf publication, cleanup or daemon startup.
- Parent main SHA: 369afd4a220190f0878b2cf120ecc06ec7c55325. The next exact-head Samba workflow run must execute both static steps and the transaction durability checker. No production C code changed in this CI contract commit.

---

## 2026-11-28 — Repair Samba workflow embedded-script indentation

- Exact-head validation found the Samba workflow file itself became invalid YAML: four newly added source assertions were inserted without the ten-space block indentation used by the embedded Python run step. GitHub created a workflow run named by the file path and no jobs were exposed. The assertions are retained and correctly indented inside the Python block.
- This is a CI harness syntax repair only; no production C behavior changed. Parent main SHA: 0a423aad49a2cfac0789f5f2bdc50d45618c04bb. The corrected Samba workflow and the preceding optional-app checker update must be rerun on a new exact SHA.
- Samba snapshot source SHA 9ffd and its follow-up a78 had XY-C1 jobs still in progress at the last poll; their exact build/TRX/artifact result remains outstanding.

---

## 2026-11-28 — Align remaining firmware/Samba regressions with implemented paths

- Exact-SHA CI on a78e02ff exposed two remaining stale source assertions: Samba's lifecycle contract still expected the old recreate_passwd_unix(0) call rather than the explicit snapshot consumer; Process lifecycle's optional-app checker still expected the old service-stop errno assignment instead of the ten-operation first-error helper.
- Updated Samba's contract to check recreate_passwd_unix_snapshot() and require router identity to be read unconditionally before the optional SMB-account loop, including the zero-account case. Updated the DNS Forwarder/optional-app contract to require exactly ten first-error captures, with service-stop capture after that operation and errno restoration before abort.
- Parent main SHA: a78e02ff07c7ea0686d666cd783b754b3b36c27f. Exact-head Samba, Process lifecycle and XY-C1 checks for this follow-up are pending. No local firmware or hardware test was performed.

---

## 2026-11-28 — Complete the Samba shared-account snapshot contract

- Exact-SHA CI on `9ffd787fddc38055a7b0f9af89b7aa7c0082035d` exposed stale integration details after the passwd-writer refactor: Samba workflow still expected the old `recreate_passwd_unix(0)` call; Process regression left file-publication assertions scoped to the compatibility wrapper instead of the snapshot consumer; and the checked-getter adapter was now unused.
- Updated both source-level contracts to check `recreate_passwd_unix_snapshot()`, moved password file publication assertions to that function, and removed the dead static adapter.
- Preserved the configured router identity when SMB account count is zero: `run_samba()` now copies `http_username` unconditionally under its already-held NVRAM transaction. A missing key still yields an empty copied value, and the snapshot consumer falls back to `SYS_USER_ROOT`, matching prior boot behavior.
- Parent main SHA: `9ffd787fddc38055a7b0f9af89b7aa7c0082035d`. Exact-head Process/Samba and XY-C1 checks are pending; the previous SHA's Process inventory and AI handoff checks passed. No local firmware or hardware test was performed.

---

## 2026-11-28
- Handoff checkpoint refreshed at parent main SHA `8b0afa2ed8a5d2f5a54e1acce7cfa1a11458ee8d`; see `SESSION_HANDOFF.md` for current UDHCP source/test state, exact-SHA CI snapshot, and next task.
- Fixed stale output propagation in the DHCP T1 callback planner: valid calls now zero `timeout` and `already_waited_sec` before returning, and the test seeds stale values before an after-T1 call.
- Local builds/tests remain unrun; use exact-SHA Actions for verification.
