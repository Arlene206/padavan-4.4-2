# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Live `main` before this correction: `e9f491a8c29cbeca7ffdfdb8a4971d001b84cdb5`. The PID-file reader now rejects malformed/truncated inputs and checks stream close status, but its first exact-head BusyBox run #48059297995 failed while compiling the new PID policy regression: the generated C source contained doubled backslashes in character/string escape literals and the test omitted `<string.h>`. Existing C regressions before that new compilation step passed.
- The escape literals and test include are corrected in THIS COMMIT; the dedicated PID policy regression must be rerun on this exact SHA before considering the slice validated.
- XY-C1 #48059298164 and Process inventory #48059297966 were queued/in progress on the failed base SHA. Verify exact-head companion results after the corrective commit. No L3/L4 claim.
- No full local BusyBox/MIPS build or physical-router validation has been performed. Develop on `main` only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807` and must not be modified.

## Active task

Finish exact-head verification of the strict `start-stop-daemon` PID-file parser, then audit `-m` publication and cleanup.

- PID-file reads are capped at 64 bytes, check stdio read and close errors, and accept exactly one positive decimal PID with optional surrounding ASCII whitespace. Numeric prefixes with trailing junk, extra tokens, signs, zero, embedded NUL and overflow are rejected.
- The first exact-head BusyBox run failed at compilation of the new C policy test because C escape sequences were written with doubled backslashes and `<string.h>` was missing. The code in THIS COMMIT fixes those test/header literals; rerun the test and Python source contract.
- First next action: inspect this commit's BusyBox and XY-C1/Process Actions. Fix any failure. Then review `write_pidfile()`'s error reporting and cleanup for failed startup after `-m` publication as a separate atomic change.
Audit and harden BusyBox `start-stop-daemon` PID-file handling.

- `do_pidfile()` previously used `fscanf("%u")`, silently accepting numeric prefixes such as `123garbage`, empty/truncated records and ignored `fclose()` errors. Such malformed state could be treated as “no process match” and allow a duplicate daemon start.
- This slice replaces that behavior with a 64-byte bounded read, checked stream errors and close status, and a strict positive decimal PID parser that allows only surrounding ASCII whitespace. Malformed, multi-token, zero, embedded-NUL and overflow values fail closed.
- A GNU89/ASan/UBSan regression covers PID-file boundaries; the static source checker pins bounded reads and failure propagation. Exact-head BusyBox/Process/XY Actions pending at commit creation. No L3/L4 claim.
- First next action: inspect this commit's exact-head BusyBox, Process inventory and XY-C1 Build/TRX/artifact results. Then inspect `-m` pidfile publication and cleanup on post-publication startup failure as a separate atomic slice.
Revalidate the staged process generation before `start-stop-daemon -S` reports an existing daemon.

- The stop branch stages PID/start_time, fails closed on unexpected metadata errors, preflights all candidates and rechecks each generation immediately before signalling.
- The start branch previously treated any non-empty `G.found_procs` list as a live daemon even though a candidate could exit or be replaced after the procfs scan. It now uses `find_current_proc()` to skip vanished/reused candidates, select a still-current match, and abort rather than start another daemon when identity reads fail. Expected EAGAIN/ENOENT/ESRCH outcomes clear errno; hard errors are normalized.
- The GNU89/ASan/UBSan policy regression now asserts errno cleanup and hard-error normalization. The Python source contract pins the start-mode generation recheck and ordering.
- First next action: inspect exact-head BusyBox and XY-C1 runs for THIS COMMIT; fix any failure and verify Build/TRX/artifact before L3 claims. Then audit `do_pidfile()` parsing/close errors and `-m` pidfile publication/exec-failure cleanup as a separate slice.
Complete the BusyBox `start-stop-daemon -K` PID identity fence.

- Root `/proc` enumeration now distinguishes clean EOF from bounded EINTR and hard readdir/closedir errors. The remaining gap was per-PID handling: `/proc/PID/stat`, `exe`, `cmdline` and `/proc/PID` access/parse failures were often mistaken for ordinary non-matches, while the candidate list stored bare PIDs.
- The PID-generation implementation exports the bounded PID-bound `procps_read_pid_start_time()` helper, preserves procfs open/read/close errors, and makes matching tri-state. Candidates store PID/start_time; `do_stop()` preflights the complete candidate set then rechecks each generation immediately before `kill(2)`. This follow-up restores the active preprocessor guard and makes the source checker assert that boundary. Only disappearance or EAGAIN PID replacement is skipped; hard identity errors abort.
- A GNU89/ASan/UBSan policy regression and source-order assertions cover classification, staged identity and signal gates. Dedicated BusyBox and XY-C1 filters cover the new production header/API. Focused local regression passed; exact-head Actions are pending at commit creation. No L3/L4 validation is claimed.
- First next action: inspect the new main SHA's BusyBox, Process inventory/fail-closed, AI docs and XY-C1 runs by exact head SHA; repair any failure before extending this source. If host contracts pass, audit `start-stop-daemon -S` startup, pidfile publication and error cleanup as a separate atomic task. Preserve the stop-side identity gates.


Completed source slices:
- AliyunDrive WebDAV: `c35b308288592d75de2711989f9cd02e706c9e6b`, tests through `55d6e76f88ba18c9888f1b831852658f1130bd19`.
- AdGuardHome: `88f6afd0787c78ce9ff26c061fc8d3833c245fb3`.
- AliDDNS: `133e316735504dbfb540200dabb8828ad18ebb44`, checker/test follow-up through `296e05573b32ec6be8a7b0d93f917ed657c9089a`.
- DNS Forwarder: `46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1` plus parser and fixture follow-ups; exact launch workflow #48013849430 passed on `2dc0442cf207e0f1e3216e77601cc53c8f9bb914`.
- DDNSTO: `2907b3800bcd52cce65ad26877c7524038db47bf`; exact DDNSTO run #48013252889 passed.
- Aria2: `8bab74ad328665c37a6ca66d387c35d13f1220c7`; private candidates, full-scan identity revalidation, final executable fence and PID 123/124 race.
- Transmission: `42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b`; full-scan identity revalidation and deterministic late-PID race.
- Dropbear: `862d1c9711659c8192749af7dcc42f2e0b6e7243`; full-scan identity and installed binary fence with late-PID regression.
- FRP: `4a7e7e8025ecb98e91ce27ef3b12192a0d39af01` full-scan snapshot fix; `e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d` preserves the separate signal-time reuse regression after the added post-scan read.
- iperf3: `645b73f4d2613434f3173069d8b02842b4ce359e`; private candidates, complete after-scan PID/start_time revalidation, canonical binary path fence, and PID 330/331 deterministic race test. Exact iperf3, Process inventory, Process fail-closed and AI docs runs all passed on that SHA.

Current Ralink IAPP slice:
- `trunk/user/ralinkiappd/iappd.sh:process_state()` formerly appended matching PIDs to `iapp_process_ids` during the initial procfs walk; it did not revisit earlier process generations after inspecting later executable symlinks.
- This slice buffers `PID:start_time` privately, revalidates every original candidate with `iappd_process_identity` after full enumeration, drops only vanished directories, returns UNKNOWN with no public PID list for an extant changed/unreadable identity, and only publishes the complete verified set.
- The lifecycle regression mutates PID 123's start_time while PID 234's executable is inspected. It requires the injection marker, replacement record, UNKNOWN status and empty `iapp_process_ids`. Existing `.github/workflows/iappd-lifecycle.yml` already covers source/test shell syntax and lifecycle execution for push and pull_request.

The process scanner audit has since advanced through Redsocks and into Adbyby. The most recent inventory artifact is #16149260801 for exact SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`; subsequent scanner conclusions must use the artifact generated for the corresponding exact source SHA.

## Current BusyBox pkill generation-fence checker correction

- Base main: `e021038b9b8281c49051195c0b8b4f0dbd1fb962`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48045162683 compiled and passed the stat-parser, interrupted-read, nullable PID-list and fuser policy C regressions. It failed only in step 11, `scripts/check_busybox_pidlist_scan.py`: line 151 searched for the obsolete literal `if (errno != 0`, while generation-aware pkill now uses `if (identity_error || (errno != 0 ...)`. This is a stale checker, not a C regression.
- The checker now locates and asserts the full current guard and preserved errno fallback. Parent exact-head Process inventory #48045162712 and HTTPD security #48045162705 passed; USB storage #48045162732 and NVRAM #48045162806 were in progress at the last poll.
- No local checkout/compiler is available. Exact-head Actions for this correction are pending; no L3/L4 validation is claimed.
- Next: verify exact-head BusyBox and umbrella runs, then implement fail-closed per-PID I/O handling in BusyBox `procps_scan()` (only ENOENT/ESRCH are skippable disappearance races; zero-length cmdline remains valid).

## Current BusyBox pkill -n checker follow-up

- Base main: `6060ec1e8f808ac27b3ed920bc657cf18d393b80`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48045629882 passed all four standalone GNU89/ASan/UBSan C regressions and then failed the source checker: an older assertion still expected `if (!pkill || last_generation_valid)`. A later production commit had strengthened `pkill -n` by re-reading the selected PID generation immediately before signal, so the old checker assertion was stale.
- Updated the contract to require the `-n` candidate to store its start_time, then verify the immediate pre-signal generation re-read, positive-status signal gate, and fail-closed identity error return. The previously fixed stale pgrep error-guard assertion remains.
- On `6060ec1e8f808ac27b3ed920bc657cf18d393b80`: AI docs #48045629596, 802.1x #48045629406, MiniUPnP UDP #48045629584, NFQUEUE #48045629694 and select bounds #48045629575 passed; HTTPD #48045629355 remained in progress. BusyBox #48045629882 failed only in the source-checker step after four host tests passed.
- No local checkout/compiler; exact-head Actions for this correction pending. No L3/L4 validation.
- Next: verify exact-head checker, then repair BusyBox `procps_scan()` per-PID error propagation.

## Current BusyBox procps per-PID inventory error slice

- Base main: `5f8596ebf26540dd7b6108ce24a64d2c889c82ba`; resulting main checkpoint: THIS COMMIT.
- Exact-source review found BusyBox `libbb/procps.c:procps_scan()` silently skipped every UID/GID `stat()` failure, failed/empty/malformed `/proc/PID/stat` records, FAST_TOP tail failures and slow-parser failures. Its cmdline branch conflated negative read errors with a valid empty file. The shared scanner in `trunk/user/shared/src/pids.c` already fails closed for all but ENOENT/ESRCH disappearance races.
- Updated BusyBox to skip only ENOENT/ESRCH, abort and free both procfs iterators on other errors, return EPROTO for empty or malformed stat data, and distinguish negative cmdline errors from zero-length kernel-thread cmdlines. Reset `argv_len` before every cmdline read to prevent stale length after an empty or vanished process. `read_to_buf()` preserves the primary read errno across `close()` and propagates close failures.
- Added host unit coverage for the disappearance classifier (ENOENT/ESRCH versus EACCES/EPERM/EIO/EINTR/ENOMEM/zero), and strengthened the stat source contract to verify UID/GID, stat, FAST_TOP, slow parser, cmdline, teardown and errno preservation. Dedicated BusyBox workflow already watches each modified source/test/checker path on push and pull_request; process-lifecycle workflow watches these BusyBox files too.
- No local checkout/compiler is available. Exact-head Actions for this source commit are pending at commit creation. No MIPS firmware build (L3) or physical-router validation (L4) is claimed.
- Next: inspect exact-head BusyBox and process-lifecycle runs. Then review the remaining optional per-PID `status`, `exe` and `smaps` reads for the same error-classification gap, and handle them in a separate bounded slice.

## Current BusyBox procps checker integration correction

- Base main: `ca2eb8273ce0a0a82991e5d0ea3be0b41bffcb66`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48046344221 passed all four GNU89/ASan/UBSan host C regressions and the PID-list source checker, then failed `check_busybox_procps_stat.py` with ValueError on line 74. The newly added Python checker used `"\\\\nvoid FAST_FUNC read_cmdline"` and `"\\\\n#if ENABLE_FEATURE_TOPMEM"`, which search for literal backslash-n rather than line breaks. Replaced these boundaries with `chr(10)`; production C and policy tests were not implicated.
- Exact-head process-lifecycle inventory #48046343983 passed. MiniUPnP select/NFQUEUE/UDP, AI handoff docs and 802.1x runs #48046343788/#48046343816/#48046343859/#48046343892/#48046344060 passed. BusyBox #48046344221 is failed only at source-contract integration; process-lifecycle umbrella #48046343769, HTTPD #48046343855, USB #48046343684, NVRAM #48046343838 and XY-C1 firmware #48046343790 were in progress at last poll.
- No local checkout/compiler or firmware artifact validation is claimed. Exact-head Actions for this checker correction pending. No L3/L4 validation.
- Next: verify the newline-corrected scanner checker, then audit optional `PSSCAN_RUIDGID` status, exe and smaps reads.

## Current BusyBox optional procps metadata failure slice

- Base main: `48a04472c666028c1226a020b00462bdbb605ff2`; resulting checkpoint: THIS COMMIT.
- Follow-up source audit found three optional fields that could still look complete after per-PID failures: `PSSCAN_RUIDGID` silently returned zero IDs on status open/read/parse failures; `PSSCAN_EXE` ignored failed `readlink` results; and `PSSCAN_SMAPS` ignored its reader return code, while `procps_read_smaps()` ignored stream read and close errors.
- Added explicit UID/GID field-presence and numeric-parse checks, ferror/fclose propagation for status and smaps, and fail-closed handling for unexpected executable readlink errors. For smaps or exe ENOENT, the scanner verifies the proc task directory still exists: an existing task may legitimately have no address space or executable image; a vanished task is skipped; other errors abort the snapshot. ESRCH remains a disappearance race.
- Static source-contract coverage now checks those paths alongside the UIDGID/stat/cmdline scanner fixes. Existing BusyBox and process-lifecycle workflow path filters cover the changed production source and checker; BusyBox host C policy tests remain the regression suite for the error classifier.
- No local checkout/compiler is available. Exact-head Actions for this source commit are pending at commit creation. No L3 MIPS build or L4 router validation is claimed.
- Next: inspect exact-head BusyBox/umbrella checks and repair any regression. If clean, continue auditing SELinux context lookup, task-directory open failures and other direct consumers of `procps_scan()`.

## Current BusyBox optional metadata and thread-directory follow-up

- Base main: `8708ac7e4860cbb00b8a5487af1246ba3bc00fdd`; resulting checkpoint: THIS COMMIT.
- The immediately preceding optional-reader slice passed dedicated BusyBox host-regression #48047479965, process-lifecycle inventory #48047479971, AI handoff docs #48047480135, HTTPD #48047480383, USB #48047480025, NVRAM #48047479950, MiniUPnP select/NFQUEUE/UDP #48047480072/#48047479952/#48047480009, and 802.1x #48047480012. Process lifecycle umbrella #48047480040 and XY-C1 firmware cross-build #48047479984 were still running at the last poll; do not infer their result from the inventory PASS.
- The new source follow-up addresses an additional incomplete-snapshot path: `PSSCAN_TASKS` previously ignored all `opendir("/proc/PID/task")` failures. It now skips only ENOENT/ESRCH disappearance and aborts on permission/I/O errors. Also free and reset the previous PID's SELinux context before each new lookup to prevent per-process context allocations leaking as the iterator is reused; retain the existing NULL-on-unavailable-label behavior for compatibility.
- Static source checker now covers task-directory failure gating and SELinux context pointer reuse. No local checkout/compiler, MIPS firmware build or target-router verification is claimed. Exact-head Actions for this checkpoint are pending.
- Next: inspect exact-head Actions; then audit all direct `procps_scan()` callers for NULL/error/EOF semantics and confirm the SELinux behavior against the target libselinux version before changing its error policy.

## Current BusyBox process iterator and thread-directory checkpoint

- Base main: `8d9eb358213feda7731c87107f2fd30fbef064ae`; resulting checkpoint: THIS COMMIT.
- On parent `8708ac7e4860cbb00b8a5487af1246ba3bc00fdd`, dedicated BusyBox host regression #48047479965 PASS and process-lifecycle inventory #48047479971 PASS; umbrella process lifecycle #48047480040 later PASS. HTTPD #48047480383, USB #48047480025, NVRAM #48047479950, MiniUPnP select/NFQUEUE/UDP #48047480072/#48047479952/#48047480009, AI handoff docs #48047480135 and 802.1x #48047480012 PASS. XY-C1 firmware run #48047479984 was still in progress at the last direct poll; no final MIPS build/firmware conclusion was available then.
- The task-directory fix now skips only ENOENT/ESRCH and aborts on EACCES/EIO/etc.; the SELinux context pointer is freed/reset before each per-PID getpidcon call while retaining the old NULL-on-unavailable-label behavior. This avoids both silent partial thread inventories and context leaks.
- A caller audit found most procps_scan consumers already distinguish NULL+errno from successful EOF (ps, top, pgrep/pkill, pstree, find_pid_by_name/pidof, mdev, sestatus). BusyBox `lsof` was the exception: it silently ignored `/proc/PID/fd` open/read failures and readlink errors, potentially returning partial listings with success.
- This slice makes lsof report fd-directory, readdir, readlink and closedir failures; only ENOENT/ESRCH process or descriptor disappearance is treated as a normal race. Added static contract coverage to the BusyBox checker.
- No local checkout/compiler; exact-head Actions pending. No physical-router verification claimed.
- Next: verify exact-head BusyBox/workflow results, inspect any caller issue revealed by Actions, and continue auditing other procfs consumers outside direct `procps_scan()` callers.

## Current lsof source-checker follow-up

- Base main: `bbdbf3b4103b93b837149e60113251df223471b0`; resulting checkpoint: THIS COMMIT.
- The lsof production change correctly distinguishes ENOENT/ESRCH process/fd races from permission/I/O failures. Review of the new Python source contract caught an incorrect newline escape: the checker searched for a backslash-n sequence rather than asserting the order of `errno = 0` and `readdir(d_fd)`. No workflow result is needed to identify this deterministic checker bug; the checker now uses positional ordering checks.
- Exact-head BusyBox workflow #48048325835 was still in progress at last poll, after its four host C tests and source contracts had started. Other workflow runs for `bbdbf3b` were also in progress; inspect them by exact head SHA after this correction.
- No local checkout/compiler or target firmware/router validation claimed.
- Next: verify exact-head BusyBox run and process inventory checks, then review additional procfs readers outside lsof.

## Current lsof checker helper-scope correction

- Base main: `4f51a2346999ab186f16d70c8f3cf1719a41bb47`; resulting checkpoint: THIS COMMIT.
- Exact-head BusyBox run #48048325835 for parent `bbdbf3b4103b93b837149e60113251df223471b0` passed all four GNU89/ASan/UBSan C tests and `check_busybox_pidlist_scan.py`. It then failed only the new lsof checker assertion because `lsof_body` begins at the `lsof_main` prototype, while `lsof_proc_error_is_gone()` is intentionally defined immediately before that prototype. The checker searched the helper's errno body in the wrong substring.
- Adjusted the contract to verify the helper's ENOENT/ESRCH return in the whole `lsof_source`, while retaining checks within the lsof_main body for open/readdir/readlink/closedir and cleanup ordering. No production source change.
- Parent process-lifecycle inventory #48048326090 PASS; HTTPD #48048325728 and AI docs #48048325993 PASS; MiniUPnP and 802.1x runs #48048325986/#48048325897/#48048325836/#48048325752 PASS. USB #48048325675 and NVRAM #48048325743 were in progress at last poll.
- Exact-head Actions for this checker-only correction pending. No local compiler, MIPS firmware or router validation claimed.
- Next: verify corrected exact-head BusyBox and umbrella runs; fix any remaining checker/production issue.

## Current lsof kernel-thread display correction

- Base main: `bba774131ef7657f67873359a652a59f37f718ba`; resulting checkpoint: THIS COMMIT.
- The parent BusyBox run #48048325835 failed only because the lsof source checker looked for the ENOENT/ESRCH helper definition within the body substring after the prototype. That scope assertion has been corrected in this commit.
- A separate review of the lsof output call found that `PSSCAN_EXE` legitimately yields `proc->exe == NULL` for kernel threads. Passing that NULL through `printf("%s")` is undefined and may crash on the target libc. lsof now also requests `PSSCAN_COMM` and prints `proc->comm` as the safe command-name fallback when no executable image exists.
- Extended the checker to require both the stat-derived comm field and the non-NULL display fallback. Exact-head actions for the preceding checker correction were not yet visible at this update; latest source commit actions must verify both assertions.
- No local compile, MIPS image or router validation claimed.
- Next: confirm BusyBox source/host checks and audit further procfs consumers for nullable executable/context values.

## Current pmap smaps error-path cleanup

- Base main: `f1122f97833885d71294a1c31bb7dec61ea637f7`; resulting checkpoint: THIS COMMIT.
- Source review found `procps_read_smaps()` is consumed by both the procps scanner and the standalone `pmap` applet. Its callback path allocates `currec.smap_name`; the newly added ferror/fclose error returns bypassed the normal cleanup at function end, leaking the current mapping name whenever a mid-stream read or close failed.
- Error branches now free the current callback-owned name before closing/returning, preserving the first read/close errno. The source checker verifies cleanup occurs before each error return.
- Exact-head runs for parent `f1122f97833885d71294a1c31bb7dec61ea637f7` were in progress at last poll, including BusyBox #48048788532 and process inventory #48048788525. Check those results and this follow-up's Actions.
- No local compile, MIPS image or physical-router validation claimed.
- Next: verify exact-head source/host checks and continue audit of smaps consumers and procfs read helpers.

## Current procfs iterator close-error handling

- Base main: `46940e34803be4dc3c7a0a4e36d1bcd8fb8442ae`; resulting checkpoint: THIS COMMIT.
- The scanner already preserved readdir errors, but ignored `closedir()` results at normal EOF on both `/proc/PID/task` and the root `/proc` directory. A close failure could therefore be reported as a successful complete enumeration.
- Both EOF paths now check close return codes. Task-directory ENOENT/ESRCH at teardown remains a vanished-process race; other failures abort. Root procfs close errors become the primary error only when readdir itself reached clean EOF; if readdir already failed, its earlier error is retained. Directory pointers are nulled before common cleanup to avoid double-close.
- Exact-head BusyBox and process-lifecycle Actions for prior lsof/smaps cleanup slices were in progress at last poll; inspect their final outcomes as well as this commit.
- No local compile, MIPS firmware build or physical-router validation claimed.
- Next: verify exact-head checks, then audit the remaining procps iterator cleanup and error precedence.

## Current procfs iterator teardown guard

- Base main: `091f08f2477d5aa061da57b450da0b0b8084955d`; resulting checkpoint: THIS COMMIT.
- Reviewing the just-added EOF close checks exposed an interaction with common cleanup: `free_procps_scan()` unconditionally called `closedir(sp->dir)`. The root-EOF path correctly nulls the already-closed pointer before calling common cleanup to prevent double-close, but required the common helper to tolerate NULL.
- Added a guarded root-directory close in `free_procps_scan()`. This allows the EOF path to free the remaining iterator allocations without calling `closedir(NULL)`; task_dir was already guarded.
- Parent Actions: process-lifecycle inventory #48049270528 and XY-C1 cross-build #48049270444 were queued; BusyBox dedicated workflow did not appear in the initial list and needs verification. Parent exact Actions also showed the earlier lsof/smaps work passing their dedicated BusyBox checks on SHA `f1122f9`/#48048788532 and `bba7741`/#48048590548.
- No local compile, target MIPS build or router verification claimed.
- Next: inspect exact-head workflows and ensure close-error paths compile under all thread/feature configurations.

## Current BusyBox mdev notification generation-fence slice

- Base main: `62c5812a06de2d8bb0f69b615f86f6ee995719da`; resulting main checkpoint: THIS COMMIT.
- Exact-head SHA `62c5812a...`: BusyBox host regression #48049411810 PASS; process-lifecycle inventory #48049411920 PASS; full process inventory/lifecycle umbrella #48049411703 PASS; USB #48049411764 PASS; NVRAM #48049411892 PASS; AI docs #48049411832 PASS; HTTPD #48049411967 PASS; MiniUPnP UDP/NFQUEUE/select #48049411874/#48049411895/#48049411831 PASS; 802.1x #48049411761 PASS. XY-C1 firmware validation #48049411840 remained IN_PROGRESS at the last poll; no final firmware/build result is claimed.
- Direct consumer audit found `mdev::signal_mdevs()` sent SIGCHLD while still enumerating `/proc`. A later scanner error caused failure to be returned after earlier peer processes had already been signalled. The code also ignored kill errors and did not fence PID reuse.
- This slice moves bounded, PID-bound `/proc/PID/stat` start_time reads into shared libbb procps code so pgrep/pkill and mdev use one implementation. mdev stages (PID,start_time) candidates, refuses to signal on an incomplete procfs snapshot, revalidates each captured generation immediately before SIGCHLD, skips only vanished/replaced tasks (ENOENT/ESRCH/EAGAIN), and reports unexpected identity/kill failures.
- Updated the PID-list source contract. Existing BusyBox workflow path filters cover `procps.c`, `libbb.h`, `pgrep.c`, `mdev.c` and the checker on push and pull_request.
- No local checkout/compiler. No L3 MIPS build or L4 router validation claimed. Exact-head Actions for this mdev slice pending.
- Next: inspect exact-head BusyBox and process-lifecycle Actions; if green, audit other applet process-side effects performed before a process scan is known to be complete.

## Current shared PID-generation symbol correction

- Base main: `676fd17986fff357a7e90314a678fe15903ecf7d`; resulting checkpoint: THIS COMMIT.
- Source review of the shared-helper extraction caught one stale internal symbol: the moved `procps_pid_generation_is_current()` body still called `pgrep_read_pid_start_time()`, even though the reader definition had been renamed to `procps_read_pid_start_time()`. This would fail to link. Corrected the call and strengthened `check_busybox_pidlist_scan.py` to assert it explicitly.
- The candidate main SHA `676fd179...` had process lifecycle inventory #48050788301, umbrella #48050788248, NVRAM #48050788358, XY-C1 #48050788398 and MiniUPnP UDP #48050788374 queued at the first poll. No test/build result is claimed for that SHA; the corrected symbol is committed before relying on Actions.
- No local checkout/compiler; exact-head Actions for this correction pending. No L3/L4 validation.
- Next: inspect exact-head process lifecycle/BusyBox Actions for the symbol correction and complete mdev generation fence.

## Current mdev expected-race errno cleanup

- Base main: `2eaec538ac213e511f28704e400766a52465966c`; resulting checkpoint: THIS COMMIT.
- The previous mdev snapshot change correctly skipped stale PID generations (EAGAIN) and vanished fd/process races (ESRCH), but could leave one of those expected-race values in `errno` while returning success. Clear errno after each ignored EAGAIN/ESRCH race and explicitly restore errno=0 before a successful function return. Unexpected identity/kill errors retain the first error.
- Exact-head Actions on `2eaec538...` were polled after the shared-helper symbol correction; keep the full result as pending until the run snapshots are directly confirmed. No local C compilation or target firmware/router validation.
- Next: inspect exact-head mdev run and continue process-control audit.

## Completed Redsocks slice

- `trunk/user/redsocks/redsocks.sh` previously published each validated PID/start_time immediately, so later pidof/procfs candidate inspection could recycle an earlier PID after its first check. Both pidof-success and procfs-fallback paths now stage candidate pairs and share a complete second identity pass before publishing.
- Any extant changed/unreadable generation returns UNKNOWN with empty public PID arrays; only vanished/zombie candidates can be dropped. The regression deliberately changes PID 12345 while PID 23456's executable is inspected in both inventory paths and requires UNKNOWN with no partial arrays.
- Existing `.github/workflows/redsocks-lifecycle.yml` includes the source, lifecycle test and checker for push/pull_request.
- Exact Redsocks lifecycle #48018944016, Process lifecycle inventory #48018943898 (artifact #16149260801, revision `ebdb160c4b677f655eb9025264d8cc3d06657356`) and AI handoff #48018943890 passed on that exact SHA. HTTPD Authentication/Security #48018943916 also passed; XY-C1 #48018943906 remained in progress at last poll.

## Completed Adbyby slice

- Inventory artifact #16149260801 records source SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`. The scanner now stages `PID:start_time` records and publishes only after complete second-pass identity validation; extant changed/unreadable candidates remain UNKNOWN with empty public arrays.
- Stop regression on source SHA `091fe1584cc32d663a3c1a32326df1a45a809614` proved PID 123 reuse while PID 456 was inspected blocks TERM/killall and DNS/firewall/cron cleanup. Checker and roadmap follow-up corrected the static contract and size cap.
- Exact follow-up SHA `533787c5f1521266f22206b22ceac041cb53c8a6`: Adbyby config #48020500720 and AI handoff #48020500801 PASS; 802.1x #48020500836, HTTPD security #48020500757 and MiniUPnP #48020500742/#48020500735/#48020500663 also PASS.
- Process lifecycle umbrella #48019893732 and inventory #48019893784 passed on Adbyby source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`. XY-C1 #48019893845 remained in progress at the last poll; check separately and do not infer L3.

## Completed ZeroTier slice

- Inventory artifact #16147989998 is tied to source revision `091fe1584cc32d663a3c1a32326df1a45a809614`. It identifies `trunk/user/zerotier/zerotier.sh:zerotier_process_pids()` as still emitting each PID immediately after its individual identity check.
- This slice buffers each matched PID and `zt_match_start_final`, then performs a second complete identity pass before emitting any PID. Only a vanished original candidate can be dropped; a still-present changed/unreadable generation returns UNKNOWN without a partial PID list.
- A deterministic test mutates earlier PID 4321's `stat` generation and executable while later PID 4322 is inspected; `kill_z` refuses to signal either PID or wait/escalate from a mixed snapshot. Exact ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI docs #48021706294 passed on SHA `21916f5466a52762face4f694aa4d7c133fb5c84`. XY-C1 #48021706306 remains in progress; other concurrent current-head regressions #48021712014/#48021711544/#48021706304/#48021706446/#48021706262/#48021706282 passed.




## Completed SmartDNS slice

- Exact-source inventory artifact #16149948900 was generated by Process lifecycle inventory run #48021711767 for SHA `21916f5466a52762face4f694aa4d7c133fb5c84`.
- It identifies `trunk/user/smartdns/smartdns_process_lifecycle.sh:smartdns_process_scan_procfs()` as publishing each validated PID/start_time during the first procfs walk, without revisiting earlier generations after later executable/argv inspection.
- The fix stages private `PID:start_time` candidates and performs a full second identity pass before publishing `smartdns_process_ids` / `smartdns_process_pids`. An extant changed/unreadable candidate returns UNKNOWN with both public arrays empty; only vanished candidates can be dropped, and a scan whose entire original candidate set vanished remains UNKNOWN.
- The first SmartDNS commit `251ccec2827d091544cf41503ab790070826673a` contained an over-escaped Python checker delimiter; a follow-up corrects the checker to use actual newline escapes. Product source/test content is unchanged by that checker-only correction.
- A deterministic regression injects replacement of earlier PID 2355's start_time and executable while later PID 2356 is inspected. The required outcome is UNKNOWN with no partial public snapshot. The existing process lifecycle workflow includes SmartDNS source/test/checker paths for push and pull_request.
- Source/test commit `251ccec2827d091544cf41503ab790070826673a`; checker newline-escape correction `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`. On the latter SHA, AI handoff docs #48022869394 passed; SmartDNS lifecycle regression completed successfully within process-lifecycle job #48022869398, which remained in progress on its unrelated later checks.



## Completed Shadowsocks slice

- `trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh:ss_process_identity_snapshot()` already bracketed each candidate's executable/argv reads with a stable start_time, but it did not revalidate earlier accepted PIDs after later candidates were inspected.
- The current slice keeps the original `PID START_TIME` candidates private and performs a second full identity pass before publishing the snapshot. An extant changed/unreadable candidate produces UNKNOWN; only vanished candidate directories can be dropped, and all-candidate disappearance remains UNKNOWN.
- The deterministic regression changes earlier PID 5208's start_time while the later PID 5209 executable is inspected. It requires status UNKNOWN and verifies that the process snapshot did not publish the stale generation. The existing `.github/workflows/shadowsocks-lifecycle.yml` covers source/test/checker on push and pull_request.

- Exact Shadowsocks lifecycle workflow #48023476713 passed on source SHA `fbadae640409371c7426858f7f7c27341f87ccc9`. The exact-source process inventory #48023476545 also passed for this SHA and produced artifact #16151352044.

## Completed shared package-client pattern slice

- `trunk/user/shared/scripts/process_lifecycle.sh:pl_process_pattern_procfs_state()` is the procfs fallback used when `pgrep -f` returns status 1. It inspected one stat record and one cmdline record per PID, without proving that the PID generation or argv stayed stable during the read.
- The new slice stages task state/start_time, reads cmdline twice, then revalidates the same stat generation before allowing a RUNNING/ABSENT decision. PID reuse or same-PID exec changes return UNKNOWN rather than a false ABSENT.
- The first implementation commit `a4125786275f991c4cc4671e5a3089e5b1552fce` over-escaped the AWK/tr/printf backslashes; this follow-up corrects those literal escapes without changing the scan design. Treat the first commit as superseded and inspect the corrected-head CI.
- Regression fixtures 460/461 inject PID reuse with identical argv and a same-generation execve argv change. On corrected SHA `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`, Process lifecycle umbrella #48025053153, inventory #48025052760 (artifact #16151432423) and AI docs #48025052792 passed. The inventory confirms exact source SHA `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`.

## Completed MiniUPnP PID-file slice

- `trunk/user/miniupnpd/miniupnpd-2.x/daemonize.c:checkforrunning()` used `kill(pid, 0)` as sufficient proof that a PID-file owner was another MiniUPnP instance. A stale PID file whose numeric PID has been reused by an unrelated live process could block startup.
- The current slice verifies the live `/proc/<pid>/exe` device/inode against `/proc/self/exe`. A different or vanished executable makes the PID file stale; unreadable identity remains UNKNOWN/fail-closed; only the same executable is considered already running.
- Regression tests cover same/different executable, vanished PID, actual procfs self identity and unreadable self path. The existing `.github/workflows/miniupnpd-config-stability.yml` compiles/runs the pidfile policy test and now also runs a static integration checker on push and pull_request. The NFT Makefile dependency is updated too.

- MiniUPnP follow-up SHA `24ae4dcc0d96167dfdfefd34eb249b4e36c99923` passed exact-head PID policy test/integration run #48027740961, 802.1x #48027741059, MiniUPnP UDP #48027740970, select bounds #48027741108, NFQUEUE #48027740960, inventory #48027741066, AI docs #48027740997, XY-C1 #48027740953 and NVRAM audit #48027741073. The original #48027386884 failure was only the renamed test-output marker; it was restored in the follow-up.
## Completed XL2TPD PID-file slice

- Exact-source inventory artifact #16151993650 for SHA `74a0bf0033d39b0679681ac866d11d75d2c3b01d` identified `trunk/user/xl2tpd/src/xl2tpd.c:consider_pidfile()` as trusting `kill(pid, 0)` alone.
- Production changes through `2f6e28d8aed5f8d846be3b436d2ae532858fcc60` strictly parse PID values, compare `/proc/<pid>/exe` device/inode, use `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, require a regular file, retry bounded reads on EINTR, and fail closed for non-ENOENT open errors, malformed and oversized files.
- `330a272a14672f24fd94edc3f05a9e11568a153b` removed `-D_GNU_SOURCE` from the wrong compile step; exact run #48030869112 still failed at the XL2TPD test. Commit `cda9a3b805aeb904e67e79dbd5af44bcf82081c0` removed the duplicate definition from the actual XL2TPD compile invocation. On exact SHA `cda9a3b805aeb904e67e79dbd5af44bcf82081c0`, Process lifecycle #48031709923 passed all 143 steps, including XL2TPD ASan/UBSan compile/run (step 140) and static integration checker (step 141).

## Completed Firefly PID-file identity/read/startup slice

- `a400de52457e2fb4a536195f9433def6518e071a` replaced the unchecked `fopen`/`fscanf`/unconditional SIGTERM path with descriptor validation, strict PID parsing and `/proc/self/exe` device/inode matching before the requested signal.
- `34b7f530e8554ec6735bbc4f067ec53b6180d48f` added an eight-consecutive-EINTR bounded PID-file reader and aligned the new source/test/checker paths in both push and PR path filters; `d29ad562e6689ddb8083f9da17812e09bfcb5124` removed an obsolete local read variable.
- `8eaf348849940a146ff2076ca0e95fe96d1b263e` made startup PID-file setup fail closed: open without `O_TRUNC`, validate the descriptor before truncation, and check setup/fork/write/close errors. Dedicated Firefly run #48033617983 and Process inventory #48033617935 passed. `fc27ca6167fc618919c7c157fc77637498b6e0d8` added static contracts for descriptor/truncation/fork order; Firefly workflow #48033809439 passed.
- Review found the startup `write()` loop retries EINTR forever, and the CLI `kill_server` branch still exits 0 even when `os_signal_server(S_STOP)` fails. This follow-up bounds the writer, adds deterministic injected-write tests, propagates stop status, and adds `main.c` to both Firefly path filters.

## Firefly bounded-write/CLI slice (superseded by later main commits)

- `os_init()` validates its pidfile descriptor before truncating and checks setup, fork, write and close paths, but the current `write()` loop retries EINTR without a bound. A prolonged stream of caught signals can keep daemon startup stuck.
- `main.c` ignores the Boolean result of `os_signal_server(S_STOP)` and unconditionally exits 0, masking stale/malformed pidfiles and signal failures from service-control callers.
- This follow-up extracts an eight-consecutive-EINTR bounded writer with progress-reset semantics, tests both successful partial progress and interruption exhaustion, and maps the stop CLI result to `EXIT_SUCCESS`/`EXIT_FAILURE`. `main.c` is added to both push and pull-request filters; exact-head Actions are pending.

## Verification boundary

- Ralink IAPP lifecycle #48017784661, Process inventory #48017784347 (artifact #16147384085), process fail-closed umbrella #48017784704 and AI docs #48017784565 passed on exact SHA `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`.
- Redsocks lifecycle #48018944016, Process inventory #48018943898 (artifact #16149260801), AI handoff #48018943890 and HTTPD Authentication/Security #48018943916 passed on exact SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`.
- Adbyby lifecycle/fail-closed umbrella #48019893732 and Process inventory #48019893784 (artifact #16147989998) passed on exact source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`; checker/roadmap follow-up Adbyby config #48020500720 and AI docs #48020500801 passed on exact SHA `533787c5f1521266f22206b22ceac041cb53c8a6`.
- HTTPD security #48020500757, 802.1x #48020500836, MiniUPnP select #48020500742, NFQUEUE #48020500735 and UDP framing #48020500663 also passed on exact SHA `533787c5f1521266f22206b22ceac041cb53c8a6`.
- XY-C1 #48019893845 remained in progress on Adbyby SHA `091fe1584cc32d663a3c1a32326df1a45a809614` at last poll; inspect its final state separately.
- ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI docs #48021706294 passed on exact SHA `21916f5466a52762face4f694aa4d7c133fb5c84`. XY-C1 Firmware Validation #48021706306 remained in progress at last poll; its current job had only reached dependency installation, so no L3 result is claimed.
- SmartDNS helper/test regression passed its dedicated step in process-lifecycle job #48022869398 on exact SHA `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`; AI handoff docs #48022869394 passed. The broad process-lifecycle job #48022869398 remained in progress through later independent checks at last poll.
- Shadowsocks lifecycle #48023476713, Process inventory #48023476545 (artifact #16151352044) and AI handoff docs #48023476754 passed on exact SHA `fbadae640409371c7426858f7f7c27341f87ccc9`. Process lifecycle fail-closed umbrella #48023476637 remained in progress through the `SCUT, vlmcsd, iperf3, mentohust, ttyd, OpenSSH and Dropbear lifecycle status propagation` step at last poll.
- XY-C1 Firmware Validation #48023476664 remained in progress during the cross-build/ccache setup at last poll; no TRX or firmware L3 pass is claimed.
- Shared package-client PID-reuse/execve pattern fallback: corrected SHA `0ce32c3e7cca692470a3085b5b8244d2ef1355ee`; Process inventory #48025052760 (artifact #16151432423), Process lifecycle umbrella #48025053153 and AI docs #48025052792 passed. XY-C1 #48025052587 remained in progress at last poll.
- MiniUPnP follow-up SHA `24ae4dcc0d96167dfdfefd34eb249b4e36c99923`: PID policy and integrated source-contract workflow #48027740961 PASS; inventory #48027741066 and AI docs #48027740997 PASS; companion 802.1x #48027741059, UDP framing #48027740970, select bounds #48027741108, NFQUEUE #48027740960, NVRAM audit #48027741073 and XY-C1 #48027740953 all PASS. The initial #48027386884 failure was the obsolete output marker, fixed by the follow-up.
- SCUTClient watchdog comm-before/after execve fence and synthetic PID-preserving replacement regression passed the dedicated workflow #48031202133 on exact SHA `0b85f82e2fae92789736587440b90619fc9c9ca8`; Process inventory #48031202256 (artifact #16154890513), AI handoff #48031201921, workflow-size guard #48031202021 and companion 802.1x #48031202247, MiniUPnP select #48031201926, NFQUEUE #48031201949, UDP framing #48031202100 and HTTPD security #48031202071 also passed.

- XL2TPD initial head `5486a0f9a2e235f2d8e5c51c033fc6b2ff9bfc25` failed Process inventory #48028817118 because its root tree accidentally pointed at `trunk/user`; corrective root-tree commit `b48a6a2ba828763bc6f24cb9aaa27d728dce92b7` restores the complete repository tree. The restored head's process inventory, umbrella and XL2TPD test/checker need fresh exact-SHA runs.

- XL2TPD follow-up `2f6e28d8aed5f8d846be3b436d2ae532858fcc60`: exact-source Process inventory #48030507787 passed, HTTPD Authentication/Security #48030507847 passed; process lifecycle umbrella #48030507897 and NVRAM transaction boundary #48030507893 were still in progress at last poll. The prior restored-head umbrella #48029773210 exposed the duplicate `_GNU_SOURCE` compile flag; this commit removes it. Fresh exact-head checks pending.

## Exact first action for the next GPT

1. Inspect the corrected BusyBox procps regression, Process inventory, process fail-closed umbrella, AI docs and XY-C1 Actions for THIS COMMIT. Confirm the start-stop-daemon source contract now passes after the `SSDD_POLICY` checker-variable correction. XY-C1 remains L3 only if Build, TRX verification and artifact upload all pass on this exact SHA. Then audit `start_stop_daemon` PID matching for PID-reuse and per-PID metadata error handling.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
