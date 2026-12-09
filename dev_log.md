## 2026-12-08 — Keep DHCPv6 IA updates retryable when control socket creation fails

- Parent main: `6594f698356ca91d508f5e5f0598f10e04cfc90e`. `ifaddrconf()` used `xsocket()`, whose fatal error path exited the DHCPv6 client before IA address/prefix publication or delegated-prefix cleanup could enter their existing retry handling.
- Replace the fatal helper with checked `socket()`; normalize an errno-less failure to EIO, log and restore the primary errno, then return -1. A socket-level ENODEV/ENXIO does not identify the named interface, so it must not be passed through the interface-disappearance completion policy. Also clear errno before SIOGIFINDEX and preserve that ioctl error across close and logging.
- Add GNU89 IA policy cases for EMFILE, ENODEV, ENXIO and errno-less socket failures, plus source-order assertions. Exact-head DHCPv6 IA host regression and XY-C1 validation pending; firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Preserve DHCPv6 send errno across socket cleanup

- Parent main: `ec9a7a06e31d46d08ebd884db6f1828f573d2364`. Both `d6_send_raw_packet()` and `d6_send_kernel_packet()` previously called close() before reporting bind/sendto/connect/write failures, allowing close errno to replace the primary packet operation error. Socket creation failures bypassed shared errno normalization too.
- Save primary errno before close, clear errno before each operation, capture socket creation errors before jumping to the report label, and route both senders through `udhcp_socket_operation_errno()` (including EIO fallback). Added source-order regression checks plus UDHCP push/PR and XY-C1 firmware-build path filters. Exact-head Actions pending.

---

## 2026-12-08 — Fix the vlmcsd lifecycle test pidof fixture

- Exact-head Process lifecycle run #48202047799 on `05b32895` failed before the launch-status assertion: a prior test refactor removed the call-count trigger but left an orphan `fi` and unconditional state mutation inside the generated mock pidof shell script, so /bin/sh returned syntax status 2.
- Remove the stale orphaned `fi`/unconditional mutation from the mock `pidof`. This lets the event-driven late-fork test reach its intended path: the mock logger injects a child only after startup timeout, and rollback verifies/stops that exact PID. The next assertion then exposed test-state leakage: the standalone stop case reused the late-fork `signals.log`; this commit clears that file before the stop case. Exact-head Process lifecycle Actions pending.

---

## 2026-12-08 — Guard long and malformed smaps lines in BusyBox procps

- Parent main: `bfe6f38af173192c2e5cc3c6193a1999523831cb`. `procps_read_smaps()` read mapping lines with a 1024-byte `fgets()`; a long path could continue into another buffer, and a hyphen in that continuation would be misread as a new mapping header. That malformed fragment then reached unbounded `skip_fields()`.
- Drain each truncated line continuation before parsing the next record; bound the four smaps header-field searches to the bytes read, and return EPROTO on an incomplete header. GNU89/ASan/UBSan helper regression passed in exact SHA run #48202047861; the source checker then failed solely because its extraction anchor searched for literal backslash-n rather than actual line breaks. Follow-up `5c9cee2f` uses the next function symbol as the boundary; exact-head run #48202516453 was still in progress at last check.
---

## 2026-12-08 — Capture errno on udhcp socket-creation failures

- Parent main: `b6445be90fdbb5d53f2ab5de0d0626b89071edec`. Full BusyBox compilation warned that `saved_errno` could be uninitialized in `udhcp_send_raw_packet()` and `udhcp_send_kernel_packet_impl()`: socket() failure jumped to `ret_msg` without the save performed at `ret_close`.
- Commit `1c3e407e` cleared errno before socket(), captured its failure errno and added a GNU89/ASan/UBSan regression; the C regression passed. Exact-head DHCP run #48200685323 failed only in checker ordering because `ret_msg` labels sat after errno normalization, so the socket-failure goto bypassed the helper.
- Follow-up `f7b8a2a2` moved both labels before errno normalization. Exact-head DHCP run #48200992002 completed SUCCESS (C regression and source checker). Also corrected `bb_perror_msg("interface", "UDP")` to `bb_perror_msg("interface %s", "UDP")` so the printf-format diagnostic includes its intended protocol label; checker now requires this.
- Exact-head DHCP socket workflow #48201222612 on `bfe6f38a` also completed SUCCESS; the corrected error-format assertion passed.
---

## 2026-12-08 — Fix the BusyBox pgrep PID-list policy include

- Parent main: `e3cc9384a1a871cc989e962848b8cbe85bf90e30`. Exact-head USB storage hotplug build #48199601407 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` failed compiling `procps/pgrep.c:421`: `procps_pidlist_vector_grow_with` was implicitly declared. The implementation is a static inline function in `include/procps_pidlist_policy.h`, but pgrep.c had not included that header.
- Added the direct include and made `check_busybox_pidlist_scan.py` require it. Exact-head BusyBox run #48200001530, Process lifecycle inventory #48200001166 and USB storage hotplug full build #48200001644 on `f3c6887b` all completed SUCCESS; no L3/L4 claims.
---

## 2026-12-08 — Preserve ten-digit descriptor names in BusyBox lsof

- Parent main: `24491567b2f38338a70626a5b241998660467c22`. `procps/lsof.c` previously used `safe_strncpy(..., 10)`, truncating 10-digit file descriptor names. It now validates canonical decimal FD names up to `INT_MAX` and copies the complete name only when the destination has room for the NUL terminator.
- Added GNU89/ASan/UBSan tests for 0/9/10-digit names, `INT_MAX`, out-of-range values, malformed names and insufficient capacity. Exact-head BusyBox procps run #48199601373 on `ee4fc4eff21f52684d64529c0fa848dfad0bd8cc` completed SUCCESS; process lifecycle inventory #48199601475 also completed SUCCESS.

---

## 2026-12-08 — Fail closed when fuser cannot identify proc-net socket device

- Parent main: `9455d1921a866c07bd6ee2dda58e3eb52cf9a88d`. `fuser` ignored `socket(AF_INET, SOCK_DGRAM)`, `fstat()` and `close()` failures while mapping proc-net socket inodes to descriptor device numbers. A missing/invalid device could silently omit real listeners from the result.
- Require successful socket creation, descriptor stat and close before parsing the table; clear errno before each call, preserve the first failure (EIO when unset), close the already-open proc-net stream and return `FUSER_SCAN_ERROR`. Added GNU89/ASan/UBSan policy cases for fd 0 and every failure stage, plus production source-order/cleanup checks. Exact-head run #48198760014 for source commit 3a7d878d failed only at the new static-checker assertion; all preceding GNU89/ASan/UBSan C regressions, including fuser policy, passed. The checker incorrectly required errno reset after close-error capture instead of immediately before close(). The checker was corrected once, but exact-head run #48199038282 still failed at the same checker step: the replacement assertion then checked the socket errno reset after socket() rather than before it. The corrected source contract was verified by exact-head BusyBox run #48199285121 on commit 24491567 (completed/SUCCESS), including all GNU89/ASan/UBSan policy regressions. No firmware L3 or hardware L4 claim.

---

## 2026-12-08 — Reset errno before BusyBox PID enumeration

- Parent main: d71587f9d6c6a76191cde8d719086a73dc1fd9c2. find_pid_by_name() now stages PID/start_time and revalidates candidates after the full procps_scan, but its EOF/error check also depends on errno.
- Added an explicit errno=0 immediately before enumeration so a stale errno inherited from a previous caller operation cannot turn normal end-of-directory into a false NULL/error result.
- Extended the source contract to require the reset precede the scan loop. Exact-head host/Process/XY-C1 Actions pending; no firmware L3 or physical-router L4 claim.

---

## 2026-12-08 — Align Crond lifecycle checker with shared process inventory

- Parent main: `2027da3885c9903d4ae5e23a8692a56e361578f6`. Crond run #48185550011 passed its GNU89/ASan/UBSan policy binaries, lifecycle-lock regression and crontab shell tests, then failed the source checker at the obsolete assertion that `pids.c` still contains `comm_match(p, procName)`.
- Shared `find_pid_by_name()` had already moved to `process_inventory_scan()` in `a248318`. The checker now follows that wrapper, validates fail-closed UNKNOWN handling/snapshot release and sentinel PID conversion, and confirms `proc_read_identity()` retains comm/argv basename matching plus Z/X zombie/dead-state exclusion. Detailed scanner semantics remain enforced by `check_shared_pids_procps_scan.py`.
- Checker-only correction; no production/runtime behavior changed. New exact-head Crond Actions pending. LPRng #48185774145 and XY-C1 #48185774191 on the prior head were still running; no firmware L3 or physical L4 claim.

---

## 2026-12-08 — Treat EPERM as live in LPRng queue PID probes

- Parent main: `a24831885761ccbdab90da988ff9ba0a8b2566b7`. `getqueue.c` used `kill(pid, 0) == 0` as a Boolean. A process owned by another UID yields `EPERM` although it exists; treating that as absent can misclassify an active job. Non-positive values also target process groups rather than a single server PID.
- Added a shared decision policy: positive PID plus successful probe or `EPERM` means alive; ESRCH and other failures remain not-alive. The production wrapper captures errno, restores the caller's errno and is used by job, destination and PID-file server status.
- Added GNU89/ASan/UBSan decision regressions and a source integration checker to the LPRng workflow. Exact-head Actions and XY-C1 Build/TRX/artifact pending; physical printer L4 NOT VERIFIED.

---

## 2026-12-08 — Route shared find_pid_by_name through validated process inventory

- Parent main: 957d6711d713cfa6280183d223e3d9de46111dbe. The BusyBox copy of find_pid_by_name() now stages PID/start_time and revalidates after enumeration; exact-head tests on 957d671 were pending at last poll.
- Found a second legacy implementation in trunk/user/shared/src/pids.c. It performed a single procps_scan() pass and returned PID-only matches, so execve() could change comm/argv after selection while PID/start_time stayed stable.
- Replaced the shared wrapper with process_inventory_scan(), which returns a completed identity-validated snapshot. The wrapper converts validated snapshot PIDs to the legacy sentinel-terminated list, preserves the empty-name allocated-list behavior, and returns NULL on UNKNOWN/inconsistent scans, overflow or allocation failure.
- Extended the shared procps contract checker and push/PR path filters to cover process_inventory.c/.h dependencies. Exact-head Actions pending; no target Build/TRX/L3 or hardware L4 claim.

---

## 2026-12-08 — Revalidate find_pid_by_name candidates before returning PIDs

- Parent main: 1ae300cbe9b79cca737062a907db9ed2936445e2. Exact-head BusyBox run #48183808502 passed the --exec and --name GNU89/ASan/UBSan tests and the corrected delegated metadata source contract. AI docs #48183808431 plus HTTPD, MiniUPnP UDP/NFQUEUE/select and 802.1x checks passed.
- find_pid_by_name() still returned PID-only matches from the initial procps_scan(). Because execve() preserves PID/start_time while changing comm/argv, a candidate could stop matching before the PID list was returned. It now stages PID/start_time, completes the enumeration, and revalidates each candidate with procps_pid_name_matches() before appending it.
- Incomplete initial scans or hard revalidation errors preserve the all-or-nothing NULL result; vanished, reused or no-longer-matching candidates are omitted. Updated the static contract to require full-scan completion before per-candidate revalidation.
- Exact-head host/Process inventory/XY-C1 validation pending. No target Build/TRX/L3 or hardware L4 is claimed.

---

## 2026-12-08 — Accept delegated comm metadata classification in BusyBox checker

- Parent main: d68582d569b5992a5e0efcadde21cf477fc1d31c. Exact-head BusyBox run #48183382086 compiled and passed both start-stop-daemon --exec and --name snapshot policy tests under GNU89/ASan/UBSan, then failed only at the source-checker assertion for pid_is_name().
- The checker assumed pid_is_name() itself calls start_stop_daemon_pid_metadata_result(). The implementation deliberately delegates bounded /proc/PID/stat parsing and disappearance-versus-hard-error classification to start_stop_daemon_read_comm(), and propagates the helper status. The checker now validates this delegation and retains pid_is_user()'s inline fail-closed assertion.
- Process inventory #48183381945, AI handoff docs #48183382003 and workflow-size guard #48183381962 passed. XY-C1 #48183381977 passed detector/input checks and was in Build XY-C1; TRX/artifact pending. Firmware L3 and physical-router L4 remain NOT VERIFIED.

---

## 2026-12-08 — Stabilize start-stop-daemon --name matching across execve

- Parent main: 64491c9557e3305405292a7a40c31c765c7bff69. The -x double-read policy passed exact-head BusyBox GNU89/ASan/UBSan and source-contract run #48182661320 on ee5fc8c; Process lifecycle inventory #48182661046 passed.
- The same PID-generation blind spot applies to --name: /proc/PID/stat comm may change across execve(), but process start_time does not. A single read could become stale before the later generation check.
- Extracted bounded comm parsing, retained the 15-byte truncation guard, and require a second stat/comm read before a positive match. Changed snapshots fail closed with EAGAIN; disappearance remains a nonmatch.
- Added GNU89 policy tests for stable match/nonmatch, changed names and invalid inputs; wired them into ASan/UBSan, source-contract checks and XY-C1 path filtering.
- Also compacted the active roadmap audit note after AI documentation run #48182993352 failed because the file exceeded its 131072-byte hard limit by 140 bytes. Exact-head tests for this slice and the docs-size correction are pending; no target L3 or hardware L4 claim.

---

## 2026-12-08 — Remove warning-prone assertion from PoPToP test stub

- Parent main: ee5fc8c673b73aa8870b2a52ab0982466fa41b6e. The scripted fcntl fallback in `pptpd_sigpipe_policy_test.c` used `assert(!"unexpected fcntl command")`, which can trigger GCC's `-Waddress` diagnostic under the runner's `-Wall -Wextra -Werror`.
- Replaced it with an explicit `errno = EINVAL; return -1;` fallback. This retains deterministic fail-closed behavior while avoiding compiler-dependent string-literal truthiness warnings.
- No production behavior changed. Exact-head PoPToP Actions pending.

---

## 2026-12-08 — Fence start-stop-daemon executable matches against execve races

- Parent main: 902feba7e42c95b713c03109bbb29ef57de2a6ec. In start-stop-daemon -x, the first matching /proc/PID/exe read returned success immediately; the later PID start_time recheck cannot detect execve() because exec does not change process start_time. A process that execs another binary could therefore retain a stale positive executable match during predicate evaluation.
- Positive executable-path matches now require a second /proc/PID/exe read with an identical target. A changed target fails closed with EAGAIN; expected ENOENT/ESRCH races remain nonmatches. The existing cmdline fallback remains for an initial nonmatching exe path.
- Added a GNU89 policy regression for stable match/nonmatch, changed targets and invalid inputs; wired it into the BusyBox ASan/UBSan workflow and source checker. XY-C1 path filtering includes the new production policy header.
- Exact-head BusyBox procps, Process inventory and XY-C1 for this production change are pending. No local build or firmware L3 is claimed. Physical-router L4 remains NOT VERIFIED.

---

## 2026-12-08 — Preserve child-exit wakeups when PoPToP self-pipe is full

- Parent main: afc35dde68af56b0cdf92dd4e62f783ba1c325db. The self-pipe write path can return EAGAIN when full. SIGTERM had a sticky flag, but SIGCHLD still relied solely on a queued integer record; if the pipe is full of unrelated events and the only child-exit record is dropped, the manager may not run its waitpid reaper until another signal arrives.
- Added a sticky SIGCHLD flag and event priority helper: SIGTERM first, SIGCHLD second, then the queued ordinary signal. Reading clears only the child flag; queued records remain for subsequent iterations. This coalesces child notifications safely because the reaper should drain all waitable children per SIGCHLD event.
- Added GNU89 tests for child priority, termination priority, and ordinary event preservation, plus source-contract assertions. Exact-head Actions pending.

---

## 2026-12-08 — Ensure Firefly configure regression triggers the actual firmware build

- Parent main: a24e4a1ec06f9a8fc56ce24427d6fb97ebdca3e6. XY-C1 run #48180471650 on 5063ed8 completed SUCCESS but skipped Build/TRX/artifact upload because the latest changed paths were test/checker-only. That meant the Firefly configure contract could pass without ever building the Firefly package.
- Added `scripts/tests/test_firefly_configure_failure.py` to `FIRMWARE_VALIDATION_CHECKERS` and made that exact regression path activate `has_firefly_package_changes()`. The workflow now treats the test as requiring a firmware build and enabling the Firefly package in the temporary XY-C1 config.
- Added a detector unit regression for both decisions. The existing XY workflow path filter already includes this file. Exact-head Actions pending.

---

## 2026-12-08 — Fail PoPToP self-pipe setup closed on fcntl errors

- Parent main: 5063ed890ff202eabe6dc8c517df71121fa06566. `sigpipe_create()` ignored both `F_SETFD(FD_CLOEXEC)` results; a failure to make the write end nonblocking returned without closing either pipe descriptor.
- Added a testable descriptor configuration helper that preserves existing descriptor/status flags, requires FD_CLOEXEC on both endpoints and O_NONBLOCK on the write endpoint, and stops at the first fcntl error. Creation now rejects duplicate initialization; any configuration failure closes both descriptors, resets them to -1, and restores the original errno. `sigpipe_close()` is idempotent for invalidated endpoints.
- Added GNU89/ASan/UBSan cases for read/write descriptor flags, each of F_GETFD/F_SETFD/F_GETFL/F_SETFL failures, and invalid descriptor input. Extended the source-contract checks. Exact-head Actions pending.

---

## 2026-12-08 — Match PoPToP checker to quoted signal-policy test path

- Parent main: ec4174d7f55b156f54436f230d916374fafbdead. PoPToP run #48179942413 passed the signal-pipe select/FD_SETSIZE sanitizer regression, then failed static source contract because the checker required the basename to appear as a separately quoted token.
- The runner correctly compiles `"$SCRIPT_DIR/pptpd_sigpipe_policy_test.c"`; changed the checker to assert that exact quoted source path. Kept the separate assertion that the resulting binary `"$TMP_DIR/pptpd-sigpipe-policy"` is executed.
- No production or test code changed. Exact-head Actions pending.

---

## 2026-12-08 — Match Firefly ID3 configure test to dependent-library argument

- Parent main: a28c214a50488609d97d377bffc804c1cdd812e3. XY-C1 run #48179942492 failed the static Firefly configure guard before Build because the test loop expected four AC_CHECK_LIB arguments for every dependency.
- The production id3tag check intentionally uses the fifth argument `[-lz]` so zlib follows `-lid3tag` in the static-library link probe. Updated the loop to expect that argument only for id3tag while retaining the four-argument error contract for other libraries.
- No production source changed; exact-head Actions pending. XY-C1 L3 remains unverified.

---

## 2026-12-08 — Harden PoPToP self-pipe signal handler

- Parent main: 1ea62e3839d7c6dd0a21e351b8211d5603efd26f. `compat.c:sigpipe_handler()` called `syslog_perror()` after nonblocking pipe write failure and redundantly called `signal()` despite its `sigaction()` registration. Logging can deadlock in asynchronous signal context and write can alter the interrupted code's `errno`.
- Added `pptpd_sigpipe_write_event()` to perform one atomic signal-number write, preserve errno, retry EINTR, and return error codes without logging. Handler now sets a sticky SIGTERM flag, calls only the write policy, and does not reinstall itself. `sigpipe_read()` gives sticky SIGTERM priority so a full pipe of queued SIGCHLD notifications cannot mask shutdown.
- Added GNU89/ASan/UBSan regression coverage for success/errno restoration, EAGAIN, short writes, EINTR retry, invalid descriptors, and termination priority. Extended source checker and dedicated push/PR filters. Exact-head Actions pending.
- Firefly XY-C1 run #48179362466 on parent 1ea62e3 was in progress at last poll; no L3/L4 claim.

---

## 2026-12-08 — Repair Firefly configure regression test indentation

- Parent main: 5efd19c2152c932998163c637aca1515f2e687c2. The new zlib link-order assertions in `test_firefly_configure_failure.py` were inserted outside the `for` body and left the following per-library error-status assertions unexpectedly indented.
- Rewrote the script so each active library error check remains inside the loop, while zlib ordering, legacy generated-only probes, and stale `config_done` postconditions are checked afterward.
- No production source changed. Exact-head XY-C1 run #48179224283 was pending; this correction triggers a new exact-head run.

---

## 2026-12-08 — Put zlib after libid3tag in Firefly link probe

- Parent main: 64140eb8fb96f2d3c26e6ffb7853e37ad92a83bc. The previous XY-C1 log shows `id3tag.h` is found but `AC_CHECK_LIB(id3tag,id3_file_open)` reports no. Source review found the probe adds `-lz` through `CFLAGS`, which puts zlib before `-lid3tag`; this order is invalid when the ID3 tag library is static and references zlib.
- Moved zlib to the fifth `AC_CHECK_LIB` argument (`[-lz]`), which produces `-lid3tag -lz` in the generated link probe. Removed the CFLAGS workaround and mirrored the generated Autoconf script.
- Extended the static regression to protect link order and reject CFLAGS use. No dependency has been disabled. Exact-head Actions pending.

---

## 2026-12-08 — Fix remaining legacy Firefly configure exit branch

- Parent main: 4aeb0f4d4d905a5ad9b968289fcdf2cf5f5cb2be. Post-commit review found the generated `configure` still had one bare `echo "...";exit` branch for the legacy vorbis probe. That probe is commented in `configure.in` but remains in the checked-in generated script (as does the disabled FLAC probe).
- Replaced the generated vorbis branch with Autoconf's non-zero error block and expanded the static regression to cover both legacy generated-only probes. No new dependency was added and no media feature was disabled.
- Exact-head XY-C1 run #48178613022 was still in progress on 4aeb0f4 at last poll.

---

## 2026-12-08 — Make Firefly configure dependency failures fail closed

- Parent main: 40ea56e9b745ec9d01ea43199b14bb69e39e73f8. XY-C1 run #48176291199 on 0063a3a passed host checks but failed the Firefly package build: `configure` printed "no libid3tag..." and returned success before generating the top-level Makefile; the next `make -C mt-daapd-svn` failed with "No targets specified and no makefile found".
- Root cause: active `AC_CHECK_LIB(...,,echo "...";exit)` actions used bare `exit`; its status was the previous successful `echo`, so make's `configure` target returned zero and `config_test` touched `config_done` despite incomplete Autoconf output.
- Updated all active missing-library actions in `configure.in` to `AC_MSG_ERROR`, aligned the checked-in generated `configure` branches (including its legacy FLAC probe), and made `config_test` require the generated `mt-daapd-svn/Makefile` even when `config_done` exists. Added an XY-C1 static regression step.
- Exact-head Firefly configuration contract #48176819979 on 40ea56e PASS; other host workflows on that SHA listed in SESSION_HANDOFF.md PASS. This build fix is not yet Actions-validated; no L3/L4 claim.

---

## 2026-12-08 — Update Firefly startup rollback source contract

- Parent main: ce9296e02b5f86a06e88f34779933a4fc92ba850. Exact-head Firefly run #48176529019 passed all GNU89/ASan/UBSan C regression binaries, then the source checker failed because it expected six `_os_rollback_pidfile()` exits.
- The generation-bound `os_init()` now has seven legitimate rollback exits, including the new start-time read failure path. Verified the source contains exactly seven and updated the static contract to match. No production code or test behavior changed.
- Earlier checker fix #ce929 normalized the multiline start-time call. Exact-head Actions pending.

---

## 2026-12-08 — Make Firefly generation source contract whitespace-insensitive

- Parent main: 0063a3a415a99b77f67b3d8924cc9d9651dd1788. Exact-head Firefly run #48176291026 passed the three GNU89/ASan/UBSan test binaries, including maximum-width PID/start_time parsing, but the source checker failed at line 111.
- The checked production call is intentionally split across lines. Replaced the raw two-argument substring assertion with a whitespace-compacted `os_init()` body check, avoiding a false negative without weakening the function/order contract.
- No production code or test behavior changed. Exact-head Actions pending.

---

## 2026-12-08 — Size Firefly stop-side PID buffer for full generation records

- Parent main: 057714ab544524cb0d83587388dc3b80b0122e25. The signal-side reader still used `char pidbuf[32]`, but the largest valid 10-digit PID + space + 20-digit unsigned start time + newline requires 32 bytes plus the terminating NUL. Expanded the read buffer to 64 and added a full-width PID/start-time format/parse regression.
- Exact-head Firefly run #48175890166 passed all sanitizer C binaries. Its integration checker alone failed because it looked for `if (recorded_start_time != 0)` while the production C condition includes `&&`; updated the assertion to match the actual conditional and added a reader-buffer contract check.
- No signal behavior changed in this follow-up.

---

## 2026-12-08 — Bind Firefly stop requests to recorded process generation

- Parent main: aa0d2eec5236c24a1b5d94f0e948b6486d7860ed. Firefly's existing PID-file stop path validates /proc/PID/exe device/inode, which rejects unrelated binaries but cannot distinguish a stale PID reused by another mt-daapd process running the same executable.
- New PID records carry Linux /proc stat start_time (field 22). The shared process_pidfile_record helper reads and formats this value; the parser accepts the old PID-only representation for upgrade compatibility.
- The stop path keeps the executable identity guard, checks the recorded generation after parsing, verifies the PID pathname inode, and reads generation again immediately before kill(). On old kernels without pidfd_send_signal(), this narrows but cannot fully eliminate the stat-to-kill race.
- Added GNU89/ASan/UBSan tests for new and legacy formats, malformed/overflow values, current process start-time reading and generation mismatch.

---

## 2026-12-08 — Revalidate legacy PID-file authority before signalling

- Parent main: fdc78d296574c0c2d71951ddc5a27fe5a20b4334. `kill_pidfile_s()` safely opens a private, regular PID file with O_NOFOLLOW and parses the descriptor, but previously called `kill(pid, sig)` without checking whether the configured path still named the opened inode.
- Added `shutils_pidfile_path_matches()` to require a regular file with the same device/inode and still-private single-link metadata. `kill_pidfile_s()` now rejects a path replaced during the read before delivering the signal.
- Extended `shutils_pidfile_open.c` to prove the original path passes, a newly added hard link is rejected with EPERM, and a replaced pathname is rejected with ESTALE while preserving both records. Strengthened the legacy wrapper checker.
- Documentation repair: the immediately preceding tree commit had an entry-path mapping error that placed the checker content in `SESSION_HANDOFF.md` and omitted `dev_log.md`. This follow-up restores the handoff and writes this entry; source, test and checker changes are retained as committed.

---

## 2026-12-08 — Point p910nd inode assertions at the C regression

- Parent main: e7fc1ee23cb83c1260ae36829cb761cc224346b1. Exact-head p910nd run #48174640613 passed GNU89/ASan/UBSan policy tests and real inetd status integration, then the source checker failed because it searched C test function names in `TEST_SCRIPT`, which is actually `scripts/test_p910nd_sigpipe.sh`.
- Added `PID_TEST` to read `scripts/test_p910nd_sigpipe.c` and moved the replacement-inode/idempotency markers to that source. This is checker-only; no production code or test implementation changed.
- PoPToP, HTTPD, MiniUPnP, 802.1x, AI docs and process-inventory checks passed on parent e656b32. NVRAM and XY-C1 were pending at last poll.

---

## 2026-12-08 — Fix p910nd source checker variable references

- Parent main: e656b323b2742f1ebb358994805baf56a5ed52e8. Exact-head p910nd run #48174242016 passed the GNU89/ASan/UBSan policy regressions and real inetd status integration, then the source checker raised `NameError: name 'TEST' is not defined`.
- The checker reads the regression source into `TEST_SCRIPT`; two newly added inode cleanup marker assertions mistakenly referenced the undefined name `TEST`. Updated both assertions to use `TEST_SCRIPT`. No production code or runtime tests changed.
- PoPToP hard-link revalidation and signal-descriptor Actions #48174453401/#48174453349 PASS on e656b32; process inventory, NVRAM, HTTPD, UDP and XY-C1 checks were still running.

---

## 2026-12-08 — Revalidate PoPToP PID-file link count after open

- Parent main: 75f907f293d4925a98bc8559411ea00118c2fe49. Source review found `pptpd_pidfile_fd_is_safe_with_stat()` checked `st_nlink == 1` when opening the pidfile, while `pptpd_pidfile_path_matches()` later checked only regular-file type and device/inode.
- A second hard link added after descriptor capture could therefore violate the single-link invariant without blocking successful publication. Path revalidation now also requires `st_nlink == 1`; the regression adds a hard link after open and asserts both path validation and identity-aware cleanup fail with ESTALE while preserving both directory entries.
- The existing PoPToP workflow already covers the modified header, C test and source checker. Exact-head Actions pending; no local compile claimed.

---

## 2026-12-08 — Correct p910nd unlink callback typedef contract

- Parent main: 768e5b6ff92ab7f0458397ffe4968b8b49729d3b. Exact-head p910nd run #48173915116 passed GNU89/ASan/UBSan policy tests and the real inetd status integration, then failed the source checker at the unlink callback typedef assertion.
- The checker compacts C by removing whitespace while preserving identifiers. The production declaration compacts to `typedefint(*p910nd_pidfile_unlink_fn)(constchar*path,conststructstat*opened_status,void*context)`; the checker incorrectly expected an unnamed-parameter spelling. Updated the assertion to the exact compact signature. No production or runtime test changes.
- XY-C1 run #48173915121 was IN_PROGRESS on this parent SHA; no Build/TRX/artifact or L3 outcome is claimed.

---

## 2026-12-08 — Normalize p910nd compact policy checker signatures

- Parent main: a188b4432e509945d6f7445241c5860f3a656cf3. Exact-head p910nd #48173677344 passed runtime GNU89/ASan/UBSan policy tests and inetd status integration. The checker then raised ValueError because it searched a compact_c()-normalized string using a marker that still contained spaces.
- Updated the open-policy boundary marker and unlink callback typedef assertion to the same whitespace-free form used for pid_policy. No production/test runtime changes.

---

## 2026-12-08 — Correct p910nd inode predicate expectations

- Parent main: 99533d60598b8c56050722338e3e2738e0a42f64. Exact-head p910nd run #48173367970 passed GNU89/ASan/UBSan tests and the inetd integration, then failed the source checker at the device identity predicate.
- Production correctly rejects a path whose device or inode differs from the opened descriptor, so its checks use !=. The checker incorrectly asserted ==; corrected both dev and ino expectations. No production code changed.

---

## 2026-12-08 — Normalize p910nd PID cleanup source assertions

- Parent main: bf9bc2e10a6e7669eb8629ee0083c188aad382a0. Exact-head p910nd run #48173064816 passed the GNU89/ASan/UBSan policy tests and real inetd integration, then failed at a source assertion for the fdopen cleanup path.
- The checker's slices preserve whitespace, but six assertions expected a no-space call string. Production uses `p910nd_pidfile_unlink_if_same(pidfilename, &pidfile_status)`; adjusted all such slice checks to match the source formatting. No production or test executable changes.

---

## 2026-12-08 — Align p910nd checker with inode-aware cleanup callback

- Parent main: 981180fed0a82163ab2c3add4cfe819b09d9ff30. Exact-head p910nd run #48172801637 passed the GNU89/ASan/UBSan PID-file/socket regression and real inetd status integration, then failed the source checker at one obsolete substring assertion: it expected `unlink_fn(path,context)`.
- The cleanup callback now intentionally receives `(path, opened_status, context)`, so the source contract checks the identity parameter. No production or test code changed.

---

## 2026-12-08 — Correct p910nd PID regression declarations and source contract

- Parent main: 52f9145ae431a5f5e05db5001bf33b8f93118847. Exact-head p910nd run #48172458338 stopped in the GNU89 -Werror compile step: `opened_status` was accidentally inserted in the lock-file symlink test, leaving it unused there and undeclared in the PID-file symlink test.
- The source checker still expected the former two-argument `p910nd_open_pidfile`; production now supplies the opened `struct stat` identity as a third argument.
- Moved the variable into the correct test, updated the checker API expectation, and added the replacement-inode tests to its required marker list. No production behavior changed.

---

## 2026-12-08 — Bind p910nd PID cleanup to the published inode

- Parent main: 6afe051aef8a010a39de8c457acee90adb32c1ea. p910nd's PID file was opened with O_NOFOLLOW, validated as a regular private single-link file, then truncated. But the fdopen/publish and later address/listener/accept failure branches removed the PID pathname with raw `unlink(pidfilename)`. If the path was replaced after publication, one of those branches could delete a different inode.
- `p910nd_open_pidfile()` now returns its validated `struct stat` identity and rechecks the path before truncation. `p910nd_finish_pidfile()` forwards that identity to its unlink callback, which uses `p910nd_pidfile_unlink_if_same()`; successful publication is followed by another path identity check.
- Replaced every raw PID path cleanup in the server with identity-checked unlink. Added sanitizer regression coverage for replacement-path preservation and idempotent cleanup; expanded the source contract and XY-C1 workflow path filter for this production input.
- Parent 6afe051: BusyBox procps/PID workflow #48170222592 PASS; process inventory #48170222244 PASS; HTTPD #48170223711 PASS; AI docs #48170222449 PASS; MiniUPnP UDP #48170221944 PASS; NVRAM #48170222073 PASS. XY-C1 build #48170222398 was still running at last poll.

---

## 2026-12-08 — Bind start-stop-daemon PID-file cleanup to the published inode

- Parent main: c74abf31cf2450d073a2cfe36d6590bf88c37852. The BusyBox applet uses a private PID-file writer, but its failure paths called libbb's generic `remove_pidfile()` macro. That remover compares the path against device/inode state populated only by the separate generic `write_pidfile()`, which start-stop-daemon never calls. The private writer only set `wrote_pidfile`; its cleanup therefore silently left PID files behind after partial write, credential setup, priority setup or exec failure.
- Added applet-private device/inode tracking from the validated open descriptor and a private cleanup helper using the existing `bb_pidfile_unlink_if_same()`. Replaced all applet calls to the generic macro; cleanup preserves errno and clears only the private state.
- Before truncation, the private writer now checks `bb_pidfile_path_is_same()` so a replaced pathname is not blindly truncated. The existing generic PID-file GNU89/ASan/UBSan regression covers identity-checked unlink and replacement-inode preservation; the source checker now verifies the applet binds its cleanup to the correct inode.
- Parent c74abf3: PoPToP PID-file/bcrelay workflow #48169522845 PASS; control-select #48169522763 PASS; process inventory #48169522834 PASS. XY-C1 #48169522941 and NVRAM #48169522956 were in progress at last poll.

---

## 2026-12-08 — Allocate bcrelay interface filter for user-provided patterns

- Parent main: 4b65468d9f04528fd3fd6e6dea2ddf23c71906ec. `bcrelay.c` stored the combined incoming/outgoing regex in a fixed 32-byte global with unbounded `sprintf`, although both patterns come directly from command-line arguments. A valid longer interface expression could corrupt adjacent globals before interface discovery.
- Replaced the fixed array with a dynamically allocated filter built by `bcrelay_create_interface_filter()`. It validates pointers, guards `size_t` addition overflow, allocates exact capacity for `incoming|outgoing\0`, and checks snprintf's result before publishing the pointer. This preserves arbitrary-length regex expressions without truncation.
- Extended the existing GNU89/ASan/UBSan log-policy test with >31-byte filter patterns and invalid-argument cases. Extended static source contract to reject the old sprintf and require the dynamic path. Exact-head Actions pending.

---

## 2026-12-08 — Preserve fragmented PPTP TCP headers during initial handshake

- Parent main: 24934c2427ee9897366a3f79e82661e9579fd94e. The initial client wait used select with the default TCP receive low-water mark and then peeked the fixed 12-byte PPTP header. A stream can deliver a partial header first, causing a valid fragmented handshake to be misclassified as a short/malformed client.
- The select policy now saves the accepted socket's SO_RCVLOWAT, temporarily raises it to sizeof(struct pptp_header), and restores the exact prior setting before the socket is handed to the control child. The existing signal pipe and fixed deadline are unchanged.
- Added a synchronized loopback TCP regression that waits until only a four-byte prefix has arrived, verifies select is not ready at the new low-water mark, then delivers the remaining eight bytes and verifies the complete header becomes readable. The source checker verifies integration and restoration order.
- On parent 24934c2, PoPToP PID-file workflow #48168631734 and all related regressions/source contracts passed. Exact-head validations for the current source change are pending.

---

## 2026-12-08 — Normalize bcrelay source-check whitespace

- Parent main: 1caf88b71e1dbd7e6a46c1f30419aca7d8ca8f41. Exact-head PoPToP run #48168382846 passed the PID-file C policy, select descriptor C policy and bcrelay log-formatting C policy under GNU89/ASan/UBSan, then failed only the static checker because it matched `snprintf(buffer,buffer_size` without accounting for spaces after the comma.
- The implementation is correctly written as `snprintf(buffer, buffer_size, ...)`; normalize the header whitespace once and assert against that compact representation. This is a checker-only correction.
- Control-select #48168382671, process inventory #48168382625 and workflow-size guard #48168382623 PASS. XY-C1 #48168382733 was in progress at last poll.

---

## 2026-12-08 — Prevent bcrelay interface-log buffer overflows

- Parent main: 69124179c8e5b6bc508d21b677102493a8f52ee2. `iflistLogIToString()` used sprintf into a 16-byte static buffer for a token containing interface name plus three integer fields; a long legal interface name and larger interface/socket numbers exceeded the buffer. `iflistToString()` also wrote a detailed interface/IP/flags string with sprintf into 81 bytes.
- Raised the interface-log token capacity to 64 and added `bcrelay_format_interface_log()` using snprintf with explicit truncation handling. Replaced remaining interface/debug formatting with bounded snprintf; expanded log arrays through the updated size constant.
- Added a GNU89/ASan/UBSan unit test for a 16-character interface name, maximum-width integer fields, short destination truncation and invalid arguments. Wired into Makefile, source checker and PoPToP workflow. Exact-head Actions pending.

---

## 2026-12-08 — Fix bcrelay select nfds and guard descriptors

- Parent main: d682d125824ce5bf2b2800f16d7fd6bb015ef1f8. `bcrelay.c` passed `MAXIF` (255, interface count) to `select()` as `nfds`, although POSIX requires the highest monitored descriptor + 1. Valid socket descriptors >=255 were silently ignored; descriptors >=FD_SETSIZE could overrun fd_set through FD_SET.
- Added `pptpd_select_add_fd()` to validate descriptors before FD_SET and track `max_nfds=max(fd+1)`. bcrelay rebuilds this value each loop; zero active sockets use `select(0,...,timeout)` to preserve periodic rediscovery.
- Added GNU89/ASan/UBSan tests for fd 0, max-nfds tracking and FD_SETSIZE rejection; extended source checker, Makefile dependencies and workflow filters. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Service manager signals during the initial PPTP packet wait

- Parent main: 8ca288c56cdec547c9dbce08900ae63bc3116f1e. The client handshake retry path waited only on the new client socket. Because the manager's SIGCHLD and SIGTERM handlers write to a signal pipe, an EINTR retry could ignore an already-queued SIGTERM until the slow-client deadline; the previous code could also drop the client on EINTR.
- The wait now monitors both client and signal-pipe descriptors, rebuilds its fd_set, and uses the existing fixed deadline. SIGCHLD runs the reap handler and resumes; SIGTERM closes the client and exits the manager wait; MSG_PEEK retries EINTR safely.
- Updated the select helper parameter names and source contract. Exact-head GNU89/ASan/UBSan and source checks pending; no L3/L4 claim.

---

## 2026-12-08 — Preserve PPTP initial-client deadline across SIGCHLD interruptions

- Parent main: bcc6e18d6f4d54e003a3f33dc3ec0c0688346589. The per-client initial-packet `select()` treated any interruption as a slow-client timeout. SIGCHLD is routed to the manager's signal pipe, so another client child exiting could interrupt this wait and cause an unrelated valid PPTP connection to be dropped.
- Retry the client wait on EINTR, rebuilding the fd set and recomputing remaining time from the original start observation. A fixed deadline prevents repeated child signals from continually resetting the slow-client timeout. Clock errors or backward-time observations fail closed; select errors close the accepted client.
- Extended the GNU89/ASan/UBSan policy tests for deadline arithmetic and the source checker for deadline/fd-set recomputation. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Rebuild PoPToP select fd sets after EINTR

- Parent main: edb597cd928217361e255c6b6a074a26e3aa44bb. `pptp_manager()` retried its main `select()` after EINTR using the same `fd_set`. POSIX does not guarantee the set contents after an interrupted call, so the retry could omit the listener or signal pipe.
- Added `pptpd_select_prepare_read_set()` and call it before every select attempt. It clears stale bits, adds only the signal pipe plus an enabled listener, validates descriptors before FD_SET, and recomputes max_fd. Slot availability is recalculated on each EINTR retry.
- Added GNU89/ASan/UBSan regression coverage proving stale listener bits are cleared, disabled-listener retries retain only the signal fd, and out-of-range inputs fail closed. Static integration checker now verifies helper-before-select and that direct connSet FD_SET calls are absent.
- Exact-head tests pending. Process lifecycle `#48165030059` was at 82/144 and XY-C1 `#48164822814` at Build (46/53) on SHA 5bae30c at last poll; no L3/L4 claim.

---

## 2026-12-08 — Match PID-file errno checker assertions to function-specific behavior

- Parent main: 5bae30cb7955be89978c4709bdb0b90fe3c184d3. Exact Process lifecycle run #48164311315 completed all earlier C/lifecycle checks, then failed in the final checker because one loop required `saved_errno = saved_errno > 0 ? saved_errno : EIO` in both PID-file identity functions.
- The read-identity function correctly assigns its fallback directly to `errno`; the signal-identity function assigns it to `saved_errno` before restoring it after snapshot release. Split the source assertions and verify the actual distinct forms.
- Checker-only fix. Exact-head Process lifecycle rerun pending; PoPToP descriptor and XY-C1 checks on 5bae30c were in progress at last inspection. No L3/L4 claim.

---

## 2026-12-08 — Guard PoPToP select descriptor bounds and accept fd zero

- Parent main: 237ceb6cee6414f0fa03034f7e950228aac461bf. `pptpmanager.c` passed signal-pipe, listen-socket and accepted-client descriptors directly to `FD_SET` without checking `FD_SETSIZE`; a high descriptor can write beyond the fixed `fd_set`. It also used zero as a rejected-client sentinel, silently skipping a valid accepted fd 0, while `createHostSocket()` rejected socket fd 0.
- Added a small `FD_SETSIZE` policy and validate all three descriptor classes before use. Invalid signal/listen descriptors fail closed; an invalid client is closed. libwrap denial now closes and continues rather than setting a fake zero descriptor. The host socket accepts fd 0.
- Added GNU89/ASan/UBSan boundary tests, manager source-contract assertions, build dependencies and workflow path/step coverage. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Normalize remaining compact PID-file checker probes

- Parent main: 0e03db1005c76302cdf44b326540b2dbb08b6b83. The integration checker had changed PID-file function bodies to whitespace-free normalization, but its order assertions still searched for strings containing spaces in the read-identity call, signal-identity call and selected identity assignment.
- Updated those expected fragments to the same compact representation. This is a checker-only correction to prevent a false negative; no production files or policy tests changed.
- Exact-head Process lifecycle validation is pending. Firefly post-close PID-file and XY-C1 runs on 0e03db1 were still pending/in progress at last inspection; no L3/L4 claim.

---

## 2026-12-08 — Revalidate Firefly PID-file path after close

- Parent main: d80376ab7777f6e00ff68a33aa4190046061313f. Firefly os_init() validated the opened PID-file path after writing but before closing the descriptor. A concurrent rename/replacement during the close interval could detach the file while the daemon still returned successful startup.
- Added a second identity check after successful close and before privilege drop. On missing/replaced/unsafe path, the existing inode-checked rollback removes only the original file; a replacement inode is preserved.
- Updated the source contract to require write -> pre-close path check -> close -> post-close path check -> privilege drop, and rollback/errno preservation on the final check. Existing policy tests cover replacement-safe cleanup. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Confirm PID-file authority before reporting a stale snapshot absent

- Parent main: a8a0f99d587ba2560f2ef6267b479457125d79bd. `process_pidfile_read_identity()` revalidated the PID-file after procfs checks when the selected process was RUNNING, but three ABSENT paths returned without checking whether the configured file had been atomically replaced during the scan: PID start-time mismatch, process identity validation ABSENT, and no matching PID in the snapshot.
- Added a second read before those ABSENT results. The exact same PID/start-time is required to confirm absence; a changed generation yields UNKNOWN/EAGAIN, ENOENT during recheck maps to UNKNOWN/EAGAIN, and other read errors remain UNKNOWN with their original errno.
- Added a pure policy regression for stable authority, changed PID, changed start-time, ENOENT, EACCES and missing errno; integration source checker verifies all three ABSENT branches call the authority recheck helper.
- Exact-head Process lifecycle and XY-C1 checks pending; no L3/L4 claim.

---

## 2026-12-08 — Normalize PID-file checker calls independent of line wrapping

- Parent main: 99ff2acea5042b29c28110ea203610572560f0bb. Exact Process lifecycle run #48162371419 passed the process PID-file identity regression, the shared PID-file record policy regression and all preceding lifecycle/integration steps, then failed only at scripts/check_process_lifecycle_integration.py:1009. The checker expected a function call without whitespace after the opening parenthesis, while the valid source wrapped the arguments onto the following line.
- Normalize all whitespace in the read-identity and signal-identity call checks before matching their argument sequence. This is a checker-only repair; production C and regression behavior are unchanged.
- Exact-head Process lifecycle validation is pending. XY-C1 run #48162371139 on product-source SHA 99ff2ac was in progress at last inspection; no L3/L4 claim.

---

## 2026-12-08 — Reject oversized PID-file records beyond the read buffer

- Parent main: a25c85bcc0ca64d816f220a151f67f3692286ea7. The bounded reader stopped when its 64-byte buffer filled but did not verify EOF. The legacy linkname parser permits bounded numeric fields with leading zeros, so a complete valid-looking prefix could occupy the buffer while unread trailing bytes remained; the reader could accept that malformed oversized file.
- When the read buffer fills, probe one extra byte. EOF is accepted; any extra byte returns EOVERFLOW; negative reads preserve their original error. The fd remains pinned for the path identity postcondition.
- Added policy coverage for EOF, extra data and read-error preservation, and a source contract that pins the extra read at the full-buffer boundary. Exact-head Process lifecycle and XY-C1 validation pending.

---

## 2026-12-08 — Exercise PID-file inode replacement on a real filesystem

- Parent main: 7acb27be768fe70ff7a6d9c8e53c2ae99898125d. The pure file identity policy already covered matching inode, replacement inode and unsafe metadata using synthetic stat records. Add a filesystem-backed regression to prove actual unlink/recreate behavior cannot accidentally reuse the still-open original inode.
- The test creates and pins the original temp file, validates its path, unlinks the name while the original fd remains open, creates a new file at the same path, then requires ESTALE and verifies the replacement content remains unchanged.
- The test normalizes ownership/mode fields in stat snapshots to the production trust contract so it is independent of the CI runner UID while keeping actual device/inode values. Exact-head Process lifecycle and XY-C1 Actions pending.

---

## 2026-12-08 — Anchor PID-file source-order contracts to success paths

- Parent main: 1dc3fc978aaa71f11a66b789dd4ea398f2704fdc. The source-order assertions added for the new reader/writer pathname checks used the first close(fd) occurrence in each function. Both functions have earlier close calls in failure cleanup branches, so the checker would reject correct control flow even though the success path ordering was correct.
- Anchor the reader's successful close after its lstat validation, and the writer's successful close after fstat, followed by rename and post-publication lstat. This retains the required semantic order without mistaking cleanup closes for the publication path.
- No product code changed. Exact-head Process lifecycle and XY-C1 checks pending.

---

## 2026-12-08 — Declare PID-file reread errno preservation state

- Parent main: 1d329fb200ea8ff3d35f8090d832d9594e129431. Process lifecycle #48160946637 reached the GNU89/ASan/UBSan process PID-file compile test and failed because the newly added post-procfs re-read branch assigned saved_errno without declaring it in process_pidfile_read_identity().
- Added the missing function-local int declaration; the intended EAGAIN mapping for ENOENT and original-error preservation are unchanged.
- Exact-head Process lifecycle and XY-C1 validation for this correction pending; no L3/L4 claim.

---

## 2026-12-08 — Confirm PID-file writer published the same inode

- Parent main: 25b54374388b804c7b1d45b4f88675f29c42dd8e. The reader now rejects detached PID-file descriptors, but the writer still returned success immediately after rename(temp_path, path) without confirming the configured name still referred to the inode it had created. A racing replacement after rename could make a completed write falsely report a live authority path.
- Capture the temp descriptor's fstat identity before close; after rename, lstat the configured path and reuse the protected-file identity policy to require the same regular root-owned, single-link, non-writable inode. Do not remove a replacement when the postcondition fails.
- Added source-order checks requiring fstat -> close -> rename -> lstat -> success. Existing focused policy unit cases cover matching and replaced inode plus unsafe path metadata. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Normalize PID-file signal source assertion

- Parent main: 4528ca9bad128811ce4b11dea27176cb703fa6f0. The d851 Process lifecycle run #48160182985 failed in the source checker after all preceding tests passed: it required a PID identity comparison invocation with no whitespace following the opening parenthesis. The C call was valid but wrapped across lines.
- Updated the checker assertion to match the normalized function body while preserving its ordering check. No production code changed.
- Exact-head Process lifecycle and XY-C1 validation for the current SHA pending; no L3/L4 claim.

---

## 2026-12-08 — Bind PID-file records to the current pathname

- Parent main: d851e008e3a4241a27f3e772f7ecd2e447c9d96d. process_pidfile_read() opened with O_NOFOLLOW and verified root ownership, regular type, single-link and non-writable metadata through fstat(), but it never verified that the configured path still named the same inode after reading. A concurrent rename could therefore make a detached descriptor's record authoritative. process_pidfile_read_identity() also did not reread the path after procfs generation validation.
- Added process_pidfile_fd_path_matches() and an lstat postcondition while the descriptor remains open; only the same protected regular inode may be parsed. After procfs identity validation, reread the path and require the same PID/start-time before publishing identity; disappearance in that interval returns UNKNOWN/EAGAIN, other errors remain fail-closed.
- Added pure policy regressions for inode match/replacement, symlink, ownership, link count, write mode and invalid pointers. Updated integration checker for lstat/close/parse and post-procfs revalidation order. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Revalidate PID-file authority before direct signal dispatch

- Parent main: 2ecf0c4d3e668f15191699d47de400ca02b89a67. Shared process_pidfile_signal() and process_pidfile_signal_group() were called directly by udhcpc, detect_link, rstats, watchdog, LPRng and HTTPD. The path was read once, procfs was then scanned and the exact PID/start-time validated, but the configured path was not read again before kill()/killpg(). Replacing the PID file during the procfs scan could therefore signal an old process no longer selected by the current path.
- Path-based signal dispatch now re-reads the file after procfs validation and compares PID plus start-time immediately before kill/killpg. Missing/read errors propagate; changed records fail with EAGAIN and no signal. The identity-only API remains unchanged because it receives no authority path.
- Added unit coverage for stable, changed PID, changed generation and invalid records, plus a source-order checker proving the second read precedes signal dispatch. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Keep detached PID-file generations fail-closed

- Parent main: 4007bf51822f1a4c74c69a40c32c59eba1e8dcdd. The first revalidation change prevented signalling when a PID file selected a different generation, but returned ABSENT immediately. If the configured PID file disappeared while the originally selected process remained alive, the lifecycle wait could then incorrectly report STOPPED and authorize follow-up.
- When the PID-file path is absent or selects another identity, now validate the captured process: return ABSENT only if that exact generation is gone; if it is still running, return UNKNOWN with EAGAIN so the caller cannot proceed as though stop completed. UNKNOWN validation errors remain preserved.
- Strengthened the injected test so the PID-file changes on the fourth read, after capture/rescan and at the actual signal-stage revalidation. It requires UNKNOWN/EAGAIN and zero TERM/KILL signals. Exact-head Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Remove duplicate XY-C1 source trigger

- Parent main: 72ca83576481f658c63171a1c8b5fcc03ca3a5d8. Exact-head XY-C1 #48158727336 for c0553ed failed in the initial Samba shared-header checker before any product build: its push filter contained services_stor.c twice, violating the repository contract that every explicit path appear once. The original occurrence was already part of the workflow; the storage helper patch added a redundant second one.
- Removed only the new duplicate services_stor.c path while retaining the new storage helper scope-test path. The existing single source trigger remains active.
- Exact-head XY-C1 and workflow-size validation for this correction pending. No L3/L4 claim.

---

## 2026-12-08 — Revalidate PID-file selection immediately before lifecycle signals

- Parent main: c0553ed66099bf011d55390e99043c579eb5393d. PID-file lifecycle targets were captured from the configured file during preflight, but service_lifecycle_validate_identity() subsequently checked only the captured PID/start-time against procfs. If the PID file was atomically replaced after preflight, the detached process could still receive TERM/KILL or a notification.
- Re-read the configured PID file before each signal and compare the complete selected identity with the captured target before the existing process-identity validation. Missing/stale files return ABSENT; changed identities are never signalled; read errors remain UNKNOWN/fail-closed.
- Added a deterministic fake-reader test that changes the selected generation after the initial snapshot and rescan, proving the lifecycle sends no TERM or KILL. Exact-head Process lifecycle/AI Actions pending; no L3/L4 claim.

---

## 2026-12-08 — Share storage lifecycle helpers across daemon feature guards

- Parent main: aa894ae7a332ac7fa0cd56358520663f14e7c727. Firefly-enabled XY-C1 #48156001529 had passed every pre-build check but failed while linking RC: calls from the Firefly path referenced `storage_media_link_publish()` and `storage_rollback_failed_start()`, which were not present in the Firefly-only translation unit.
- Root cause was preprocessor scope, not missing object linkage: the media-link publisher definition was nested only under `APP_TRMD`, and the failed-start rollback definition only under `APP_MINIDLNA`. Both are shared by MiniDLNA, Firefly, Transmission and Aria.
- Moved both static helpers into the existing union guard for those four daemon families, before any individual app blocks and before their call sites. Removed the rollback block's unnecessary forward declarations for service-specific stop functions.
- Added a host Python regression that parses the preprocessor stack and asserts each helper is defined exactly once under the common guard before use. XY-C1 now runs it before firmware compilation and is triggered by the storage source/test paths.
- Parent XY-C1 #48157663013 had passed pre-build checks and was in Build XY-C1 at last poll. Exact-head validation for THIS COMMIT pending; no L3/L4 claim.

---

## 2026-12-09 — Verify PPTPD PID-file pathname after publication

- Parent main: 1a763efdcfd7ff6dd7baef05f03d5f06a729fe0e. `pptpd.c::log_pid()` validated the opened descriptor and completed the PID write, but after closing the descriptor it returned success without confirming the configured pathname still named that inode. Concurrent unlink/replacement during writing could leave pptpd running with a missing or substituted PID file.
- Added a post-close `lstat()` device/inode postcondition. Missing or replaced names now fail startup; inode-checked cleanup preserves a different replacement. Added an injected-write regression that replaces the path while the original fd remains pinned and verifies ESTALE plus intact replacement content.
- The existing PPTPD PID-file workflow already covers these source, header, test and checker paths. Exact-head Actions are pending. No L3/L4 claim.

---

## 2026-12-08 — Cover the full uint16 procfs argv boundary

- Parent main: 94662f89dfecf39419ca1355f3d123f1b23f8833. Exact-head BusyBox #48156427944 passed all C host regressions, `check_busybox_pidlist_scan.py` and `check_busybox_procps_stat.py`.
- The dynamic procfs cmdline reader caps its record at `UINT16_MAX`, matching `procps_status_t.argv_len`. Add an explicit large-record boundary test: accept exactly 65,535 bytes after fragmented reads; reject 65,536 bytes with `EOVERFLOW` and no output record.
- Register the boundary case with the existing source checker so the cap cannot silently drift from its regression.
- Firefly-enabled XY-C1 #48156001529 on b6f67e8 had passed all pre-build checks and remained in Build XY-C1. Exact-head validation for THIS COMMIT is pending.

---

## 2026-12-08 — Check argv-length reset at the enclosing cmdline block

- Parent main: fcd09f5be65d607d62a4dd2e1371b75e817d9c07. Exact-head BusyBox #48156154986 passed all GNU89/ASan/UBSan host regressions and `check_busybox_pidlist_scan.py`, then failed the stat source checker.
- The only remaining assertion mistake was scope: production correctly executes `sp->argv_len = 0` before `strcpy(filename_tail, "cmdline")`, but the checker sliced from that filename assignment and therefore could not see the reset.
- Move the reset assertion to the enclosing ARGVN/ARGV0 block and verify ordering: clear stale length, set cmdline filename, then publish the complete `uint16_t` length after a successful read.
- b6f67e8 SQLite Autosetup option correction was still at setup/dependency installation in XY-C1 run #48156001529; no target result yet.

---

## 2026-12-08 — Align procps cmdline contract with dynamically sized records

- Parent main: b6f67e82accbdc372e1caf187fe7b04fd17a7362. Exact-head BusyBox run #48155653368 on its parent 39a756e completed all C host regressions under GNU89/ASan/UBSan and passed the PID-list checker, but the final stat checker still required the old fixed-buffer cmdline `n < 0` / `n == 0` branches.
- Production now uses `read_to_alloc_buf()`, classifies ENOENT/ESRCH via `read_error`, treats `cmdline_length == 0` as a valid kernel-thread record, and sets the complete `argv_len` only for ARGVN. Update the source contract for those exact semantics and the heap ownership split.
- Concurrent SQLite compatibility correction b6f67e8 updated SQLite 3.49.2 Autosetup feature flags to `--disable-load-extension` and `--disable-json`; exact-head XY-C1 #48156001529 was in progress at last poll. Firmware L3 not yet verified.

---

## 2026-12-08 — Align SQLite 3.49.2 feature switches with Autosetup

- Parent main: 39a756e9e9b3757416982323a12e49a9e126ea4e. The Firefly-enabled XY-C1 run #48153975551 for 31d1f1b1ac3bf170a448d6f3e9d103042a8159fe passed SQLite cross-configure argument tests, firmware detector tests and production-path detection, then failed in SQLite configure with `Error: Unknown option --disable-dynamic-extensions`.
- The package was still using pre-3.49 configure names. SQLite 3.49.2 uses Autosetup: replace `--disable-dynamic-extensions` with `--disable-load-extension`, and `--disable-json1` with `--disable-json`. The 3.49.2 downstream packaging update documents these exact option changes; the unsupported `--target` had already been removed in the previous slice.
- Updated the package options and strengthened `test_libsqlite_configure_args.py` to pin the package version and require the new flags while rejecting both obsolete spellings. The make fixture also exercises the accepted feature switches.
- The previous exact Firefly-enabled build is an actual FAIL, not a host-only issue; this correction must pass a new exact-SHA run through SQLite configure, the optional Firefly dependency build, Build XY-C1, TRX verification and artifact upload before L3 is claimed.

---
## 2026-12-08 — Fix newline boundaries in the procps source checker

- Parent main: b7fe32bc941c227670fe5d109d880d718326dc2d. That commit replaced the obsolete direct `procps_read_with_retry()` assertion with checks for the new complete-record helpers.
- Static review found the newly added slice boundaries contained a double-escaped `\\n`, so Python would search for literal backslash-plus-n instead of an actual line break. Use `chr(10)` in both source slices to avoid escape-layer ambiguity.
- The dc8ae0c C regressions all passed and the PID-list source contract passed; exact-head BusyBox run #48155440893 for b7fe32 was in progress when this correction was prepared.
- Exact-head validation for THIS COMMIT is pending.

---

## 2026-12-08 — Update procps source contract for complete-record reads

- Parent main: dc8ae0c1e024141c897b283511d18152ba10f68e. Exact-head BusyBox run #48155121324 compiled and ran all GNU89/ASan/UBSan C regressions successfully, and `check_busybox_pidlist_scan.py` passed.
- The final source-contract step failed because `check_busybox_procps_stat.py` still required the removed direct call `procps_read_with_retry(fd, buf, PROCPS_BUFSIZE-1)`. The production reader now calls `procps_read_bounded_record_with()`, which calls `procps_read_with_retry_cb()`; argv reads use the dynamic bounded-record helper.
- Updated the contract to assert the new stat/argv call paths and verify both helpers use the bounded EINTR retry callback. No production-source change in this follow-up.
- Process inventory #48155121031 PASS; XY-C1 #48155121301 was still initializing at the last poll. Exact-head re-run pending.

---

## 2026-12-08 — Read complete procfs stat and argv records

- Parent main: e35e1b09223b19e2eb2a09a971e4503bad177b5a. Exact-head Process inventory #48154773788 and Firefly-enabled XY-C1 #48154773566 were in progress. The preceding 31d1f1b XY-C1 run had passed all pre-build checks and entered Build XY-C1.
- Static review found `read_to_buf()` made one `read(2)` call capped at 1023 bytes. `procps_scan()` then treated that prefix as a complete `/proc/PID/cmdline` snapshot. Fragmented reads could truncate even shorter records; long argv data could be cut before argument boundaries and create false process-name matches in `find_pid_by_name()`.
- Stat reads now use a fixed bounded reader with short-read accumulation and an EOF overflow probe. Cmdline reads use a geometrically growing allocation bounded by `UINT16_MAX`, the storage width of `procps_status_t.argv_len`. Over-limit records fail with `EOVERFLOW`; hard read and close errors retain their errno.
- Added scripted host regressions for EINTR/fragmented reads, exact-capacity EOF, over-limit records and hard read failures; strengthened the procps source checker. The existing BusyBox workflow covers every modified source/test/checker path and compiles host tests under GNU89/ASan/UBSan.
- Exact-head Actions are pending at commit creation; no L3/L4 claim.

---

## 2026-12-08 — Complete Firefly optional-library validation matrix

- Parent main: 31d1f1b1ac3bf170a448d6f3e9d103042a8159fe. Commit 31d1f1b1ac3bf170a448d6f3e9d103042a8159fe added SQLite to Firefly dependency detection and triggered a Firefly-enabled XY-C1 run. Its SQLite configure regression, firmware-input detector test and production-input detection passed; Build XY-C1 was still in progress at the last poll.
- Audited Firefly's actual configure arguments: iconv, SQLite3, FLAC and FFmpeg are enabled; libid3tag is passed explicitly, and its configure probe links with `-lz`. The configured mDNS backend defaults to POSIX, so Avahi is not an enabled external dependency.
- Extended the XY-C1 path filter and `has_firefly_package_changes()` to include libflac, libiconv, libid3tag and zlib alongside libav and libsqlite. Added a table-driven regression asserting every dependency path is a firmware input, requests the Firefly variant and appears in the workflow path filter.
- This closes the remaining obvious dependency-only trigger gaps. The current dependency-matrix commit's host and standard XY checks are pending; the Firefly-enabled MIPS build remains tracked on #48153975551.

---
## 2026-12-08 — Include SQLite in Firefly-enabled firmware validation

- Parent main: 9a3a09a4693a274e1793977654e4225401a58dfe. Commit 9a3a09a4693a274e1793977654e4225401a58dfe removes the generic unsupported `--target` from SQLite configure arguments and adds a standalone GNU make regression.
- Follow-up review found that Firefly's package Makefile configures mt-daapd with `--enable-sqlite3`, but the XY-C1 detector's `firefly_changed` classification only included Firefly source and libav. A SQLite-only change would trigger a normal XY-C1 build while leaving the optional Firefly package disabled.
- Added `trunk/libs/libsqlite/` as a Firefly production dependency in the detector and regression. Documented the mt-daapd link dependency next to the package-local configure filter. The existing workflow already watches the SQLite Makefile path, and will temporarily set CONFIG_FIRMWARE_INCLUDE_FIREFLY=y for this change.
- Exact-head XY-C1 run #48153225781 for 9a3a09a is still building; its SQLite cross-configure unit test and firmware-input detector test passed. The new commit will trigger a second build with Firefly explicitly enabled. No L3 claim until Build, TRX verification and artifact upload pass on that same SHA.

---
## 2026-12-08 — Drop the unsupported target flag for SQLite

- Parent main: 7568d8a1e0f3aecc63f0090207a60ca213d399ae. Its exact-head XY-C1 run is the first to get beyond the libav linker failure, but it stopped while configuring SQLite 3.49.2: the bundled configure reported `Error: Unknown option --target`.
- The generic package rules add `--target`, `--host` and `--build` to every package. SQLite's configure accepted the host/build values but not the unused target value. Remove only `--target=%` from SQLite's inherited CONFIGURE_ARGS, preserving the other cross-compilation flags and package-specific options.
- Add a GNU make behavior regression, register it as a firmware-validation checker, and run it before XY-C1 build; include SQLite Makefile and the regression in XY-C1 path filters to guarantee target validation.
- Exact-head SQLite test and firmware build pending; no L3/L4 claim.

---

## 2026-12-08 — Match pkill bounded-reader callback contract

- Parent main: a28afd41cfb0e1c72306723beee3823d20ea1a09. Exact-head BusyBox regression #48152293275 failed at the new pgrep host-test compile because the scripted callback accepted a context argument while the policy callback type did not.
- Make the policy callback context-aware, pass the script state through every test read, and bridge production `procps_read_with_retry` with a small adapter. The earlier undefined `UNUSED_PARAM` test-only failure from #48152127589 was corrected in a28afd4.
- Exact-head validation for THIS COMMIT is pending.

---

## 2026-12-08 — Keep the pkill bounded-reader test standalone-C clean

- Parent main: 98336407c15fe39bc7f5b54cd0850aa406098197. The bounded procfs reader is committed there; its exact-head Actions were starting.
- Static review found the new standalone policy test used `UNUSED_PARAM`, a BusyBox internal macro not provided by the system headers included by the host-only test. Replace it with a portable `(void)fd` cast so the GNU89 `-Werror` regression compiles independently of BusyBox headers.
- This does not change production behavior; exact-head Actions for the follow-up are pending.

---

## 2026-12-08 — Reject truncated pkill procfs command snapshots

- Parent main: e40e7205c72f22734b4d4459cfe9f77f8efec8ff. The Firefly PID-path replacement fence is in e40; exact Firefly host #48151502616, Process inventory #48151502523 and AI docs #48151502617 passed, while XY-C1 #48151502845 was at Build.
- Review found `pgrep_read_procfs_file()` made a single read capped at 1023 bytes and treated the returned prefix as complete. In whole-command `pkill -f -x` mode, a command line continuing past that prefix could be mistaken for an exact whole-command match.
- Added a bounded procfs record reader that tolerates fragmented reads, detects full-buffer truncation with a one-byte EOF probe, rejects over-limit records as `EOVERFLOW`, and preserves hard read errors. Wired it into all of pkill's repeated stat/cmdline identity snapshots.
- Added GNU89 policy coverage for fragmented records/embedded NULs, exact-capacity EOF, overflow and read-error propagation, and strengthened the production source checker. Existing BusyBox workflow path filters already cover all changed paths.
- Exact-head BusyBox regression, Process inventory and XY-C1 validation are pending at commit creation; no firmware L3 or router L4 claim.

---

## 2026-12-08 — Fence Firefly stop signals against PID-path replacement

- Parent main: 9cb35f6cf2d84b1f4ba19d4c1440c776d3683842. The package-local libav linker-driver fix is committed at 9cb35f6cf2d84b1f4ba19d4c1440c776d3683842. Its exact-head XY-C1 run #48150795621 passed the firmware-input detector and is currently building the target; Process inventory #48150795583 was still running at the last poll.
- Review found that os_signal_server() pinned and validated a PID-file descriptor, read a PID, checked /proc/<pid>/exe, then sent the signal without confirming that the configured pathname still named the descriptor inode. A concurrent rename/replacement could make the request use a detached PID record.
- The signal path now captures descriptor identity during the safe-fd check, resolves the configured path, and revalidates that it still names the same inode immediately before kill(). Missing/replaced paths fail closed; process executable identity validation remains in force.
- Extended the replacement regression to read and parse a valid PID from the pinned descriptor before replacing its pathname, then verify the identity predicate rejects the replacement. The static integration checker enforces parse → process identity → path identity → kill ordering.
- This production-source change triggers the conditional Firefly-enabled XY-C1 build. Exact-head Firefly host and MIPS/TRX/artifact Actions are pending; no L3 or L4 claim.

---
## 2026-12-08 — Pass the compiler driver through libav recursive make

- Parent main: ea7ba9c1d7a01f7fefab92a52f4f62de3a7a6335. The preceding configure-only `--ld="$(CC)"` fix is on that SHA; its exact-head XY-C1 run #48150436224 was still pending when this correction was prepared.
- Deeper review found that `Build/Compile/Default` also passes `LD="$(TARGET_LD)"` as a command-line variable through `MAKE_FLAGS`. GNU make command-line assignments override FFmpeg's generated `config.mak`, so configure's `--ld` alone cannot change the actual recursive link command; it would still invoke raw `mipsel-linux-musl-ld.bfd` with GCC-only `-Wl` options.
- Override `TARGET_LD` locally in the libav package to `$(TARGET_CC)`, before including package.mk. This reaches both configure and recursive make while leaving the repository-wide linker contract unchanged.
- Include `trunk/libs/libav/**` in XY-C1 path triggers and classify production libav paths as Firefly build dependencies, so future linker/decoder changes exercise the temporary Firefly-enabled target configuration. Extend the existing detector regression to cover this dependency and the package-scoped override.
- Exact-head host regression and Firefly-enabled XY-C1 Build/TRX/artifact validation are pending; no L3/L4 claim.

---

## 2026-12-08 — Use the cross-compiler driver for libav shared links

- Parent main: d03dce6849d0ba31e2b16d904773c183ae011607. Firefly host workflow #48148772300 passed on the parent commit, including GNU89/ASan/UBSan pidfile regressions and the Firefly source contract.
- The first Firefly-enabled XY-C1 target run #48148772287 confirmed detector output FIREFLY_CHANGED=true and switched the temporary config to CONFIG_FIRMWARE_INCLUDE_FIREFLY=y. The MIPS build then failed before compiling Firefly, while linking libav 0.11: raw mipsel-linux-musl-ld.bfd rejected GCC-driver flags '-Wl,-soname,...' and '-Wl,--gc-sections'.
- FFmpeg's configure supports --ld. The package wrapper exports LD as the raw linker, but FFmpeg's SHFLAGS/LDFLAGS are intended for a compiler driver. Set --ld="$(CC)" so ccache and the MIPS GCC driver consume the -Wl flags correctly; leave the generic linker setting unchanged for other packages.
- Added a static regression to require --ld="$(CC)" whenever the package selects shared libav output. Exact-head Firefly-enabled XY-C1 build and TRX/artifact validation are pending; no L3 claim yet.

---
## 2026-12-08 — Revalidate Firefly PID path after publication

- Parent main: c740ae900258c506fee68793fab541638d55da26. The first Firefly startup rollback implementation passed exact-head host workflow #48147004539.
- Review of the new success path exposed a remaining rename window: the daemon wrote through the pinned descriptor but never checked that the PID pathname still referred to that inode after the write. A concurrent replacement could therefore leave the process running without its PID published at the configured path.
- Added a reusable same-inode path predicate and revalidate after the bounded write, before startup succeeds. A missing/replaced path now fails startup, attempts same-inode rollback without deleting the replacement, and preserves the primary errno. The same predicate backs the initial pre-daemonization check and rollback.
- Runtime coverage now exercises same-path, ENOENT and atomically replaced states. The source checker enforces post-write/pre-close ordering and all five rollback sites.
- This Firefly production-source change should trigger the new conditional Firefly-enabled XY-C1 target build. Exact-head Firefly host and XY-C1 Actions are pending; no L3/L4 claim yet.

---
## 2026-12-08 — Repair Firefly-enabled XY-C1 workflow shell block

- Parent main: 07c38bbd6b96791217afef0d5d0735d8e8f2658b. The XY-C1 workflow-file validation run #48147949533 failed on commit 07c38bbd6b96791217afef0d5d0735d8e8f2658b. Inspection found the inserted build script had been corrupted at shell grep patterns containing the replacement token `$'`, duplicating later workflow steps and truncating the command.
- Reconstructed the complete Build XY-C1 step from the known-good parent workflow and inserted it by bounded string slicing. The Firefly option is enabled only for Firefly production changes, and the tracked template is restored by an EXIT trap.
- Tightened the regression to require the complete grep command and exactly one TRX verification and host-only reporting step, preventing a truncated shell block or duplicated YAML steps from passing.
- The earlier Firefly host workflow #48147004539 passed. Exact-head YAML, detector and XY-C1 Actions for this repair are pending; no target-build result is claimed.

---
## 2026-12-08 — Wire Firefly package into XY-C1 target validation

- Main parent: 6a80c413d25ecaf64d4dc796bebd5d79433490ae. The Firefly PID-file rollback at 07380aff6b20b96b2f3898f1ea713d61aca18a35 passed exact-head Firefly workflow #48147004539, including all GNU89/ASan/UBSan policy executables and PID-file source-integration checks.
- The XY-C1 workflow omitted the optional Firefly package from its path filter. The default XY-C1 template also sets CONFIG_FIRMWARE_INCLUDE_FIREFLY=n, so simply adding the path would still skip compiling the package.
- Added the Firefly production path to the firmware trigger, emitted a firefly_changed output from the complete Git-tree detector, and temporarily enables the optional package for Firefly production-source changes only. An EXIT trap restores the tracked template, and the step summary distinguishes this validation configuration.
- Added regression coverage for conditional package selection, Firefly production/test path classification and the temporary target-config override. Exact-head Actions are pending. No L3 claim is made until a Firefly production-source push completes the enabled MIPS build, TRX verification and artifact upload.

---
## 2026-12-08 — Preserve earlier PID 1 alarms when scheduling Optware polling

- Parent: `07380aff6b20b96b2f3898f1ea713d61aca18a35`. The Optware result-pipe FD_CLOEXEC integration at `ca0b6c900e255a2f0360a99e18cfa40831a04319` passed storage-hotplug workflow #48145637730. A nearby review found `start_rwfs_optware()` called `alarm(5)` unconditionally. SIGALRM is shared by PID 1 deferred work; the read-retry scheduler explicitly preserves a shorter existing deadline, but the Optware call could replace one with five seconds and delay unrelated pending work.
- Added `storage_optware_preserve_earlier_alarm()` with regression cases for no existing alarm, shorter/equal/later deadlines, and a zero-delay request. Production now reads the previous remaining alarm, schedules the five-second result poll, and restores the earlier deadline if needed.
- Strengthened both embedded storage-hotplug source-audit copies to require the wrapper and policy use rather than a raw `alarm(5)` in `start_rwfs_optware()`.
- Exact-head storage-hotplug, process inventory/umbrella, AI handoff and XY-C1 actions are pending at commit creation.

---

## 2026-12-08 — Roll back failed Firefly PID-file publication

- Main parent: ca0b6c900e255a2f0360a99e18cfa40831a04319. The preceding Optware result-pipe close-on-exec change is commit ca0b6c900e255a2f0360a99e18cfa40831a04319; its host checks passed and exact-head XY-C1 #48145638077 was still running when this slice began.
- Source review found that Firefly os_init() could leave a truncated or partial PID file after PID formatting, write, or close failure. A failed privilege drop also left a valid-looking PID path although main exits and the daemon never completes startup.
- Added descriptor identity capture, absolute-path resolution before daemonization, and same-inode cleanup. Rollback refuses to unlink a replacement path and preserves the original failure errno.
- Added GNU89 policy coverage for removing the original file, treating ENOENT as idempotent success, and preserving an atomically replaced path while the original descriptor pins its inode. Extended the Firefly source checker to require all four rollback sites.
- The existing Firefly configuration workflow already includes every changed source, policy, test and checker path. Exact-head host Actions for this commit are pending; no L3 or L4 validation is claimed.

---
## 2026-12-08 — Apply both close-on-exec flags to the Optware result pipe

- Main parent: `37c373eaed3895ba5ba0a5a580cab7a69caf23d4`. Source review found that `storage_optware_configure_result_pipe()` already had regression coverage proving the read end is nonblocking and both pipe descriptors are `FD_CLOEXEC`, but `rwfs_optware_start_worker()` duplicated only the nonblocking read-end setup and write-end close-on-exec setup. The PID 1 read end could therefore leak across an unrelated exec while the asynchronous MTD worker was pending.
- Replaced the duplicated `fcntl()` sequence with the tested shared helper. Failure still follows the existing cleanup path, which closes both descriptors. Removed the now-unused local `flags`.
- Tightened both duplicated storage-hotplug source-audit blocks to require the production helper call and independently verify the helper applies `FD_CLOEXEC` to both ends. The existing `storage_optware_start_policy.c` test checks read-end `O_NONBLOCK` and `FD_CLOEXEC` on both descriptors.
- Exact-head storage-hotplug, process inventory/umbrella and XY-C1 validation are pending at commit creation. No new firmware or router-level result is claimed.

---

## 2026-12-08 — Correct LPRng rollback source-checker boundary

- Parent: `d642b5543583a1aef2fce0f71b25e0dcc5dfa0dd`. Exact LPRng workflow #48142781743 compiled and passed the new `sig_atomic_t` policy regression and all preceding policy/integration steps. The final static checker failed because its new rollback helper selector used a doubly escaped newline, so `handler_body()` searched for a literal backslash-n sequence that does not occur in the C source.
- Replaced the fragile signature extraction with a source prefix ending at the first signal-flag declaration, which includes `lpd_rollback_failed_fork()` and excludes later reaper code. The checker still requires both the PID-generation and signal-safe mirror reset in that rollback block. Production source and test executable are unchanged.
- XY-C1 workflow #48142782056 for source SHA `d642b5543583a1aef2fce0f71b25e0dcc5dfa0dd` is still running; this checker-only commit will trigger its own exact-head LPRng and firmware validation runs. No L3/L4 claim.

---

## 2026-12-08 — Keep LPRng SIGUSR2 handler PID access signal-safe

- Base: `510e67bee8a3b8a8bfd2e2d841cc1cc9f73c5e47`. LPRng exact workflow #48141152499 passes the prior child-reaper slice, but `sig_remove()` still read `lptstatus.pid`, an ordinary `int` from asynchronous signal context.
- Added `volatile sig_atomic_t lpd_signal_worker_pid` with a compile-time width guard. The parent publishes it after PID-generation handling and before clearing the fork-pending latch. Failed-fork rollback clears it; the SIGUSR2-masked reaper callback clears it before restoring the signal mask. The handler reads one local snapshot and never dereferences `lptstatus`.
- Added a GNU89 policy regression and stronger static source checks for handler state, publication and cleanup ordering. Exact-head LPRng and XY-C1 Actions pending; older XY run #48140742177 is still for source SHA `8e94a60aaf6874b61c7d3aedee0f71de0f17f286` and does not validate this new change. No L3/L4 claim.

---

## 2026-12-08 — Verify LPRng untracked-child termination fallback

- Source commit: 8e94a60aaf6874b61c7d3aedee0f71de0f17f286. Checker correction: 70b20ff26be510aed9dff61bf14fc9e2611ea01b.
- Exact-head LPRng run #48141152499 PASS on 70b20ff. The new bounded child-reaper policy tests passed (SIGKILL success, ESRCH/already-exited, EPERM, missing errno, unexpected status, and invalid PID); all existing GNU89/ASan/UBSan tests and both LPRng source integration checkers passed.
- The first run #48140742292 on 8e94a60 failed only because the static checker sliced the extracted main body using an invalid relative opening-if locator and expected the wrong diagnostic phrase. The checker-only correction in 70b20ff passed the full workflow; production C was unchanged between the two commits.
- Process inventory #48140742340, NVRAM #48140742319, HTTPD #48140742428, MiniUPnP select/UDP/NFQUEUE #48140742390/#48140742332/#48140742317, 802.1x #48140742215, process umbrella #48140742224 and AI handoff #48141152532 passed. XY-C1 #48140742177 remains in Build XY-C1 on source SHA 8e94a60; TRX verification and artifact upload are pending. No L3 claim until all three finish on that exact source SHA.

---

## 2026-12-08 — Fix LPRng untracked-worker source-checker boundaries

- Parent main: 8e94a60aaf6874b61c7d3aedee0f71de0f17f286. Exact-head LPRng run #48140742292 passed the new GNU89/ASan/UBSan child-reaper policy executable and all other policy/source integrations, then failed in scripts/check_lprng_sigchld.py.
- The checker tried to find the opening `if (...)` from inside a body extracted by `handler_body()`; the function-body slice made that relative search brittle. The production call was present at the exact expected identity_publish offset. The checker also expected the diagnostic phrase "cannot terminate" while the implementation emits "or terminate" after the identity error.
- Changed the checker to inspect the generation-capture block from the exact identity_publish offset through the fork-guard release and aligned the diagnostic assertion. No production C or policy test changed.
- Re-run the full exact-head LPRng workflow; the failed run was a checker-only failure after host policy tests passed. XY-C1 #48140742177 is independently pending on the parent source SHA.

---

## 2026-12-08 — Terminate LPRng workers whose PID generation cannot be captured

- Parent main: cc49c64af7e07dec1a885b1749ddc6cbe26a4514.
- The active LPD listener reserves a printer, forks a direct worker, and then reads /proc/PID/stat field 22 to publish its PID generation. On a procfs read/parse failure it previously left the worker running with start_time=0. Cancellation deliberately rejects that unverified identity, so a live worker could remain uncancellable and hold printer-busy state indefinitely.
- The parent now sends SIGKILL to the still-unreaped direct child before clearing the fork/publication guard. This numeric PID use is bounded to the interval before waitpid releases it: SIGCHLD only latches work, and this parent has not reaped that child. The normal SIGCHLD reaper retains final PID/busy-state cleanup; ESRCH is treated as already exited, while other kill failures are logged at CRIT and never converted into false success.
- Added GNU89/ASan/UBSan policy coverage for successful signalling, ESRCH, EPERM, missing errno, invalid status and invalid PID; extended the source contract to enforce signal-before-guard-release ordering. Exact-head Actions pending. No L3/L4 claim.

---

## 2026-12-08 — Trigger XY-C1 firmware validation for xl2tpd production changes

- The userland build list includes `xl2tpd` unconditionally (`trunk/user/Makefile`, `dir_y += xl2tpd`), and its package Makefile builds and installs `/usr/sbin/xl2tpd`.
- The XY-C1 workflow's push path allowlist omitted `trunk/user/xl2tpd/**`. Consequently the production hardening in `45df173778d94c33edefb73192806efddc5c215f` did not schedule the XY-C1 firmware workflow. Its dedicated GNU89/ASan/UBSan and production integration workflow #48138157499 passed, but that is not a firmware target build.
- Added the package path to the XY-C1 workflow and a unit regression that checks the unconditional package inclusion, the path filter, and host-only classification of its test directory. Editing the workflow itself is fail-safe classified as a production-input change, so the new exact-head run should exercise Build XY-C1, TRX verification and artifact upload.
- Exact-head Actions for this commit are pending at commit creation. No L3 or L4 claim until matching evidence is available.

---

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

## 2026-12-08 持续开发

- `8e328f9809d61ccc916579f824e59457248c9061`：`mdev`、`bootchartd` 的进程列表快照改为 recoverable realloc；OOM/溢出路径释放活动 procfs iterator，信号发送前失败关闭。CI：BusyBox procps stat parser stability regression: completed/success (48195477350); Process lifecycle inventory - 8e328f9809d61ccc916579f824e59457248c9061: completed/success (48195477380); XY-C1 Firmware Validation: in_progress/PENDING (48195477417); HTTPD Authentication and Security Regression: completed/success (48195477355); USB storage hotplug stability regression: completed/success (48195477328); NVRAM transaction boundary audit: completed/success (48195477507)。
- `0f3ba5a3baeb433481f0071942f9a34e9290d6fd`：`pgrep/pkill` staged PID 列表与 `-n` 命令快照采用可恢复分配；失败时释放 iterator、保留 errno，并在部分快照上禁止后续动作。CI：Shadowsocks proxy process lifecycle regression: completed/success (48196108907); NVRAM transaction boundary audit: completed/success (48196108891); Process lifecycle inventory - 0f3ba5a3baeb433481f0071942f9a34e9290d6fd: completed/success (48196108901); HTTPD Authentication and Security Regression: completed/cancelled (48196108935); USB storage hotplug stability regression: completed/cancelled (48196108890); BusyBox procps stat parser stability regression: completed/success (48196108896)。
- 接力下一项：核验文档提交 SHA 的 Actions；继续排查 `fuser.c` / `pstree.c` 等剩余 procps 扫描消费者的分配失败和 incomplete-snapshot 处理。
