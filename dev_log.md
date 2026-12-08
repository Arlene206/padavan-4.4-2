## 2026-12-08 — Pin the live xl2tpd PID-file inode until shutdown

- Parent main: b5adfeb9d7e6a5328aa706c31a6c63645a5232f7. The exact-head run #48137341108 exposed that a closed-and-unlinked inode may be reused; a dev/inode snapshot by itself cannot guarantee replacement protection if the old inode is no longer allocated.
- The daemon now retains the descriptor returned by successful PID publication for its entire lifetime. This pins the published inode while the persistent sibling flock prevents cooperating instances from racing the owner check/write path. Shutdown compares the current pathname against the pinned dev/inode, removes only that exact inode, then closes the PID and lock descriptors.
- Added a regression that atomically replaces the PID pathname while the daemon-style descriptor remains open, proves the old inode identity cannot be reused, and verifies stale cleanup leaves the replacement untouched. The helper now returns the still-open descriptor only after complete write/fsync and pathname identity verification.
- Exact-head GNU89/ASan/UBSan and source integration validation pending. The deterministic temporary-file test correction is in parent commit b5adfeb. No L3/L4 claim.

---

## 2026-12-08 — Make xl2tpd inode replacement regression deterministic

- Parent main: 94579e0ca939f5726c12c7216180062145a81988.
- Exact-head xl2tpd workflow #48137341108 passed GNU89/ASan/UBSan compilation but the inode-cleanup runtime test failed: the test unlinked its original temporary file before creating a replacement, allowing the filesystem to reuse the freed inode. The test incorrectly assumed that a later-created pathname occupant must have a distinct inode.
- Keep both temporary files allocated concurrently, record both identities, and atomically rename the replacement over the original path. The regression now deterministically verifies that cleanup leaves a different inode untouched and only deletes the exact requested inode.
- Test-only correction; exact-head Actions pending. No L3/L4 validation.

---

## 2026-12-08 — Serialize xl2tpd startup and publish PID files safely

- Parent main: 04c3709f233fed3dddc7b61c57072b45556949d5.
- The existing xl2tpd reader rejected malformed/unreadable records and verified the previous PID against the executable inode, but its writer still unlinked the stale path before opening it without O_NOFOLLOW. A failed open silently allowed the daemon to continue without a PID file; partial writes and close failures were also ignored.
- Added a persistent sibling .lock file with nonblocking exclusive flock, held until shutdown, to serialize duplicate-start checks and publication. The lock inode is intentionally not unlinked on exit.
- PID publication now opens without following symlinks, validates a single-link regular file owned by the effective user before truncation, retries EINTR/short writes, checks fsync/close, and records the published device/inode. Startup fails closed on publication errors. Shutdown removes only the exact regular-file inode owned by this daemon, preserving a replacement PID file.
- Added GNU89/ASan/UBSan policy tests for lock contention, partial/EINTR/zero writes, symlink rejection, ownership checks, publication and inode-safe cleanup, plus a dedicated Actions workflow and source integration assertions. Exact-head validation pending; no firmware L3/L4 claim.

---

## 2026-12-08 — Make DHCPv6 PID-file publication failure-safe

- Parent main: 3c90ec71b049cb198a4dd5208c456ffc31c018d9.
- After the generic PID-file writer began returning errors, udhcpc6 still ignored that result at initial startup and after either daemonization path. With an explicit -p PIDFILE, it could advertise startup or continue DHCPv6 lease handling without the requested process identity file.
- The background path is particularly important: its PID file already contains the pre-daemon PID. A failed rewrite must not erase the ownership marker, or final cleanup cannot safely remove that stale record. Generic write_pidfile() now keeps the previous owned device/inode until a replacement PID record is completely written; successful publication replaces the marker, while failed replacement keeps cleanup ownership.
- udhcpc6 now fails before discovery if initial PID publication fails. Its background helper returns failure; the no-lease path exits through PID-file cleanup, and the bound path deconfigures the active lease (retrying cleanup if needed) before exiting. The existing -R release-on-exit path still goes through its release handler.
- Extended the PID-file source checker and exact-head BusyBox workflow filters to cover d6_dhcpc.c. GNU89/ASan/UBSan and integration validation pending. No L3/L4 claim.

---

## 2026-12-08 — Correct PID-file declaration checker

- Parent main: `9a0779165c679ce733d30595daa1e75031399177`; exact-head BusyBox run #48134454106 passed all standalone GNU89/ASan/UBSan policy tests and the writer-order assertions, then failed at `check_busybox_pidfile.py:34`.
- The checker expected `extern int write_pidfile(...)`, but the real public header correctly declares `int write_pidfile(... ) FAST_FUNC;` without the redundant extern keyword. Updated the checker to require the actual API declaration. No production code changed.
- Fresh exact-head BusyBox validation is required to confirm both PID-file and procfs integration checkers now pass. XY-C1 c60fb #48134105698 and NVRAM #48134105643 were pending at last poll; L3/L4 remain NOT VERIFIED.

---

## 2026-12-08 — Correct PID-file status checker after exact-head failure

- Parent main: c60fb49b9808ad25d94cf59ca7c07afeac2936ad. Exact-head BusyBox run #48134105658 passed all 10 standalone GNU89/ASan/UBSan C policy executables, then failed at scripts/check_busybox_pidfile.py line 18.
- The new checker encoded literal backslash-n/backslash-t characters instead of matching source line boundaries. It also compared the PID-file call against the first bb_info_msg in the whole file rather than the DHCP server's later started message.
- Replaced those brittle text checks with positional assertions within the writer and within the DHCP server startup block. Added an explicit assertion that the default server PID-file path remains /var/run/udhcpd.pid, and included files.c in the workflow path filters because the checker depends on that default.
- Production changes on c60fb49 are unchanged. The exact-head BusyBox workflow must rerun on this checker correction; no L3/L4 claim.

---

## 2026-12-08 — Fail closed when udhcpd cannot publish its PID file

- Parent main: cc189493788df67e9928daf321af2ea1e7d10dc2.
- BusyBox's hardened generic write_pidfile() helper still returned void. A caller therefore could not distinguish a completed PID-file publication from open, metadata, truncate, write or close failure.
- udhcpd has a mandatory default /var/run/udhcpd.pid and contained a commented-out failure check. It proceeded into DHCP service startup even when its PID file was not published, leaving service stop/restart supervision without the expected identity.
- Changed write_pidfile() to return 0 on successful publication (and retain the optional empty-path no-op) or -1 with the original failure errno. Updated the disabled-feature macro to an integer no-op. udhcpd now terminates before the started message and packet loop when its required PID file cannot be created.
- Extended the production source checker and both workflow path filters to cover the server callsite. Exact-head GNU89/ASan/UBSan and source-checker results are pending. No firmware L3 or physical-router L4 claim.

---

## 2026-12-08 — Repair killall5 diagnostic-order checker

- Parent main: c6cb454a0192a03d39afa0331b0a7ba06f5d6205. Exact-head BusyBox run #48132815136 on its parent dde482 completed all GNU89/ASan/UBSan C policy executables and the generic PID-file checker successfully, then failed only in scripts/check_busybox_pidlist_scan.py.
- The updated checker located bb_perror_msg("can't signal pid %d") without the comma that separates the format string from its argument, so the exact substring did not exist. Its final failure assertion also retained the deleted report_pos variable after the checker changed to combined_error_gate.
- Replaced the brittle locator with the stable bb_perror_msg("can prefix, asserted the signal pid format text, and anchored the final return check to combined_error_gate. No production code changed.
- c6cb454 adds strict fuser PORT/PROTO parsing; its exact-head host regression and this checker correction both require fresh CI on the resulting main SHA. No L3/L4 claim.

---

## 2026-12-08 — Strictly parse fuser network-target arguments

- Parent main: `dde4822804fb832d11f08d958fcaf39b8c3c979f`. The active fuser CLI used `sscanf("%u/%4s")` to recognize `PORT/PROTO`. Since `%4s` stops after four characters, a token such as `123/TCP6junk` was accepted as `123/TCP6`, potentially matching processes against an unintended network table. The port conversion also did not enforce the TCP/UDP 16-bit port range.
- Added a strict allocation-free parser in `fuser_scan_policy.h` for unsigned decimal ports 0–65535 and exact `TCP`, `UDP`, `TCP6`, `UDP6` names. Replaced the truncated scanf parser in `fuser_main()`; kept the file-target fallback semantics.
- Added GNU89 regressions for valid protocol forms, zero/maximum ports, negative/positive signs, over-range/overflow, unsupported/lowercase names, truncated/suffixed protocol text, extra slash and trailing whitespace. Extended the source checker to enforce strict parsing before proc-net path selection and forbid the old width-limited scan.
- Parent SHA `dde4822804fb832d11f08d958fcaf39b8c3c979f` had BusyBox #48132815136 and XY-C1 #48132815020 in progress at last poll; new exact-head Actions must validate this slice. L3/L4 remain NOT VERIFIED.

---

## 2026-12-08 — Preserve killall5 resume errors on compound failure paths

- Parent main: `b2dd9e6cd530ae39657144affcb85e5262b97e14`; exact-head BusyBox procps run #48131926670 passed the killall5 complete PID-generation preflight test and source checker.
- The killall5 error path could fail to resume a process cohort after `kill(-1, SIGCONT)`, but earlier `scan_error` or `signal_error` branches returned first and suppressed the resume failure diagnostic.
- Changed reporting to emit scan, signal and resume errors independently, then return failure if any are set. Extended the source checker to require the resume diagnostic after SIGCONT and before the combined error return.
- Exact-head BusyBox Actions for this focused follow-up are required. XY-C1 #48131926151 remained building at step 45; no L3/L4 claim.

---

## 2026-12-08 — Preflight every killall5 PID generation before signalling

- Exact source baseline: `95caffccbc16ba74f094e5449a6f9bce2b9665f2`. The active `killall5` implementation staged a complete `PID:start_time` snapshot, but the identity-check and per-PID signal were in a single loop. A hard procfs error on a later candidate could be discovered only after earlier processes had already received the requested signal.
- Split the signal commit into two phases: first revalidate every staged PID generation and remove vanished/reused PIDs; abort to the common SIGCONT/resume path if any unexpected error occurs. Only after the whole preflight succeeds does the signal phase begin, and each retained generation is checked again immediately before `kill(2)`.
- Added a GNU89 regression with a valid first candidate and a later EACCES; it asserts no simulated signal is committed. Extended `check_busybox_pidlist_scan.py` to enforce ordering and no per-PID signal inside the preflight loop.
- Exact-head LPRng #48130511800, Process inventory #48130511847, AI handoff #48130511833, NVRAM #48130512026, HTTPD #48130511753, MiniUPnP select/NFQUEUE/UDP #48130511843/#48130511945/#48130511817 and 802.1x #48130511795 all PASS on `95caffccbc16ba74f094e5449a6f9bce2b9665f2`.
- XY-C1 #48130511661 completed HOST-ONLY, with Build/TRX/artifact skipped; L3 and physical-router L4 remain NOT VERIFIED. The new BusyBox change requires exact-head CI.

---

## 2026-12-08 — Add negative-PID LPRng cancellation regression

- Parent main: `1ad0ad4d2f56d7839f3ca91a98cfcc47fe59f4c0`; its exact-head LPRng run #48129599349 passed all host policy executables and failed only the source-checker lookup of the multiline reservation condition.
- The checker locator fix is now in main, but no LPRng workflow run was returned for that checker-only commit despite the checker path filter. Added explicit regression coverage for a negative `pid_t` passed to `lpd_child_remove_signal_decision()`; it must fail with `EINVAL`. The source checker now requires this assertion, and the changed LPRng test path exercises the full workflow against the latest checker.
- This commit changes test/checker/handoff/log only; production behavior is unchanged. Exact-head Actions must verify both the new negative-PID case and the reservation-order source contract.
- XY-C1 on the prior source SHA was HOST-ONLY, with Build/TRX/artifact skipped; L3 and L4 remain NOT VERIFIED.

---

## 2026-12-08 — Match multiline LPRng reservation condition in source checker

- Parent main: `b0d322537f9216dbe66cd2bd7d886bb0f24c2747`; exact-head LPRng run #48129599349 passed all GNU89/ASan/UBSan policy executables, then failed only the source checker at line 682.
- The first locator repair searched backwards for a literal one-line `if (lpd_printer_reservation_publish(`. The actual production condition contains a line break after `if (`, so the literal prefix was absent.
- Replaced the brittle full-prefix lookup with the nearest preceding `if (` and a whitespace-only interior assertion before the reservation callee. The existing reservation failure cleanup, unlock-before-fork and PID-generation ordering checks are unchanged.
- Exact-head AI handoff #48129599378 passed on the parent. Parent XY-C1 #48129138433 was HOST-ONLY: Build, TRX and artifact steps were skipped. L3/L4 remain NOT VERIFIED. The new checker requires exact-head validation.

---

## 2026-12-08 — Fix LPRng source-checker reservation condition lookup

- Parent main: `d2a4df02c12077e5e78a6a4dacbefe76d2b59734`; exact-head LPRng run #48129138080 passed the GNU89 ASan/UBSan child-reaper regression and all preceding LPRng host policy and source checks, then failed in `scripts/check_lprng_sigchld.py:677`.
- The checker located the `lpd_printer_reservation_publish(` callee and then searched forward for the enclosing `if (` prefix. That prefix necessarily occurs before the callee, so the lookup raised `ValueError` although production code and all prior host tests passed.
- Changed only the source-checker locator to find the enclosing reservation condition with a bounded backwards search; retained all marker-before-publication, failure cleanup, unlock-before-fork and identity-publication ordering assertions.
- The corrected checker, handoff and Actions for the resulting commit require exact-head validation. XY-C1 L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Repair LPRng deferred-cancellation regression function boundary

- Parent main: `f0061c566873a0150fef52dca65ff233ae2568ba`; resulting test/handoff/log commit: THIS COMMIT.
- Exact-head LPRng SIGCHLD run #48128647654 failed in its first GNU89 compile step at `lpd_child_reap_policy.c:202`: replacing the previous test signature had left its original standalone function body behind, producing an unexpected top-level brace. No test executable or later workflow step ran.
- Removed the orphaned body and retained its two deferred-decision assertions inside the new `test_remove_signal_is_deferred_for_the_entire_worker_admission_window()` test. The assertions still cover PID-zero deferral decision and published identity decision; no production code or policy expectations were relaxed.
- The parent SHA `f0061c566873a0150fef52dca65ff233ae2568ba` exact-head AI handoff contract #48128647780 PASS. Its LPRng SIGCHLD test failed only at compile syntax; other Actions (XY-C1 #48128647601, process inventory #48128647660, process fail-closed #48128647765 and NVRAM #48128647922) were still running at last poll. This corrective commit needs a fresh exact-head LPRng run.
- L3 XY-C1 and L4 physical-router status are unverified until exact evidence completes. No local firmware build was available.

---

## 2026-12-08 — Cover LPD reservation publication with deferred cancellation

- Base main: `a9956bec5a30d0d5332b8071e0b3b067ddb2f88a`; resulting source/policy/test/checker/handoff/log commit: THIS COMMIT.
- Review of the just-added deferred-SIGUSR2 latch found a second edge in the same race: the marker was enabled only after `lpd_printer_reservation_publish()` returned and after the printer lock was released. A cancellation arriving after the NVRAM busy reservation became visible but before the marker assignment could still be discarded while the worker had not yet forked.
- Moved the marker to immediately before reservation publication, so it now spans NVRAM busy publication, lock release, fork, and PID/start_time capture. Failed reservation publication and failed fork clear both the marker and inherited pending latch; the child branch also clears its private copies.
- Added a pure async-safe signal-action classifier. During the entire publication window SIGUSR2 is deferred (rather than also killing any stale/unpublished PID); outside that window only a published PID > 1 is signalled immediately. GNU89 regression now tests the pre-reservation no-op, pre-fork and PID-publication deferral, published-worker immediate action, and invalid PID no-op.
- Strengthened `check_lprng_sigchld.py` to assert that the marker precedes `lpd_printer_reservation_publish()`, both failed-reservation fields are cleared before continuing, and the successful path retains the marker through fork/PID-generation publication.
- Parent exact-head SHA `a9956bec5a30d0d5332b8071e0b3b067ddb2f88a`: LPRng SIGCHLD #48127426271 PASS; process lifecycle inventory #48127426030 PASS; process inventory fail-closed regression #48127425673 PASS; NVRAM #48127426243 PASS; HTTPD #48127425530 PASS; AI handoff #48127427819 PASS. XY-C1 #48127426244 was still IN_PROGRESS at Build XY-C1; L3/TRX not claimed and L4 remains NOT VERIFIED.
- No local full firmware/toolchain build was available. The current-source LPRng host regression and source checker must pass on THIS COMMIT's exact-head Actions before this slice is considered green.

---

## 2026-12-08 — Preserve LPRng removal signals across worker PID publication

- Base main: `5933e7bf252583c48a2754e20e76ced489d2e8e9`; resulting atomic source/policy/test/checker/handoff/log commit: THIS COMMIT.
- The active LPD parent had a fork-to-PID-publication window: `sig_remove()` handled SIGUSR2 immediately, but `lptstatus.pid` is written only after `fork()` returns in the parent. A cancellation arriving in that interval saw PID zero and was silently discarded even though the newly created worker could already be running.
- Added a `sig_atomic_t` marker for the bounded fork/PID/start_time publication interval and a coalescing pending-SIGUSR2 latch. The handler retains immediate cancellation for an already-published direct child; when it runs during publication, the parent main loop replays the request after draining SIGCHLD and validates the published PID/start_time with `lpd_child_signal_identity()` before signalling. Failed fork and child branches clear the parent-only marker/latch.
- Added GNU89 reaper-policy tests for the zero-PID publication window, a current published generation, no-pending no-op, and missing-generation fail-closed behavior. Extended `check_lprng_sigchld.py` to assert atomic signal-latch handling, SIGCHLD-before-remove ordering, and fork/publication clear points. The existing LPRng workflow already covers all changed paths.
- Reviewed inventory artifact #16197257696 (run #48125186202, source SHA `44a5427a90b2379571fad4997c23f592b8ce8058`). The active Makefile links `LPD_OBJS = lpd.o`, not the legacy `lpd_lisa.c`; observed queue-control signal callers are under `#ifdef REMOVE`, absent from the active build flags. No fixes are claimed for those inactive paths.
- The helper's local GNU89 ASan/UBSan scratch regression passed. Exact-head Actions for this repository slice are pending at commit creation; L3 firmware/TRX and L4 physical-router validation remain NOT VERIFIED.

---

## 2026-12-08 — Correct LPRng include ordering and remove inactive REMOVE-only experiments

- Source fix: `b21e5e4688279dae36150c6426341a3319df0000` moved `#include "lp.h"` before `#include "child.h"` in the active `lpd.c` translation unit. `child.h` declares APIs using `plp_status_t` and `plp_signal_t`; both typedefs are provided by `portable.h`, which is included through `lp.h`. XY-C1 build logs on `729dcc1e9ce1d81262a3c0adab7096b24f32272b` (#48121505603) and `217124452f9085bbaad5cb2c2c9f08ba14640e27` (#48122276157) confirmed the compile failure was at `lpd.o` with these unknown types. Added a source-contract assertion for the required include order.
- Important correction to the preceding LPC status experiment: `Server_active()`, `Do_control_status()` and `Service_all()` were all under `#ifdef REMOVE`, and the observed XY-C1 compiler command did not pass `-DREMOVE`. Those edits therefore did not affect the active firmware. Commit `44a5427a90b2379571fad4997c23f592b8ce8058` restores `getqueue.c`, `lpd_control.c`, `lpd_dispatch.c`, the queue-owner policy header/test and lock-policy workflow to their pre-experiment versions; the unused tri-state helper and its test were removed. Do not treat the earlier disabled-branch edits as production fixes.
- Exact-head host evidence on `44a5427a90b2379571fad4997c23f592b8ce8058`: LPRng SIGCHLD #48125186982 PASS; LPRng lock fallback #48125186302 PASS; HTTPD #48125186281 PASS; AI handoff #48125186353 PASS; workflow-size guard #48125186530 PASS; process inventory #48125186202 PASS. NVRAM #48125186999 and XY-C1 #48125186091 remained IN_PROGRESS at last check. Parent SHA `b21e5e4688279dae36150c6426341a3319df0000` LPRng child regression #48124679785 PASS; XY-C1 #48124679776 remained IN_PROGRESS at last check.
- L3 firmware/TRX validation is not claimed until the exact-head XY-C1 run succeeds; L4 physical-router validation remains NOT VERIFIED. No local full cross-build was available.

---

## 2026-12-08 — Validate LPC status PIDs against queue-owner generations

- Base main: `05f99572ac2dcb488e6940794700807ccc9929bf`; resulting atomic source/checker/handoff/log commit: THIS COMMIT.
- `Do_control_status()` used `Server_active()`, which parsed only the leading PID and trusted `kill(pid, 0)`; a stale queue PID reused by an unrelated process could be reported as a live LPD server. It also passed `Printer_DYN` instead of the configured queue-lock filename. The unspooler lookup did not join its filename to `Spool_dir_DYN`.
- `Server_active()` now resolves the configured filename beneath the spool directory and returns a PID only when `process_pidfile_read_identity(..., "lpd", ...)` validates the recorded PID/start_time generation. LPC status now uses `Queue_lock_file_DYN` and `Queue_unspooler_file_DYN`. No signal is sent by this status path.
- Added source integration assertions for path construction, generation validation, and both configured filenames. Parent exact-head LPRng lock-policy run #48119461001 PASS (including GNU89 ASan/UBSan runtime tests); HTTPD #48119461243 PASS. Parent LPRng reaper run #48119018496 PASS. XY-C1 #48119018482 was still IN_PROGRESS at last check; no L3 completion is claimed. Local full source build unavailable; current-source L3/L4 remain NOT VERIFIED.

---

## 2026-12-08 — Close the LPRng reaped-worker PID reuse window

- Base main: `414510ab9b9ed008fa593c380a3131ceb6e85898`; resulting atomic source/policy/test/checker/handoff commit: THIS COMMIT.
- `waitpid()` releases a PID before returning; the old callback left `lptstatus.pid` set during status-file I/O and a ten-second grace. A pending SIGUSR2 could run `sig_remove()` and send SIGKILL to a new process that reused that PID.
- `lpd_waitpid_system()` now blocks SIGUSR2 for each waitpid call and the callback uses `lpd_reap_owner_pid_detach()` to clear the matching printer-worker PID before restoring the prior signal mask. This occurs before status-file work and the existing 10-second busy grace; the busy flag is retained until the grace completes. Signal-mask restoration is retried after a wait loop if a callback/adapter failure leaves it blocked.
- Added matching/mismatching/invalid-input regression cases plus production source-order assertions. Host GNU89 `-Wall -Wextra -Werror` ASan/UBSan reaper regression: PASS. Exact-head Actions pending; full LPRng firmware build not run; L3/L4 NOT VERIFIED.

---

## 2026-12-08 — Fence LPRng child cleanup signals by PID generation

- Base main: `11175615233800fc45a813d69bf636572c340f56`; resulting atomic source/test/checker/workflow/handoff commit: THIS COMMIT.
- LPRng `child.c` now stores heap records containing PID and `/proc/PID/stat` field-22 start_time. Procfs reads use bounded EINTR retry helpers, preserve read/close errors, and strictly validate the embedded PID and comm delimiter.
- `Countpid()` checks current generations; `Killchildren()` revalidates before each group or process signal, drops only confirmed gone/reused entries, and retains unknown entries without signalling. Fork-child and cleanup paths release record allocations. A child that cannot be safely tracked is terminated and exactly waited.
- GNU89 `-Wall -Wextra -Werror` ASan/UBSan regression (parenthesized comm, malformed/truncated/overflow input, identity classification and live `/proc/self/stat`): PASS. Added source contract and dedicated Actions coverage; exact-head CI pending.
- Full LPRng target build not run; L3/L4 NOT VERIFIED.

---

## 2026-12-08 — Harden wpa_supplicant daemon PID-file publication and cleanup

- Production source base: main `72ae2d7562b00eeb14e040d39c6a99c557feb7b8`; source commit `909d2cf804a0578a199fb88143a72d220c91f8c7`; workflow include-path correction `54f9e348e3e679018d2da26d77c591bfd2e722a5`; checker whitespace correction `6afdf4109cdf3b31679f4c5a91db05b9693bdbe2`.
- Replaced unsafe PID-file truncation/unconditional unlink in both wpa_supplicant Unix and internal OS backends. Shared helper atomically publishes the legacy PID-only record, rejects symlink/hardlink and unsafe paths, validates writes/close, pins the resulting inode, and removes it only if teardown still sees the exact same inode. Existing owned regular PID files migrate to mode 0644.
- Regression covers atomic publication, legacy mode migration, symlink/hardlink refusal, non-daemon cleanup, replacement preservation, unsafe parent and invalid arguments. Dedicated CI initially failed twice: first compile lacked the helper include path; after that correction the compile/runtime test passed but the static checker required whitespace-normalized matching. Both issues were fixed in separate atomic test commits.
- Final exact-head wpa workflow #48105036365 PASS (GNU89 ASan/UBSan runtime and source checker); HTTPD #48105036550 PASS; production-source process inventory #48104318764 PASS (artifact #16188050884); AI handoff #48104318771 PASS; workflow guard #48104318964 PASS; NVRAM #48104318833 PASS. Local GNU89 -Wall -Wextra -Werror ASan/UBSan regression PASS. Full cross-toolchain package build NOT RUN; no L3/L4 claim.

## 2026-12-08 — Restore required active-task handoff heading

- Base main: `e9bc88ba254f06bade79d91a4df9d78bec9a8e56`; resulting atomic documentation commit: THIS COMMIT.
- Exact-head AI handoff documentation run #48099594506 failed because `scripts/check_ai_handoff_docs.py` requires the literal `## Active task` section while the current handoff called it `## Current task checkpoint`. The checkpoint content was present; the heading drift made the contract fail.
- Restored the required active-task heading and refreshed the handoff with the exact fuser source baseline, Actions evidence, validation boundary and next engineering action. No production code or regression semantics changed.
- Validation: deterministic checker diagnosis from exact-head job log; full documentation workflow for THIS COMMIT pending. No local full-repository validator run. L3/L4 NOT VERIFIED.

---

## 2026-12-08 — Propagate BusyBox fuser scan close failures

- Base main: `120b5f25e9eddc9b656029f53d551446864bf760`; resulting atomic main commit: THIS COMMIT.
- `procps/fuser.c:scan_recursive()` ignored `closedir()` errors, while `scan_proc_net_or_maps()` ignored `fclose()` failures and a read error even after a partial match. A destructive `fuser -k` pass could therefore mistake an incomplete procfs/stream walk for a complete inventory.
- The scanner now records the first error across nested reads and cleanup, rejects failed directory closes, propagates stream read/close failures even after a partial match, and restores the first errno. The shared policy helper adds GNU89 test cases for primary-error precedence and EIO fallback; the Python source contract checks both production paths.
- L1 source review: PASS. Isolated GNU89 ASan/UBSan first-error helper harness: PASS. Full BusyBox product compile: NOT RUN (no local checkout/toolchain). Exact-head Actions for THIS COMMIT: pending at commit creation; inspect live Actions by exact SHA. L3/L4 NOT VERIFIED.

## 2026-12-08 — Pin BusyBox bootchartd stop targets to PID generations

- Base main: `f0ace46609c01491f33728089d6f5d40b1c8283c`; resulting atomic main commit: THIS COMMIT.
- `bootchartd stop` previously used a PID-only list from `find_pid_by_name("bootchartd")` and sent SIGUSR1 to each candidate. Exit and PID reuse between discovery and `kill(2)` could signal a different task.
- Added `bootchartd_stop_processes()`: snapshot PID/comm/argv0/start_time for matching processes, retain the existing self-exclusion, finish the procfs scan before signal side effects, preflight all pinned generations, and revalidate each generation immediately before SIGUSR1. Expected vanished/reused tasks are skipped, unexpected identity errors fail closed, and non-ESRCH signal errors are reported.
- Extended `check_busybox_pidlist_scan.py` to enforce full-scan, preflight and signal-time identity checks, and assert the PID-only stop call is gone. Existing shared GNU89 policy tests cover current/vanished/reused/hard-error classification.
- L1 source review: PASS. Local L2: NOT RUN (no local checkout/compiler). Parent `f0ace46609c01491f33728089d6f5d40b1c8283c` BusyBox regression, process inventory, AI docs, NVRAM and USB Actions PASS; parent XY-C1 #48075991165 remains in progress at Build, with TRX/artifact pending. Exact-head Actions for THIS COMMIT: PENDING. L3/L4 NOT VERIFIED.

## 2026-12-08 — Revalidate BusyBox halt's linuxrc PID before signalling

- Base main: `0e485fc37597959da5aa4449c416d9a2b3a58e3a`; resulting atomic main commit: THIS COMMIT.
- `halt_main()` previously obtained a PID-only list from `find_pid_by_name("linuxrc")` and signalled the first result directly. A process exit and PID reuse between enumeration and `kill(2)` could direct shutdown signaling to an unrelated task.
- Replaced that selection with a complete `procps_scan()` of PID/comm/argv0/start_time. It retains the first matching `linuxrc` candidate while finishing enumeration, fails closed on procfs errors, and checks the original PID generation immediately before signalling. Vanished/reused candidates use the existing init/telinit fallback; unexpected metadata errors are logged without signalling the unverified PID.
- Extended `check_busybox_pidlist_scan.py` to enforce complete scan, identity capture and immediate generation recheck. The shared GNU89 generation-policy unit suite already covers signal/skip/hard-error decisions.
- L1 source review: PASS. Local L2: NOT RUN (no local checkout/compiler). Exact-head BusyBox/process-inventory/fail-closed/AI-docs/XY-C1 Actions: PENDING at commit creation. The parent killall change's XY-C1 #48074323131 was still running; no L3 for this or the parent is claimed until exact-source Build/TRX/artifact all pass. No L4.

## 2026-12-08 — Pin BusyBox killall candidates to PID generations

- Base main: `54697f5337a0eb8989bd374da6abc958f62b2cb2`; resulting atomic main commit: THIS COMMIT.
- `killall` previously obtained a PID-only list from `find_pid_by_name()` and signalled those PIDs without checking that they still represented the original tasks. A process exit and PID reuse between scan and `kill(2)` could therefore target a different task.
- Added a shared `procps_status_matches_name()` helper preserving the existing comm/argv0 basename rules. `killall_by_name()` now stages matching PID/start_time pairs from a complete procfs scan, preflights every generation before the first signal, and revalidates each pinned generation immediately before signalling. Expected disappearance/reuse races are skipped; unexpected identity errors fail closed; self-only matches preserve success semantics.
- Extended the shared PID-list policy with a tested generation-decision classifier, added GNU89 test coverage for signal/skip/error errno handling, and extended the procps source contract to enforce the full snapshot/preflight/signal ordering. Existing workflow path filters already include the changed files.
- L1 source review: PASS. Local L2: NOT RUN (no local checkout/compiler). Exact-head BusyBox/process inventory/fail-closed/AI-docs/XY-C1 Actions: PENDING at commit creation. Parent SHA `54697f5337a0eb8989bd374da6abc958f62b2cb2` has L3 Build/TRX/artifact PASS (#48071809132); this new production-source SHA requires its own L3 run. No L4 router validation.

## 2026-12-08 — Revalidate start-stop-daemon match predicates before decisions and signals

- Base main: `58dd83a1a765b514b4979de823573080da21270d`; resulting atomic main commit: THIS COMMIT.
- Audit found that `start-stop-daemon` retained each candidate's PID/start_time and revalidated that generation, but after initial procfs discovery it did not reevaluate the mutable `-x` executable, `-n` comm/name or `-u` owner predicates. An extant process can exec, change its comm or change UID while retaining the same PID start_time; the cached result could otherwise suppress `--start` or be signalled by `--stop` after it no longer matched.
- Extracted the filters into `pid_matches_options()`; added `check_candidate()` to recheck requested predicates and confirm the pinned generation. Applied the full check when `--start` decides an existing process is live, during the full `--stop` preflight, and immediately before each signal.
- Added explicit match/no-match/hard-error errno normalization and GNU89 unit coverage. Extended the source contract to require the filter order and revalidation points in both start and stop paths.
- L1 source review: PASS. Local L2: NOT RUN (no local checkout/toolchain). Exact-head BusyBox regression, Process inventory, fail-closed umbrella, AI docs and XY-C1: PENDING at commit creation. L3 target build and L4 router validation: NOT VERIFIED.

## 2026-12-08 — Correct BusyBox generic PID-file checker scope

- Base main: `002f8f1ee5d0858788251dc4c3b60b3955dcde79`; resulting commit: THIS COMMIT.
- Exact-head #48070971147 failed after all earlier procps/fuser/killall5/start-stop-daemon host tests passed. It was running commit `002f8f1`, whose corrected test already removed the undefined standalone `UNUSED_PARAM` token.
- Review found the next static checker assertion searched for `if (wrote_pidfile)` inside `libbb.h`; the condition is implemented in `pidfile.c`, while the header only maps the legacy `remove_pidfile()` macro to `remove_pidfile_safe()`.
- Corrected the assertion to inspect the production source. No C source or regression test changed.

---

## 2026-12-08 — Fix BusyBox PID-file regression test portability

- Base main: `c9f24b2a9c96bdd2c663818cff1ab6cc1b5e411b`; resulting commit: THIS COMMIT.
- The first test draft used BusyBox's `UNUSED_PARAM` macro in a standalone host test that did not include `libbb.h`; replaced it with an explicit unused-parameter cast.
- Closed the retained temporary-file descriptor before reusing the local descriptor variable in FIFO and `/dev/null` cases.
- Corrected the source checker to match the production multiline inode-cleanup call. No production behavior changed.

---

## 2026-12-08 — Harden BusyBox generic PID-file writer

- Base main: `b557f9c553d8a0b1aa5c6a70c8c3bbb53f488366`; resulting commit: THIS COMMIT.
- The generic `libbb/pidfile.c` used `O_TRUNC` before checking the opened file, followed symlinks, could block on FIFOs, ignored `full_write()` short/error results and set `wrote_pidfile` true for any regular file before confirming publication. DHCPv4 server, DHCPv6 client and ntpd all call this helper.
- Added no-follow/nonblocking/no-controlling-terminal/cloexec open flags, exclusive-create/fallback-open semantics, regular-file/effective-owner/single-link/no-group-or-world-write validation, pathname/inode revalidation before truncate, complete writes with bounded EINTR retry, rollback on partial publication and inode-aware cleanup through the existing `remove_pidfile()` macro.
- Added standalone GNU89/ASan/UBSan tests for open policy, symlink/FIFO/nonregular targets, owner/mode/hardlink validation, inode-safe removal, short writes, EINTR and failure propagation. Added a production source checker and workflow path/step coverage.
- On base `b557f9c`, UDPXY cleanup/write, process inventory, AI docs and companion regression runs passed; XY-C1 was still building at the last poll. Exact-head Actions for this generic PID change pending; no L3/L4 claim.

---

## 2026-12-08 — Fix UDPXY pidfile test declarations and checker contract

- Base main: `18899001deabc2787da09413306fbd6dd2caa2a5`; resulting commit: THIS COMMIT.
- Exact-head #48069089127 failed compilation because the new `mkstemp()` integration test lacked `<stdlib.h>`.
- Exact-head #48069089327 passed the GNU89/ASan/UBSan policy binary but the checker searched for `udpxy_pidfile_fd_is_safe()` inside `util.c`; the production file calls `udpxy_pidfile_stat_is_safe()`, while the descriptor wrapper is header-inline.
- Added the declaration header and corrected both cleanup/write checker contracts. No production C behavior changed.

---

## 2026-12-08 — Harden UDPXY and UDPXREC PID-file lifecycle

- Base main: `ed298171d34b3b8e7424a52d9754e0a4ad1044ce`; resulting commit: THIS COMMIT.
- `make_pidfile()` followed symlinks, could block opening FIFOs, and truncated a path without validating the opened descriptor. UDPXY unconditionally unlinked the configured path after setup errors; UDPXREC cleaned up only on normal `record()` completion.
- Added `O_NOFOLLOW|O_NONBLOCK|O_NOCTTY|O_CLOEXEC`, exclusive-create/fallback-open semantics, effective-owner/regular-file/single-link/no-group-or-world-write checks before lock/truncate, post-lock/path-inode revalidation and inode-checked rollback after partial writes.
- Added `make_pidfile_with_stat()` while retaining the old API wrapper. UDPXY and UDPXREC now clean up only a successfully published inode; UDPXREC cleanup runs on every finalization path.
- Added GNU89/ASan/UBSan policy cases for symlink/FIFO/nonregular/hardlink/mode/owner and replacement-file protection, expanded the production short-write test for partial-write rollback, and updated both source checkers/workflow path filters. Exact-head Actions pending at commit creation; no L3/L4 claim.

---

## 2026-12-08 — Fix PPTPD stat-pointer source-contract matcher

- Base main: `7f0d5740763f21dbcc7a721b7f0e655142437334`; resulting commit: THIS COMMIT.
- Exact-head #48065697566 passed the GNU89/ASan/UBSan C policy regression, then failed the Python integration contract because it searched for `st.st_nlink != 1`; production accepts `struct stat *st` and correctly uses `st->st_nlink`.
- Corrected the checker to match pointer-member syntax. No production C or regression semantics changed.
- Process inventory and AI docs passed; MiniUPnP select/UDP/NFQUEUE, 802.1x and PoPToP control-signal suites passed. XY-C1 was host-only with Build/TRX/artifact skipped because there were no production input changes. NVRAM remained in progress. No L3/L4 claim.

---

## 2026-12-08 — Fix PoPToP cleanup regression include order

- Base main: `effb2f6f2119de984ad05f2955afc764aaebb0c0`; resulting commit: THIS COMMIT.
- Review of the newly committed cleanup regression found its test function was inserted before `pptpd_pidfile_policy.h`, so its inline helper declaration and `SIGTERM` definition were not yet visible to the compiler.
- Moved the test block below the policy-header include. No production source or test semantics changed.
- Exact-head validation for parent `effb2f6` was queued at last inspection; do not claim its result until the corrected source has been built on this new SHA.

---

## 2026-12-08 — Stop BCRELAY when PPTPD PID-file startup fails

- Base main: `b4103a5d579ef032b6c3748914fe93e573e155a1`; resulting commit: THIS COMMIT.
- PPTPD launches optional BCRELAY before publishing its PID file. If `log_pid()` fails, startup returned immediately and bypassed the normal BCRELAY termination after `pptp_manager()`, leaving a helper process behind.
- Added an injectable cleanup policy that sends SIGTERM to a positive child PID, treats ESRCH as already stopped, and reports other failures. The startup failure path logs cleanup errors but restores the original PID-file errno before returning.
- Added GNU89 callback tests for no child, SIGTERM success, ESRCH and EPERM, plus a source contract requiring cleanup inside the pidfile failure branch.
- Current base `b4103a5`: exact-head BusyBox, inventory, AI docs and companion checks were still running at inspection. No L3/L4 claim.

---

## 2026-12-08 — Restore PID policy include-guard regression and mode assertion

- Base main: `f26f2af3e0841216ddf08a8a1c7083dfd165e8c0`; resulting commit: THIS COMMIT.
- Exact-head BusyBox #48064948130 compiled and passed every C regression, including the expanded start-stop-daemon PID policy test, then the Python checker failed because it requires the policy header to be included twice to prove include-guard safety. The prior edit had removed the intentional duplicate.
- Restored the duplicate include, added direct O_NOCTTY flag assertions to the GNU89 test, and updated the checker’s open-mode expectation from 0666 to 0644 to match the safer creation mode.
- Process inventory #48064948187 and AI handoff docs #48064948215 PASS on the base SHA; XY-C1/NVRAM/USB were pending. Exact-head reruns pending; no L3/L4 claim.

---

## 2026-12-08 — Validate PID-file inode trust before destructive write

- Base main: `761fa884b1a081f1782cb9a28c0a16f154d012c8`; resulting commit: THIS COMMIT.
- The `-m` writer already rejected symlinks and skipped non-regular targets, but it would truncate a regular inode regardless of owner, link count or group/world-write permissions.
- Added a pre-truncation policy requiring owner == effective UID, link count == 1, and no group/world write bits. New files use requested mode 0644; non-regular targets keep the compatibility no-op.
- Added policy regression cases for foreign owner, multiple links and unsafe modes. Added `O_NOCTTY` to read/write flags. Exact-head validation pending; no L3/L4 claim.

---

## 2026-12-08 — Correct PPTPD PID-file integration checker

- Base main: `0deae757b8857d48f4c73ff62eca80ef924eed64`; resulting commit: THIS COMMIT.
- Exact-head PPTPD #48064498174 passed the GNU89/ASan/UBSan policy regression, then failed only because the Python checker still expected the replaced `pptpd_pidfile_fd_is_safe(fd, geteuid())` production call.
- Updated the source contract to require the stat-returning safety helper used by rollback. No production C or test change.
- Process inventory #48064498175 and AI docs/companion checks passed; XY-C1/HTTPD/NVRAM were pending. No L3/L4 claim.

---

## 2026-12-08 — Roll back incomplete PPTPD PID-file publication

- Base main: `42959ef8be48599aa5a4388d219d50f383960b8c`; resulting commit: THIS COMMIT.
- `pptpd_pidfile_write_record_with()` truncates before writing. A mid-write error leaves a partial record; `log_pid()` returned failure after close but did not remove the incomplete file. A close failure similarly left a PID file although startup failed.
- The policy now reports whether truncation succeeded and supports inode-checked path cleanup. The daemon captures the opened file's device/inode and removes the path only if it still names that same regular file; replacement files and symlinks are not unlinked. Original write/close errno is preserved.
- Added GNU89 tests for partial-write cleanup, truncate-failure no-cleanup and replacement-target protection. Base `42959ef` BusyBox, Process inventory and AI docs passed; XY-C1 remained in build and NVRAM/USB suites were still running. No L3/L4 claim.

---

## 2026-12-08 — Validate start-only arguments before daemonizing

- Base main: `c549844255eb88e4fe79f7f43e493dcfa2e5c207`; resulting commit: THIS COMMIT.
- `start_stop_daemon_main()` parsed `--chuid` and `--nicelevel` after daemonizing/forking. On the non-MMU path the parent exits success before the child diagnoses malformed values, so service-control callers may receive a false-success result.
- Move only the argument parsing before backgrounding; keep setgid/setuid, getpriority/setpriority, PID-file publication and exec in the child. Add source-contract coverage for parse → background → PID publication.
- Base `c549844`: exact-head BusyBox and Process inventory passed; AI docs and companion HTTPD/802.1x/MiniUPnP checks passed. XY-C1, USB and NVRAM remained in progress at inspection. No L3/L4 claim.

---

## 2026-12-08 — Apply no-follow nonblocking flags to PID-file reads

- Base main: `0d294383e44f45852f6be2797c59e3e026916c21`; resulting commit: THIS COMMIT.
- The prior writer hardening did not cover `do_pidfile()`: its remaining `fopen_for_read()` followed symlinks and could block indefinitely on a FIFO before the strict reader's fstat check.
- Added read-only `O_NOFOLLOW|O_NONBLOCK` flags and an fdopen-based opener. Final-component symlinks are rejected; FIFOs open nonblocking and reach the existing non-regular skip path; `/dev/null` remains compatible.
- Extended the GNU89 open-policy test to exercise both read/write paths for symlinks, FIFOs and `/dev/null`; added source contracts for the new reader opener. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Reject symlink and blocking special-file PID-file targets

- Base main: `0719be422726b7c850c7c4ae0f52d56f6e9667cd`; resulting commit: THIS COMMIT.
- The `O_TRUNC` ordering fix still followed symlinks and could block opening a FIFO before the regular-file check.
- Centralized `O_WRONLY|O_CREAT|O_NOFOLLOW|O_NONBLOCK` in the production PID-file open policy. Symlinks are rejected without truncating their referent; FIFO opens fail immediately; regular-file handling and the legacy non-regular no-op remain intact.
- Added GNU89 regressions for symlink target preservation, FIFO nonblocking behavior and `/dev/null` compatibility. Exact-head Actions pending at commit creation; no L3/L4 claim.

---

## 2026-12-08 — Fix pidfile source-checker variable ordering

- Base main: `2217c16e549c7d69276d7a75981d4e4a7040c415`; resulting commit: THIS COMMIT.
- Exact-head BusyBox #48061884759 compiled and passed every GNU89/ASan/UBSan regression, including the added PID-file file-type test, then the Python source checker raised `NameError`: its new `pidfile_scan` assertions appeared before the variable assignment.
- Moved the existing source-body extraction above the assertions. No production C or policy-test code changed.
- Process inventory #48061884763 and AI docs #48061884853 were still in progress; XY-C1 #48061884801 had not yet reached Build at last inspection. Recheck exact-head workflows; no L3/L4 claim.

---

## 2026-12-08 — Preserve special-file PID-file compatibility

- Base main: `1849cc2d5fcd6eb4ec5566761bd28371a9ce04ab`; resulting commit: THIS COMMIT.
- The `-m` writer deliberately skips non-regular destinations such as `/dev/null`; the strict PID-file reader initially treated the same empty character device as malformed input.
- The reader now fstat-checks before reading: non-regular files are closed and treated as an absent PID record, while fstat and close failures remain fatal. Only valid regular-file records reach process matching.
- Added GNU89 policy tests for regular/non-regular/error classification and a Python source-order contract. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Avoid truncating pidfiles before descriptor validation

- Base main: `244eafa70b368ed468915f1ce25fe880867313df`; resulting commit: THIS COMMIT.
- The checked `-m` writer still opened with `O_TRUNC` before `fstat()`. If descriptor validation failed, an existing valid pidfile had already been destroyed even though `wrote_pidfile` was not set and rollback would not remove it.
- Open without `O_TRUNC`, verify the descriptor type first, and call `ftruncate()` only for a confirmed regular file. A failed `fstat()` now leaves an existing file's contents intact; a failed truncate is reported before any write, and the first error is preserved. Static source contract pins open → fstat → regular-file check → truncate → write.
- On base `244eafa`, BusyBox host regression #48061200204, Process inventory #48061200207 and AI docs #48061200282 passed; XY-C1 #48061200108 was still building. Recheck exact-head Actions after this commit; no L3/L4 claim.

---

## 2026-12-08 — Handle getpriority() failure before start-stop-daemon exec

- Base main: `0ea657e8951ceb1e492635b712b1b272040f3720`; resulting commit: THIS COMMIT.
- The `-m` startup path checked `setpriority()` but ignored errors from the preceding `getpriority()`. Because `getpriority()` can legitimately return -1, it now resets errno before the call and classifies only `-1` plus nonzero errno as failure. A real read failure rolls back the just-published pidfile and preserves the original errno.
- Added GNU89 policy tests for valid nice value -1 and error returns, plus a source-order/rollback contract. The dedicated BusyBox workflow already compiles the extended policy test.
- Exact-head Actions pending at commit creation; no full target firmware build or router result claimed.

---

## 2026-12-08 — Fix source-checker quoting in pidfile rollback assertion

- Base main: `94145b0b7fea2e81fc3c2a3cf370c7c9b7e4204b`; resulting commit: THIS COMMIT.
- The checked `-m` pidfile writer implementation and local GNU89 policy regression are in place. The new Python source assertion for the literal `can't execute` message was emitted with invalid quoting and would prevent the checker from starting.
- Rewrote the assertion with a double-quoted Python literal. No production C code changed.
- Exact-head BusyBox, Process, AI docs and XY-C1 results remain to be checked; no L3/L4 claim.

---

## 2026-12-08 — Check start-stop-daemon pidfile publication and rollback

- Base main: `e82f8e6b9e7a9eabc4159d96fadd145281f26dfa`; resulting commit: THIS COMMIT.
- The generic BusyBox `write_pidfile()` silently discarded open/full_write/close failures. After making `do_pidfile()` reject empty or malformed state, a short publication could leave a corrupt pidfile that blocks later starts/stops.
- Replaced the `-m` call with an applet-local checked writer: preserve the non-regular-file no-op behavior, require a complete PID write, check close, and unlink a regular partial file on error. Chown/nice argument parsing occurs before publication. setgid/setuid/setpriority and exec failure paths attempt pidfile rollback while preserving errno.
- Added GNU89/ASan/UBSan write-result tests and static source-order/cleanup assertions. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Keep all start-stop-daemon PID policy helpers inside the header guard

- Base main: `b13589c3fe7b7be4a3d4014b466ba9aa934bec6d`; resulting commit: THIS COMMIT.
- Review after the PID parser compile fix found `start_stop_daemon_pidfile_parse()` was still placed after the policy header's `#endif`. A second include in the same translation unit could therefore redefine the static inline helpers.
- Moved the closing guard to the end of the header, added a deliberate double-include to the GNU89 regression TU, and pinned both properties in the Python source contract.
- Exact-head BusyBox #48059528896, Process inventory #48059529057, AI docs #48059529115, USB #48059529229 and HTTPD #48059529241 passed on base SHA `b13589c`. XY-C1 #48059529202 and NVRAM #48059529205 were still in progress at last inspection. Recheck the current commit's exact-head Actions. No L3/L4 claim.

---

## 2026-12-08 — Correct PID-file parser C test escape literals

- Base main: `e9f491a8c29cbeca7ffdfdb8a4971d001b84cdb5`; resulting commit: THIS COMMIT.
- Exact-head BusyBox #48059297995 passed the existing procfs C regressions, then the new PID policy test failed to compile: its generated header/test contained doubled backslashes in C whitespace/embedded-NUL escapes, and the test used `strlen()` without including `<string.h>`.
- Corrected the C escape sequences and added the missing standard header. No production behavior changed in this corrective slice.
- Re-run the exact-head BusyBox, Process inventory and XY-C1 workflows. The preceding BusyBox failure is a test-compilation failure, not a passing result. No L3/L4 claim.

---

## 2026-12-08 — Reject malformed or incomplete start-stop-daemon pidfiles

- Base main: `2fff71b523cf2f20fad1d1631656ed4ca1dd7418`; resulting commit: THIS COMMIT.
- `do_pidfile()` used `fscanf("%u")`, so numeric-prefix garbage could be accepted, while empty/partial records and delayed stdio errors were ignored. The applet could then treat a corrupt pidfile as an empty match and start a duplicate daemon.
- Added a 64-byte bounded reader that checks `ferror()` and `fclose()`, plus strict positive-decimal parsing with ASCII whitespace only. Trailing tokens, signs, zero, embedded NULs, malformed content and values above `INT_MAX` now fail closed.
- Added GNU89/ASan/UBSan boundary cases and source-order assertions. Local regression PASS before commit; exact-head Actions pending. No L3/L4 claim.

---

## 2026-12-08 — Revalidate start-stop-daemon candidates before start

- Base main: `9e43ee4b5cc2e1a3a794cfa22450555cf75306c2`; resulting commit: THIS COMMIT.
- `start-stop-daemon -S` trusted a non-empty candidate list after procfs scanning. A candidate could exit or be replaced before the applet's “already running” decision, causing a stale false-positive and preventing a required daemon start.
- Added generation-aware lookup that rechecks each PID/start_time before declaring a daemon present. Vanished/reused candidates are skipped; hard identity-read failures abort rather than risk starting a duplicate. The shared decision policy clears errno for expected races and supplies EIO when an unexpected failure lacks errno.
- Extended the GNU89/ASan/UBSan policy test and Python source contract for errno cleanup and start-mode generation ordering. Focused test run and exact-head Actions pending at commit creation; no L3/L4 claim.

---

## 2026-12-08 — Align the procps source contract with the exported PID reader

- Base main: `58cf260b03b57e67b3e3754315378f668e85d204`; resulting commit: THIS COMMIT.
- Exact-head BusyBox run #48057443123 passed every host C regression, including the new PID-generation classification test, then the source-contract checker failed because one pre-existing assertion still searched for the former `static int procps_read_pid_start_time()` definition. The production helper is now exported as `int FAST_FUNC` for start-stop-daemon; updated the remaining stale checker signature to match.
- This is a checker-only correction. The same run's Process inventory #48057443400 completed PASS; XY-C1 run #48057443146 was still building at last inspection. Recheck all exact-head workflows after this commit. No MIPS/router result is claimed.

---

## 2026-12-08 — Keep modern start-stop-daemon identity code outside the legacy guard

- Base main: `f28412d152419f99501da8a11bdc0531bd7ac82c`; resulting commit: THIS COMMIT.
- Review of the just-created PID-generation patch found the replacement range had removed the closing `#endif` for `OLDER_VERSION_OF_X`, unintentionally placing the new production helper/matchers inside that legacy-only conditional. Restored the boundary immediately before the new helper and added a source-contract assertion so future edits cannot silently hide the active applet implementation.
- Corrected a checker fixture token to match the standalone regression's actual PASS line. No test result is inferred from the earlier queued Actions; the new exact-head workflow runs must verify both fixes.

---

## 2026-12-08 — Fence BusyBox start-stop-daemon PID generations and metadata errors

- Base main: `591b154bf97e2b0f07fa21cdb72a0b1c4faf2301`; resulting commit: THIS COMMIT.
- The preceding bounded `/proc` readdir repair still left two destructive-path gaps: per-PID `stat`/`readlink`/cmdline failures were collapsed into “no match”, and candidates stored only numeric PIDs. Permission/I/O/parse failures could create partial matches; PID reuse before `kill(2)` could target a replacement task.
- Export the existing bounded, PID-bound `procps_read_pid_start_time()` helper. Metadata reads retry bounded EINTR and preserve open/read/close errors. Matching distinguishes expected disappearance (ENOENT/ESRCH), ordinary mismatch, and hard failure; staged candidates retain PID/start_time, receive a full preflight, and are revalidated immediately before signalling. Reused/vanished candidates are skipped; unexpected identity failures abort.
- Added GNU89/ASan/UBSan policy tests and static integration contracts. The dedicated BusyBox workflow and XY-C1 path allowlist now cover the new production/API dependencies.
- Local standalone policy regression: PASS. Exact-head BusyBox, Process inventory/fail-closed, AI docs and XY-C1 Actions: pending at commit creation. No full BusyBox compile, MIPS L3 or physical-router L4 claim.

---

## 2026-12-08 — Correct start-stop-daemon source-checker variable

- Base main: `b8e9d496c3b6b6ef025beff7a42d20013b683256`; resulting commit: THIS COMMIT.
- Exact-head BusyBox run #48053227428 compiled and passed all five host C regressions, including the new start-stop-daemon readdir test, then failed at the Python source-contract step with `NameError: SSD_POLICY is not defined`. The declared source variable is `SSDD_POLICY`.
- Corrected the stale checker identifier only; production source and the passing C test are unchanged.
- On the failed base SHA, Process inventory #48053227294 PASS and AI handoff #48053227405 PASS. Process umbrella #48053227637 was still in progress at Optware lifecycle; XY-C1 #48053227290 remained in setup-go, with Build/TRX/artifact pending.
- Next: rerun exact-head BusyBox and companion workflows for THIS COMMIT. No local MIPS build or router validation.

---

## 2026-12-08 — Fail closed on start-stop-daemon procfs enumeration errors

- Base main: `ffc5eebab53839fdbb3791414e9e583e6083dfd2`; resulting commit: THIS COMMIT.
- `start-stop-daemon::do_procinit()` treated every `readdir()` error as a stale process and continued. A persistent EIO/EACCES could loop indefinitely; an interrupted or partial scan could silently lead to signalling only the processes observed before the error. It also ignored `closedir()` failures.
- Added an injectable readdir policy with eight bounded EINTR retries. It distinguishes an entry, clean EOF and a hard/incomplete scan. The production scan now validates complete numeric PID names, checks every reader result and the final `closedir()`, and aborts via `bb_perror_msg_and_die` before `do_stop()` can signal a partial snapshot.
- Added a GNU89/ASan/UBSan host regression for entry/EOF, stale errno, transient/persistent EINTR, EIO, EACCES and invalid arguments. Integrated the static source contract and push/PR host workflow filters; XY-C1 now watches the production applet and its policy header.
- Parent exact-head `ffc5eebab53839fdbb3791414e9e583e6083dfd2`: BusyBox #48052341404, Process inventory #48052341740, process fail-closed umbrella #48052341501, AI docs #48052341403 and workflow-size guard #48052341744 PASS. XY-C1 #48052341442 remained at Build XY-C1; no L3 result.
- No local MIPS build or router validation. Next: inspect exact-head Actions and then audit per-PID start-stop-daemon matching/identity separately.

---

## 2026-12-08 — Defer killall5 signals until complete process inventory

- Base main: `1526a5b481227da451ea87e1feb69559dc0cddde`; resulting commit: THIS COMMIT.
- BusyBox `killall5` sent its requested signal to each process inside the `procps_scan()` loop. A late /proc enumeration error therefore returned failure only after earlier processes had already received the target signal. It also parsed `-o PID` omissions lazily and ignored targeted kill failures.
- The applet now validates the entire omit list before temporary SIGSTOP, stages selected (PID,start_time) pairs and reaches the target-signal phase only after clean procfs EOF. It revalidates each process generation immediately before the signal, skips vanished/reused tasks, reports unexpected identity/kill errors, checks resume status and restores the stopped cohort before returning.
- Added a shared decision policy and GNU89/ASan/UBSan C regression for incomplete scans and current/vanished/reused/unexpected-error generations. The integrated Python source contract asserts option validation, scan, stage, EOF gate, generation recheck and delayed signaling.
- BusyBox host workflow now compiles/runs the new policy test on push/PR. XY-C1 filters now include BusyBox kill.c, mdev.c and the new policy header; the previous filter missed mdev.c, so its recent cleanup had no XY-C1 run.
- Parent SHA `1526a5b481227da451ea87e1feb69559dc0cddde`: BusyBox #48051641158 PASS, Process inventory #48051641253 PASS, AI docs #48051641145 PASS, 802.1x #48051641265 PASS, HTTPD #48051641376 PASS. XY-C1 was not triggered. No local build or router validation.
- Next: inspect exact-head Actions for THIS COMMIT, then continue auditing process-control callers for side effects before complete enumeration.

---

## 2026-12-08 — Clear errno after expected mdev process races

- Base main: `2eaec538ac213e511f28704e400766a52465966c`; resulting commit: THIS COMMIT.
- The new mdev PID-generation fence intentionally ignores stale-generation EAGAIN and disappeared-target ESRCH. A skipped EAGAIN or ESRCH could remain in errno when the function returned success, which is an undesirable success-state ambiguity for callers.
- Clear errno when ignoring those expected races and before a successful return; continue preserving the first unexpected read/kill error.
- No local compilation. Exact-head Actions pending. No L3/L4 claim.
- Next: verify exact-head workflows and continue process-control side-effect audit.

---

## 2026-12-08 — Fix shared PID-generation reader symbol after extraction

- Base main: `676fd17986fff357a7e90314a678fe15903ecf7d`; resulting commit: THIS COMMIT.
- The shared `procps_pid_generation_is_current()` helper retained one stale internal call to `pgrep_read_pid_start_time()` after the reader had been renamed and moved into `libbb/procps.c`. Updated the call to `procps_read_pid_start_time()`; this prevents an undefined external symbol/link failure.
- Extended the PID-list static checker to require the exact internal call in addition to PID-reuse EAGAIN behavior. No local compiler; exact-head Actions pending.
- Parent `676fd179...` had process inventory/umbrella, NVRAM, XY-C1 and MiniUPnP UDP runs queued at first poll; no parent PASS result is inferred.
- Next: inspect exact-head Actions and resume process-control side-effect audit.

---

## 2026-12-08 — Stage mdev notifications and fence PID generations

- Base main: `62c5812a06de2d8bb0f69b615f86f6ee995719da`; resulting commit: THIS COMMIT.
- The prior `mdev::signal_mdevs()` sent SIGCHLD inside its `procps_scan()` loop. If a late /proc entry was unreadable, it returned failure only after already signalling earlier peers. It also ignored kill errors and did not protect against PID reuse.
- Promoted the bounded, PID-bound `/proc/PID/stat` start_time reader and generation comparator from pgrep into shared libbb procps code. pgrep now uses the same exported helper.
- mdev stages matching (PID,start_time) candidates, refuses to signal if the procfs enumeration ends with errno, revalidates each PID generation immediately before SIGCHLD, skips a vanished/reused target (ENOENT/ESRCH/EAGAIN), and propagates unexpected identity/kill errors.
- Updated the PID-list source checker for the shared helper and mdev scan→stage→EOF-check→revalidate→signal ordering. Existing workflow filters cover all touched paths on push and pull_request. No local compilation; exact-head Actions pending. No MIPS/router validation claimed.
- Next: inspect exact-head Actions, then inspect other process-control applets for partial-scan side effects.

---

## 2026-12-08 — Guard nullable procfs iterator teardown

- Base main: `091f08f2477d5aa061da57b450da0b0b8084955d`; resulting commit: THIS COMMIT.
- The newly added root-`/proc` EOF handling closes the directory and sets `sp->dir = NULL` before invoking common cleanup, avoiding a possible second close. The common `free_procps_scan()` helper previously called `closedir(sp->dir)` unconditionally, so that control flow would invoke `closedir(NULL)`.
- Guarded the root iterator close in common teardown and added a static contract check. Task-directory teardown was already NULL-guarded.
- No local compiler/firmware/router validation. Exact-head Actions pending; parent process-lifecycle and XY-C1 runs were queued at last poll.
- Next: inspect exact-head source/firmware build results and validate feature-configuration compile paths.

---

## 2026-12-08 — Propagate procfs iterator close failures at EOF

- Base main: `46940e34803be4dc3c7a0a4e36d1bcd8fb8442ae`; resulting commit: THIS COMMIT.
- `procps_scan()` previously ignored `closedir()` return values at normal EOF for both `/proc/PID/task` and the top-level `/proc` iterator. A teardown error could therefore leave the caller believing it received a complete inventory.
- Both EOF paths now check `closedir()`. Task-dir ENOENT/ESRCH is treated as a process-disappearance race; other close failures abort. A top-level close failure is returned only if readdir itself reached clean EOF; an earlier readdir error remains primary. Pointers are nulled before cleanup to prevent double-close.
- Source checker now asserts both EOF close paths and the error precedence. No local compiler or router validation; exact-head Actions pending.
- Next: inspect exact Actions and audit iterator close paths.

---

## 2026-12-08 — Free pmap mapping names on smaps I/O errors

- Base main: `f1122f97833885d71294a1c31bb7dec61ea637f7`; resulting commit: THIS COMMIT.
- `procps_read_smaps()` is called directly by pmap with a callback. During parsing, the current `currec.smap_name` is allocated for callback output. The prior newly added read/close error returns bypassed the function's normal terminal free, leaking that name on mid-stream I/O or fclose failure.
- Added conditional cleanup of the current mapping name in both error branches, while preserving the primary errno. The BusyBox source checker now asserts each free occurs before its matching error return.
- Parent `f1122f9` BusyBox and process inventory Actions were in progress at last poll; this follow-up's exact-head Actions pending. No local compiler or target runtime validation.
- Next: confirm CI and continue auditing all smaps and procfs reader callers.

---

## 2026-12-08 — Avoid NULL executable names in BusyBox lsof

- Base main: `bba774131ef7657f67873359a652a59f37f718ba`; resulting commit: THIS COMMIT.
- lsof requests `PSSCAN_EXE`, but the procfs contract allows a NULL executable path for kernel threads. Passing that pointer to `printf("%s")` is undefined and can vary across older target libcs. Added `PSSCAN_COMM` and use the stat-derived command name whenever `proc->exe` is NULL.
- Extended the static source contract to enforce both the comm request and safe fallback.
- Parent BusyBox exact-head #48048325835 had passed four host C tests and the PID-list checker, then failed the stat integration checker only on the helper-scope assertion now corrected by the preceding commit. Exact head for the scope correction wasn't yet visible at this update.
- No local compile or target runtime test. No L3/L4 claim.
- Next: verify exact-head BusyBox and process-lifecycle Actions, then resume procfs reader audit.

---

## 2026-12-08 — Correct lsof disappearance-helper source contract scope

- Base main: `4f51a2346999ab186f16d70c8f3cf1719a41bb47`; resulting commit: THIS COMMIT.
- Parent BusyBox run #48048325835 reached the production scanner checker after the four host C regressions and PID-list source checker passed. The lsof contract failed because its helper definition precedes the `lsof_main` prototype, but the checker searched for ENOENT/ESRCH terms only in the later `lsof_main` substring.
- Changed that single assertion to inspect the whole source for the helper's exact ENOENT/ESRCH return, while retaining all in-function ordering and error propagation checks.
- No production source change or local compiler run. Parent process-lifecycle inventory #48048326090 PASS; HTTPD #48048325728, AI docs #48048325993, MiniUPnP runs #48048325986/#48048325897/#48048325752 and 802.1x #48048325836 PASS; USB/NVRAM were still running at last poll. Exact-head Actions pending.
- Next: confirm corrected exact-head checks and continue procfs consumer audit.

---

## 2026-12-08 — Correct lsof source-checker readdir ordering assertion

- Base main: `bbdbf3b4103b93b837149e60113251df223471b0`; resulting commit: THIS COMMIT.
- The initial lsof source checker used a literal escaped newline sequence instead of asserting that errno is cleared before `readdir(d_fd)` and before `xmalloc_readlink()`. Replaced this fragile text check with source-position ordering assertions; no production change.
- The lsof code itself now propagates fd-directory open/readdir/readlink/closedir errors and skips only ENOENT/ESRCH disappearance races. BusyBox run #48048325835 for the parent SHA was in progress at last poll.
- No local compiler, MIPS build or router test claimed.
- Next: verify exact-head Actions and continue the procfs-reader audit.

---

## 2026-12-08 — Fail closed on BusyBox lsof descriptor enumeration

- Base main: `8d9eb358213feda7731c87107f2fd30fbef064ae`; resulting commit: THIS COMMIT.
- The broader caller audit found ps, top, pgrep/pkill, pstree, find_pid_by_name/pidof, mdev and sestatus already use errno/NULL to distinguish an incomplete procps scan. BusyBox `lsof` was the exception at the descriptor layer: it silently ignored `/proc/PID/fd` open failures, readdir failures, readlink failures and close failures, then returned success with a partial list.
- Updated lsof to skip only ENOENT/ESRCH process or individual-fd disappearance races. Permission/I/O/other errors stop enumeration, close the active fd directory, release the procps iterator, preserve the first error and return EXIT_FAILURE.
- Extended `check_busybox_procps_stat.py` to enforce lsof’s fail-closed open/readdir/readlink/closedir behavior. Dedicated BusyBox workflow already includes lsof and checker path filters.
- Parent #8708: BusyBox host regression #48047479965 PASS; process-lifecycle inventory #48047479971 PASS; umbrella #48047480040 PASS. XY-C1 cross-build #48047479984 remained running at last poll; no MIPS firmware conclusion claimed. No local compiler/router testing.
- Next: inspect exact-head lsof/BusyBox Actions and audit remaining procfs readers outside direct procps_scan callers.

---

## 2026-12-08 — Fail closed on BusyBox task-directory opens and release SELinux context

- Base main: `8708ac7e4860cbb00b8a5487af1246ba3bc00fdd`; resulting commit: THIS COMMIT.
- Exact-head validation for the prior optional status/exe/smaps slice: BusyBox host regression #48047479965 PASS; process-lifecycle inventory #48047479971 PASS; HTTPD #48047480383, USB #48047480025, NVRAM #48047479950, AI docs #48047480135, MiniUPnP select/NFQUEUE/UDP #48047480072/#48047479952/#48047480009 and 802.1x #48047480012 PASS. Process-lifecycle umbrella #48047480040 and XY-C1 cross-build #48047479984 remained in progress at last check.
- `PSSCAN_TASKS` previously ignored every failure to open `/proc/PID/task`, so EACCES/EIO could produce a partial thread list. It now skips only ENOENT/ESRCH disappearance and tears down the scan on all other errors.
- The process iterator reuses its SELinux context pointer across PIDs; the prior code overwrote/leaked old contexts or nulled them without freeing on lookup failure. It now frees and resets the context before each lookup, preserving the documented NULL-on-unavailable-label behavior.
- Added source-checker assertions for task directory error handling and context pointer lifetime. No local compiler or target firmware/router validation; exact-head Actions pending.
- Next: verify exact-head checks, then audit nullable/partial-result handling and early-stop semantics in all procps_scan callers.

---

## 2026-12-08 — Fail closed on optional BusyBox procps metadata reads

- Base main: `48a04472c666028c1226a020b00462bdbb605ff2`; resulting commit: THIS COMMIT.
- Extended the BusyBox scanner audit to `PSSCAN_RUIDGID`, `PSSCAN_EXE` and `PSSCAN_SMAPS`. Previously status open/read/format failures silently left zero IDs; failed executable readlink returned NULL without classifying errors; smaps read/close errors were ignored by the reader and its caller.
- Status now requires both numeric Uid/Gid records and detects open, ferror, missing-field and fclose failures. Smaps checks stream and close errors; the scanner aborts on unexpected errors, but validates the proc task directory before accepting ENOENT as a valid no-address-space state. Executable readlink errors are similarly classified; ENOENT is accepted only when the task directory still exists, while other failures abort.
- Extended `check_busybox_procps_stat.py` source contracts for the optional paths. Existing BusyBox workflow filters include `procps.c` and the checker. Host classifier tests already distinguish disappearance from EACCES/EPERM/EIO/EINTR/ENOMEM.
- No local checkout/compiler, L3 firmware or L4 router validation. Exact-head Actions pending.
- Next: inspect exact-head workflows; if green, audit SELinux context and task-directory opens plus nullable scanner consumers.

---

## 2026-12-08 — Correct BusyBox stat checker newline boundaries

- Base main: `ca2eb8273ce0a0a82991e5d0ea3be0b41bffcb66`; resulting commit: THIS COMMIT.
- Exact-head BusyBox run #48046344221 passed the stat parser, bounded interrupted-read, nullable PID-list and fuser host tests; the PID-list source checker also passed. The new stat source checker then raised ValueError because its Python source searched for the literal backslash-n string rather than newline boundaries.
- Replaced the two bad boundaries with `chr(10)` in `check_busybox_procps_stat.py`. This is a checker-only correction; production C was not changed.
- Exact-head Process lifecycle inventory #48046343983 passed. MiniUPnP select/NFQUEUE/UDP, AI docs and 802.1x #48046343788/#48046343816/#48046343859/#48046343892/#48046344060 passed. BusyBox failed only at the source-checker integration step; process umbrella, HTTPD, USB, NVRAM and XY-C1 were pending at last poll.
- No local checkout/compiler, MIPS build or router validation. Exact-head Actions for THIS COMMIT pending.
- Next: verify source checker, then extend per-PID fail-closed handling to optional status/exe/smaps reads.

---

## 2026-12-08 — Fail closed on BusyBox procps per-PID read failures

- Base main: `5f8596ebf26540dd7b6108ce24a64d2c889c82ba`; resulting commit: THIS COMMIT.
- BusyBox `libbb/procps.c:procps_scan()` could silently drop arbitrary UID/GID stat errors, failed/empty/malformed `/proc/PID/stat` reads, FAST_TOP tail failures and slow-parser failures; cmdline handling also treated every read failure as a valid empty kernel-thread command line. The sibling shared scanner already allows only ENOENT/ESRCH as normal process-disappearance races.
- Added disappearance-only classification, centralized iterator teardown with primary errno preservation, EPROTO for malformed stat data, distinct negative-error/zero-length cmdline handling, and reset of stale `argv_len` before each cmdline read. `read_to_buf()` now retains the original read errno across close and propagates close errors.
- Added host unit coverage for ENOENT/ESRCH versus EACCES/EPERM/EIO/EINTR/ENOMEM/0 and strengthened the stat source checker for the production error paths. Existing dedicated BusyBox and process-lifecycle workflow filters cover the changed code, tests and checker.
- No local checkout/compiler. Exact-head Actions for THIS COMMIT pending. No L3/L4 validation.
- Next: inspect exact-head workflows, then review status/exe/smaps optional metadata reads in a separate task.

---

## 2026-12-08 — Align PID-list checker with pkill -n pre-signal revalidation

- Base main: `6060ec1e8f808ac27b3ed920bc657cf18d393b80`; resulting commit: THIS COMMIT.
- Exact-head BusyBox run #48045629882 passed all four standalone GNU89/ASan/UBSan C regressions, then failed the static checker because it still expected `if (!pkill || last_generation_valid)`. Production had since added a fresh `pgrep_pid_generation_is_current(last_pid, last_start_time)` immediately before the delayed `-n` signal.
- Updated the contract to require the selected PID generation is stored, the final re-read precedes the signal, only a positive identity status permits signalling, and an identity read error returns failure. No production source changed.
- Parent run AI docs #48045629596, 802.1x #48045629406 and MiniUPnP UDP/NFQUEUE/select checks #48045629584/#48045629694/#48045629575 PASS; HTTPD #48045629355 was in progress. BusyBox failed only in the static contract step after host tests passed.
- No local checkout/compiler; exact-head Actions for this checker correction pending. No L3/L4 validation.
- Next: verify exact-head checks, then fix BusyBox `procps_scan()` per-PID procfs errors.

---

## 2026-12-08 — Update PID-list checker for generation-aware pkill

- Base main: `e021038b9b8281c49051195c0b8b4f0dbd1fb962`; resulting commit: THIS COMMIT.
- The generation-aware pkill path now correctly gates scan completion on both `identity_error` and the `errno` EOF/error discriminator, while preserving the intentional `-o` early-stop exception. Its static checker still searched for the old standalone `if (errno != 0` literal and raised ValueError before production integration checks ran.
- Updated `check_busybox_pidlist_scan.py` to assert the current complete condition, including the errno fallback. Exact-head BusyBox run #48045162683 had all four standalone GNU89/ASan/UBSan tests pass (stat parser, interrupted I/O, nullable PID list and fuser policy) before this stale checker failed.
- Parent Process inventory #48045162712 and HTTPD Authentication/Security #48045162705 PASS; USB storage #48045162732 and NVRAM audit #48045162806 were in progress at last poll. Exact-head Actions for THIS COMMIT pending. No local tests or L3/L4 validation claimed.
- Next: verify exact-head checks, then fix BusyBox per-PID procfs errors in `procps_scan()`.

---

## 2026-12-08 — Correct proc stat generation fixtures

- Base main: `c06000ab7d8da61605eaa43428589c22f4ec5191`; result: `e021038b9b8281c49051195c0b8b4f0dbd1fb962`.
- Added the missing stat field values to the PID-generation parser fixtures so their expected values exercise field 22 (`start_time`), not the preceding `it_real_value` slot. No production parser change.
- On exact SHA `e021038b9b8281c49051195c0b8b4f0dbd1fb962`, all standalone C regression steps passed; the integrated PID-list static checker then failed because it still expected the pre-generation-fence pgrep condition. The failure is corrected by the immediately preceding entry.
- Process inventory #48045162712 and HTTPD security #48045162705 PASS; USB/NVRAM were pending. No local compiler or L3/L4 claim.

---

## 2026-12-08 — Bound Firefly startup writes and return stop failures

- Base main: `fc27ca6167fc618919c7c157fc77637498b6e0d8`.
- Review after startup PID-file hardening found its `write()` loop could retry EINTR forever; repeated caught signals could leave daemon initialization stuck. Add an eight-consecutive-EINTR bounded writer, resetting the budget after each positive write, with injected regression coverage for both progress and permanent interruption.
- The Firefly `main.c` stop command ignored `os_signal_server(S_STOP)` and always exited 0. Propagate its Boolean result to `EXIT_SUCCESS`/`EXIT_FAILURE`; add `main.c` to both push and pull-request path filters.
- Parent Firefly workflow #48033809439 passed, including the PID-file policy C regression and startup source contract. Exact-head checks for this follow-up are pending. No local compile, firmware build or physical-router validation is claimed.

---

## 2026-12-08 — Bound Firefly PID-file reads and cover PR path filters

- Base main: `a400de52457e2fb4a536195f9433def6518e071a`.
- Manual review of Firefly `os_signal_server()` found that its new PID-file reader retried `read()` on EINTR forever. A signal storm could therefore keep service control stuck indefinitely. Extract the bounded record reader with an eight-consecutive-EINTR budget, reset only after positive read progress, and add deterministic injected-read coverage for both reset and exhaustion behavior.
- The Firefly workflow's `push.paths` included the new signal source, policy, test and checker, but `pull_request.paths` did not. Mirror those paths so PR-only changes trigger the regression.
- Parent exact SHA `a400de52457e2fb4a536195f9433def6518e071a`: Firefly configuration/credential/pidfile run #48032209742 PASS; Process inventory #48032209664, AI docs #48032209655, workflow-size #48032209611 and HTTPD Auth/Security #48032209679 PASS. NVRAM audit #48032209746 was still running at the time of review.
- Exact-head Actions for this follow-up are pending. No local compile, MIPS build or router validation is claimed.

---

## 2026-12-08 — Fence SCUTClient watchdog identity checks across execve

- Base main: `330a272a14672f24fd94edc3f05a9e11568a153b`.
- `watchcat_pid_status()` sampled PID start time around cmdline inspection but not `/proc/PID/comm`; an `execve()` can preserve PID and start time while replacing the executable, leaving the old cmdline snapshot stale.
- Add fail-closed comm reads immediately before and after cmdline inspection, reject a changed comm, and add a synthetic procfs regression that changes only comm after `tr` returns otherwise-valid watchdog argv. Extend the SCUT workflow's inline source/test contract.
- Exact-head SCUT Actions are pending at commit creation. The exact `330a272a14672f24fd94edc3f05a9e11568a153b` process-lifecycle workflow #48030869112 is still running; XL2TPD test/checker status must be read from that run. No local shell test, firmware build or router validation is claimed.

---

## 2026-12-08 — Remove duplicate XL2TPD GNU feature macro from workflow compile

- Corrected-tree process lifecycle run #48029773210 passed its first 139 checks and failed only when compiling the XL2TPD policy test: the test source already defines `_GNU_SOURCE`, but the workflow also passed `-D_GNU_SOURCE`; `-Werror` made the duplicate macro warning fatal.
- Removed the redundant command-line definition. The source-level feature macro remains, preserving the declarations needed by `mkdtemp`; this changes only the workflow compile invocation.
- Meanwhile commit `2f6e28d8aed5f8d846be3b436d2ae532858fcc60` hardened pidfile handling: `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, regular-file `fstat`, EINTR-safe bounded reads, and fail-closed handling of non-ENOENT open errors, malformed or oversized pidfiles. Its exact-source inventory #48030507787 and HTTPD Auth/Security #48030507847 passed; umbrella #48030507897 was still running at last poll.
- New workflow commit exact-head CI is pending. No local compile, MIPS image or router validation is claimed.

---

## 2026-12-08 — Repair XL2TPD commit tree base and re-trigger exact-head CI

- The first XL2TPD source commit `5486a0f9a2e235f2d8e5c51c033fc6b2ff9bfc25` accidentally used the `trunk/user` subtree SHA as the repository-root base tree. That exposed component directories at the root and removed root scripts; inventory job #48028817118 failed because `scripts/audit_process_lifecycle.py` could not be found.
- Corrective commit `b48a6a2ba828763bc6f24cb9aaa27d728dce92b7` reconstructed the root tree from verified parent root `3a519981ceda8e50b2e1599bef47609364d7b090`, reapplied the eight intended XL2TPD/source/test/workflow/docs blobs, and restored the expected 15 root entries including `.github`, `scripts`, `docs`, `toolchain` and `trunk`. The frozen backup was not touched.
- This follow-up only adjusts the process workflow comment and handoff/log so the process inventory/lifecycle and AI docs workflows run on the restored head. No local build or target/router validation is claimed.

---

## 2026-12-08 — Reject xl2tpd startup blocked by an unrelated process reusing its pidfile PID

- Inventory run #48028002516 produced exact-source artifact #16151993650 for SHA `74a0bf0033d39b0679681ac866d11d75d2c3b01d`. It still shows `trunk/user/xl2tpd/src/xl2tpd.c:consider_pidfile()` using `kill(pid, 0)` as sufficient proof that the previous PID-file owner is another xl2tpd instance.
- A stale `/var/run/xl2tpd.pid` can survive daemon exit; if its numeric PID is reused by an unrelated live process, xl2tpd refuses to start. The new policy strictly parses the PID file and compares `/proc/self/exe` with `/proc/<pid>/exe` by device/inode. Different or vanished executable means stale PID file; unknown procfs identity fails closed.
- Added ASan/UBSan unit tests for valid/malformed/overflow PID values, same/different/missing executable, current-PID self exclusion and unavailable procfs, plus a source-contract checker. Wired both into the process-lifecycle workflow for push/pull_request and added the header to the xl2tpd build dependency.
- MiniUPnP marker compatibility follow-up on SHA `24ae4dcc0d96167dfdfefd34eb249b4e36c99923` passed the full MiniUPnP lifecycle, inventory, docs, 802.1x, UDP, select, NFQUEUE, NVRAM and XY-C1 runs. The newer NFSd PID/execve fence commit `74a0bf0033d39b0679681ac866d11d75d2c3b01d` passed NFS lifecycle #48028002092, inventory #48028002516, AI docs #48028002422, HTTPD security #48028002249, workflow size #48028002995 and USB hotplug #48028002549; XY-C1 #48028002224 was in progress at last poll.
- MiniUPnP follow-up SHA `24ae4dcc0d96167dfdfefd34eb249b4e36c99923` passed exact-head PID policy test/integration run #48027740961, 802.1x #48027741059, MiniUPnP UDP #48027740970, select bounds #48027741108, NFQUEUE #48027740960, inventory #48027741066, AI docs #48027740997, XY-C1 #48027740953 and NVRAM audit #48027741073. The original #48027386884 failure was only the renamed test-output marker; it was restored in the follow-up.
- New xl2tpd exact-head workflow checks are pending at commit creation. No local shell/C compile, MIPS firmware image or physical-router validation is claimed.

---

## 2026-12-08 — Preserve MiniUPnP PID regression marker used by integrated workflow

- Exact-head CI #48027386884 compiled and ran the new PID-file policy regression and the new executable-identity checker successfully (steps 6 and 7). The later integrated source-contract step failed because an existing workflow assertion still intentionally checks the stable test output marker `miniupnpd atomic PID-file publication and full-write regression: PASS`.
- Restored that compatibility marker; the added executable-identity assertions remain exercised by the new standalone checker and C test. No production source change.
- Parent main: `94e8c94d2cbc7642fb3e4de4fc466d9b7abd2b14`. Inventory #48027386826 passed and produced artifact #16152772526 for the exact parent SHA; AI handoff docs #48027386868 and workflow size guard #48027386835 passed. The MiniUPnP umbrella failure is an obsolete expected-output marker, not a compiler/runtime test failure.
- Corrected-head MiniUPnP workflow and related exact-SHA checks are pending at commit creation.

---

## 2026-12-08 — Reject stale MiniUPnP PID files that alias unrelated live processes

- `daemonize.c:checkforrunning()` treated every PID for which `kill(pid, 0)` succeeded as an already-running MiniUPnP instance. A stale PID file can outlive its daemon; once that PID is reused by an unrelated live process, MiniUPnP would incorrectly refuse to start.
- Added `miniupnpd_pidfile_process_executable_matches()`: it compares the device/inode of `/proc/self/exe` with `/proc/<pid>/exe`, distinguishes a disappeared PID from an unreadable identity, and reports only a matching executable as a duplicate. Unknown identity remains fail-closed; a live different executable makes the pidfile stale.
- Added deterministic tests for same executable, different executable, missing PID, real `/proc/self/exe`, and unreadable self identity. Added a static integration checker and wired it into the existing MiniUPnP config/pidfile workflow for both push and pull_request.
- Added the PID policy header to the NFT makefile's `daemonize.o` dependency so incremental builds rebuild the object when the included policy changes.
- Parent main: `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`. On that exact SHA, Process inventory #48025052760 (artifact #16151432423), Process lifecycle umbrella #48025053153, AI handoff #48025052792 and the listed MiniUPnP/FRP/DNS/802.1x regressions passed. XY-C1 #48025052587 was still in progress at last poll. This slice's exact-head tests are pending at commit creation; no local native test, firmware image or router validation is claimed.

---

## 2026-12-08 — Correct shell/AWK escapes in package-client pattern scanner

- Review of the first shared pattern-scan diff found over-escaped backslashes in the AWK stat parser, the `tr` NUL/newline translation and the test's `printf` fixtures. The parser would reject stat records and the fixtures would contain literal escape text rather than NUL-delimited argv.
- Corrected each affected source/test escape to one literal backslash. The scan logic and two PID-reuse/execve regressions are otherwise unchanged; the first implementation commit is superseded by this follow-up.
- Parent main: `a4125786275f991c4cc4671e5a3089e5b1552fce`. Exact-head workflows for that initial commit were still running when corrected; the corrected commit requires fresh exact-SHA validation. No local shell/MIPS firmware/router validation is claimed.

---

## 2026-12-08 — Fence Optware package-client pattern scans against PID reuse and execve

- `pl_process_pattern_procfs_state()` is the fallback used when BusyBox `pgrep -f` reports no match. It previously read a candidate's `stat` task state once and then inspected `cmdline` once, so PID reuse or `execve` during those reads could produce a torn process observation and incorrectly certify the package-client set as ABSENT.
- Added a strict `pl_pattern_read_task_identity()` parser for the expected PID, task state and `start_time`. The fallback now reads cmdline twice (detecting same-PID exec/argv changes) and then re-reads stat; a changed command line or process generation returns UNKNOWN, while vanished proc directories remain skippable.
- Added deterministic regressions: PID 460 retains identical cmdline bytes while its start_time changes during the read, and PID 461 keeps the same start_time while its cmdline changes from an unrelated script to `ipkg.sh`. Both must return UNKNOWN; stable absence and the post-scan pgrep start-race checks remain covered.
- Existing `.github/workflows/process-lifecycle-regression.yml` already runs `trunk/user/shared/tests/process_lifecycle.sh` and watches the shared lifecycle helper on push and pull_request; no workflow path change was needed.
- Parent main: `fbadae640409371c7426858f7f7c27341f87ccc9`. Exact Shadowsocks lifecycle #48023476713, process inventory #48023476545 (artifact #16151352044) and AI docs #48023476754 passed on that SHA. Process fail-closed umbrella #48023476637 and XY-C1 #48023476664 were still in progress at last poll. Exact-head checks for this shared-shell change are pending at commit creation; no local shell/MIPS firmware/router validation is claimed.

---

## 2026-12-08 — Revalidate Shadowsocks PID generations after complete procfs scan

- `ss_process_identity_snapshot()` individually bracketed each daemon's executable/argv reads with start_time, but published each candidate to its output buffer before inspecting later numeric PIDs. A later PID lookup could overlap reuse of an earlier PID and leave a mixed-generation process snapshot.
- The snapshot now stages every first-pass `PID START_TIME` pair and revalidates the full original set through `ss_process_identity_matches()` before publishing. Only disappeared candidates can be dropped; an extant changed or unreadable candidate returns UNKNOWN with no snapshot output, and a scan whose entire candidate set vanished remains UNKNOWN.
- Added PID 5208/5209 regression: inspecting the later PID's executable changes the earlier PID's start_time. The complete snapshot must return UNKNOWN and the test asserts that the injected replacement remains present and no signal was sent.
- Existing `.github/workflows/shadowsocks-lifecycle.yml` already includes the lifecycle helper, regression and checker in both push and pull_request; no path-filter change was required.
- Parent main: `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`. SmartDNS helper/test regression passed its exact-head process-lifecycle step in #48022869398; AI handoff docs #48022869394 passed. The full process-lifecycle job was still running and its remaining steps were pending; no local checkout/firmware/router validation is claimed.

---

## 2026-12-08 — Correct SmartDNS checker function-boundary escapes

- Review of the newly created SmartDNS full-scan commit found the static checker used literal backslash-n text instead of Python newline escapes in its `body()` delimiters. That would make the source-contract test fail before checking the new scan fence.
- Corrected the two delimiter literals; production source and regression fixture are unchanged. The correction is a separate atomic checker/documentation follow-up to the SmartDNS source commit `251ccec2827d091544cf41503ab790070826673a`.
- Exact-head Actions for the corrected tree are pending at commit creation. No local checkout or shell execution is claimed.

---

## 2026-12-08 — Revalidate SmartDNS PID generations after complete procfs scan

- `smartdns_process_scan_procfs()` previously appended each exact PID/start_time directly to the public inventory while inspecting later proc entries. A later executable/argv lookup could overlap reuse of an earlier PID, leaving a stale or partial process snapshot.
- The scanner now stages original `PID:start_time` records, revalidates every captured generation after complete enumeration, drops only vanished proc directories, and returns UNKNOWN with empty public PID arrays when an extant candidate changes or becomes unreadable. The verified arrays are published only after the complete second pass.
- Added a deterministic PID 2355/2356 regression: while the later PID's executable is inspected, PID 2355 is replaced with a new start_time and foreign executable. The scan must return UNKNOWN and leave both public arrays empty.
- Existing `.github/workflows/process-lifecycle-regression.yml` already covers `trunk/user/smartdns/**`, the lifecycle test and static checker on both push and pull_request; no workflow filter change was needed.
- Parent main: `21916f5466a52762face4f694aa4d7c133fb5c84`. ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI handoff docs #48021706294 passed on that exact SHA. XY-C1 #48021706306 was still in progress at commit creation. SmartDNS exact-head CI is pending; no local checkout/test or MIPS firmware/router validation is claimed.

---

## 2026-12-08 — Revalidate ZeroTier PID generations after complete procfs enumeration

- `zerotier_process_pids()` previously emitted each matched PID immediately after `zerotier_process_matches()` accepted it. A later PID's executable/argv inspection could overlap reuse of an earlier PID, while the caller retained an already-published stale PID.
- The scanner now stages each `PID:start_time` from the matcher, then revalidates every captured process after the complete first pass. Output is withheld until the full second pass succeeds; only vanished directories can be dropped, while an extant changed/unreadable candidate returns UNKNOWN with no partial output.
- Added deterministic PID 4321/4322 regression: the later PID's executable stat hook recycles PID 4321 to a new generation and different executable. `kill_z` must fail before TERM/KILL and must not wait on a mixed snapshot. Existing ZeroTier workflow covers source, lifecycle test and static checker on push/PR.
- Parent main: `533787c5f1521266f22206b22ceac041cb53c8a6`. On that exact SHA Adbyby config #48020500720, AI docs #48020500801, HTTPD security #48020500757, 802.1x #48020500836 and MiniUPnP #48020500742/#48020500735/#48020500663 all passed. XY-C1 #48019893845 remained in progress at last poll. ZeroTier exact-head CI pending at commit creation; no local or target build/router validation claimed.

---

## 2026-12-08 — CI follow-up for Adbyby full-scan PID fence

- The Adbyby stop-postcondition shell regression passed on initial source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`, including the new PID 123/456 late-reuse injection and proof that neither PID is signalled and DNS/firewall/cron cleanup is not run.
- The Adbyby config workflow then exposed a stale checker assumption: `check_adbyby_hosts_config.py` required the old in-loop public PID append. The implementation now stages and publishes from `adbyby_validate_process_candidates()`; update the checker to assert the new private-candidate/full-revalidation contract and retain its per-signal identity assertions.
- AI handoff CI also found `REFACTOR_ROADMAP.md` at 131758 UTF-8 bytes (hard cap 131072). Condense overlapping Redsocks/Adbyby entries to restore size headroom.
- Process inventory #48019893784 passed on exact SHA `091fe1584cc32d663a3c1a32326df1a45a809614`, artifact #16147989998. Process lifecycle umbrella #48019893732 and XY-C1 #48019893845 were still in progress at last poll. This follow-up commit reruns the affected gates.

---

## 2026-12-08 — Revalidate Adbyby PID generations after full candidate enumeration

- `adbyby_process_snapshot()` previously verified each `pidof` PID separately and appended it immediately to public `adbyby_pids`/`adbyby_process_ids`. Looking up a later candidate's executable could overlap reuse of an earlier accepted PID, leaving a stale generation in the snapshot.
- The scanner now keeps `PID:start_time` records private, revalidates each candidate after the full first-pass enumeration, drops only vanished PIDs and returns UNKNOWN with empty public arrays when an extant PID no longer proves the same executable and generation.
- Added deterministic stop-postcondition regression: while PID 456's executable is inspected, PID 123 is recycled to a foreign executable/new start_time. The complete stop must fail before signalling either PID or cleaning DNS/firewall/cron state. Existing process-lifecycle umbrella covers the source and test.
- Parent main: `ebdb160c4b677f655eb9025264d8cc3d06657356`. Redsocks lifecycle #48018944016, Process inventory #48018943898 (artifact #16149260801), AI handoff #48018943890 and HTTPD security #48018943916 passed on this exact parent. XY-C1 #48018943906 remained in progress at last poll. Adbyby exact-head CI pending at commit creation; no local shell/full firmware build/router validation claimed.

---

## 2026-12-08 — Revalidate Redsocks PID generations after complete candidate enumeration

- `redsocks_process_state()` validated pidof candidates independently, while `redsocks_procfs_state()` exposed candidates as it walked procfs. A later executable lookup could overlap reuse of an earlier PID, leaving a stale generation in the published process snapshot.
- Both paths now stage candidate `PID:start_time` pairs privately and use a shared post-scan identity pass. The public PID and identity arrays are published only after every extant candidate still matches; changed/unreadable identities return UNKNOWN with no partial snapshot, while vanished/zombie candidates can be dropped.
- Added deterministic late-PID reuse regressions for pidof-success and pidof-false-negative/procfs fallback: inspecting PID 23456's executable changes PID 12345's start_time and must force UNKNOWN with empty public arrays. The existing Redsocks lifecycle workflow already runs the source, test and checker on push/pull_request.
- Parent main: `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`. On that exact SHA, IAPP lifecycle #48017784661, Process inventory #48017784347, Process fail-closed umbrella #48017784704 and AI docs #48017784565 passed. XY-C1 #48017784405 remained in progress at last poll. Redsocks exact-head Actions pending at commit creation. No local shell, full firmware/TRX build or physical-router validation claimed.

---

## 2026-12-08 — Revalidate Ralink IAPP PID generations after full procfs scan

- `process_state()` previously appended each matching `PID:start_time` to the public `iapp_process_ids` while continuing to enumerate `/proc`. A later executable lookup could overlap reuse of an earlier PID, while an ensuing UNKNOWN return could leave a misleading partial list.
- The scanner now accumulates private candidates, revalidates every saved generation with `iappd_process_identity` after the full listing, drops only candidates whose proc directory vanished, and returns UNKNOWN with the public list empty if an extant candidate changed or became unreadable. It publishes the complete verified list only after all candidates pass.
- Added a deterministic readlink hook: inspecting PID 234's executable changes PID 123's start_time; a function-only lifecycle fixture requires status UNKNOWN, the trigger and replacement record, and an empty public PID list. The existing `iappd-lifecycle.yml` already runs shell syntax and the complete lifecycle test on push and pull_request.
- Parent main: 645b73f4d2613434f3173069d8b02842b4ce359e. On that exact SHA, iperf3 lifecycle #48016875477, Process inventory #48016875407, Process fail-closed #48016875221 and AI docs #48016875211 passed. XY-C1 #48016875675 was in_progress; do not claim L3 until exact-source Build, TRX and artifact steps all pass. No local shell or firmware build is claimed.

---

## 2026-12-08 — Revalidate iperf3 PID generations after full procfs scan

- `iperf3_scan_once()` previously appended matching PID:start_time pairs directly to the public `IPERF3_MATCHES` while continuing to inspect later proc entries. A later executable/argv check could overlap reuse of an earlier PID, leaving a stale generation in the inventory; an UNKNOWN scan could also leave a published prefix.
- The scan now collects private candidates, revalidates each candidate against its captured start_time after the complete enumeration, drops only vanished proc directories, returns UNKNOWN for extant changed/unreadable candidates, and publishes `IPERF3_MATCHES`/count only after the entire verified pass. It also confirms that the configured binary still resolves to the same canonical path before publication.
- Added a deterministic fixture: inspecting PID 331's executable changes PID 330's start_time; the scan must return UNKNOWN with an empty public match list and count. Existing `iperf3-process-lifecycle.yml` covers source/test shell syntax and execution for push and pull_request.
- Parent main: e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d. FRP lifecycle #48016634234, AI handoff #48016633907 and Process inventory #48016633842 all passed on this exact SHA after the FRP signal-time fixture was shifted to call 3. The iperf3 exact lifecycle Actions are pending for this product-source commit. No local shell or target build claimed.

---

## 2026-12-08 — Preserve FRP signal-time reuse regression after adding scan revalidation

- Exact FRP lifecycle #48016213763 on main 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01 passed launcher syntax and all preceding lifecycle cases, then failed in `frp_stop.sh`: the existing signal-time PID-reuse fixture expected its injected reuse on executable inspection call 2. The new full-scan snapshot now performs an additional, intentional second-pass identity read, so call 2 correctly invalidated the inventory as UNKNOWN before the signal-stage path could be reached.
- Moved the existing signal-time injection to call 3 so it continues exercising the separate validate-before-signal fence after the new first-pass + post-scan checks. The new dedicated PID 123/124 test remains responsible for asserting that generation drift during the scan returns UNKNOWN and publishes no partial snapshot.
- Pinned the adjusted call count in `scripts/check_frp_lifecycle.py`. No FRP production source changed in this correction.
- Parent main: 4a7e7e8025ecb98e91ce27ef3b12192a0d39af01. On that parent AI docs #48016213725 and Process inventory #48016213735 passed; FRP #48016213763 failed for the obsolete fixture call count. XY-C1 #48016213721 remains in progress. Exact-head FRP and AI checks are required for this test/checker/handoff commit.

---

## 2026-12-08 — Revalidate FRP PID generations after complete procfs scan

- FRP's process inventory already checked each match's executable, argv, UID and start_time, and the signal path revalidated each saved pair before kill. However, `frp_service_pids()` printed each candidate while still enumerating later proc entries. PID reuse during a later executable lookup could make the returned snapshot contain an obsolete earlier generation, and a later UNKNOWN read could leave a misleading output prefix.
- The scanner now stores PID:start_time candidates privately, revalidates every original generation after the full procfs walk, drops only candidates whose proc directory vanished, and returns UNKNOWN for an extant changed/unreadable candidate. It emits the complete verified PID/start_time list only after all candidates pass.
- Added a deterministic regression where inspecting PID 124's executable changes PID 123's start_time; the API must return UNKNOWN and emit no partial snapshot. Updated `scripts/check_frp_lifecycle.py` to enforce scan → revalidation → vanished-only drop → complete output order. The existing FRP lifecycle workflow already includes the changed source, stop regression and checker for push and pull_request.
- Parent main: 862d1c9711659c8192749af7dcc42f2e0b6e7243. Dropbear exact lifecycle #48015587691, Process inventory #48015587668 and Process fail-closed #48015587604 all passed on that SHA. AI docs #48015587820 failed because the root log had only 3 records; the following same-commit repair restores the 20 retained records from pre-rotation source blob 3a55f760b6cc5594a3617d34d6424193342824ca. XY-C1 #48015587757 was still running. No local shell or firmware build claimed.

---

## 2026-12-08 — Restore the 20-entry development-log rolling window

- The exact-head AI handoff check #48015587820 exposed that `dev_log.md` had only three dated records after a prior handoff update. The archive index records that the pre-rotation 120-record root blob was `3a55f760b6cc5594a3617d34d6424193342824ca`; its 20 newest complete records are restored verbatim after the three recent process-identity entries.
- The restored root now retains 25 complete dated records, below the 120-record rotation threshold. The existing archive parts and `docs/dev-log/INDEX.md` are unchanged; this repair adds no duplicate archive and rewrites none of the retained source records.
- Exact-head AI docs rerun is required on this commit. No product-source behavior changed in this documentation repair.

---

## 2026-12-08 — Revalidate Dropbear PID generations after complete procfs scan

- Dropbear already fenced each candidate PID with comm, start_time and executable inode/path checks, but its inventory published the candidate list while the /proc walk was still inspecting later entries. A later executable lookup could recycle an earlier accepted PID; an UNKNOWN return could also leave a partial public list populated.
- The inventory now accumulates private PID:start_time candidates, revalidates every original generation after the complete scan, drops only candidates whose proc directory vanished, and returns UNKNOWN with the public list empty if an extant candidate changed or became unreadable. It rechecks the configured binary inode and canonical path before publishing the complete snapshot.
- Added a deterministic race: stat of PID 124's executable changes PID 123's start_time. The regression requires the trigger, changed stat record, UNKNOWN state, and an empty public snapshot. Existing Dropbear lifecycle workflow already gates the source and full test on push/PR.
- Aria2 identity #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7; Transmission identity #48014765047 and Process inventory #48014764980 passed on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. AI docs #48014764887 failed only because the previous handoff omitted the literal "Before context exhaustion"; this checkpoint restores it. Process fail-closed #48014764917 and XY-C1 #48014764790 were still in progress at last poll.
- Parent main: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. No local shell, target MIPS runtime or firmware build claimed; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Revalidate Transmission PID generations after complete procfs scan

- Transmission's inventory accumulated PID:start_time candidates during the /proc walk and immediately exposed the list. A later daemon's executable lookup could recycle an earlier PID after its identity had been accepted.
- The scanner now keeps initial matches private, revalidates each saved PID/start_time after complete enumeration, drops only vanished proc directories, and returns UNKNOWN with an empty public PID list if an extant candidate changed or became unreadable. It confirms the installed daemon executable inode again before publishing the verified snapshot.
- Added a deterministic race: inspection of PID 124's executable changes PID 123's start_time; the completed scan must return UNKNOWN, verify the trigger/replacement fixture, and publish no partial PID list. The Python source contract pins the ordering and the focused workflow already includes source, test and checker in both push and pull_request filters.
- Also restored the canonical handoff headings and cross-session mandate after exact AI docs run #48014349133 failed on the missing "# Cross-session execution mandate". Aria2 identity regression #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7; Process inventory/umbrella and XY-C1 were still in progress at last poll. This Transmission source slice's exact-head checks are pending. No local shell or firmware build claimed.

---

## 2026-12-08 — Revalidate Aria2 PID generations after complete procfs scan

- Aria2's inventory captured each matching PID:start_time while walking /proc, but published those entries immediately. A later PID's executable check could race with reuse of an earlier PID, leaving an obsolete identity in the process snapshot used by duplicate-start and signal control.
- The scanner now accumulates private candidates, revalidates every saved generation after the full walk with the existing executable/comm/start-time identity gate, drops only candidates whose proc directory vanished, and returns UNKNOWN with the public PID list empty for any extant changed/unreadable identity. It also rechecks the installed executable inode and canonical path before publication.
- Added deterministic test injection: inspection of PID 124's executable changes PID 123's start_time; the completed scan must return UNKNOWN and expose no partial list. The static source contract pins scan → recheck → binary/path fence → publication order.
- Product source, regression and checker are committed atomically in the Aria2 commit. Exact-head Aria2 lifecycle passed (#48014349140 on 8bab74ad328665c37a6ca66d387c35d13f1220c7); exact-head Process inventory #48014764980 and Process fail-closed #48014764917 and XY-C1 #48014764790 need to be interpreted only on their recorded SHA. No local shell or firmware build claimed.

---

## 2026-12-08 — Revalidate procfs-only daemon identities after full inventory scan

- AliyunDrive WebDAV's procfs fallback validated each matching PID while walking `/proc`, then returned the accumulated PID set without rechecking early candidates after later entries had been scanned. A candidate could be recycled, exec'd or change UID after its per-PID checks but before the overall snapshot was returned; unlike the separate pidof-derived subset, procfs-only candidates had no completed-scan revalidation.
- Added a post-enumeration pass over every procfs-derived identity. It confirms the saved starttime, current non-zombie/non-kernel state, expected UID, executable device/inode, and repeats UID/executable/starttime observations before publishing the final list. A vanished PID is removed; an extant ambiguous or changed identity returns UNKNOWN.
- Added deterministic regressions for starttime drift after the per-PID scan and for a primary PID changing owner after a second same-binary process has been enumerated. Updated the AliyunDrive static source contract and roadmap. No local checkout was available, so no local shell/QEMU test is claimed; exact-head Actions are required.
- Parent main: `2f84a518417e6fd9f6e93f88c34e783c13670330`. This source/test/checker slice is committed atomically; AliyunDrive lifecycle/QEMU, AI docs and XY-C1 Build/TRX/artifact checks must be verified on the resulting exact main SHA. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Verify ZeroTier planet snapshot bytes before publication

- Parent main: `328d0c3165cc74977b7aedae4fc2c8f2bc2eb6d7`. `zerotier_import_planet_file()` captured an MD5 digest for the uploaded file and checked that the source pathname still matched after `cp`, but did not hash the private `planet.new` file. A same-inode writer could transiently change the source during the copy and restore the original bytes before the post-copy source check; the private copy could then contain torn bytes while the original source digest appeared unchanged.
- Added a digest check of the private stage against the initial source digest immediately after `cp` and before Base64 encoding or publication. A missing/unreadable stage or any byte mismatch aborts through the existing rollback/cleanup path.
- Added a caller regression that deterministically substitutes a same-length torn stage while restoring the source inode and bytes before the source post-copy check. It requires the import to fail, preserve the original upload, last-good planet file and NVRAM value, and remove the private stage. Extended the lifecycle source checker to pin both the digest comparison and its ordering before encoding.
- Exact-head ZeroTier lifecycle #48007624639 PASS (shell syntax, caller regression and source contracts). XY-C1 #48007624663 is still pending Build/TRX/artifact. AI handoff #48007624870 exposed a roadmap 128 KiB overflow (131,215 bytes); this checkpoint compresses verbose dashboard rows and restores byte headroom. No local firmware build or physical-router L4 claim.

---

## 2026-12-08 — Preserve USB config newline semantics after NUL-safe read

- Parent main: `92df6125324f769f090ece66007bd7eed8329c1a`. Its exact-head USB regression #48006772207 failed at the new NUL-line alignment assertion. The byte-counted reader had correctly rejected and consumed the embedded-NUL physical line, but it also stripped every ordinary LF; the existing `ReadParseParam()` consumer and the regression expect short lines to retain the newline as `fgets()` did.
- Updated the byte-counted reader to preserve LF/CRLF bytes whenever they fit, and to preserve the legacy full-buffer probe behavior for a terminal CRLF when the payload already fills the destination. It still counts every byte explicitly, rejects embedded NUL, drains the whole physical line after an error, and returns overlong before NUL when both limits are violated. The previously added binary regression now verifies that the next valid setting is returned with its expected newline.
- The prior source SHA #48006772207 USB job failed only at `embedded NUL config line remainder was not consumed`; this was caused by the newline representation mismatch, not failure to drain input. The new correction must be re-run on its own exact SHA. On parent SHA `92df6125324f769f090ece66007bd7eed8329c1a`, AI docs #48006772331 and 802.1x #48006772095 PASS; MiniUPnP UDP #48006772092, NFQUEUE #48006772001 and select #48006772023 PASS. XY-C1 #48006772332, NVRAM #48006772020, process #48006772067 and HTTPD #48006772032 were still in progress at last poll.
- No local checkout/compiler; no local test claim. L3 requires exact-head XY-C1 Build/TRX/artifact; L4 NOT VERIFIED.

---

## 2026-12-08 — Reject embedded NUL bytes in USB modeswitch config lines

- Parent main: `78cff2158687c3a4a9984e2f464f878da466affd`. Review of the complete-line reader from `78cff2158687c3a4a9984e2f464f878da466affd` found a parser-boundary defect: `fgets()` may read embedded NUL bytes, but `strlen(destination)` stops at the first NUL. A line such as `k=v\\0x=y\\n` could be accepted as the shorter `k=v` setting while suffix bytes were exposed as another setting; an oversized line with an early NUL could also bypass the length check.
- Replaced `fgets()+strlen()` with an explicit byte-counted `fgetc()` loop. It consumes the complete physical line, preserves CR bytes except the CR in CRLF, enforces the 1023-byte payload bound without truncation, rejects embedded NUL with a distinct status, and clears the destination on rejection.
- The production wrapper now reports embedded NUL explicitly and aborts before parsing a partial value. Added a binary tmpfile regression with an embedded NUL followed by suffix text and a second valid setting; it asserts rejection/clearing and confirms the next line remains aligned. The source checker pins byte-counted NUL detection, wrapper handling and regression markers.
- On parent SHA `78cff2158687c3a4a9984e2f464f878da466affd`: USB bounds #48006230410 PASS, AI docs #48006230415 PASS, workflow size guard #48006230449 PASS and 802.1x #48006230441 PASS. XY-C1 #48006230424, NVRAM #48006230418 and process #48006230489/#48006230472 were still in progress at last poll. The new production SHA requires its own exact-head USB and XY-C1 Build/TRX/artifact runs.
- No local checkout/compiler was available; no local C test or firmware build is claimed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Reject truncated USB modeswitch config-file lines

- Parent main: `199a37fb2bfac9b63972b5b514e6cd09e45544ca`. The config-file/stdin branch of `ReadParseParam()` used `fgets(Str, LINE_DIM-1, file)` twice. A line longer than the fixed buffer was silently split: the first fragment could be parsed as a complete setting and the remainder could be mistaken for a separate key. This path is distinct from the `-f` embedded-token overrun fixed in `94ba719fc6838da5e0f0c58ae967b636f537eae6`.
- Added a bounded complete-line reader for file/stdin input. It accepts at most 1023 payload bytes (with or without a final newline), consumes the remainder of an overlong physical line and reports an explicit failure before any partial config value is parsed. I/O errors also fail closed.
- Added GNU89 host regressions for maximum-length lines with and without newline, overlong lines, and EOF. Extended the source checker and added `trunk/user/usb-modeswitch/**` to the XY-C1 firmware workflow path filter so changes in this firmware package trigger cross-build validation.
- No local checkout/compiler is available; exact-head host regression and XY-C1 Build/TRX/artifact results are pending at commit creation. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Cover 6rd mapping-length and /3 prefix boundaries

- Parent main: `94ba719fc6838da5e0f0c58ae967b636f537eae6`; this is a host-regression/checker-only hardening slice. The 6rd parser uses `wan6_sixrd_prefix_mapping_is_valid()` to require the IPv4 suffix bits to fit after the delegated IPv6 prefix, but the existing address-policy test did not exercise that arithmetic or the exact 2000::/3 boundary.
- Added GNU89 cases for maximum and adjacent-invalid mapping lengths (IPv4 mask /0 with IPv6 /96 vs /97; /24 with /120 vs /121; /31 with /128), invalid mask/prefix bounds, and the first/last accepted global-unicast /3 prefixes plus immediate outside neighbors. The source checker now pins the mapping formula and requires all boundary cases.
- No product C source/header changed. The previous current production prefix policy remains in `08f2d49f7b953457385ef7ef835126270e415097`; exact-head 08f2 6rd, DHCP callback, WAN route, NVRAM, process, MiniUPnP, HTTPD, 802.1x and AI-doc Actions passed. XY-C1 #48004769967 was still IN_PROGRESS at Build XY-C1 when last checked; TRX/artifact pending. A later concurrent `main` commit `94ba719fc6838da5e0f0c58ae967b636f537eae6` adds the separate USB modeswitch embedded-line bounds fix; its focused USB regression #48005555645 PASS, NVRAM audit #48005555613 IN_PROGRESS, and no exact-head XY-C1 run had appeared in the initial inventory. Do not claim L3 for either source slice until the matching firmware checks complete.
- No local checkout/compiler was available. L4 (physical-router) remains NOT VERIFIED.

---

## 2026-12-08 — Bound USB modeswitch embedded configuration lines

- Parent main: `08f2d49f7b953457385ef7ef835126270e415097`. `ReadParseParam()` copied every `-f` embedded configuration token into the fixed `Str[LINE_DIM]` buffer with `strncpy(..., LINE_DIM-1)` and did not guarantee a trailing NUL when a token was at least 1023 bytes. The following `strlen()`, `strchr()` and configuration copies could then read beyond the buffer.
- Added a capacity-aware config-line helper and routed both the initial `##` marker and every following embedded line through it. Lines up to 1023 bytes are copied with their terminator; longer lines fail closed before parsing rather than being truncated or read unterminated.
- Extended the GNU89 boundary regression for 1023/1024-byte lines, smaller destinations, invalid pointers and guard/destination preservation. The production checker now requires both parser call sites to use the helper and pins the fail-closed branch. The existing focused workflow covers all changed source, helper, test and checker paths.
- No local checkout/compiler is available; no local test result is claimed. Exact-head USB regression and XY-C1 firmware Build/TRX/artifact checks are pending at commit creation. MIPS/uClibc runtime and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Restrict 6rd prefixes to global-unicast space

- Parent main: `3038c4565ab0d047e68f5803d34f355a0e965f0c`. The shared IPv6 endpoint predicate intentionally permits ULA and link-local addresses for directly connected peers, but a 6rd domain uses the service provider's normally allocated IPv6 prefix. RFC 5969 Section 11 describes 6rd as using the provider address space normally delegated by an RIR; accepting `fdxx::/8` or `fe80::/10` as a provider prefix would accept a non-provider scope through the generic unicast predicate.
- Added `wan6_sixrd_prefix_is_global_unicast()` requiring the 2000::/3 global-unicast allocation before the existing generic endpoint checks. Prefix normalization still clears RFC 5969 reserved host bits first. The generic WAN endpoint policy remains unchanged so link-local and ULA next hops continue to work where appropriate.
- Extended the GNU89 6rd prefix regression to reject ULA, link-local and the well-known NAT64 translation prefix, while retaining the RFC 5969 `2001:db8::/32` example as a syntactically valid global-prefix fixture. Updated the 6rd checker to pin the range predicate and each negative test. The existing path-filtered workflow already includes the helper, test and checker.
- 6rd regression #48004173302 PASS on exact SHA `3038c4565ab0d047e68f5803d34f355a0e965f0c`; HTTPD #48004173428, NFQUEUE #48004173458, AI docs #48004173495, select #48004173224, 802.1x #48004173271 and UDP #48004173277 also PASS on that exact SHA. Production source SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` has XY-C1 #48003961198 still IN_PROGRESS at Build XY-C1; TRX and artifact pending. This new product helper change requires a fresh exact-head 6rd and XY-C1 run. No local checkout/compiler; no local test claim. L4 NOT VERIFIED.

---

## 2026-12-08 — Fix 6rd checker to inspect the prefix-policy header

- Parent main: `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6`. The exact-head run #48003812098 for the preceding implementation completed its three compiled C regressions and SIT rollback checker successfully, then failed in `scripts/check_wan6_sixrd_relay.py`: a new assertion looked for `wan6_sixrd_prefix_normalize_usable()` in the `POLICY` variable, which intentionally reads only `wan6_sixrd_option_policy.h` (the relay-list parser). The normalizer lives in `wan6_sixrd_prefix_policy.h`.
- Added a distinct `PREFIX_POLICY` source and bound the normalizer assertion to that header. The corrected production source SHA `6cf02d3b0c7a65a31235bb5207ecb4afe76343e6` restores the DHCP selector call and relay assignment; its own exact-head 6rd, WAN route, DHCPv6 and XY-C1 workflows were still running at this checkpoint.
- No product C file changed in this checker correction. No local checkout/compiler was available. Do not mark the slice green until #48003961125 (6rd regression) and downstream current-head Actions complete; XY-C1 must pass Build/TRX/artifact on the exact 6cf production source. L4 remains NOT VERIFIED.

---

## 2026-12-08 — Correct 6rd source integration after diff review

- Parent main: `169fdd2ce028fb59de3901e8e3f35b8eb21a8591`. Review of the previous commit's full diff caught two mechanical integration mistakes before treating its Actions as validation: the DHCP selector call's function-name prefix had been dropped after the new early-return check, and the direct SIT 6rd branch had lost the assignment from the validated relay snapshot to its local route/gateway string.
- Restored the full checked `wan6_read_nvram_match_status()` call and the `sit_relay = sit_relay_text` assignment. The source-contract checker now asserts that the direct 6rd branch retains both the validated relay variable and endpoint, and its PASS message is emitted only after all assertions.
- No change to the intended security rule: normalize the DHCP-provided 6rd prefix, reject non-unicast classes, and do so before publishing the address/size/relay tuple. The parent SHA's exact-head Actions were still in progress at the last poll; this correction needs its own exact-head WAN 6rd, DHCPv6, WAN route and XY-C1 Actions. No local C compiler was available, so do not claim a local compile.
- Earlier exact production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` passed Build/TRX/artifact in XY-C1 #48001210519. This follow-up source SHA still needs its own L3 result; L4 remains NOT VERIFIED.

---

## 2026-12-08 — Reject unusable DHCP 6rd prefixes before NVRAM publication

- Parent main: `e2752e04ba892c5d2cfb167a5735f14cf22237cb`. `store_ip6rd_from_dhcp_status()` validated IPv6 syntax, mapping lengths and host-bit normalization, but omitted the usable-unicast check that `start_sit_tunnel()` later required. It still published the parsed address/size/relay tuple to NVRAM. A multicast, IPv4-embedded, loopback or unspecified prefix could therefore replace a usable saved tuple and make the next WAN restart fail.
- Added `wan6_sixrd_prefix_normalize_usable()` to combine RFC 5969 host-bit clearing with the shared IPv6 unicast policy. The DHCP callback rejects unusable prefixes before `wan6_publish_6rd_snapshot()`; WAN preflight and direct 6rd tunnel startup use the same helper so the policy cannot drift.
- Extended the GNU89 IPv6 address regression for multicast, IPv4-mapped and unspecified prefixes. The 6rd source-contract checker now enforces both the combined helper and validation-before-publication ordering. The existing `wan6-sixrd-relay-stability.yml` workflow covers the C regression and integration checker.
- No local checkout/compiler was available; host C/ASan/UBSan and exact-SHA firmware Actions must validate this commit. Previous production SHA `e31b33ee9ef87e84e69761731ae2e2bcc12eca34` passed XY-C1 Build, TRX verification and artifact upload in #48001210519; this new production-source SHA needs its own L3 run. On checker/docs SHA `e2752e04ba892c5d2cfb167a5735f14cf22237cb`, WAN route #48001521668, AI handoff #48001521723 and HTTPD #48001521604 passed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Align IPTV endpoint checker with shared IPv4 policy

- Base main: `bc1e2faee7721a550d7ab464ae641b3853f52226`; production/source fix remains `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`.
- Exact-head WAN route #48001210501 passed all compiled regression steps, including static IPTV startup policy, then failed only in `scripts/check_wan_manual_gateway.py:62`. The source contract incorrectly searched for `inet_pton()` inside `wan_viptv_static_policy.h`; the production helper intentionally delegates to `wan_ipv4_literal_is_usable_unicast()` in `wan_ipv4_endpoint_policy.h`, where strict `inet_pton()` parsing and usable-unicast classification live.
- Updated the contract to require the shared endpoint-policy include and delegation for both address and gateway. It retains strict endpoint parsing assertions in the shared header and all existing positive/negative runtime cases. No C source or runtime validation policy changed.
- Exact WAN DHCP #48001210502 PASS on the same source SHA. XY-C1 #48001210519 was still IN_PROGRESS after host checks began; Build/TRX/artifact remained pending, so L3 NOT VERIFIED. No physical-router test; L4 NOT VERIFIED.
- No local checkout/compiler was available. This checker correction and refreshed handoff require exact-head Actions.

---

## 2026-12-08 — Restore required handoff checkpoint contract

- Base main: `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`. This is a documentation-only validation correction; no firmware source changed.
- Exact-head AI handoff documentation run #48001210503 failed in `scripts/check_ai_handoff_docs.py` because the compact handoff omitted the mandatory checkpoint heading and exact required sentence, and also lacked required canonical section headings / the cross-session execution mandate. Restored those contract elements while keeping the checkpoint focused on the static IPTV gateway initialization fix.
- The handoff now distinguishes the source baseline from later documentation commits, retains the frozen-backup/PR constraints, and gives the next GPT an exact action: fetch current main and inspect its exact-head push Actions before closing the static-IPTV slice.
- Run #48001210503 is a push run for `e31b33ee9ef87e84e69761731ae2e2bcc12eca34`; this follow-up requires a fresh exact-head AI handoff validation. No local checkout was available. L3 and L4 remain NOT VERIFIED.

---

## 2026-12-08 — Read and validate static IPTV gateway before use

- Base main: `00c3958e6ff5180334e966c314ed8ff356ee76f9`; this commit fixes a real uninitialized-read defect in `trunk/user/rc/src/net_wan.c:launch_viptv_wan()`. The strict static IPTV gateway validator received `viptv_gate_setting` before its checked NVRAM copy, so it read uninitialized stack bytes.
- The callback now obtains the checked gateway snapshot before validating the address/netmask/gateway tuple, and copies all validated values into local startup buffers before any old-VLAN removal or new interface setup. Empty and canonical `0.0.0.0` gateway sentinels remain supported; unusable configured gateways fail closed.
- Updated `scripts/check_wan_vlan_setup.py` and the WAN DHCP workflow's embedded source contract to require gateway read → checked return → strict tuple validation → local copies → VLAN teardown. Existing GNU89 IPv4-policy regression continues to cover canonical, alias, loopback, multicast, class-E and optional-gateway cases; no assertion was weakened.
- Parent exact-head push failures: WAN route #48000007271 (`00c3958...`) stopped at the stale `check_wan_vlan_setup.py:690` expectation for the old `is_valid_ipv4()` call; WAN DHCP #48000006807 on the same SHA passed earlier regression steps and failed in its final embedded source contract for the same obsolete matcher. Both failures were checker-contract mismatches after preceding policy regressions passed; triage also exposed the uninitialized gateway read fixed here.
- XY-C1 #48000007387 on parent `00c3958...` passed firmware-input detection and remained IN_PROGRESS at Build XY-C1; TRX verification and artifact upload were pending. This commit needs its own exact-head Actions. L3 and physical-router L4 are NOT VERIFIED.
- No local checkout/compiler was available; host C tests were not run locally. GitHub Actions are the execution/validation path for this change.

---

## 2026-12-08 — Harden static IPTV IPv4 endpoint validation

- Base main: `07efc606dc95fc15782454c608b39aa69148c2f5`; strict WAN/LAN resolver and gateway work is in `ba62b54d864cfd72a08b55f04803e7503534d3d0`, with stale deconfig-checker repair `07efc606dc95fc15782454c608b39aa69148c2f5`.
- Found a separate static IPTV path that still accepted `inet_aton()` shorthand/octal/hex aliases for its interface address, netmask and gateway, and treated `0.0.0.0` as a present gateway, potentially installing a meaningless default route.
- Added canonical usable-unicast address validation and contiguous netmask validation; optional gateway accepts only empty/NULL, canonical `0.0.0.0` sentinel, or usable unicast. Address publication, gateway snapshot, and the route callback all defend the same policy; a malformed non-empty gateway now fails before interface/NVRAM/route side effects.
- Added GNU89 regression coverage for private/link-local positives; abbreviated/octal/hex, loopback, multicast, invalid netmask negatives; and empty/zero gateway semantics. Extended `check_wan_manual_gateway.py` to guard the production call sites and test cases. Exact-SHA Actions pending; no local compiler available.

---

## 2026-12-08 — Align LAN deconfig source contract with strict gateway policy

- Base main: `ba62b54d864cfd72a08b55f04803e7503534d3d0`; LAN/WAN DNS strict-literal source change is `ba62b54d864cfd72a08b55f04803e7503534d3d0`.
- Exact-head WAN DHCP callback #47999049428 compiled and passed DHCP lease-input and LAN DHCP callback regressions, then failed at `scripts/check_lan_dhcp_deconfig.py:186`: a pre-existing assertion still required `is_valid_ipv4(snapshot.static_gateway)`. The source now correctly uses `dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway)` for restoration/fallback, so the stale source assertion is updated. No production source changed in this follow-up.
- Manual LAN resolver route-failure regression #47999049408 PASS on `ba62b54...`; WAN route status was still running at inspection. Exact-head rerun is pending after this checker update.
- XY-C1 on preceding WAN-only SHA `a0d2b6...` had entered the actual Build XY-C1 step; final TRX/artifact status was not yet available. Current strict-LAN source SHA has a separately queued XY-C1 run.

---

## 2026-12-08 — Extend strict IPv4 validation across LAN resolver paths

- Base main: `a0d2b6f4387911ccd6409a25571ad4178e34f1f4`; prior WAN-only commit `a0d2b6f4387911ccd6409a25571ad4178e34f1f4` has WAN DHCP callback #47998369068 PASS. WAN route #47998369077 failed only because the source checker requested nonexistent `del_man_gateway_routes()`; the actual teardown function is `man_down_internal()`. Corrected that check.
- Generalized the endpoint-based nameserver predicate to `resolver_ipv4_nameserver_is_usable()` and applied it to all five WAN DNS route/resolver call sites and LAN manual/automatic/DHCP/deconfig resolver publication. This rejects inet_aton shorthand/octal/hex aliases, loopback and non-unicast space while retaining private and link-local unicast DNS.
- LAN configured gateway predicates now use the strict gateway validator; conntrack cleanup only accepts canonical usable unicast LAN addresses. Kept legacy parsing only for AP/lease route-delete cleanup to ensure routes created by older firmware can still be removed.
- Extended LAN source contracts to guard the resolver and gateway callers; extended manual LAN resolver contract likewise. Existing GNU89 resolver regression covers strict literals. Exact-SHA tests pending; no local compiler available.
- XY-C1 #47998369221 had passed host checks and entered real Build XY-C1 at last poll; TRX verification and artifact upload were pending. Do not claim L3 until all three succeed.

---

## 2026-12-08 — Reject non-literal and non-unicast WAN DNS inputs

- Base main: `f87cf10e2ecb6688cc1fe933a38381296c7e6d03`; the preceding inline DHCP checker repair SHA `f87cf10e2ecb6688cc1fe933a38381296c7e6d03` had no push runs visible in the first exact-head poll.
- Confirmed a legacy IPv4 validation gap: shared `is_valid_ipv4()` delegates to `inet_aton()` and accepts shorthand/octal/hex spellings (for example `127.1`, `0x7f000001`, and `010.0.0.1`). WAN resolver generation and MAN DNS host-route add/delete used that permissive predicate directly on static/VPN/WAN DNS tokens.
- Added `wan_resolver_ipv4_nameserver_is_usable()` using the existing strict `inet_pton` + usable-unicast endpoint policy. All three resolver upstream sources and both MAN DNS route loops now reject aliases, loopback, multicast, reserved and broadcast space while preserving RFC1918 and link-local unicast DNS servers.
- Extended the resolver GNU89 regression with canonical/private/link-local positives and shorthand/octal/hex/loopback/non-unicast negatives; extended `check_wan_dns_read_status.py` to assert all five production consumers use the strict policy. Local compiler unavailable; exact-SHA Actions pending.
- Firmware L3 and physical-router L4 NOT VERIFIED for this production slice.

---

## 2026-12-08 — Correct IPTV DHCP option-validation ordering contract

- Base main: `488cde6d46db5e05fd03bd8e4fca93f66e9fe088`; preceding checker-only fix: `488cde6d46db5e05fd03bd8e4fca93f66e9fe088`.
- Exact-head WAN DHCP callback #47997575192 failed only at the embedded `Verify WAN callback applies interface before publishing lease state` assertion (Python line 583). The contract expected legacy option 33 (`routes`) to be read before RFC3442 option 121, but `udhcpc_viptv_bound()` correctly validates option 121 first, then option 249, and only then reads/validates option 33. The compiled DHCP policy, LAN deconfig regression, dltime publication and other earlier steps passed.
- Updated the inline contract to require the actual security-relevant order: 121 read/validate → 249 read/validate → option 33 read/effective-list/validate; it also asserts the option-249 presence/fallback selector. No product C source changed. Exact-head rerun is pending at commit creation.
- The same Actions run's other completed workflows: route status #47997575187 PASS, AI handoff #47997575156 PASS, MiniUPnP UDP #47997575144 PASS, MiniUPnP NFQUEUE #47997575127 PASS, MiniUPnP select #47997575187 PASS (same run id noted only once in GitHub run list); workflow-size guard #47997575201 PASS. HTTPD #47997575073 was still in progress at inspection.
- XY-C1 build/TRX/artifact status from the preceding exact source baseline remains host-only/not verified; physical router L4 NOT VERIFIED.

---

## 2026-12-08 — Normalize the remaining WAN DHCP inline route contract

- Base main: `c325e4c8cbf78784e1bc462b8e5fea3abe8306ea`; preceding checker repair: `c325e4c8cbf78784e1bc462b8e5fea3abe8306ea`.
- Exact-head WAN route status #47996995686 PASS and AI handoff documentation #47996995635 PASS. WAN DHCP callback #47996995644 passed its compiled DHCP policy, LAN deconfig, and `check_wan_dhcp_dltime_publication.py` steps, then failed in the inline `Verify WAN callback applies interface before publishing lease state` contract at lines 327–328. The workflow compared a multiline `control_dhcp_routes()` predicate using whitespace-sensitive strings.
- The two assertions now operate on `control_routes_compact`, matching the adjacent whitespace-independent source checks. No production C source was changed. Exact-head WAN DHCP validation for this correction is PENDING at commit creation.
- Corrected the handoff: LAN DHCP classless static-route reconciliation is already implemented (core `118f8a2`, with on-link and option-249 follow-ups), including per-BOUND/RENEW route reconciliation and deconfig ownership cleanup. Do not repeat that completed work. XY-C1 #47996995577 on source baseline `cbb7998...` was host-only; Build/TRX/artifact were skipped, so L3 remains NOT VERIFIED.

---

