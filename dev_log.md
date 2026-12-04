## 2026-12-04 — Fix per-daemon firewall-call ordering in storage checker

- Parent: `91d64888c72b953b7eb452ead777db87cddd7756`; checker/handoff only, no production source changes.
- Exact parent USB hotplug run #47284757514 passed all focused storage C policy compile/run cases (including the confirmed launch-exits-before-outer-snapshot regression), the embedded caller-graph check, and the preceding storage/mtd shell regressions. It then failed in `scripts/check_storage_safe_remove.py:1077` on the aria branch of a semantic source assertion.
- Cause: the loop checked each daemon's before/launch/after order against `storage_service_start_firewall_refresh_needed(` using `storage_start.index()`. On its second iteration, the first match was Transmission's refresh call, which necessarily precedes Aria's before-state probe. This was a checker false-positive, not a runtime failure.
- Fix: normalize the caller body and construct the exact helper invocation per daemon, then check before → helper launch → after → that same daemon's refresh call. The source checker continues to require both daemon paths and shared policy semantics.
- Process lifecycle #47284757515, NVRAM #47284757461, workflow-size #47284757479, AI handoff #47284757508, 802.1x #47284757581, and MiniUPnP UDP/select/NFQUEUE plus AP/router checked-mode runs passed on parent SHA `91d6488`.
- XY-C1 #47284757536 on SHA `91d6488`: Build was in progress at checkpoint; TRX and artifact upload pending. No current L3 claim until all succeed for same source SHA. Physical L4 not verified.
- Exact-head checker validation is pending on this new commit; no local compile/test is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Reconcile confirmed daemon launch if it exits before outer snapshot

- Parent: `8852eb613bb6f6859dada09fbc33882c357cb01e`; production policy, regression, semantic checker, workflow ordering contract and handoff.
- Race: `run_torrent_with_start_state()` / `run_aria_with_start_state()` may verify a successful launch and set `daemon_started=1`, then the daemon can exit before the caller's separate final inventory probe. The outer observations become ABSENT→ABSENT. The prior `storage_service_start_firewall_refresh_needed()` ignored the confirmed launch flag whenever final presence was ABSENT, potentially leaving stale global firewall/UPnP mappings after this invocation briefly published the daemon.
- Fix: in the final-ABSENT branch, request reconciliation when `daemon_started != 0` as well as when the initial inventory was RUNNING or UNKNOWN. This is evidence-gated; a mere ABSENT→ABSENT call without confirmed launch still does not refresh. UNKNOWN final and repeated RUNNING without launch evidence remain fail-closed.
- Regression: add `PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 1, 1` for a confirmed launch that exits before the outer snapshot. Extend the semantic checker to require the flag in both policy and regression.
- Parent USB hotplug #47284261341 failed only at embedded Python line 718: the source-order assertion used `rindex("process_state =")`, which also matched the later equality test in the private helper. The workflow now checks the meaningful launch → start-result evaluation → rollback ordering instead.
- Exact-head C/ASan/UBSan and workflow results are pending on THIS COMMIT; no local test/build is claimed.
- XY-C1 #47282886366 successfully built, verified TRX and uploaded artifact for production SHA `6fb6f3d`; this does not transfer to new source changes. Physical L4 remains unverified.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Complete storage hotplug helper-aware source contracts

- Parent: `e19aaf639d8612582f2cc67fb21cfc125659f158`; workflow/checker documentation only, no production runtime changes.
- The source refactor at `6fb6f3d` leaves public `run_torrent()`/`run_aria()` as thin wrappers; launch enable checks, tri-state inventory, launch rollback and staged media-link publication live inside private `run_torrent_with_start_state()`/`run_aria_with_start_state()`.
- The initial caller-graph workflow check was partially aligned in `af3b7ae`; exact run #47283518089 then moved further through the workflow but failed at embedded Python line 697 because later loops still required launch postconditions and media-link publication in the public wrappers.
- This change updates the remaining daemon-start and media-link source-contract loops to inspect the private helper bodies, removes obsolete "non-ABSENT always rebuilds" assertions, and separately checks both public wrappers delegate to the private helpers.
- The final `check_storage_safe_remove.py` checker was aligned in `e19aaf6`; its exact-head USB run #47284108394 was queued at last poll.
- Process lifecycle #47283518118 on `af3b7ae` completed PASS. XY-C1 #47282886366 remains source-SHA scoped to `6fb6f3d`; host tests passed but the target build was still in progress, TRX/artifact pending. No L3/L4 or local test/build claim.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align storage eject contracts with private Transmission/Aria helpers

- Parent: `9541d7e1602a997da550ad4ea1134e8899f041db`; checker/handoff only; no production runtime files changed.
- The source refactor in `6fb6f3d` preserves public `run_torrent()` and `run_aria()` as wrappers. Checked enable-read, tri-state process gating, launch rollback and media-link publication live in the private `run_torrent_with_start_state()` and `run_aria_with_start_state()` helpers.
- Storage hotplug #47282886357 and process lifecycle #47282886386 exposed downstream contracts that still parsed public wrappers as full implementations. The workflow caller-graph and process integration checker were aligned in `af3b7ae`; the final `check_storage_safe_remove.py` script still checked rollback and staged media-link publication against the wrappers.
- The final checker now validates private helper bodies for launch rollback and atomic media-link publication, while separately requiring both public wrappers to delegate with NULL launch-state output.
- `af3b7ae` hotplug #47283518089 and process lifecycle #47283518118 were pending at the last poll; this commit retriggers the exact storage workflow with the corrected final checker.
- XY-C1 #47282886366 remained on source SHA `6fb6f3d`: host checks passed, target build pending, TRX and artifact upload pending. No L3/L4 or local test/build result is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bound MiniUPnP staged-config unlink EINTR retries

- Parent: `af3b7ae99b1c0c8c2b5db9b8107d3dd89274599e`; production cleanup fix, deterministic host regressions and workflow source contract.
- `miniupnpd_config_file_remove_with_unlink()` performed one unlink attempt. A transient EINTR therefore left the staged config behind and returned an error despite the shared config-sync module already defining an eight-retry EINTR budget.
- Apply the shared `CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES` policy: retry only EINTR, clear the retained path on success/ENOENT, and preserve the path plus final errno when the bounded budget is exhausted.
- The test hook now injects unlink EINTR. New cases require two transient interruptions to recover on the third call, and a persistent storm to stop after nine total calls while preserving the still-existing stage for a later caller retry. Existing EACCES retention remains covered. The MiniUPnP config workflow now asserts the retry gate in the production helper.
- Parent `af3b7ae99b1c0c8c2b5db9b8107d3dd89274599e` workflow status at task start: storage hotplug #47283518089 and process lifecycle #47283518118 were in progress; the other queued workflows were not yet all settled. This task is independent of those source-contract checks and will be validated by the exact-head MiniUPnP config workflow.
- No local checkout/shell execution is available; no local test is claimed. The next exact-SHA CI run must prove both the new host cases and the helper source contract.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align remaining storage/process workflow contracts with Transmission/Aria helper split

- Parent: `24e8c5588756fb4d89b00709440c0463ac224348`; checker-only follow-up, no production C changes.
- Exact parent `6fb6f3d` surfaced two more downstream contracts which still treated `run_torrent()` and `run_aria()` as full implementations:
  - USB storage hotplug #47282886357 failed at its embedded caller-graph assertion for `service_status = run_torrent();` / `run_aria();`. `start_stor_apps()` now correctly invokes the start-state helpers and verifies before/after inventories.
  - Process lifecycle #47282886386 failed at `check_process_lifecycle_integration.py:234`: its checked enable-snapshot contract extracted the now-thin public wrapper, so the expected NVRAM gate and launch ordering were absent from the parsed body.
- Updated the hotplug workflow to assert internal-helper calls, per-daemon before/after samples and the shared firewall policy. Updated process-lifecycle contracts to inspect helper bodies for enable snapshot, fail-closed presence, support, launch and media-link ordering, while separately pinning public wrapper delegation and media-publication behavior.
- Immediate parent `24e8c55` storage-enable workflow #47283133946 PASS (6/6 steps), validating the previous workflow fix. Parent `6fb6f3d` NVRAM #47282886310 PASS (24/24); process #47282886386 and storage hotplug #47282886357 failed only on the stale source contracts above. XY-C1 #47282886366 was still building when last checked (Build in progress, TRX and artifact pending); no L3 claim.
- No local checkout/shell execution is available; no local test is claimed. Exact-head hotplug and process-lifecycle Actions for THIS COMMIT must validate these checker migrations.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Update storage-enable workflow for internal Transmission/Aria helpers

- Parent: `6fb6f3dd4379a85b4a82a5cfbe3936a38fed53a0`; workflow source-contract only, no production source change.
- Exact-head workflow `Storage application checked enable snapshot regression` #47282886628 failed in step 4 at its embedded Python assertion for `int run_torrent(void)`. The production refactor intentionally preserves that public function as a thin wrapper; the checked NVRAM enable snapshot and the existing process/support/media-link ordering now reside in `run_torrent_with_start_state(int *started)`. Aria has the same wrapper/helper split.
- Updated the workflow to inspect the internal start helpers for enable-read, fail-closed, support and media-link ordering, while separately verifying public `run_torrent()` and `run_aria()` still delegate to those helpers. Existing policy assertions remain intact.
- Parent exact-SHA Actions already PASS: VSFTPD #47282886415; firewall startup #47282886516; MiniUPnP UDP #47282886337 and NFQUEUE #47282886370; select #47282886636; 802.1x #47282886341; AP/router mode #47282886413; Samba config #47282886400; MiniDLNA config #47282886311; Firefly config #47282886521; USB modem identity #47282886385; libdisk share-list #47282886342; IPv6 checked read #47282886425; NFS lifecycle #47282886620; AI handoff #47282886356.
- Parent USB storage hotplug #47282886357, process lifecycle #47282886386, NVRAM #47282886310 and XY-C1 #47282886366 were still in progress at last poll. The storage-enable workflow above is the only completed failure found at that poll. Exact-head outcomes must be rechecked independently.
- No local checkout/shell execution is available; no local test is claimed. This workflow correction and handoff update are committed together as THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Gate Transmission/Aria firewall refresh on startup state

- Parent: `986f3c5689784bdc4a25bfb96b6adfe93bb07359`; production source, shared policy, regression matrix and source-contract checker updated atomically.
- `start_stor_apps()` previously requested a global firewall/UPnP rebuild whenever `is_torrent_run()` or `is_aria_run()` was anything other than confirmed ABSENT. Re-entering storage startup while either daemon was already RUNNING therefore rebuilt firewall/UPnP unnecessarily; UNKNOWN also triggered a broad rebuild even though the corresponding start helper refuses to launch when inventory is uncertain.
- Added private `run_torrent_with_start_state(int *started)` and `run_aria_with_start_state(int *started)` helpers, preserving the public `run_torrent()` and `run_aria()` APIs as wrappers. The helpers report a launch only when the command succeeded and a final process inventory confirms RUNNING.
- Added shared `storage_service_start_firewall_refresh_needed()`: confirmed final ABSENT reconciles only when the initial inventory was RUNNING/UNKNOWN (possible stale mapping); final RUNNING reconciles only for a known ABSENT→RUNNING transition or a confirmed launch; final UNKNOWN/invalid state never authorizes a rebuild. RUNNING→RUNNING with no launch evidence is explicitly a no-op.
- Added C regression cases for stale-rule cleanup after possible exit, launch from ABSENT, confirmed launch, launch after a race, repeated RUNNING, UNKNOWN/invalid final state, and an already-absent disabled daemon. Updated the source checker to pin helper fail-closed behavior, preserved public wrappers, before/after sample ordering and the repeated-start regression.
- Parent `28f1957` exact-head VSFTPD #47281698236 PASS; process inventory #47281698355 PASS; NVRAM #47281698316 PASS; UDP #47281698330 PASS; NFQUEUE #47281698287 PASS; select #47281698196 PASS; 802.1x #47281698356 PASS; workflow-size guard #47281698267 PASS; AP/router status #47281698217 PASS; AI handoff #47281698230 PASS. XY-C1 #47281698342 was still in Build XY-C1 at the last poll; TRX verification and artifact upload were pending, so no L3 claim is made.
- Parent handoff-only commit `986f3c5` AI handoff documentation contract #47281832874 PASS. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remained unchanged.
- No local checkout/shell execution is available. Exact-head Actions for THIS COMMIT will validate the production source and regression; no local test is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bound FTP staged-config unlink interruptions

- Parent: `166d5e16f4582608c92ff445da4cddc7442ba642`; production cleanup fix plus deterministic host regressions.
- The FTP staged-file removal helper attempted `unlink()` only once. Unlike the shared config-file sync helpers, it did not retry EINTR. A signal interruption could therefore strand a private config stage on the first failure, and the writer's single cleanup retry offered no bounded guarantee under a repeated signal storm.
- Update `ftp_config_file_remove_with()` to retry EINTR up to `CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES` (eight retries after the first call), preserve the staged pathname and original errno when the budget is exhausted, and clear the name on success/ENOENT.
- The host regression injects two transient EINTRs followed by success, then a persistent EINTR storm. It requires exactly three calls in the transient case, exactly nine in the bounded case, preservation of the still-existing staged file on exhaustion, and successful caller retry after the storm stops. The VSFTPD source contract now pins the bounded retry invariant.
- Exact parent #47281379459 VSFTPD stability passed all 12 steps, including the newly added rename-failure cleanup case. Parent #47281379493 NVRAM and #47281379589 XY-C1 were still in progress at the last poll; parent XY firmware Build/TRX/artifact must be individually checked before any L3 claim.
- No local checkout/shell execution is available; no local test is claimed. Exact-head VSFTPD Actions for THIS COMMIT will validate the new test and source contract.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Cover FTP config rename failure cleanup

- Parent: `775ae0b316f9d65e344533351547557f120b002c`; adds a host regression for the pre-publication rename error path.
- The configuration publication suite already covers buffered-write failure, file-fsync EINTR exhaustion, stage-unlink retry, missing parent, symlinked parent, and parent-directory fsync failure after rename. It did not directly execute the `rename(staged_path, target_path)` failure branch.
- Added a deterministic conflict: create the staged file first, then create a directory at its destination and publish. Require `rename()` to report `EISDIR`, the stream and staged name to be cleared, the stage entry to be removed, and the conflicting destination directory to remain intact.
- Exact parent SHA `775ae0b316f9d65e344533351547557f120b002c`: VSFTPD stability #47280900721 PASS (all 12 steps); workflow-size #47280900702 PASS; AP/router status #47280900700 PASS; MiniUPnP UDP #47280900742 PASS; NFQUEUE #47280900712 PASS; select bounds #47280900687 PASS; 802.1x #47280900794 PASS; AI handoff #47280900657 PASS; process inventory #47280900845 PASS. XY-C1 #47280900768 passed host/source gates but Build XY-C1, TRX and artifact upload were SKIPPED, so no L3. NVRAM #47280900694 was still in progress at 21/23 steps when checked.
- No local checkout/shell execution is available; no local test is claimed. This regression will be validated by the exact-head VSFTPD workflow on THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align FTP UNKNOWN policy check and use a real newline in config regression

- Parent: `d80c5a963935bf667c75ef2ac5c318d7935152fa`; fixes the exact-head VSFTPD source-check failure and tightens the newly added test fixture.
- VSFTPD run #47280472214: compile and execute step 3 PASS, including the FTP config publication regression. Source-contract step 4 FAILED at Python line 1139 because the checker required the comment fragment `UNKNOWN is never enough`, while `ftp_daemon_policy.h` accurately documents `An UNKNOWN inventory is never enough:`. The production policy and tri-state predicates are intact; this was a stale wording assertion. Update the checker to match the actual policy comment.
- Also correct the two new C fixture literals from a backslash-backslash-n sequence to the single C newline escape `\n`. This ensures the test writes and then compares a real newline-terminated config line, rather than a literal backslash followed by n.
- Exact parent-SHA outcomes: storage hotplug #47280179189 PASS; process lifecycle inventory #47280472194 PASS; NVRAM transaction boundary #47280472206 PASS; AI handoff docs #47280472268 PASS; 802.1x #47280472195 PASS; MiniUPnP UDP #47280472193 PASS. VSFTPD #47280472214 is the single failure described above.
- This atomic workflow/test/log/handoff correction is THIS COMMIT. Exact-head Actions remain pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Cover FTP config parent-directory fsync failure after rename

- Parent: `1e946367d3bb6b3d8d0e74088a48dda294438596`; adds a host regression case without changing production behavior.
- `ftp_config_file_publish()` syncs the staged file, closes it, atomically renames it over the destination, then syncs the containing directory. If that final directory fsync fails, the new file is already visible and the temporary pathname has been consumed, but the function must still report failure because durability is unknown. The production comment states this contract; the existing test covered file-fsync failures before rename but not this post-rename boundary.
- Added deterministic second-fsync fault injection to `ftp_config_file.c`. The regression requires EIO to propagate, exactly two fsync calls, a cleared stage path, no remaining temp entry, and the complete new destination contents despite the reported durability failure.
- Exact-head Actions for parent `1e946367d3bb6b3d8d0e74088a48dda294438596` were still pending/being polled; do not treat pending results as PASS. This test is picked up by the VSFTPD stability workflow path filter. No local execution is claimed.
- This atomic test/log/handoff commit is THIS COMMIT.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Repair duplicated FTP source assertion introduced during normalization

- Parent: `8ca3f39c2ffc3804489ce432ddc3d64791d85e45`; checker-only correction.
- Exact-head USB storage run #47279875176 on the parent completed the full preceding storage matrix, then Python rejected `scripts/check_storage_safe_remove.py:999` with `SyntaxError: '(' was never closed`.
- Cause: the previous edit inserted a new normalized-source assignment and a second `require(` without replacing the old opening `require(` block. This commit replaces the entire assertion block as one unit: one normalized source variable and one balanced `require` with the ABSENT and UNKNOWN checks.
- Exact parent-SHA Actions: AI handoff #47279875138 PASS; MiniUPnP NFQUEUE #47279875115 PASS; MiniUPnP UDP #47279875109 PASS; MiniUPnP select #47279875105 PASS; 802.1x #47279875132 PASS. XY-C1 #47279875623 completed host validation but Build XY-C1, TRX and artifact upload were SKIPPED; not L3. Storage failed only because of the checker SyntaxError, not a reported storage production test failure.
- The corrected balanced block plus handoff/log update are THIS COMMIT. Exact-head Actions are pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Normalize FTP policy test calls before source assertions

- Parent: `5189155c6d13f29d425b4cd5d9ada86f2ca2f6d3`; checker-only follow-up, with no production C behavior change.
- Inspection of the just-created checker commit `5189155` found its Python raw regex had double-escaped metacharacters (`\\s` and `\\(`), so it would search for literal backslashes instead of C whitespace. Do not treat that checker patch as validated.
- Replace the unnecessary regexes with a normalized test-source view (`" ".join(ftp_test.split())`) and assert the formatted function-call prefix there. This accepts normal line wrapping while retaining separate ABSENT and UNKNOWN coverage requirements.
- Parent `5189155` exact-head Actions were still being scheduled when this correction was prepared; no result is claimed for them here. The preceding `0bccc01` storage run failed on line 999 because the original literal substring omitted the newline after the opening parenthesis. The policy/unit tests had already passed before that source-contract assertion.
- This atomic checker/log/handoff correction is THIS COMMIT. Exact-head validation remains pending; no local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Make FTP policy regression source checks whitespace-tolerant

- Parent: `0bccc01ac29112a4594595faa2b23a335de24aa6`; checker-only correction, no production source change.
- Exact-head USB storage hotplug #47279460247 passed the earlier duplicate FTP-helper and caller checks, plus the full preceding storage test matrix, then failed at `scripts/check_storage_safe_remove.py:999`.
- The remaining assertion searched for `ftp_start_firewall_reconcile_needed(PROCESS_PRESENCE_ABSENT` as a literal substring. The C regression deliberately formats the call with a newline immediately after the opening parenthesis, so the test cases exist and compile but the source checker failed to recognize them. Replaced the two literal call-site tests with whitespace-aware regular expressions for ABSENT and UNKNOWN.
- Exact parent-SHA Actions: AI handoff #47279460246 PASS; MiniUPnP UDP #47279460295, NFQUEUE #47279460426, select #47279460270, and 802.1x #47279460297 PASS. Storage #47279460247 FAILED only at this false-negative source assertion after earlier matrix stages passed.
- XY-C1 #47279460263 completed successfully, but Build XY-C1, TRX verification and artifact upload were SKIPPED because no firmware production inputs changed. This is not L3 evidence.
- The regex correction and this handoff/log update are THIS COMMIT. Exact-head Actions are pending. No local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Remove duplicate stale FTP startup assertions from the storage contract

- Parent: `24939096750ee8d584a76b9512122b5056bfad81`; source-contract-only correction, with no production C behavior change.
- Exact-head USB storage run #47278845221 on the parent passed the earlier FTP helper assertion added in the previous commit, then failed at duplicate legacy assertion `scripts/check_storage_safe_remove.py:938`. That second block still parsed `run_ftp()` as the inline implementation and expected the pre-refactor two-argument firewall policy.
- The same duplicated contract also expected `start_stor_apps()` to call `run_ftp()` directly. Update every remaining duplicate assertion to inspect `run_ftp_with_start_state(int *started)`, verify UNKNOWN rejection precedes `/sbin/vsftpd`, check wrapper delegation, and validate the three-argument start/firewall decision including the confirmed-launch flag.
- Exact parent-SHA CI: AI handoff #47278845261 PASS; MiniUPnP UDP #47278845231, NFQUEUE #47278845313, select #47278845310, and 802.1x #47278845382 PASS. XY-C1 #47278845247 completed host validation, but production-input detection skipped Build XY-C1, TRX verification and artifact upload because this parent changed only checker/docs; it is not L3 evidence. Storage #47278845221 FAILED only at the stale duplicated assertion.
- The corrected checker and handoff/log update are THIS COMMIT. Exact-head storage Actions remain pending; no local shell/test execution is claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Bind storage FTP startup contract to the internal tri-state helper

- Parent: `64f042ab93796f17a859c9386fe85c9741d78a8a`; this is a checker-only correction, with no production C behavior change.
- Exact-head USB storage hotplug run #47277903374 failed at `scripts/check_storage_safe_remove.py:869`. The policy/unit tests and preceding storage caller-graph checks passed; the final checker still extracted the public `run_ftp()` wrapper and expected the old inline tri-state implementation.
- Production startup now lives in `run_ftp_with_start_state()`: it returns for a confirmed RUNNING daemon, refuses every state other than confirmed ABSENT before launching, and reports whether this call started the daemon. The public wrapper delegates to that helper.
- Fix: bind the source contract to the internal helper, assert the UNKNOWN gate occurs before `eval("/sbin/vsftpd")`, and assert the public wrapper delegates. The existing GNU89 policy regression covers the transition and UNKNOWN cases.
- Exact parent-SHA Actions: MiniUPnP UDP #47277903510, workflow-size guard #47277903449, 802.1x #47277903560, MiniUPnP NFQUEUE #47277903455, AI handoff #47277903509, and MiniUPnP select #47277903407 PASS; USB storage #47277903374 FAILED only at the stale checker assertion above.
- The corrected checker and canonical checkpoint updates are committed together as THIS COMMIT. Exact-head Actions for this commit are pending; no local shell/test execution is claimed. XY-C1 L3 and router L4 are not claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Update storage-hotplug FTP startup contract

- Parent: `04c5e32ce939b00b3c27e1d6fa7e2532f2ded1e2`.
- Exact-head storage hotplug run #47277408360 failed at source-contract Python line 637. Its C tests and preceding hotplug tests passed; the failing assertion still expected `start_stor_apps()` to call the public `run_ftp()` wrapper directly.
- The FTP startup fix intentionally calls `run_ftp_with_start_state()` inside the storage-start path so the firewall policy knows whether a daemon was actually launched. The public wrapper remains available to unrelated callers.
- Fix: update the storage-hotplug source contract to check the internal start-state helper, before/after procfs samples, and launch-state argument passed into the tri-state firewall gate. No production behavior changes in this checker-only commit.
- Re-run storage hotplug and vsftpd workflows on the new exact SHA.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Complete FTP source-contract migration

- Parent: `4ffc3634e8b88053349f3e44a0f23837488e4058`.
- Exact-head vsftpd workflow #47277714579 still failed at the same inline Python assertion line 1068. The prior correction removed the obsolete startup-presence assertion but exposed an adjacent pre-existing stop-policy assertion that also referenced a removed `after` parameter. The production stop policy takes `final_presence`.
- Fix: assert the current final-ABSENT contract directly and inspect the storage-stop wrapper's final-presence delegation. This is a source-contract-only correction; C test compilation and execution had already passed on the prior attempt.
- Re-run the vsftpd workflow on this exact SHA.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Repair FTP startup source-contract assertions

- Parent: `d0e938e5aaad8291461ae84af23a8e4f49b7628a`; follow-up to the FTP firewall reconciliation change.
- Exact-head vsftpd workflow #47277408525: the C regression executable compiled and passed, but the source-contract step failed at Python assertion line 1068. The checker still expected the removed `storage_service_process_presence_changed(before, after)` implementation and compared multi-line policy-test calls as raw single-line strings.
- Fix: bind assertions to the new `ftp_start_firewall_reconcile_needed()` helper semantics and normalize test source whitespace before matching three-argument cases. No production C behavior changed in this checker-only follow-up.
- Re-run the vsftpd workflow on this exact commit SHA before treating the FTP task as validated.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Avoid FTP firewall rebuilds on unknown daemon presence

- Parent: `999a0dc55e5047b7c3757a70a969a1141f568b51`; focused fix in storage-triggered FTP start reconciliation.
- Defect: `start_stor_apps()` treated any UNKNOWN pre/post vsftpd inventory as permission to call the global firewall/UPnP rebuild. But `run_ftp()` explicitly refuses to spawn a duplicate when its own presence check is UNKNOWN; the daemon may already be serving clients. A broad firewall rebuild can tear down active FTP data-channel/NAT/UPnP state even though no new daemon was started.
- Fix: expose whether this invocation actually launched and reached stable RUNNING state. Reconcile firewall only when final daemon absence is confirmed, a known ABSENT→RUNNING transition occurred, or this call confirmed a new launch. UNKNOWN alone no longer authorizes global firewall changes. The public `run_ftp()` API remains unchanged for other callers.
- Regression: cover unknown→unknown, unknown→running with and without a newly confirmed launch, running→unknown, known absent/running transitions and absent final state. Source contract verifies the launch flag is set only after stable-daemon confirmation and passed into the decision.
- Host validation: exact-head `vsftpd-stability.yml` is required. No local shell compile is claimed; physical router validation remains separate.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Restore executable mode for IPv4 helper

- Parent: `8401bfbabe1e10139ef27856d72bc1ed7a9d02de`; the IPv4 CA trust policy itself compiled through shell syntax and the signed API regression.
- Exact-head AliDDNS workflow #47275402736 failed at the IPv4 host test because `aliddns-ipv4.sh` had been written to the Git tree as mode `100644`. The regression executes the helper directly, and the production image also installs it as an executable. This is a Git mode regression, not a runtime trust-policy failure.
- Fix: restore the helper's executable Git mode (`100755`) without changing its contents. The exact-head workflow must be rerun on the new commit; the full IPv4 CA cases have not yet run successfully.
- Exact failure evidence: shell syntax PASS; signed API transport regression PASS; IPv4 lookup failed immediately with `Permission denied` before invoking the helper. No local shell tests are claimed.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Apply CA trust-store verification to public IPv4 discovery

- Parent: `243a886f05f25ec2c751202a6c280a8ae29f7500`; this slice closes the parallel trust-validation gap in `aliddns-ipv4.sh`.
- Defect: signed AliDNS API requests now validate CA path metadata, but the standalone WAN IPv4 discovery helper still accepted any readable CA path. A substituted bundle could therefore falsify WAN-address discovery and feed an incorrect address into the DDNS update flow.
- Fix: the IPv4 helper now applies the same real-directory, owner, mode, link-count, regular-file, non-empty and no-symlink checks before curl.
- Regression: the IPv4 helper host test rejects missing/empty/directory/leaf-symlink/parent-symlink/hard-link and group/world-writable CA files or directories, checking that curl is never invoked for an untrusted trust store. The semantic checker enforces the production helper and cases.
- No local shell execution is claimed. Exact-head AliDDNS workflow is the required host validator.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Enforce CA trust-store metadata at AliDDNS request time

- Parent: `d1f69cf5a5a653c25e6e8755d3158490f376402b`; this follow-up closes the remaining gap between the CA archive publisher's validation and the runtime API request.
- Review finding: rejecting only a symlinked/empty leaf was insufficient. The publisher also rejects symlinked parent directories, non-root ownership, extra hard links, and group/world-writable directory or file modes. Because the RC startup path records preparation failure but still invokes optional autostart, AliDDNS itself must enforce the complete trust-store boundary before each credential-bearing request.
- Fix: add `aliddns_ca_bundle_is_trusted()`, mirroring the publisher's directory and leaf metadata checks; `send_request()` fails before curl unless the full CA path is trusted.
- Regression: exercise readable leaf symlinks, parent-directory symlinks, directories, missing/empty files, hard-linked files, and group/world-writable directory/file modes; each rejected case must leave the curl invocation counter unchanged. The source checker binds the metadata policy and ordering to the production helper.
- No local shell execution is claimed. Exact-head AliDDNS API transport Actions are the host validator; firmware build and physical-router validation are separate.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Reject unsafe CA bundle paths at AliDDNS request time

- Parent: `769af00cb3e665835540a921da235c699b089400`; production change is limited to the AliDDNS request trust-store boundary.
- Defect: `copyscripts.sh` and boot autostart already reject symlinked CA paths, but `send_request()` only checked readability. A direct/manual AliDDNS invocation could therefore follow a readable symlink to a substituted CA file and use it as a TLS trust anchor.
- Fix: every signed API request now requires the configured CA bundle to be a readable, non-empty regular file and explicitly rejects symlinks before invoking curl. HTTPS-only transport, the fixed CA path, and existing request timeouts remain unchanged.
- Regression: the API transport fixture now covers missing, empty, directory and readable-symlink CA paths, and verifies that curl is never invoked for any invalid trust bundle. The Python source contract enforces the same guard before curl.
- No local shell run is claimed. The exact-head AliDDNS API transport workflow is the required host validator; firmware build and physical-router validation are separate.
- Beijing date: 2026-12-04 (UTC+8).

## 2026-12-04 — Align MTD load fixture checker with explicit status regressions

- Parent: 6ef9a3f3706413067826e5b3acebe2e3444dbd2c; no production path changed in this follow-up.
- Exact 7052 USB storage workflow #47273423283 passed the full storage test matrix, BusyBox ash MTD load transaction fixture, caller graph, and both shared-helper branch checks, then failed the final semantic checker at the broad MTD fixture contract.
- Root cause: the source checker still required three diagnostic strings from old negative run_load assertions. The test now asserts exact loader statuses through expect_load_status 1/2, including verified blank media, successful-but-empty stream, corrupt nonempty media, hash cleanup failure and save-lock cleanup failure. The old diagnostic substrings were removed when exact statuses were added, so the checker rejected the stronger replacement.
- Updated the checker to require the actual status assertions plus the named cases, corruption/extraction/rollback injections, and BusyBox ash invocation. Existing checks for TAR_FAIL, MV_FAIL_AT, partial extraction and workflow path coverage remain.
- Exact 7052 XY-C1 #47273423351 completed SUCCESS as host-only; Build XY-C1, TRX verification and artifact upload were SKIPPED, so it does not establish L3.
- Exact 6ef9 Actions were triggered by the RC retry change; at last poll the RC notification workflow #47273796486, workflow-size #47273796449 and Process lifecycle #47273796331 were IN_PROGRESS; USB storage #47273796453 and XY-C1 #47273796502 were QUEUED. These statuses are not PASS.
- No local Python/shell execution is claimed. Exact-head USB storage hotplug is required to verify the complete checker. Physical-router L4 remains NOT VERIFIED.
- Beijing update: 2026-12-04 13:27:21 (UTC+8).

---
## 2026-12-04 — Retry PID 1 notification queue after failed self-wakeup

- Parent: `7052c1e76238b4b2dad53506425ec2ab3a398720`; this atomic slice changes the bounded notification requeue failure path and its exact source-contract workflow.
- Defect: after processing a full 10-entry batch, PID 1 detects another safe queue marker and calls `kill(1, SIGUSR1)` to schedule the next pass. If that wakeup fails, the previous code only logged the error; the remaining markers stayed queued without any retry timer, so they could remain unprocessed until an unrelated notification arrived.
- Fix: capture errno (falling back to EIO), log it, and reuse the existing coalescing-safe `rc_notify_schedule_read_retry()` mechanism. The shared SIGALRM path calls `rc_notify_retry_deferred_read_error()`, which re-enters the queue drain. Existing pending alarm deadlines are not postponed.
- Regression: the exact RC notification workflow now extracts the bounded-requeue failure branch and requires the signal failure to feed the captured error to the read-retry scheduler. Existing GNU89 policy tests already cover pending-state record/take lifecycle and retry-state coalescing.
- Parent `7052c1e76238b4b2dad53506425ec2ab3a398720`: AI docs #47273423295, MiniUPnP UDP #47273423232, 802.1x #47273423250, MiniUPnP select #47273423120, and MiniUPnP NFQUEUE #47273423193 PASS. USB storage #47273423283 and XY-C1 #47273423351 were still in progress; all exact-SHA results for this new change remain pending.
- No local C/host run is claimed. Exact-head RC queue, Process, workflow-size and XY-C1 Build/TRX/artifact checks are required. Physical-router L4 remains NOT VERIFIED.
- Beijing update: 2026-12-04 13:25:32 (UTC+8).

---

## 2026-12-04 — Update safe-remove checker for shared MTD blank-media status helper

- Parent: `cd13aeca636a52568b429da97f359f4fd997aa6e`; this commit updates the storage source checker and the handoff/log only.
- Exact ffe23 USB storage run #47272763260 failed at its final checker step, after the full storage caller graph and earlier test matrix passed. The remaining stale assertion still required inline hash/save-lock removal statements inside both empty-output branches.
- Production code now routes both branches through `func_mark_blank_storage()`, which removes scratch, hash and save-lock state in order and publishes result 2 only after all three operations succeed. The checker now verifies each branch first proves the partition erased, then calls the helper, then returns 2; it also independently checks helper cleanup ordering and that the non-erased paths retain the save barrier.
- This is a checker alignment with the production refactor, not a relaxation of the erase proof or cleanup contract.
- Parent `cd13aeca636a52568b429da97f359f4fd997aa6e` has 52 push workflows triggered by the RC change; exact-head RC notification queue #47273196132 was in progress at last check, storage-hotplug #47273196622 queued, Process inventory #47273196293 queued, and XY-C1 #47273196651 queued. Other host checks are pending/in progress; no PASS is inferred from queued status.
- No local Python/shell execution is claimed. Exact-head storage-hotplug, RC notification queue, workflow-size, Process and XY-C1 must be checked. L3 and physical-router L4 are not yet verified.
- Beijing update: 2026-12-04 13:22:30 (UTC+8).

---

## 2026-12-04 — Preserve failed PID 1 reboot-notification requests

- Parent: `ffe23a24830ea2bef82041a1f80c16d20efdef44`; this atomic change is scoped to the reboot notification branch and its existing RC notification source-contract workflow.
- Defect: the `RCN_RESTART_REBOOT` handler set `stop_handle = 1` and discarded `sys_exit()`'s `kill(1, SIGTERM)` result. If the shutdown request failed, the handler still treated the notification action as successful and could remove its incomplete marker.
- Fix: capture the shutdown call status, merge every nonzero result into `action_result`, stop draining the queue only after a successful shutdown request, and log the failure with the captured errno (or EIO fallback). A failed request now keeps the incomplete marker under the existing fail/retry semantics and does not falsely terminate the queue pass.
- Regression: the notification policy suite already exercises positive errno, raw -1 and sticky error normalization; the workflow's inline source contract now binds that tested result policy to the reboot handler and its success-only stop gate.
- Parent `ffe23a24830ea2bef82041a1f80c16d20efdef44` storage-hotplug #47272763260 was still running at last poll; AI docs #47272763318 PASS and MiniUPnP NFQUEUE #47272763295 PASS. XY-C1 #47271991268 on production SHA `177c84b` still building; Build/TRX/artifact not yet complete.
- No local C/test run is claimed. Exact-head notification-queue, Process lifecycle and workflow-size checks must validate this change. Beijing update: 2026-12-04 13:20:39 (UTC+8).

---

## 2026-12-04 — Align storage caller-graph checker with shared blank-MTD cleanup helper

- Parent: `81f3f9dffe6f68d46b4ebce74d0c70e175277276`; commit contains the checker correction and handoff/log updates only.
- Exact parent USB storage hotplug run #47272360393 reached the final `scripts/check_storage_safe_remove.py` step after the storage matrix, BusyBox ash regressions, dev_init tri-state fixture, and full storage caller graph had passed. The checker failed because it still expected three inline `rm -f "$slk"` blocks inside `func_load()`.
- The production refactor intentionally consolidated the two erased/empty-media paths into `func_mark_blank_storage()`; it now owns the ordered scratch → hash → save-lock cleanup and publishes status 2 only afterwards. `func_load()` therefore has two calls to that helper and one remaining inline checked save-lock removal for successful archive publication. The old literal-count assertion was stale, not a source regression.
- Updated the checker to assert the shared helper's cleanup order/status publication and the two blank-path call sites plus the successful-load cleanup separately. No production behavior or acceptance criterion was weakened.
- Exact 81f3 host Actions: Process inventory/lifecycle #47272360430 PASS; Process inventory source artifact #47272360425 PASS; AliyunDrive lifecycle #47272360514 PASS; MiniUPnP select/NFQUEUE/UDP #47272360385/#47272360420/#47272360455 PASS; 802.1x #47272360417 PASS; AI handoff #47272360403 PASS. Storage-hotplug #47272360393 had only the final checker failure described above.
- Exact HTTPD regression #47272252302 PASS on ancestor `a9c9b95`; its only changed source contract is preserved on current main. Production XY-C1 #47271991268 is still pending on SHA `177c84b`; L3 is not claimed.
- No local test execution is claimed. Exact-head storage-hotplug rerun is required. Physical router L4 remains NOT VERIFIED.
- Beijing update: 2026-12-04 13:17:11 (UTC+8).

---

## 2026-12-04 — Fix PID 1 storage-load test executable setup

- Parent: a9c9b954a6c845992e9b5d5c125715b64ee55c39. Exact parent storage-hotplug #47271991226 and Process inventory #47271991238 both reached the shared PID 1 shell regression and stopped at the new dev_init_boot_policy.sh mock-loader setup.
- Root cause: the test replaces chmod with a counting mock for directory-policy assertions. The new mock loader setup accidentally called that mock instead of the real chmod, so the temporary mtd_storage.sh fixture was not executable; the helper correctly rejected it with status 127. This is a regression-fixture defect, not a firmware runtime failure.
- Fix: invoke command chmod for the fixture, matching the existing later storage-fill fixture. The mocked loader status cases remain unchanged.
- Parent MTD storage load/save/backup #47271991441 PASS; PID1 mdev config #47271991230 PASS; Process inventory #47271991239 PASS; AI docs #47271991246 PASS. Parent storage-hotplug and Process failures share this one fixture failure. Exact-head reruns are required for this commit.
- No local shell run is claimed. Exact storage-hotplug, Process inventory, HTTPD boot-order, and XY-C1 checks remain required. Beijing update: 2026-12-04 13:14:02 (UTC+8).

---

## 2026-12-04 — Align HTTPD cross-workflow boot-order contract with checked MTD restore

- Parent: 177c84b91e89e68a9850c0c286628c3e2397b0d0; this commit contains only a source-contract correction plus handoff/log updates.
- Exact parent HTTPD run #47271991363 reached “Verify HTTPD auth and route-access wiring”; every preceding compile, runtime policy and source-contract check passed. Its final failure was the stale ordering assertion at the shared dev-init source contract: it compared lock-directory provisioning against the first textual occurrence of mtd_storage.sh load, which is now the helper definition above boot setup. The actual invocation is required_storage_load || exit 1.
- Updated the HTTPD contract to compare the actual required load call, preserving the requirement that both private tmpfs directories be created before storage restore. This does not loosen the production safety ordering.
- Parent storage-hotplug #47271991226 was in progress (all 17 first steps passed; BusyBox ash Optware lifecycle build was running); MTD load/save/backup #47271991441 PASS; PID 1 mdev configuration #47271991230 PASS; Process lifecycle #47271991239 PASS; AI handoff #47271991246 PASS. XY-C1 #47271991268 was in progress. Results for the new commit must be checked by exact SHA.
- No local test is claimed; the exact HTTPD workflow is the validator for this correction. Beijing update: 2026-12-04 13:13:09 (UTC+8).

---

## 2026-12-04 — Fail closed when persistent MTD settings cannot be restored at boot

- Base main: `eb9a90ccac7a01b8386f47d3c5a00c79e9acec2f`; resulting commit: THIS COMMIT. Production paths: `trunk/user/scripts/files/sbin/mtd_storage.sh` and `trunk/user/scripts/files/sbin/dev_init.sh`; regression paths: `trunk/user/scripts/tests/mtd_storage_load_transaction.sh`, `trunk/user/scripts/tests/dev_init_boot_policy.sh`, and `scripts/check_dev_init_boot.py`.
- Defect: `dev_init.sh` discarded the exit status of `mtd_storage.sh load`. A corrupt, ambiguous, unreadable, or incompletely published MTD archive could fall through to default-file generation and user startup, silently replacing active settings with defaults.
- Fix: MTD load returns status 2 only after a complete full-partition read proves erased flash and scratch/hash/save-lock cleanup succeeds. A valid archive remains status 0; corrupt, unknown, missing-partition, extraction, publication, and cleanup failures remain status 1. `dev_init.sh` accepts only 0 or the proven-blank 2 and aborts before default fill or user scripts for all other statuses.
- Regression coverage: exact status assertions for decompressor-failure and nominal-success empty erased-flash paths; corrupt media, hash cleanup failure and save-lock cleanup failure remain status 1. The dev-init fixture accepts mocked 0/2 and rejects 1/127. The semantic checker enforces blank-proof, cleanup ordering, and restore-before-fill-before-user-script ordering.
- Parent validation: `eb9a90ccac7a01b8386f47d3c5a00c79e9acec2f` storage-hotplug #47270759015 PASS, AI handoff #47270759033 PASS, MiniUPnP select/NFQUEUE/UDP #47270759037/#47270759039/#47270759046 PASS, 802.1x #47270759180 PASS. Parent XY-C1 #47270759094 was host-only (Build/TRX/artifact skipped); production SHA b477 #47269954491 separately passed Build/TRX/artifact. NVRAM #47270494348 on ancestor `0038c3d` PASS.
- Verification: source/test consistency reviewed; no local shell run is claimed because the active workspace is remote GitHub only. Exact-head storage-hotplug and XY-C1 workflows must validate this source change. L1 review complete; L2/L3 pending; physical-router L4 NOT VERIFIED.
- Beijing time: 2026-12-04 13:10:58 (UTC+8). Exact-head CI for this commit: pending creation/verification.

---

## 2026-12-04 — Complete shutdown checker whitespace normalization

- Inspection found the previous checker correction still left two mixed-offset comparisons: the MTD order assertion and the RWFS-unmount-before-persistence assertion used raw-source offsets after `persist_gate` became a compact-source offset. The required status tokens also needed compact spellings.
- Normalized all required status markers and both remaining order comparisons against the same whitespace-compacted function body. This preserves the gate's full status checklist and ordering requirements.
- The exact b477 storage run #47269954141 passed the compiled persistence regression and full caller graph; its only failure was the source assertion requiring a one-line assignment. Fresh storage-hotplug validation is running on the current descendant.

## 2026-12-04 — Normalize shutdown persistence checker around split assignment

- Exact b477 run #47269954141 completed the checked file/directory tests, storage-persistence GNU89 policy test, all later host regressions and the whole storage caller graph, then failed only at source-checker line 1376. The production assignment was split across two lines (`shutdown_service_stops_verified =` then the helper call), while the checker demanded a one-line literal.
- Changed the checker to compact whitespace for assignment, ordering and persistence-condition inspection; no production semantics or assertion strength was weakened. Also restored the missing blank line between policy functions.
- The storage persistence policy regression was independently compiled with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan in this session and printed PASS. Exact-head storage-hotplug rerun is required for full integration.
- Exact b477 Process inventory/lifecycle #47269954283 PASS; handoff docs #47269954591 PASS; Firewall #47269954492 PASS; USB modem identity #47269954151 PASS. XY-C1 #47269954491 was still building on b477; TRX/artifact pending.
- Earlier production SHA c48a3cb XY-C1 #47268474999 is now confirmed SUCCESS on exact head: Build XY-C1, TRX verification and artifact upload all PASS. This grants L3 to c48a3cb only. Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Fail closed on skipped power-off service teardown before MTD snapshot

- Reviewed the documented shutdown persistence boundary in `shutdown_router(int level)`. Reboot (0) and halt (1) execute service, LAN/WAN, logger and LAN stop phases; power-off (2) deliberately skips those phases. Their status variables start at zero, so the existing MTD persistence predicate incorrectly treated “not attempted” as “verified successful” and could snapshot storage while those services were still active.
- Added `storage_persistence_shutdown_services_verified()`: only levels 0/1 can pass, and all four relevant stop-result groups must be zero. `shutdown_router()` computes this after RWFS teardown and requires it before `storage_save_time()` / `write_storage_to_mtd()`. Power-off still proceeds normally, but skips the final storage snapshot when the skipped teardown phases cannot be verified.
- Expanded the existing GNU89 storage-persistence policy regression to cover reboot/halt success, power-off/invalid-level rejection, and each independent stop failure. Extended `check_storage_safe_remove.py` to assert the policy semantics and the production call ordering. The existing storage-hotplug workflow already compiles this policy test and path-filters all changed files; no workflow edits were needed.
- This is a fail-closed correctness fix, not a hardware validation claim. Host compiler is unavailable in this execution environment; exact-head storage-hotplug Actions are required. Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Correct compact-source log tokens in Internet hook checker

- Static review found the embedded checker whitespace-compacts C source, which also removes spaces inside string literals. Corrected the two log-message lookup tokens to their compact forms (`cannotinspectinternetstatehook` and `internetstatehookfailed`). Separate assertions still require the human-readable log text in the raw function body.
- Checker-only follow-up; production source and tests are unchanged. Exact-head detector Actions will confirm.

## 2026-12-04 — Repair final detect-internet source checker for checked hook

- Exact-head detect-internet run #47269027653 on `8a50b083f7b496de06ba8dbd1206b9f948466274` now parsed YAML and passed all four compiled GNU89 policy regressions, then failed in its final embedded source checker at line 219. A second assertion still required `if (check_if_file_exist(script_inet))`, although the production Internet-state hook now uses checked stat status.
- Replaced that final legacy ordering assertion with the checked flow: checked stat → unexpected-error branch/log → confirmed-script gate → hook execution → hook exit-status/log. The checker also rejects the old boolean probe. This is a checker-only correction; product source and previous test coverage are unchanged.
- The four policy regression compile/run steps on #47269027653 all passed; only the source-contract step failed.
- Exact-head YAML repair commit `8a50b08` passed workflow parsing and ran the detector job, but the final legacy assertion is the remaining failure. The workflow's 10-space YAML block indentation is now correct.
- c48 production WAN hook code still awaits XY-C1 run #47268474999 Build/TRX/artifact completion. Hardware L4 remains NOT VERIFIED.

## 2026-12-04 — Restore workflow YAML indentation for Internet-state hook contract

- The detect-internet workflow run #47268849673 on `4ee3b168a519f679fdc7be54f158081e5e638acc` failed before creating any job. Inspection found three new Python assertions inserted at column zero rather than retaining the 10-space indentation of the YAML `run: |` block; the workflow could not be parsed.
- Restored the embedded-script indentation on all four Internet-state hook assertions. This is a workflow syntax repair only; `net_wan.c` source is unchanged.
- Ancestor production `c48a3cb`: WAN teardown #47268474980 PASS, Process #47268474953 PASS, workflow-size guard #47268474949 PASS. WAN route #47268475176 failed only in a second stale post-up boolean assertion, repaired in `ec2345d`. Detect-internet #47268474982 had failed its stale Internet-hook boolean assertion; the first attempted fix is the YAML error repaired here.
- `ec2345d` WAN route run #47268728824 PASS and its AI docs, 802.1x, MiniUPnP select/UDP/NFQUEUE runs PASS. XY-C1 #47268474999 for `c48a3cb` was still building at last poll; TRX/artifact pending.
- Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Align detect-internet checker with checked Internet-state hook

- The exact `c48a3cb` detect-internet workflow #47268474982 passed its GNU89 policy tests and failed only in its final source-contract step at embedded line 166, which still required `check_if_file_exist(script_inet)`.
- The Internet-state notification hook now distinguishes missing optional script from unexpected `stat()` errors using `check_if_file_exist_status()`. Updated its workflow assertion to require checked inspection, explicit error logging, and confirmed-existence execution while preserving the existing action-status return behavior.
- The first checker-only correction `ec2345d` also repairs the companion WAN detector source checker after WAN route run #47268475176 failed at `check_wan_detect_wan_status.py:212`; the failure was a stale post-up boolean assertion. Exact-head reruns are still required.
- On production commit `c48a3cb`, Process #47268474953 PASS, WAN teardown #47268474980 PASS, and workflow-size guard #47268474949 PASS. XY-C1 #47268474999 remained in Build XY-C1 with TRX/artifact pending. Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Align WAN detect checker with checked optional-hook lookups

- Exact WAN route run #47268475176 on `c48a3cb4f066908c539f1c782f4bdcc7f7195e68` compiled and passed the earlier source/policy steps, then failed at `scripts/check_wan_detect_wan_status.py:212` because this second checker still required `if (check_if_file_exist(script_postw))`. The source now uses checked file-presence status.
- Updated the detector checker to assert stat inspection → error status accumulation → confirmed-presence gate → hook execution → exit-status accumulation/logging, for both WAN-up and WAN-down. It also requires the Internet-state hook to use checked presence and rejects the legacy boolean calls.
- Production change remains `c48a3cb`; this follow-up is checker-only. The dedicated WAN route checker had reached the production caller assertions; the failure was solely the stale source-contract string. Exact-head reruns must pass.
- Exact Process checker fix `290a026` passed run #47268119241; workflow-size guard passed #47268474949. XY-C1 for the WAN production change, run #47268474999, was queued/starting ccache at the last poll; the earlier production commit `6993808` run #47267345344 completed Build, TRX verification and artifact upload successfully.
- Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Propagate unexpected stat failures for WAN user hooks

- Audited the remaining legacy boolean file-presence consumers in `net_wan.c`. The optional WAN post-up, post-down and Internet-state hooks used `check_if_file_exist()`, which maps every `stat()` failure to “absent”; permission, I/O and other unexpected errors therefore silently skipped the hook.
- Replaced all three checks with `check_if_file_exist_status()`. Missing paths and non-regular files retain the existing optional/no-op behavior; unexpected inspection errors are logged explicitly. WAN up/down add inspection failures to the existing first-error route status while continuing independent work. Internet-state notification keeps its existing action-status return contract and reports inspection failures without changing event retry behavior.
- Extended the WAN route integration gate to require checked presence, the WAN-up/down status aggregation, confirmed-existence execution, and absence of the legacy boolean calls. Existing `file_presence_policy.c` tests cover ENOENT/ENOTDIR optional absence and EACCES/EIO propagation; existing route tests cover hook execution error aggregation.
- Local compiler is unavailable in this session; exact-head WAN route and XY-C1 Actions are required for validation. Hardware L4 remains NOT VERIFIED.

## 2026-12-04 — Align XUPnPD stop integration contract with tri-state lifecycle

- Review of the repaired process checker found a second stale XUPnPD assertion in its later stop-wrapper section: it required the removed `is_xupnpd_support()` gate and a direct `return kill_services(...)`, while production now performs checked procfs preflight, preserves the kill result, re-scans, and enforces the confirmed-ABSENT postcondition.
- Updated the integration contract to reject the legacy support gate and require two process-inventory scans, the tri-state stop preflight, a no-op only for confirmed absence, error-preserving `kill_services`, and the post-stop presence check in order. Production source and the dedicated XUPnPD start/stop policy test are unchanged.
- Exact Process run #47267345290 on ancestor `6993808efbed4ca36d5c18deedc1b07a8ac74713` first failed at line 614 on the old startup support assertion, which was repaired in `ef2d8d8`. Its descendant run #47267886162 was still in progress before reaching the shared-library integration step; this second contract correction is proactive, not a claimed observed CI failure.
- No firmware product input changed. Physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Align process lifecycle contract with checked XUPnPD executable inspection

- Process inventory/lifecycle run #47267345290 on `ad74156dd8f1f6ee834c6e3ff90e690438bbf63e` passed its shared scanner, daemon policy and XUPnPD GNU89/ASan/UBSan regression steps, then failed in `scripts/check_process_lifecycle_integration.py:614`: the source checker still required the removed `if (!is_xupnpd_support())` gate.
- XUPnPD startup now checks its enable-port NVRAM value, confirms process inventory, then checks executable presence with `xupnpd_binary_support_status()`; unexpected inspection errors propagate and only confirmed absence plus a missing binary is an optional no-op. Updated the checker to assert that order and reject the obsolete boolean gate. Production source and unit cases are unchanged.
- The parent workflow failed at the source checker only after the XUPnPD test passed; exact-head Process validation is required on the checker repair. No firmware product source changed and physical-router L4 remains NOT VERIFIED.

## 2026-12-04 — Align WAN route checker with split deferred-connect signature

- Exact-head WAN route run #47267345397 on `6993808efbed4ca36d5c18deedc1b07a8ac74713` passed its compile/runtime regressions, including the XUPnPD invalid-state policy test, then failed in the final source-contract step with `ValueError: substring not found`.
- The checker requested literal signature `int deferred_wan_connect(void)`, while production uses the equivalent split declaration `int\ndeferred_wan_connect(void)`. It now locates the function independent of return-type line wrapping and requires checked inspection → error return → confirmed-present no-op → deferred-deadline clear. Production source is unchanged.
- On the same parent SHA, Firewall Startup #47267345506, WAN teardown #47267345555 and AP/router mode, MiniUPnP, 802.1x, workflow-size and AI handoff runs passed. Process lifecycle #47267345290 and XY-C1 #47267345344 were still running at last poll; the XUPnPD policy regression had passed in the Process run.
- Checker-only follow-up; no firmware product input changes and no physical-router L4 claim.

## 2026-12-04 — Repair exact-head firewall, WAN teardown and XUPnPD regressions

- Exact-head parent `d37f8e015b1f90055fe34896d11ad285ed2a10ec` exposed four distinct failures: the firewall inline checker used an undefined `root`; the WAN teardown checker still expected the removed boolean callback-script probe; the XUPnD stop postcondition mapped an invalid enum to `EBUSY` instead of `EIO`; and the Process umbrella omitted the shared include directory when compiling the XUPnPD policy test.
- Defined the firewall checker root, updated the WAN source contract to require checked stat → error return → confirmed-present gate → deadline clear, corrected invalid-state handling to fail closed with `EIO`, and added `trunk/user/shared/src` to the test include path. The existing XUPnPD unit already asserts the invalid-state result; no test was weakened.
- Parent Actions: WAN callback state, AI handoff docs, process inventory and XY-C1 host/Build/TRX/artifact all passed; Firewall Startup #47265164352, WAN teardown #47265164212, WAN route #47265164171 and Process lifecycle #47265164680 failed for the causes above. This commit requires fresh exact-head runs. XY-C1 L3 was verified on the parent only; the policy source change requires fresh exact-SHA verification. Physical-router L4 remains NOT VERIFIED.
- Host compiler is not available in this execution environment; no local build or hardware result is claimed.

## 2026-12-04 — Preserve WAN callback-script inspection errors before deferred reconnect

- `deferred_wan_connect()` used the legacy boolean presence API for `/tmp/udhcpc.script`. An EACCES/EIO from `stat()` was indistinguishable from an absent callback and could allow a deferred WAN reconnect to clear its deadline and restart the WAN while callback state was unknown.
- Switched to `check_if_file_exist_status()`; a confirmed existing callback still suppresses duplicate startup, confirmed absence still permits reconnect, and unexpected inspection errors now preserve errno and abort before clearing the deadline or changing WAN state. Extended the existing WAN route workflow source contract and tied it to the shared stat-error regression.
- No local router/hardware result is claimed; exact-head WAN and related Actions are required.

## 2026-12-04 — Execute the XUPnPD stop-policy unit regression in CI

- The process workflow initially ran the XUPnPD source checker but did not compile the expanded `xupnpd_daemon_policy.c` test, and the checker still expected the test's previous PASS banner. Added the GNU89 ASan/UBSan compile/run step and synchronized the output marker. The new C cases now execute in CI rather than being source-only assertions.

## 2026-12-04 — Include XUPnPD policy checker in pull-request triggers

- Completed the XUPnPD process-first start/stop regression integration by adding its new policy header, policy test, and source checker to the pull-request path filter as well as the push filter. The source and checker step are unchanged from the preceding commit.

## 2026-12-04 — Fail closed on XUPnPD executable uncertainty and verify stop identity

- Found the same optional-daemon lifecycle flaw in XUPnPD: `start_xupnpd()` checked its executable before procfs, and `stop_xupnpd()` returned success without inspecting procfs whenever the executable path looked absent. A stat error or an unlinked executable could hide a live daemon from the public stop path.
- Added checked `xupnpd_binary_support_status()`; startup now checks process inventory first and only uses executable status after confirming ABSENT. Unexpected stat failures propagate before config/PID-file mutation; a missing executable remains an optional no-op.
- Stop now uses procfs tri-state preflight, refuses UNKNOWN before `kill_services()`, and requires a fresh ABSENT postcondition. Added pure policy cases for absent/running/unknown/invalid states and integrated `check_xupnpd_startup.py` into the process-lifecycle workflow and its path filters.
- No router firmware build/hardware result is claimed; exact-head process-lifecycle Actions are required.

## 2026-12-04 — Correct Adbyby stat-regression marker in firewall contract

- The checked Adbyby snapshot fix's new workflow assertion initially named the regular-file policy test incorrectly. The existing shared test is `test_unexpected_stat_failures_are_propagated`; corrected the exact source-contract marker before interpreting any Actions result. Production source is unchanged.

## 2026-12-04 — Preserve Adbyby firewall snapshot inspection errors

- Found another lossy filesystem-presence call in `start_firewall_ex_locked()`: `check_if_file_exist("/home/root/.adbyby.save")` treated every stat failure as “no optional save file”. Permission or I/O errors could therefore skip restoration of previously saved Adbyby filter/NAT rules while firewall startup continued as if the snapshot were absent.
- Replaced the boolean check with `check_if_file_exist_status()`. ENOENT remains an optional no-op through the existing regular-file policy; unexpected inspection errors now preserve errno, record a service-start failure, and cannot enter the restore policy as “absent”. Extended the firewall workflow source contract and tied it to the existing stat-error regression.
- No local firmware build or router hardware result is claimed; exact-head firewall Actions are required.

## 2026-12-04 — Align process-lifecycle storage contract with checked executable inspection

- Exact-head process lifecycle run #47262916764 failed at `scripts/check_process_lifecycle_integration.py` line 237 because the checker still required the removed `if (!is_dms_support())` gate. The daemon process-inventory and stop-preflight changes were not the failure; the checker stopped before the remaining service assertions.
- Updated the contract for MiniDLNA, Firefly, Transmission and Aria to require NVRAM enable validation, tri-state process inventory, checked executable inspection, then launch, and to reject legacy boolean support gates. The DMS-specific contract now verifies the same process-first order.
- Checker-only correction; exact-head process lifecycle Actions rerun this source contract.

## 2026-12-04 — Align process-lifecycle integration contract with checked daemon startup

- Exact-head process lifecycle run #47262916764 failed only in `scripts/check_process_lifecycle_integration.py`: its storage-daemon contract still demanded the removed `if (!is_dms_support())` and `if (!is_*_support())` gates. The process inventory and service-stop code had already passed the earlier steps.
- Updated the source contract for all four optional daemons to require NVRAM enable validation first, then tri-state process inventory, then checked executable inspection for confirmed-absent processes, then launcher invocation. It explicitly rejects the old boolean support gates and retains post-launch identity checks.
- Checker-only correction; exact-head process lifecycle Actions will be rerun.

## 2026-12-04 — Tighten storage-enable regression against legacy boolean gates

- Review of the follow-up source contract found its negative assertion for old `is_*_support()` gates used an OR that could pass even if a legacy gate remained. Replaced it with a per-function exact negative assertion. This is checker-only; production code and process-first semantics are unchanged.

## 2026-12-04 — Align MiniDLNA and storage-enable contracts with tri-state process-first startup

- Exact-head Actions on `749d69d` exposed two stale inline source checks after the daemon lifecycle correction: storage-enable still searched for `is_*_support()` calls in three start functions, and MiniDLNA config validation expected the removed `if (!is_dms_support())` gate. Both failures were `ValueError: substring not found` in checker code, not compile or runtime test failures.
- Updated the checks to require successful NVRAM enable reads, then tri-state process inventory, then checked executable inspection before any storage-link/configuration mutation. This explicitly preserves an already-running daemon if its executable disappeared while still preventing launch when an absent daemon's executable cannot be inspected.
- Product source is unchanged in this checker follow-up; new workflow runs are required on the exact commit.

## 2026-12-04 — Complete storage-daemon policy pull-request path coverage

- The checked-daemon change already reached the storage workflow push filter, but the second matching path entry in the pull-request filter was left without the new policy/test paths. Completed the PR filter and normalized the source checker's whitespace compaction regex so the exact one-line checked inspection assertion is clear.
- No product source changed; the storage workflow will validate this checker-only follow-up on its own exact head.

## 2026-12-04 — Preserve storage-daemon process state when executable inspection is uncertain

- MiniDLNA, Firefly, Transmission and Aria support detection used legacy boolean `check_if_file_exist()`; EACCES/EIO could be treated as “not installed”. Worse, every `is_*_run()` gated process inventory on that executable check, and stop paths could consequently report success while a live storage-backed daemon remained active. An unlinked executable could hide a live process the same way.
- Process-state queries now always use process inventory. Start paths preserve RUNNING/UNKNOWN state first, then use checked executable inspection for a confirmed-absent daemon and propagate inspection errors before configuration or launch. Stop paths use tri-state inventory directly; UNKNOWN refuses name-wide termination, while confirmed ABSENT remains a no-op. Public boolean support wrappers remain for compatibility but are no longer internal safety gates.
- Added a GNU89 checked-support policy regression and source contracts for all four app lifecycles; storage workflow compiles it with ASan/UBSan and watches the policy/test paths. Exact-head Actions are required; no local compile or router hardware result is claimed.

## 2026-12-04 — Align process lifecycle SSH firewall checker with checked binary status

- The repository-wide process-lifecycle workflow also runs `check_sshd_firewall_status.py`, whose terminal SSH stop contract still required direct legacy binary-presence calls. That contradicted the checked `sshd_process_name_read()` implementation and would leave a second stale regression guard in the tree.
- Updated the checker to enforce both status-returning binary inspections, the shared fail-closed name policy, UNKNOWN-presence propagation and stop refusal before process termination. No product source changed in this checker-only correction.

## 2026-12-04 — Align XY-C1 RWFS integration contract with checked mountpoint errors

- Exact-source XY-C1 run #47261716150 failed at step 23, “Verify RWFS mount and Optware readiness integration”. The integration checker still required the old boot log text (“worker launch failed; retry is scheduled”), which was replaced because mountpoint inspection errors do not necessarily schedule a worker retry.
- Updated the checker for the new log message and added ordering contracts proving RWFS mountpoint stat errors return before Optware teardown, unmount, UBI detach, MTD lookup or worker launch. It also ties the source contract to the shared directory-presence policy regression. No product source changed in this checker-only correction.

## 2026-12-04 — Update PID 1 workflow contract for checked SSH binary selection

- Exact-head PID 1 notification workflow #47261715857 failed in its inline source check after the SSH fix replaced direct `sshd_process_name_for_binaries()` calls with `sshd_process_name_read()`. The source behavior was correct; the older cross-service checker still expected the previous function shape.
- Updated the workflow contract to assert both process-presence and stop paths use checked binary inspection, and that a failed inspection prevents name-based termination. No product source changed in this checker-only follow-up.

## 2026-12-04 — Fail closed on RWFS mountpoint inspection during teardown/startup

- `umount_rwfs_partition()` and `start_rwfs_optware()` used the legacy boolean directory-presence API. An EACCES/EIO from inspecting the RWFS mountpoint could be treated as absence: shutdown could continue to UBI detach without proving the mountpoint state, while startup could silently skip Optware and report success.
- Both paths now use `check_if_dir_exist_status()`. Expected missing/non-directory paths retain optional semantics; unexpected inspection failures are returned with errno preserved before any Optware stop, unmount, UBI detach, MTD lookup or worker launch. The boot log no longer claims a retry was scheduled for every startup failure.
- Extended the storage source contract to enforce both call paths. Existing shared GNU89 ASan/UBSan tests exercise the checked directory policy. Exact-head storage Actions must pass; no local compiler or router hardware result is claimed.

## 2026-12-04 — Align storage caller graph with USB inspection status propagation

- Exact-head storage-hotplug run #47261078926 reached the whole-caller-graph source contract and failed at the stale assertion that `exec_printer_daemons()` contains four service-status merges. The current function correctly has six: device-node inspection, optional hook inspection, hook execution, p910nd, u2ec and lpd results.
- Updated the workflow's expected count to six. The preceding storage policy/build checks completed; the full storage workflow needs a fresh exact-head run. No product source changed in this checker-only correction.

## 2026-12-04 — Preserve SSH stop uncertainty when daemon binaries cannot be inspected

- SSH process selection used the legacy boolean file-presence API for `/usr/bin/dropbearmulti` and `/usr/sbin/sshd`. EACCES/EIO could be collapsed into “binary absent”, so `stop_sshd()` could return success without verifying or stopping a daemon.
- Added checked binary selection. Unexpected inspection errors now map process presence to UNKNOWN, abort restart preflight, and make direct stop return failure with errno preserved before any kill attempt. Expected missing binaries retain the optional-daemon behavior.
- Added GNU89 policy cases for both binary inspection failures, negative/errno-less errors, no binaries, and normal Dropbear/OpenSSH priority. Updated the SSH source contract. Exact-head Actions are required; no local compiler or hardware result is claimed.

## 2026-12-04 — Refuse to replace /home/admin when directory inspection fails

- restore_home_dir() used check_if_dir_exist() and therefore treated EACCES/EIO as proof that /home/admin was not a directory. It could then unlink an existing regular file or symlink and replace it with /home/root, even though the initial path state was unknown.
- Added checked directory presence policy/API. ENOENT/ENOTDIR and existing non-directory targets retain the previous repair path; unexpected stat failures now return with errno preserved before unlink or symlink operations.
- Added policy regression coverage and wired its GNU89/-Werror/ASan/UBSan build into storage-hotplug-stability.yml. Extended check_storage_safe_remove.py to require the status-before-unlink ordering and both workflow path filters. No local compile or hardware behavior claim.

## 2026-12-04 — Fail closed on USB printer device-node inspection errors

- exec_printer_daemons() still used check_if_dev_exist(), which mapped every stat() failure to no printer. A transient EACCES/EIO while checking /dev/usb/lpN could make the deferred hotplug worker return success and acknowledge its event without launching the printer daemon.
- Added rc_device_node_presence_status() and check_if_dev_exist_status(). Only ENOENT/ENOTDIR and an existing non-device path mean absence; unexpected inspection errors are returned. The USB loop records the first error, skips only the unverified node, and continues starting other verified printers. The existing nonzero-status hotplug path therefore retains its retry opportunity.
- Added character/block, non-device, missing-path, EACCES/EIO, errno-less and invalid-result policy coverage. The USB workflow now compiles this regression and triggers on its shared helper/test; its source checker verifies helper error propagation and launch ordering. The Mdev workflow already compiles the same test. No local compile or hardware result is claimed.

## 2026-12-04 — Ensure USB printer hook regression runs in the USB suite

- Moved the new optional-hook inspection-status regression into `tests/usb_printer_nvram_policy.c`, which is actually compiled by `usb-modem-identity-stability.yml`; restored the unrelated generic `service_start_status.c` test file to its parent contents.
- Corrected the source-checker's expected token to account for whitespace compaction. The `services_usb.c` production change from `a73971d` is unchanged. This follow-up ensures the USB workflow both compiles the regression and can reach its source-contract check.
- No local compile is claimed; the corrected exact-head USB workflow must pass before this slice is treated as validated.

## 2026-12-04 — Propagate USB printer optional-hook inspection failures

- `exec_printer_daemons()` previously used the boolean `check_if_file_exist()` for `/opt/bin/on_hotplug_printer.sh`. This collapses unexpected `stat()` failures into absence, silently skips the configured hook, and reports no failure to the USB hotplug caller.
- The hotplug path now uses `check_if_file_exist_status()`. Unexpected inspection failures are normalized and merged into the first startup status while the independent per-device `p910nd` launcher still runs. Missing/non-regular optional scripts retain their previous no-op behavior; explicit hook execution failures remain reported as before. Restart paths with `call_fw == 0` still do not run the hotplug-only script.
- Added an explicit service-start regression for EACCES/EIO inspection failure visibility with continued core spooler launch, plus source-order assertions in `check_usb_printer_nvram.py`. The shared file-presence policy regression covers expected absence and unexpected stat errors. No local compile is claimed; exact-head USB workflow and XY-C1 remain required.

## 2026-12-04 — Propagate MiniUPnP lease-file inspection failures

- `update_upnp_locked()` used the legacy boolean `check_if_file_exist(UPNPD_LEASE_FILE)`; this treated every `stat()` error as an absent lease file and returned success without refreshing existing daemon mappings. Unexpected EACCES/EIO-style inspection failures are now normalized, the process snapshot is released, errno is preserved, and the refresh returns a nonzero status while leaving current mappings intact.
- ENOENT/ENOTDIR and non-regular targets retain the previous no-op/optional-absence behavior through `check_if_file_exist_status()`. The shared GNU89 file-presence regression already covers expected absence plus EACCES/EIO propagation; the MiniUPnP workflow now source-checks caller error propagation and the order of snapshot release/early return before signaling.
- Parent `f2127a0380f4579bcaab7bfe5d41f465252fc096` carried the custom shutdown-script inspection fix. Its AI handoff #47258536424 and workflow-size #47258536025 passed; exact-source XY-C1 #47258536064 and Mdev security #47258536711 were in progress at last poll, and Process inventory #47258536172 was queued. This commit requires fresh exact-head MiniUPnP, Process/Mdev where triggered, and XY-C1 validation.

## 2026-12-04 — Propagate custom shutdown-script inspection failures

- Two remaining rc.c call sites used the legacy boolean check for SCRIPT_SHUTDOWN. Because check_if_file_exist() collapses every stat() failure into “absent”, EACCES/EIO could silently bypass a configured custom shutdown hook.
- flash_firmware() now uses check_if_file_exist_status(). Unexpected inspection errors abort the firmware update, restore the background service snapshot, set errno after restoration and return -1. ENOENT/ENOTDIR remains optional absence.
- shutdown_router() now records unexpected inspection errors in shutdown_script_status. Power-down still proceeds, but its existing storage-persistence gate skips MTD persistence when the hook could not be inspected.
- Extended central and Mdev inline source contracts for both paths. Existing GNU89/ASan/UBSan file-presence policy tests cover expected absence and unexpected stat errors; no local test execution is claimed.
- On parent c28f1e0, NVRAM audit #47258067734 and AI docs #47258067736 passed. Exact-source XY-C1 #47256839960 for b6dd67f completed Build, TRX verification and artifact upload successfully; this new rc.c source change requires a fresh exact-head XY-C1 run.

## 2026-12-04 — Remove duplicated live prefix from session handoff

- Corrected an accidental handoff-history splice that duplicated the previous live session prefix after the historical divider. Preserved the historical archive beginning with the 2026-12-03 TAR numeric parsing entry; only `SESSION_HANDOFF.md` structure/status wording changed.
- The current NVRAM transaction audit #47258067734 on `4620e73acf76a4d68f33ba5d6153d1cefa34480e` was IN_PROGRESS and AI handoff validation #47258067736 was SUCCESS at the time of this documentation correction.

## 2026-12-04 — Align NVRAM boundary audit with PID 1 optional signal status

- NVRAM transaction boundary audit #47257027661 on `bd5897df4d79812da29eb167a61efea03cbb3134` ran its NVRAM C regressions successfully, then the repository-wide scanner returned two stale PID 1 source-contract failures: it still expected `if(!sigusr1_status)` and the old one-argument `init_signals(&usr1_handler_status)` call. The scanner reported `RAW_USERLAND_BYPASS_COUNT: 0`, scanned 5,104 userland and 44,114 kernel source files, and passed the kernel NVRAM single-value ioctl snapshot contract; no bypass finding was reported.
- Updated `scripts/check_nvram_transaction_boundary.py` to validate the actual two-output PID 1 signal setup, required event mask, optional SIGHUP/SIGUSR2 classification, optional status aggregation, and DEGRADED boot-status propagation. This is source-contract alignment; production C and NVRAM behavior are unchanged.
- On exact main SHA `4af158e2dfcfb892823de75cee8415e2de255c04`, HTTPD security #47257525630, AI handoff docs #47257525308, workflow-size guard #47257525303, MiniUPnP UDP/NFQUEUE/select #47257525416/#47257525302/#47257525721, and 802.1x #47257525335 passed. The b6dd67f XY-C1 source build #47256839960 remained in progress at last poll (Build XY-C1 running; TRX/artifact pending); no L3 or hardware L4 claim.

## 2026-12-04 — Align HTTPD PID 1 signal contracts with optional event handling

- HTTPD Authentication and Security run #47257302751 on exact main SHA `eded7aa7b1b884650606b7c4e8f532c825188769` passed the preceding NVRAM policy/test steps, then its RC/NVRAM integration checker raised `ValueError: substring not found` while looking up the removed one-argument `init_signals(int *sigusr1_status)` signature. The same stale checker also assumed the former one-argument call and pointer guard. The failure is a test-contract mismatch; it does not indicate a production signal-policy failure.
- Updated both duplicated PID 1 signal-contract blocks in `.github/workflows/httpd-security.yml` to verify the two-output initializer, required versus optional event signal handling, optional status aggregation, optional boot-status propagation, and required event-handler mask.
- On the parent SHA, Mdev security #47257302744, AI handoff docs #47257302835, workflow-size guard #47257302760, MiniUPnP UDP/NFQUEUE/select #47257302787/#47257302828/#47257302845, and 802.1x #47257302775 passed. Process inventory #47257302768 and XY-C1 #47257302709 were still in progress at last poll. No same-SHA firmware Build/TRX/artifact completion or hardware L4 is claimed.

## 2026-12-04 — Fix whitespace-compacted startup-script checker expectation

- Exact-head Mdev security #47257027538 on bd5897df4d79812da29eb167a61efea03cbb3134: the new file-presence regression compiled and passed, then central check_dev_init_boot.py failed because it searched for "else if" after compacting all whitespace from the C function.
- Corrected the central and inline checker to match the actual compact token "elseif(started_script_exists)". Production C source is unchanged; no local test run is claimed.
- AI docs #47257027588, Process inventory #47257027584 and AP/router mode #47257027632 passed on the parent. XY-C1 #47256839960 for production source parent b6dd67f was still in progress at last poll; Build/TRX/artifact must be verified before an L3 claim.

## 2026-12-04 — Fix NULL declaration in startup-script policy regression

- Exact-head Mdev security run #47256839622 on b6dd67f reached the new file-presence regression after the preceding C policy tests passed, then failed compilation: NULL was undeclared because the test omitted <stddef.h>.
- Added the standard header to file_presence_policy.c. The implementation logic and production source are unchanged; no local test result is claimed.
- XY-C1 #47256839960 for b6dd67f was queued at last poll; the firmware Build/TRX/artifact steps remain unverified and must pass on the corrected exact SHA.

## 2026-12-04 — Propagate persistent boot-script inspection errors

- check_if_file_exist() collapses every failed stat() into "file absent". PID 1 used this boolean for /etc/storage/started_script.sh, so EACCES, EIO and other unexpected errors silently skipped a configured script and did not degrade boot status.
- Added check_if_file_exist_status() backed by rc_regular_file_presence_status(): ENOENT/ENOTDIR and non-regular targets retain legacy absence behavior; all other stat errors propagate with errno/EIO normalization. The original boolean helper remains unchanged for unrelated callers.
- init_router() now reports and aggregates unexpected inspection errors while continuing firmware autostart. Added GNU89/Werror/ASan/UBSan tests and central plus inline source contracts. No local test execution is claimed.
- Parent cabb502: Mdev #47255267301, AI docs #47255267352, workflow size #47255267273, 802.1x #47255267410 and MiniUPnP #47255267248/#47255267372/#47255267430 PASS. Its XY-C1 #47255267376 was host-only and skipped firmware Build/TRX/artifact. The earlier production signal SHA fcd2c5d XY-C1 #47254746815 now PASSED Build, TRX verification and artifact upload; the new boot-script source SHA still requires its own full Build/TRX/upload.

## 2026-12-04 — Update mdev security workflow for PID 1 optional-event signal contract

- Mdev security run #47254904940 on `8fb79e0d711c0292894f6d95ab1c3ab09d2fe4e0` passed the C policy tests and central `check_dev_init_boot.py`, then failed its final embedded workflow contract.
- The inline contract duplicated outdated PID 1 assumptions: one `init_signals` output pointer, the old main-loop call, and inclusion of every event signal in the handler mask. Updated it to validate required SIGUSR1/SIGALRM mask membership, optional SIGHUP/SIGUSR2 classification, optional-status aggregation, and the two-output call.
- Test/workflow contract only; no production code changes. New exact-head mdev and Process workflows must pass before this signal slice is considered green.

## 2026-12-04 — Align PID 1 signal checker with the two-output initializer

- Exact-head Mdev config security run #47254746875 on `fcd2c5d23a92bf0b898a43f0cf874dc8e91cf12c` passed all six preceding C regression builds/runs, including the PID 1 signal policy GNU89/ASan/UBSan test, but failed the source checker at line 439.
- The production initializer now correctly rejects either missing output pointer: `if (!sigusr1_status || !optional_signal_status)`. Three duplicated checker blocks still expected the prior one-pointer guard. Updated all three and added an assertion that the optional status is initialized to zero.
- Checker-only correction; no production source change. Exact-head mdev security and Process lifecycle reruns are required. XY-C1 #47254746815 was still in progress at last poll; no firmware L3 or router hardware L4 claim is made.

## 2026-12-04 — Separate optional PID 1 event-handler failures from required signals

- `init_signals()` installed SIGHUP, SIGUSR1, SIGUSR2 and SIGALRM handlers but merged every installation error into the hard startup status. The main-loop signal policy only records SIGUSR1 and SIGALRM; SIGHUP/SIGUSR2 are no-op events. An optional handler install failure could therefore prevent router startup.
- Added an explicit policy classifying SIGHUP/SIGUSR2 as optional and keeping SIGUSR1/SIGALRM required. Signal action masks now include only the required event signals (plus shutdown/fatal signals), and optional handler errors merge into the existing degraded status instead of the fatal signal gate.
- The optional status is shared with the reserved SIGUSR2 block attempt, preserving first-error ordering. Added GNU89 signal-policy test cases and source contracts for the updated `init_signals()` signature and both mask/install paths.
- On parent `b6e1f1226568fb45d47f23c2d112080042567cf5`, exact-head Process lifecycle #47253991471, Process lifecycle inventory #47253991422, PID 1 notification #47253991987, mdev security #47253992067 and AI docs #47253991546 passed. XY-C1 #47253992355 was still in progress; no L3 or hardware L4 claim is made for the parent or this new source SHA.

## 2026-12-04 — Keep reserved SIGUSR2 mask failure out of PID 1 fatal startup gate

- `init_main_loop()` installs the SIGUSR2 event handler before trying to block the reserved signal. The handler only records the event, and SIGUSR2 currently has no router action. Previously, a failure of the later block operation was merged into the hard `signal_status` prerequisite, which prevented `init_router()` from running even though the handler was available.
- Retain this failure separately as optional startup status, report it, and merge it into the router result as DEGRADED. Fatal signal-handler setup failures remain hard gates; a SIGUSR2 block failure alone no longer suppresses router startup.
- Added a regression to `init_router_result_policy.c` and source-contract assertions to `check_dev_init_boot.py`. Exact-head Process lifecycle GNU89/ASan/UBSan and source-checker Actions are required; no local test execution is claimed.
- Parent `db8372c898d81f0e7a4925af0381e58f9019a2da` passed all applicable push workflows. Its XY-C1 Build, TRX verification and artifact upload completed successfully in run #47252541130. The new source SHA still requires a fresh XY-C1 artifact and exact-head Actions; no router hardware L4 is claimed.

## 2026-12-04 — Fix unresolved RC service-status helper in firmware link

- XY-C1 run 47251374677 on 494c052049d21462a7e5be6e70d65561026f1aff passed earlier checks and then failed during the RC object link with an undefined reference to rc_first_service_start_status.
- The helper is a static inline in service_start_status.h; services_ex.c called it without including that header, while rc.c already included it. Added the missing source include and a regression assertion in check_process_lifecycle_integration.py.
- On 81cb5de0247db444a2787b2b8dd3b8fba3dd378e, Process lifecycle and MiniUPnP config Actions were in progress at last poll; a fresh firmware link is expected from this source change.
- This fixes a genuine firmware link defect; no L3 or hardware L4 pass is claimed until the fresh exact-head build and artifact upload complete.

## 2026-12-04 — Fix whitespace-sensitive lifecycle lock return contracts

- Exact-head MiniUPnP config run `47251835809` on `fd08b60b7f341e691af247026e66125ed6d870bf` failed at embedded Python line 638. The checker compacted a multiline C call, which retained one separator after the opening parenthesis, but expected no separator.
- Process lifecycle run `47251835584` on the same SHA failed on the corresponding assertion in `check_miniupnpd_lifecycle_lock.py`. Updated both expected strings to the actual normalized call, `miniupnpd_lifecycle_lock_finish( lock_fd, ...)`.
- The broader `check_process_lifecycle_integration.py` stale-wrapper assertions were also corrected in `1c4a4a3`; its exact-head run was queued at last poll.
- No runtime behavior changed; no firmware L3 or router hardware L4 pass is claimed.

## 2026-12-04 — Update process integration checker for locked firewall helper

- Process lifecycle run `47251579187` on `7c8e08d1e20043150dccde07e9d2d26a784f90c7` reached `scripts/check_process_lifecycle_integration.py:3025` and failed because its firewall assertions still targeted the thin public wrapper in `net.c`.
- Replaced that source contract with checks against the lock-held implementation in `services_ex.c`: AP-mode gate, process inventory and preflight before firewall restore, locked UPnP refresh, first-error aggregation, preserved errno, and final lifecycle-lock release.
- Process lifecycle on `fd08b60b7f341e691af247026e66125ed6d870bf` was still pending at last poll. Its config-workflow run `47251835809` failed; exact assertion diagnosis remains outstanding.
- The update is source-checker only. No new production behavior, firmware L3 or hardware L4 is claimed.

## 2026-12-04 — Correct MiniUPnP first-error aggregation source contract

- Exact-head MiniUPnP config run `47251579231` on `7c8e08d1e20043150dccde07e9d2d26a784f90c7` reached the embedded firewall source contract and failed at line 636: the checker expected a direct return from `rc_first_service_start_status()`.
- The implementation assigns the aggregate to `status`, restores the original firewall errno when appropriate, then returns `miniupnpd_lifecycle_lock_finish(lock_fd, status, "firewall restart")`. Updated the workflow and lifecycle checker to assert the actual contract and lock-release return.
- Process lifecycle run `47251579187` remained in progress at last poll. The earlier XY-C1 run on `494c052` also remained in progress; its compile command includes the shared source directory, but no L3 result is claimed.
- Validation/source-contract only; no new runtime behavior and no hardware L4 result.

## 2026-12-04 — Repair the remaining MiniUPnP workflow and lifecycle contracts

- On commit `494c052049d21462a7e5be6e70d65561026f1aff`, the Process lifecycle checker still had two assertions that expected firewall restore and UPnP refresh inside `net.c::restart_firewall()`; update them to verify the actual locked helper and its preflight/restore/refresh/unlock sequence.
- The MiniUPnP config workflow change in the same commit introduced two Python-contract defects: the `firewall_policy` read lost its YAML block indentation, and a missing comma concatenated two expected source paths. The corresponding workflow run had no jobs and failed immediately. Corrected both.
- The process and XY-C1 workflow compile commands now include `trunk/user/shared/src` for the focused process-inventory header; their push/PR path filters already include the dedicated preflight header from `494c052`.
- These are test/workflow corrections only. Exact-head Process lifecycle, MiniUPnP config, Firewall Startup and XY-C1 runs are required before declaring the slice green or L3; no hardware L4 result is claimed.

## 2026-12-04 — Update MiniUPnP config and focused test build contracts

- Exact-head Firewall Startup run `47250893354` on `1deb9474183d29def460178db4381302db2ad02f` passed after the duplicate WAN/RC source contract was moved to the lock-held helper. USB modem WDM/NDIS, AI handoff, 802.1x, WAN route and WAN DHCP callback regressions also passed on that SHA.
- MiniUPnP config stability still carried the previous inline-firewall source assertion. Replaced it with checks for lifecycle-lock acquisition, process-inventory preflight before firewall restore, lock-held UPnP refresh, and unlock after refresh; added the dedicated header to its path filters.
- Added the shared-source include directory to the XY-C1 and Process lifecycle UPnP policy-test compile commands and tracked the new header in both workflows' path filters.
- Process lifecycle and XY-C1 runs on `1deb947` were pending at last poll. This is CI/build integration only; no firmware L3 or router hardware L4 pass is claimed.

## 2026-12-04 — Update the duplicate core-firewall status contract

- Exact-head Firewall Startup run #47250586043 passed the new focused UPnP C test, the new firewall preflight/order checker, and the earlier WAN/storage/IPv6/VPN status checks. It then reached a second, older firewall source-contract block later in `check_modem_wan_start_status.py` that still expected the removed inline `restart_firewall()` implementation.
- Updated the second block to assert the public delegation and the locked helper's firewall restore, UPnP refresh, first-error aggregation and lock-release path. The earlier checker block was already updated and passed on that exact head.
- Validation-only correction; no production source changed. Re-run Firewall Startup and the target XY-C1 build on the resulting SHA.

## 2026-12-04 — Point shared startup contract at the isolated firewall policy

- Exact-head Firewall Startup run #47250369921 passed the new C policy test and the dedicated firewall preflight/order checker, then the older cross-module startup checker failed because its newly added assertion still looked for the helper in `miniupnpd_daemon_policy.h` after the helper had been moved to the dedicated header.
- Updated `check_modem_wan_start_status.py` to read and validate `miniupnpd_firewall_restart_policy.h`. The C policy compile now passed on the failed-run head after the dedicated header isolated it from unrelated static daemon helpers; the remaining failure was checker-only.
- Re-run the exact Firewall Startup and XY-C1 workflows on the correction commit. No firmware build or router hardware result is claimed here.

## 2026-12-04 — Isolate firewall preflight policy from the MiniUPnP daemon header

- Exact-head Firewall Startup run #47250082194 passed the updated source-order checker but its standalone UPnP policy compile failed under `-Werror`: including the broad `miniupnpd_daemon_policy.h` pulled in unrelated file-local static functions that this focused test did not call, producing unused-function diagnostics.
- Moved only the tri-state firewall preflight function into a small dedicated `miniupnpd_firewall_restart_policy.h` that owns the process-inventory dependency. The production caller and focused test include this narrow header; the broad daemon policy header returns byte-for-byte to its prior content. Workflow path filters now watch the dedicated header.
- This is a compile-scope correction, not a change to the firewall preflight behavior. Re-run exact-head Firewall and XY-C1 Actions; no firmware L3 or physical L4 result is claimed.

## 2026-12-04 — Move MiniUPnP preflight policy to its owning daemon header

- Exact-head Firewall Startup run #47249382716 passed the new UPnP C policy and ordering check, then the existing `check_modem_wan_start_status.py` failed because it still asserted the former inline `restart_firewall()` implementation. Replaced that stale source contract with checks for the locked helper, preflight-before-restore ordering, and refresh-under-lock.
- XY-C1 run #47249381935 failed compiling because the first patch added `process_inventory.h` to generic `upnp_restart_policy.h`, whose broad consumers do not all have the shared include path. Moved the preflight adapter into `miniupnpd_daemon_policy.h`, which already owns the process-presence type and error mapping, and kept the generic policy header dependency-free.
- No new runtime behavior beyond the preceding firewall fix. Re-run exact-head Firewall and XY-C1 workflows after this correction; no firmware L3 or hardware L4 pass is claimed here.

## 2026-12-04 — Preflight and serialize MiniUPnP around firewall rebuild

- The firewall builder recreates IPv4 filter/NAT tables and flushes MiniUPnP dynamic chains before `restart_firewall()` requests a lease reload. Previously, a failing/UNKNOWN process inventory was discovered only after the destructive table restore: the daemon correctly refused to signal an unverified process, but existing port mappings had already been removed.
- Firewall restart now acquires the MiniUPnP lifecycle lock, validates process inventory before any table restore, rejects UNKNOWN/invalid state without touching firewall rules, performs the rebuild, then calls the lock-held UPnP refresh before releasing the lock. This serializes the complete rebuild/refresh against managed MiniUPnP start/stop/update operations. AP-mode no-op and partial-firewall-failure no-start behavior remain intact.
- Added GNU89 ASan/UBSan tri-state preflight cases and an exact-source ordering contract to the firewall workflow. Local checkout execution unavailable; exact-head Actions required. No hardware L4 claim.

## 2026-12-04 — Align safe-remove checker with fail-closed stop gate

- Exact-head USB storage hotplug run #47247513214 on `ba31425b7f02a238097a4e7cf7cdb49aa62a3af5` passed the full caller-graph/lock-order checker and all compiled tri-state policy cases, then failed in `scripts/check_storage_safe_remove.py`. Its shared start/stop assertion still required the old `if (need_restart_fw)` condition after the stop path was intentionally tightened to `if (need_restart_fw && !firewall_refresh_blocked)`.
- Updated the standalone checker to distinguish start and stop gates and explicitly assert FTP/Transmission/Aria final-state blockers. No production source changed. Exact-head rerun required; no full firmware or hardware PASS claimed.

## 2026-12-04 — Normalize multiline storage firewall assertion whitespace

- Exact-head USB storage hotplug run #47246986895 on `0a654f01e0c88f2194ce3b64bdb348ddd79c233e` reached the final source-contract checker and failed at the Transmission/Aria refresh-call assertion. The production calls intentionally place the first argument on the line after the opening parenthesis; the checker collapsed newlines to spaces but its expected string omitted that space. This was a checker false negative, not a C policy-test or source failure.
- Adjusted the expected normalized call spelling to include the single space introduced by whitespace compaction. No firmware source/test behavior changed; rerun the exact Storage workflow on this commit.

## 2026-12-04 — Keep storage source assertions outside the per-service branch

- During post-commit diff review of `39ef8e6`, the new storage firewall contract assertions were found inserted between an `if/else` branch in the embedded Python source checker. Moved them after the per-service loop so the `stop_ftp` / other-service branch remains syntactically intact; assertions are unchanged in meaning.
- This is a workflow-only correction. The production source fix and GNU89 tri-state policy cases remain those in `39ef8e66acb8e96d4f3a95f4345b8e5752d834c1`; exact-head Storage hotplug, process lifecycle, and XY-C1 runs must be inspected before claiming validation.

## 2026-12-04 — Gate storage firewall rebuild on final daemon presence

- The storage-eject stop group treated Transmission/Aria's tri-state process result as a Boolean before stopping. `PROCESS_PRESENCE_UNKNOWN` is negative and therefore truthy; when inventory failed, the stop helper correctly refused name-wide signalling, but the stale pre-stop value still authorized a broad firewall/UPnP rebuild. A rebuild could also be triggered by one absent daemon while another FTP/Transmission/Aria daemon remained RUNNING or UNKNOWN.
- Added pre/post presence policy: refresh is requested only when a previously RUNNING/UNKNOWN Transmission or Aria daemon is confirmed ABSENT. The shared rebuild is blocked unless each configured dynamic-mapping daemon's final inventory is positively ABSENT. Failed/unknown stops now preserve the existing firewall/UPnP state while storage removal returns failure.
- Added GNU89 ASan/UBSan policy cases for tri-state transitions and invalid values, plus exact-source workflow assertions for Transmission, Aria, FTP and the shared final-state gate. Local checkout execution was unavailable; exact-head Storage hotplug and XY-C1 Actions remain the validation requirements. No physical-router L4 claim.

## 2026-12-03 — Make Switch CLI rollback checks whitespace-insensitive

- Exact-head Switch CLI run `47242427382` on `cdc8ba72a63e927c0f988b0162bde35183eab561` passed the GNU89 ASan/UBSan policy test and preceding MTK ESW source checks, then failed at Python source-checker line 429. The production VLAN rollback code normalizes both port and VLAN restore errors; its assignments are line-wrapped, while the checker searched for single-line text.
- Updated the workflow contract to compact whitespace before asserting both normalization assignments. This removes a formatting-only false negative without weakening the semantic assertions. Exact-head Switch CLI Actions on this workflow commit are required to close the failure.
- Exact-head Switch CLI run `47245881371` on `0f54da4a8defd16ac1768cf1c1aabd440c5bfc4e` passed after the whitespace-insensitive contract repair. The current-head AI docs, MiniUPnP UDP/select/NFQUEUE, 802.1x and Workflow Size Guard runs also passed.

## 2026-12-04 — Align WAN route source contract with checked LLTD restart snapshot

- WAN route regression #47244161238 on production SHA `4b79fc6a985ee1ad1ecff128dcc6ce1824f205a5` failed only at the obsolete inline source assertion that required `nvram_match("lltd_enable", "1")` after service teardown. The production LLTD fix intentionally snapshots the checked NVRAM value before teardown and uses `wan6_lltd_restart_after_stop()`; the IPv6-specific source contract already checks the fail-closed preflight and policy cases. The host tests in the WAN route job had completed before the stale source assertion failed.
- Updated `.github/workflows/wan-route-status.yml` to require the new checked restart helper and reject the old lossy NVRAM match. This is validation-only; no firmware source behavior changed.
- Local checkout/test execution was unavailable in this session. Exact-head Actions on the resulting commit are required; no PASS is claimed here.

## 2026-12-03 — Repair IPv6 source-checker test-file load order

- Corrected the LLTD regression source-checker edit so `wan6_teardown_test` is loaded before its new assertions. The initial insertion had joined the test-file assignment to the last assertion; this is a checker-only repair, with no additional firmware source changes.
- The follow-up exact-head IPv6 Actions run must validate the corrected Python checker and GNU89 policy test; the preceding `4b79fc6` run is not considered a PASS.

## 2026-12-03 — Snapshot LLTD restore intent before IPv6 teardown

- `full_restart_ipv6()` stopped LLTD during IPv6 mode changes, then used legacy `nvram_match("lltd_enable", "1")` after other teardown/reconfiguration. A checked NVRAM read failure collapses to false, so a previously enabled LLTD daemon could remain stopped without an error.
- The restart path now reads `lltd_enable` with `nvram_get_checked()` before acquiring the DNSMasq lock or stopping services. Read failure aborts before teardown; a missing key keeps the legacy disabled default. The captured restore intent, not a later lossy read, controls LLTD restart after a confirmed successful stop.
- Added policy regressions for checked configuration errors/invalid states and for stop-success gating. The existing IPv6 service-type workflow already compiles `wan6_teardown_policy.c` with GNU89, ASan and UBSan and checks `net6.c` integration.
- No local firmware or physical-router test is claimed; exact-head Actions status must be inspected after commit.

## 2026-12-03 — Preserve checked iNIC radio state during VLAN restart

- `switch_config_vlan(0)` previously used `get_mlme_radio_rt()` after programming the runtime VLAN table. That legacy getter maps NVRAM backend errors to zero, so an unreadable radio state was treated as radio-off and the iNIC switch isolation reset was silently skipped.
- Runtime VLAN restart now checks `mlme_radio_rt` only when the iNIC main interface is up. A read error propagates out of `switch_config_vlan()`; `restart_switch_config_vlan()` already keeps WAN PHY quiesced on any topology/reconciliation error. Interface-down remains a no-op without an unnecessary NVRAM read.
- Added a fail-closed bridge policy and GNU89 regression coverage for down/up, radio-on/off, read errors and invalid inputs. The existing LAN bridge workflow compiles the policy test with ASan/UBSan and runs a source contract.
- No local firmware or physical-router test is claimed; exact-head Actions status must be inspected after commit.

## 2026-12-03 — Fail closed on obsolete NVRAM cleanup errors

- `nvram_cleanup_obsolete_legacy_key()` previously logged checked-read and `nvram_unset()` failures but returned no status. `nvram_convert_old_params()` therefore reported success and allowed router startup to continue with an incomplete legacy-key migration.
- The cleanup path now distinguishes absent, present, and read-error results; it never unsets after an uncertain read, propagates unset failures, attempts all independent obsolete-key cleanups, and returns the first failure to the existing fatal migration gate before NVRAM defaults are restored.
- Added injectable cleanup callbacks and regressions for absent/present keys, lookup failure, unset failure, invalid presence results, and invalid arguments. The Process workflow already compiles this test with GNU89, ASan and UBSan and runs the PID 1/RC source contract.
- Local GNU89 ASan/UBSan policy smoke test passed. Exact-head Actions are pending; no MIPS firmware/TRX or physical-router result is claimed.

## 2026-12-03 — Fail RAETH probe when MTK ESW control registration fails

- `rather_probe()` previously ignored `esw_ioctl_init()` after publishing the netdevice. A fixed-major `register_chrdev()` failure therefore left Ethernet registered but the switch ioctl device and link-status hook unavailable, with no probe error.
- Switch-control initialization now runs after the driver's resources/debug interface are ready but before `register_netdev()`. Its error is logged and propagated through the existing probe cleanup. If netdevice registration subsequently fails, the successful switch-control registration is unwound before the netdevice is freed.
- `esw_ioctl_init()` now clears the idempotent B-WAN initializer flag when `register_chrdev()` fails, allowing a later probe retry to initialize the common mapping again.
- The Switch CLI source contract checks the init-before-publication order, checked error path, unwind ordering, and failed-`register_chrdev` state reset.

## 2026-12-03 — Serialize the canonical B-WAN table initializer

- Follow-up source tracing corrected the earlier missing-initializer diagnosis: `ioctl_mt762x.c` includes `ioctl.c`, and the included common `fill_bridge_members()` already populates all seven B-WAN modes and seeds U-Boot VID 1/2 pool bits. The earlier commits added a second copy of that table rather than discovering a missing mapping.
- The real ordering hazard is that `raether_probe()` publishes the netdevice with `register_netdev()` before it calls `esw_ioctl_init()`. An early `ei_open()` can therefore reach `esw_ioctl_init_post()` before the probe's common initializer. The MTK ESW init-post path now calls the canonical helper as a fallback.
- The common helper is now idempotent under the existing `esw_access_mutex`: the first caller fills the matrix and pool markers; concurrent or subsequent calls do not rewrite state that the switch callbacks/ioctls may already be reading. Teardown resets the initialized flag for a later probe.
- The Switch CLI source contract checks all eleven canonical port/rule entries, U-Boot VID markers, serialized one-time initialization, both call paths, and the register-netdevice-before-ESW-init order. The duplicate table and duplicate source contract were removed.

## 2026-12-03 — Propagate MTK ESW startup configuration failures

- `ei_open()` previously discarded the return value of `esw_ioctl_init_post()` and continued with `forward_config()`, queue startup and interrupt enable. It now stores the status and enters its existing `fail_open` cleanup before forwarding setup on any switch initialization error. The Switch CLI source contract pins that error gate before `forward_config()`.

## 2026-12-03 — Propagate MTK ESW startup configuration failures

- `ei_open()` called `esw_ioctl_init_post()` but discarded its return value, then continued with `forward_config()`, started the Ethernet queue and enabled interrupts. The MTK ESW initializer already returns checked MDIO/register failures from bridge-mask, MAC-enable, VLAN and IGMP configuration; ignoring them could bring up the interface with a partially programmed switch after the open path had explicitly detected an error.
- `ei_open()` now stores the result in `err` and enters its existing `fail_open` cleanup path before forwarding configuration whenever ESW initialization fails. The Switch CLI source-contract checks the error branch is ordered before `forward_config()` and targets the existing cleanup label.

## 2026-12-03 — Make B-WAN source-contract extraction newline-safe

- The production initializer follows the surrounding kernel style with `static void` and the function name on separate lines. The source-contract used a same-line signature literal, which would fail before checking the mapping. Changed the extractor to anchor on the unique `esw_fill_bridge_members(void)` declarator instead.
- The mapping assertions still cover all eleven entries across seven bridge modes and the U-Boot VID 1/2 pool markers.

## 2026-12-03 — Cover every MTK ESW B-WAN bridge combination

- Expanded the Switch CLI source contract from four single-LAN cases to all seven supported bridge modes, including LAN3+LAN4, LAN1+LAN2, and LAN1+LAN2+LAN3. The expected table checks both each membership flag and its corresponding WAN-LAN VLAN rule, and asserts the initializer contains exactly the eleven expected assignments.
- This prevents a future edit from silently omitting one physical port or assigning a combined mode to the wrong VLAN rule.

## 2026-12-03 — Preserve U-Boot VLAN rows in the MTK ESW software pool

- Follow-up review of the legacy MTK ESW initialization showed that the bridge-membership initializer also seeded VID 1 and VID 2 in `g_vlan_pool`. The current driver resets tracked VLAN rows starting at VID 2; without marking the U-Boot-preloaded VID 2, a bridge transition that moves untagged WAN traffic to another VID could leave the old VID 2 row active with stale membership.
- Restored the `CONFIG_MT7530_GSW`-guarded VID 1/2 bookkeeping in `esw_fill_bridge_members()`. The source contract now asserts both initial pool markers remain present before the VLAN membership map is cleared and initialized.

## 2026-12-03 — Restore MTK ESW B-WAN membership initialization

- `g_bwan_member` was a static zero-initialized matrix used by LAN/WAN forwarding masks and VLAN-rule selection, but this driver had no write or initialization path for it. As a result, supported B-WAN bridge modes behaved as though no LAN ports belonged to WAN, omitting those ports from the bridge masks and VLAN programming.
- Added explicit LAN1, LAN2, LAN3, LAN4, LAN3+LAN4, LAN1+LAN2, and LAN1+LAN2+LAN3 membership rows, with each physical port bound to its corresponding WAN-LAN VLAN rule. The disable and disable-WAN modes remain empty. The full matrix is populated at the start of `esw_ioctl_init_post()`, before the first mask or VLAN operation.
- The Switch CLI source-contract suite now checks every port/rule binding and ensures initialization precedes the first bridge-mask application.

## 2026-12-03 — Roll back partial MTK ESW VLAN-create operations
- Exact-head Switch CLI #47237882090 exposed a real regression-test failure: the transaction normalized primary snapshot/apply errors but forwarded positive return values from rollback callbacks unchanged. Normalize only nonzero port/VLAN restore statuses before invoking the diagnostic callback; zero remains success. Added coverage for positive statuses in both VLAN-only and port-stage rollback branches, while preserving original operation errors.

- Fixed a rollback-bookkeeping edge case: when the VLAN row had been restored successfully but a port-register restore failed, the callback still set the VLAN pool bit. The later bulk reset interprets that bit as a row to delete, so it could erase the just-restored pre-existing VLAN. The cleanup marker is now retained only when VLAN-table restoration itself fails; a port-only rollback failure preserves the pool state restored by `esw_vlan_create_restore_vlan()`. Added a host-policy regression for success, negative error and positive error statuses.
- Extended the transaction regression with null/incomplete operation-table rejection, positive callback status normalization at snapshot/VLAN/port stages, and a failed VLAN-only rollback callback; all checks also assert that recovery preserves the original operation error.
- Scoped the rollback-order source contract to the `apply_ports()` failure branch: the earlier global text search matched the legitimate `restore_vlan()` call in the separate VLAN-write failure branch and would otherwise report a false ordering failure.
- Reworked the policy source contract to extract `mtk_esw_vlan_create_transaction()` by balanced braces instead of stopping at the first C comment; the in-function recovery comment had hidden the rollback callbacks from the old substring parser. The subsequent 9ab run reached this second checker after all C policy tests passed.
- Corrected the workflow extractor's VLAN-accept function boundary: the newly inserted transaction callbacks had moved ahead of `vlan_create_entry()`, so the old substring boundary included callback bodies and falsely tripped the unrelated `return status` contract. The first exact-SHA run passed the compiled policy regression; its source-contract failure is now isolated and fixed.
- Kept the callback declarations aligned with the workflow's exact source-contract anchors, so CI can extract each transaction stage without relying on whitespace.

- `vlan_create_entry()` published the VLAN table row, then changed each member port's PVID/PVC attributes. A later MDIO failure returned immediately, leaving already-updated ports and the new VLAN row active even though the ioctl reported failure.
- Added a checked VTCR RD_VID snapshot (including the hardware INVALID flag), plus pre-mutation snapshots of each affected port's PVID/PVC registers and the previous VLAN-pool bit. The create path now runs as snapshot → VLAN commit → port configuration.
- Any port-stage failure restores affected ports in reverse order and then restores the previous VLAN row (or clears a previously absent row). Rollback continues after individual repair failures and preserves the original operation error. A failed VLAN-row restore retains the VID in the software pool for follow-up cleanup (reserved VID 1 is excluded from the bulk reset loop); a port-only restore failure preserves the previous pool bookkeeping.
- Added host tests for valid/absent VLAN readback, timeout and every MDIO failure stage, successful transaction ordering, VLAN-write failure recovery, partial port failure recovery, rollback failure reporting, and snapshot failure with no mutation. Exact-head Switch CLI Actions will validate the kernel policy test and source integration; hardware/firmware L3 and physical L4 are not inferred.

## 2026-12-03 — Bound RTL8367 storm-rate selectors before ioctl

- The RTL8367 kernel driver defines an inclusive storm-control input range of 0..1024 Mbps and rejects values above 1024. Its four control handlers otherwise receive the unsigned user value unchanged; the RC API had no matching pre-ioctl validation.
- Added a shared multi-valued rate predicate and apply it to unknown-unicast, unknown-multicast, multicast and broadcast wrappers. Zero remains valid to preserve the existing kernel behavior; values above 1024 now fail with `-EINVAL` before device access.
- Extended the GNU89 control-policy regression for 0, 1, 1024, 1025, 65535 and `UINT_MAX`. The Switch CLI workflow source contract checks all four guards precede ioctl while preserving rate selectors as multi-valued (not boolean).
- Parent `e3d07fe66dbb06a8f419582dad4abd1edf15db1d`: VLAN rule ID policy/source/test committed; exact-head Actions still require a fresh poll before their final status can be recorded. This storm-rate slice requires new exact-head validation. Firmware L3 and physical-router L4 remain unverified.

## 2026-12-03 — Reject RTL8367 VLAN rule IDs outside the UAPI table

- The RTL8367 UAPI defines exactly six VLAN rules (WAN_INET, WAN_IPTV and WAN_LAN1..LAN4). The upstream kernel handler rejects IDs above rule 5 before indexing its six-element rule arrays, but `phy_vlan_rule_set()` did not validate `rule_id` and unnecessarily issued an ioctl for arbitrary selectors.
- Added an explicit six-entry rule-ID policy and reject `6`, larger values and `UINT_MAX` with `-EINVAL` before field packing/device access. VID, priority and tagged checks remain unchanged.
- Extended the GNU89 VLAN policy test with rule IDs 0, 5, 6, 255 and `UINT_MAX`; the exact-head Switch CLI source contract now requires the rule-ID guard to precede both packing and ioctl.
- Parent `fb7ebbec313a6a6b01ed88a5ff27687f777edb56`: Switch CLI #47233870951 PASS (new port-selector ASan/UBSan and source-contract checks reached); workflow-size #47233871246 PASS; HTTPD #47233870990, AP/router #47233871022, 802.1x #47233870930, MiniUPnP UDP #47233871033, select #47233871093, NFQUEUE #47233871250, AI docs #47233871042 and process inventory #47233871563 PASS. NVRAM #47233871027, Process #47233870892 and XY-C1 #47233871018 were still running at checkpoint. This new VLAN rule-ID source/test slice requires fresh exact-head Actions; firmware L3 and physical-router L4 are not inferred.

## 2026-12-03 — Reject invalid RTL8367 port selectors before ioctl

- The RTL8367 status/speed/byte counters and link-mode APIs accepted any integer selector and passed it to the device ioctl. The CLI status/speed/MIB commands likewise performed the ioctl before discovering that an unknown selector had no display name.
- Replaced the duplicated port-name switch with one table-driven UAPI selector map. Public APIs now reject IDs absent from that map with `-EINVAL` before opening the device; CLI display paths validate before ioctl while preserving the WAN/LAN aggregate link commands.
- Added GNU89 boundary coverage for known selectors, gaps, out-of-range/UINT_MAX values and empty maps. The switch workflow now compiles/runs the test under ASan/UBSan and source-checks all four public API guards plus the three CLI pre-ioctl guards.
- Parent `beb66d44715d2a1b75d37da8e110a488e12cc355`: exact-head Switch CLI #47230763753, AI handoff #47230763997, workflow-size #47230763883, MiniUPnP UDP #47230763764, NFQUEUE #47230763866, select #47230764028 and 802.1x #47230763909 all PASS. The port-selector source/test/workflow slice requires fresh exact-head Actions; no firmware L3 or physical-router L4 result is implied.

## 2026-12-03 — Correct signed RTL8367 power guard source contract

- Exact-head Switch CLI on 34c1bf5dedbb152c031930f5e3e277b82f23ea4f ran the new control-policy host binary successfully, then failed the Python source contract at phy_ports_power(int power_on). The production wrapper intentionally casts signed power_on to unsigned before checking 0/1, ensuring negative values are rejected; the contract expected the bare identifier and did not match the correct cast.
- Updated only the workflow's expected guard argument to (unsigned int)power_on. Production code and behavior are unchanged. This allows subsequent LED and bridge source checks to execute.
- Parent 34c: workflow-size #47230546467, AP/router #47230546422, 802.1x #47230546431, MiniUPnP select #47230546856 and NFQUEUE #47230546492 PASS. AI docs, XY-C1, NVRAM, process inventory, HTTPD and UDP were in progress.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Validate RTL8367 LED and bridge enumerations

- CLI command documentation specifies LED action modes 0..11 and WAN bridge mode/isolation values 0..8 and 0..3. Their low-level wrappers previously forwarded arbitrary values directly to ioctl.
- Added explicit range predicates and reject invalid values with `-EINVAL` before ioctl for both LED groups and the bridge-mode wrapper. Boolean on/off controls remain 0/1-only; storm-rate controls remain multi-valued and are not passed through the boolean validator.
- Extended the GNU89 + ASan/UBSan host test and Switch CLI source contract for valid boundaries and invalid adjacent/out-of-range values.
- Parent `d89e2c5684e9f47a450fff9c7cf775753a61129e`: the previous binary-selector change and exact-head Actions still require live verification; this commit's exact-head results are pending.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Preserve multi-valued RTL8367 storm and LED controls

- Review of the new binary-selector guard found it had also been applied to four storm-rate wrappers and two LED mode wrappers. Those APIs are multi-valued (CLI documents storm rates 1..1024 and LED modes 0..11), so the bool predicate would incorrectly reject valid values.
- Removed the boolean guard from all six multi-valued wrappers while retaining 0/1 guards only for port power, iNIC isolation/disable, jumbo frames, Green Ethernet, EEE and IGMP snooping.
- Extended the source contract to assert the boolean helper is absent from the storm and LED wrappers.
- Parent `fa54e3279679b58a37273cfeafa014c75c06556e`: boolean control test and exact-head Actions still require verification; this correction itself is pending.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Reject non-boolean RTL8367 on/off selectors

- RTL8367 CLI commands for port power, iNIC isolation/disable, jumbo-frame acceptance, Green Ethernet, EEE and IGMP/MLD snooping document binary values, but the corresponding low-level wrappers forwarded any integer/unsigned selector to ioctl.
- Added `switch_rtl8367_boolean_selector_is_valid()` and reject values outside 0/1 with `-EINVAL` before ioctl for whole-port, WAN, LAN, iNIC, jumbo, green, EEE and IGMP controls.
- Added GNU89 + ASan/UBSan host coverage for 0, 1, 2, 255 and UINT_MAX, plus source-contract coverage across all nine wrappers.
- Parent `e04aeb87ee47ba16edd587758c8aee17e9f2e106`: RTL8367 VLAN regression passed locally with GNU89 + ASan/UBSan. Switch CLI #47230014040, AI docs #47230013974, workflow-size #47230014447, NVRAM #47230014166, XY-C1 #47230014025, process inventory #47230014171/#47230014114, 802.1x #47230014547, select #47230014303, UDP #47230014681, NFQUEUE #47230014089, AP/router #47230014219 and HTTPD #47230014851 were pending/in progress at last poll.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Validate RTL8367 VLAN accept-frame mode before ioctl

- `phy_vlan_accept_port_mode()` previously forwarded the selector and port mask without validating them. The CLI documents mode values 0..2, corresponding to the SDK's ALL, TAG_ONLY and UNTAG_ONLY accept-frame enum values; the legacy RTL8367 API uses a 14-bit port domain (0..13).
- Added a shared policy predicate requiring mode 0..2 and rejecting port-mask bits outside `0x3FFF`. The public wrapper returns `-EINVAL` before issuing the ioctl on invalid input.
- Added host cases for all valid modes, negative/oversized selectors, bit 14 and all-high-bits masks, and extended the source contract to verify validation occurs before the ioctl.
- Parent `0ab13d2ec198809176b3162f5ec7a22f60776068`: local 14-bit VLAN mask regression passed GNU89 + ASan/UBSan. Exact-head Switch CLI #47229744884, AI docs #47229745035, workflow-size #47229744776, NVRAM #47229744988, process inventory #47229744976, 802.1x #47229744929, select #47229744828, UDP #47229744945, NFQUEUE #47229744897 and AP/router consumer #47229744821 were in progress/pending at last poll.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Preserve the RTL8367 legacy API's 14-port VLAN mask

- Review caught a compatibility mismatch in the first VLAN validation draft: the bundled RTL8367C SDK reports an eight-port mask, but `switch_rtl8367.c` is the legacy `/dev/rtl8367` userland backend. Its existing IGMP static-port wrapper explicitly validates port indexes through 13, so using an 8-bit VLAN membership mask would reject valid logical ports 8..13.
- Corrected the RTL8367 userland VLAN policy to accept `0x0000..0x3FFF`, retaining 14 logical port bits while rejecting bit 14 and above. VID/FID/priority/tag ranges and validate-before-pack behavior are unchanged.
- Updated host cases to accept bit 13 and reject bit 14; updated the workflow's exact source-contract expected mask. The previous 8-bit draft passed local GNU89 + ASan/UBSan, but the 14-bit correction requires a fresh run.
- Parent `bc2dc7e7fbbc4562a27ee7b7f89785b0921640f5`: workflow-size #47229459672 PASS; AI docs #47229459466 PASS; Switch CLI #47229459606 had all new VLAN steps PASS and was still running later MDIO checks; XY-C1 #47229461411, NVRAM #47229459522 and process inventory #47229459551 were in progress.
- No firmware or physical-router validation is implied.

## 2026-12-03 — Reject RTL8367 VLAN arguments before lossy ioctl packing

- The in-tree RTL8367C SDK defines eight logical ports (`RTK_MAX_NUM_OF_PORT=8`, `RTK_MAX_PORT_MASK=0xFF`) and a 4-bit FID (`RTK_FID_MAX=0xF`). The userland RTL8367 VLAN wrappers previously applied masks to VID, FID, priority, tag selector and member/untag masks before packing, so oversized/negative inputs could silently alias a different valid configuration.
- Added `switch_rtl8367_vlan_policy.h` to validate VID 0..4094, FID 0..15, priority 0..7, tagged 0/1, port mask 0..0xFF and untag subset of member. The public port-VID, VLAN-entry and rule APIs return `-EINVAL` before packing when invalid; valid fields are then shifted without truncating masks.
- Added GNU89 + ASan/UBSan boundary regression and exact source-contract coverage. Local results will be recorded after execution; GitHub Actions must confirm the exact commit.
- Parent `78595f3b7bc6b37aa160227cf5e25c6487d85a24`: bridge retry exact-head Switch CLI #47228689360, AI docs #47228689494, workflow-size #47228689156, 802.1x #47228689138, select #47228689100, UDP #47228689775 and NFQUEUE #47228689444 passed. NVRAM #47228689607 was cancelled during the raw ioctl/kernel API audit. XY-C1 #47228689446 remained in progress during SmartDNS checks.
- Parent `e2f4194`: Switch CLI #47228806361, AI docs #47228806334, workflow-size #47228806327, AP/router #47228806333, process lifecycle #47228806353 and HTTPD security #47228806352 passed; NVRAM #47228806423, process inventory #47228806466, XY-C1 #47228806418 were pending/in progress.
- No firmware or physical-router validation is implied.

